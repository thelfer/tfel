/*!
 * \file   mfront/include/MFront/GenericParallel/Kokkos.hxx
 * \brief  This file declares the primitive of the `kokkos` backend of the
 * `generic-parallel` interfaces, based on Kokkos.
 * \date   05/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_GENERICPARALLEL_KOKKOS_HXX
#define LIB_MFRONT_GENERICPARALLEL_KOKKOS_HXX

#include <new>
#include <utility>
#include <Kokkos_Core.hpp>

// The supported builds of Kokkos are the ones of Kokkos 5.3. Kokkos 4 is
// refused, as are the backends and the options that Kokkos has removed
// between its versions 5.0 and 5.3, whatever the version of Kokkos
// (OpenMPTarget backend, legacy implementation of the views and code
// deprecated in Kokkos 4, which the unified memory as the default memory
// space of CUDA requires).
//
// The OpenACC backend is also refused. Kokkos then performs its atomic
// operations by the ones of OpenACC, on the threads of the host too, and
// updates of the statistics are lost in the loops of the OpenMP execution
// space (Kokkos 5.3.1 built by `nvc++` 25.11, the only compiler that Kokkos
// 5.3 supports for this backend).
//
// The NextSilicon backend is refused too: Kokkos does not then declare
// `Kokkos::SharedHostPinnedSpace`, in which the blocks of statistics are
// allocated.
#if KOKKOS_VERSION < 50000
#error "kokkos backend: Kokkos 5.0 or later is required"
#elif defined(KOKKOS_ENABLE_OPENMPTARGET)
#error "kokkos backend: Kokkos_ENABLE_OPENMPTARGET is not supported"
#elif defined(KOKKOS_ENABLE_IMPL_VIEW_LEGACY)
#error "kokkos backend: Kokkos_ENABLE_IMPL_VIEW_LEGACY is not supported"
#elif defined(KOKKOS_ENABLE_DEPRECATED_CODE_4)
#error "kokkos backend: Kokkos_ENABLE_DEPRECATED_CODE_4 is not supported"
#elif defined(KOKKOS_ENABLE_OPENACC)
#error "kokkos backend: Kokkos_ENABLE_OPENACC is not supported"
#elif defined(KOKKOS_ENABLE_NEXTSILICON)
#error "kokkos backend: Kokkos_ENABLE_NEXTSILICON is not supported"
#endif

#include "MFront/GenericParallel/Batch.hxx"
#include "MFront/GenericParallel/StatusBlockPool.hxx"
#include "MFront/GenericParallel/KokkosUtilities.hxx"
#include "MFront/GenericParallel/KokkosBackendExecutionPolicy.hxx"

namespace mfront::generic_parallel::kokkos {

  namespace internals {

    //! \brief atomic operations of the statistics, provided by Kokkos
    struct Atomics {
      //! \brief add a value to a counter
      KOKKOS_FUNCTION static void add(atomic_size_type* const p,
                                      const atomic_size_type v) {
        Kokkos::atomic_add(p, v);
      }
      //! \brief replace a counter by the minimum of its value and a value
      KOKKOS_FUNCTION static void min(atomic_size_type* const p,
                                      const atomic_size_type v) {
        Kokkos::atomic_min(p, v);
      }
      /*!
       * \brief set a flag (see `signalEvents`), by an exchange: on the CUDA
       * devices, Kokkos performs the additions of 64 bits integers by
       * compare-and-swap loops, which the threads signalling the first
       * events would repeat
       * \return true if the flag was already set
       */
      KOKKOS_FUNCTION static bool testAndSet(atomic_size_type* const p) {
        return Kokkos::atomic_exchange(p, atomic_size_type{1}) != 0;
      }
    };

    /*!
     * \brief kernel applying a function at one point and updating the
     * statistics of the batch, called by the loops of Kokkos (see
     * `Kokkos::parallel_for`).
     *
     * The statistics are updated by atomic operations, which are only
     * performed if an event occurs at this point (see `updateStatistics`).
     *
     * \tparam Statistics: statistics updated by the devices
     * \tparam PointFunction: function object applied at one point
     */
    template <typename Statistics, typename PointFunction>
    struct Kernel {
      //! \brief apply the function at the `i`-th point
      KOKKOS_FUNCTION void operator()(const size_type i) const {
        const auto r = this->f(i);
        if (this->statistics != nullptr) {
          updateStatistics<Atomics>(*(this->statistics), r, this->rdt0,
                                    this->signalled, this->events);
        }
      }
      //! \brief function object applied at one point
      PointFunction f;
      //! \brief statistics, accessible by the device, or null if the
      //! function never reports an event
      Statistics* statistics;
      //! \brief flag set by the threads which signal an event, if the
      //! statistics are the ones of a block (see `StatisticsBlock`)
      atomic_size_type* signalled;
      //! \brief flag set by the first thread which signals an event (see
      //! `signalEvents`), or null
      int* events;
      //! \brief ordered key of the initial time step scaling factor
      atomic_size_type rdt0;
    };

    /*!
     * \return a block of statistics (see `StatisticsBlock`), the statistics
     * being allocated in the memory space of the execution space, on the
     * device of the given instance, or a null pointer if an allocation
     * failed
     * \tparam Statistics: statistics updated by the devices
     * \param[in] space: instance of the execution space
     * \param[in] shared: if true, the block is allocated in the pinned
     * memory of the host (`Kokkos::SharedHostPinnedSpace`), which the device
     * accesses
     */
    template <typename Statistics, typename ExecutionSpace>
    StatisticsBlock<Statistics>* allocateStatisticsBlock(
        const ExecutionSpace& space, const bool shared) noexcept {
      using Block = StatisticsBlock<Statistics>;
      using MemorySpace = typename ExecutionSpace::memory_space;
      auto* const device =
          allocate<DeviceStatistics<Statistics>, MemorySpace>(space);
      if (device == nullptr) {
        return nullptr;
      }
      auto* const block =
          shared ? allocate<Block, Kokkos::SharedHostPinnedSpace>(space)
                 : allocate<Block, Kokkos::HostSpace>(space);
      if (block == nullptr) {
        deallocate<MemorySpace>(space, device);
        return nullptr;
      }
      return ::new (block) Block{
          .device = device, .neutral = false, .events = 0, .statistics = {}};
    }  // end of allocateStatisticsBlock

    /*!
     * \return the pool of blocks holding the statistics of the synchronous
     * computations of a function of the generated library on the devices
     * (see `StatisticsBlock`). The blocks are identified by the device of
     * the instance of the execution space (see `getDevice`).
     * \tparam Statistics: statistics updated by the devices
     * \tparam PointFunction: function applied at the points, which is
     * specific to a generated function
     * \tparam ExecutionSpace: execution space
     *
     * As for the `cuda` and `hip` backends, each generated function, and
     * thus each generated library, has its own pool: a pool shared by
     * several libraries through the dynamic linker would be destroyed when
     * the library which initialized it is unloaded, even if another library
     * still uses it.
     */
    template <typename Statistics,
              typename PointFunction,
              typename ExecutionSpace>
    auto& getStatisticsBlocks() noexcept {
      using Device = decltype(getDevice(std::declval<const ExecutionSpace&>()));
      using Pool = StatusBlockPool<StatisticsBlock<Statistics>, Device>;
      static auto pool = Pool{};
      return pool;
    }  // end of getStatisticsBlocks

  }  // end of namespace internals

  /*!
   * \brief apply a function at the points of a batch and report the
   * statistics of the batch.
   *
   * Kokkos must have been initialized by the calling code. The statistics
   * are updated by atomic operations, only performed if an event occurs at
   * a point. If the calling code gives statistics, they are updated, and
   * this function returns once the kernels are launched if the computations
   * are asynchronous. Otherwise, the statistics are held by a local variable
   * if the execution space accesses the memory of the host, and otherwise by
   * a block of a pool, the statistics being in the memory of the device of
   * the instance of the execution space (see `StatisticsBlock`), as by the
   * GPU and SYCL backends: a call without event performs neither copy nor
   * additional synchronization. As for the SYCL backend, a SYCL device
   * which can't access the pinned memory of the host can't signal events:
   * the statistics are then reset and copied back at each call. A
   * synchronous computation waits for the completion of the kernels of the
   * instance of the execution space. The device of an instance of a CUDA or
   * HIP execution space is made the current device of the calling thread,
   * as Kokkos does.
   *
   * \tparam ExecutionSpace: execution space, which accesses the memory of
   * the host, or is `Kokkos::Cuda`, `Kokkos::HIP` or `Kokkos::SYCL`
   * \tparam StatisticsHandler: handler of the statistics (see
   * `MFront/GenericParallel/Batch.hxx`)
   * \tparam PointFunction: function object taking the index of a point and
   * returning the statistics associated with this point
   * \param[in,out] s: output status, which must have been initialized
   * \param[in] n: number of points
   * \param[in] e: execution of the batch. The policy is a
   * `KokkosBackendExecutionPolicy<ExecutionSpace>`, or null for the default
   * instance of the execution space.
   * \param[in] h: handler of the statistics
   * \param[in] f: function
   * \return the status
   */
  template <typename ExecutionSpace,
            typename StatisticsHandler,
            typename PointFunction>
  int apply(typename StatisticsHandler::OutputStatus& s,
            const size_type n,
            const BatchExecution<typename StatisticsHandler::Statistics>& e,
            const StatisticsHandler& h,
            const PointFunction& f) {
    using Statistics = typename StatisticsHandler::Statistics;
    using Kernel = internals::Kernel<Statistics, PointFunction>;
    using ExecutionPolicy = KokkosBackendExecutionPolicy<ExecutionSpace>;
    constexpr auto label = "mfront::generic_parallel::kokkos::apply";
    if (n == 0) {
      return s.status;
    }
    // the instance of Kokkos tested here is the one of the library. The
    // calling code may have initialized another one, for instance if it is
    // linked with a static library of Kokkos
    if (!Kokkos::is_initialized()) {
      return report(s, -7,
                    "the instance of Kokkos used by this library is not "
                    "initialized: the calling code must initialize Kokkos "
                    "and be linked with the same shared library of Kokkos "
                    "as this library");
    }
    const auto p = checkBackendExecutionPolicy<ExecutionPolicy>(
        e.policy, e.statistics != nullptr);
    if (p.error != nullptr) {
      return report(s, -5, p.error);
    }
    const auto space =
        p.policy == nullptr ? ExecutionSpace{} : p.policy->execution_space;
    const auto error =
        ensureStackSize<Kernel>(space, p.common_options.preserve_stack_size);
    if (!error.empty()) {
      return report(s, -7, error);
    }
    const auto range =
        Kokkos::RangePolicy<ExecutionSpace, Kokkos::IndexType<size_type>>(space,
                                                                          0, n);
    const auto rdt0 = toOrderedKey(h.initial().rdt);
    if ((e.statistics != nullptr) || (!h.hasEvents())) {
      // statistics given by the calling code: the result is given by the
      // report function of the library. Without event, the statistics, if
      // any, are not accessed by the kernel, as for the GPU backends
      Kokkos::parallel_for(label, range,
                           Kernel{f, e.statistics, nullptr, nullptr, rdt0});
      if (!p.common_options.asynchronous) {
        space.fence();
      }
      return s.status;
    }
    // synchronous computations: the statistics are held by a local variable
    // if the execution space accesses the memory of the host, and otherwise
    // by a block of the pool (see `StatisticsBlock`)
    auto statistics = Statistics{};
    h.initialize(statistics);
    if constexpr (Kokkos::SpaceAccessibility<ExecutionSpace,
                                             Kokkos::HostSpace>::accessible) {
      Kokkos::parallel_for(label, range,
                           Kernel{f, &statistics, nullptr, nullptr, rdt0});
      space.fence();
      return h.report(s, statistics);
    } else {
      static_assert(is_device_execution_space<ExecutionSpace>,
                    "the kokkos backend supports the execution spaces which "
                    "access the memory of the host, Kokkos::Cuda, "
                    "Kokkos::HIP and Kokkos::SYCL");
      using MemorySpace = typename ExecutionSpace::memory_space;
      using Bytes = Kokkos::View<char*, MemorySpace, Kokkos::MemoryUnmanaged>;
      using HostBytes =
          Kokkos::View<char*, Kokkos::HostSpace, Kokkos::MemoryUnmanaged>;
      // a device which can't access the pinned memory of the host can't
      // signal events: the flag of the block is then left set
      const auto shared = accessesHostPinnedMemory(space);
      const auto block =
          internals::getStatisticsBlocks<Statistics, PointFunction,
                                         ExecutionSpace>()
              .acquire(getDevice(space), [&space, shared]() noexcept {
                return internals::allocateStatisticsBlock<Statistics>(space,
                                                                      shared);
              });
      auto* const b = block.get();
      if (b == nullptr) {
        return report(s, -7,
                      "unable to allocate the statistics of the evaluation");
      }
      if (!b->neutral) {
        // reset, after an event or at the first use. The copy is completed
        // before the kernels are launched: its source would not outlive an
        // exception thrown by their launch
        auto neutral = getNeutralStatistics(statistics);
        Kokkos::deep_copy(
            space, Bytes(reinterpret_cast<char*>(b->device), sizeof(neutral)),
            HostBytes(reinterpret_cast<char*>(&neutral), sizeof(neutral)));
        space.fence();
      }
      b->neutral = false;
      b->events = shared ? 0 : 1;
      Kokkos::parallel_for(label, range,
                           Kernel{f, &(b->device->statistics),
                                  &(b->device->signalled),
                                  shared ? &(b->events) : nullptr, rdt0});
      space.fence();
      if (b->events == 0) {
        b->neutral = true;
        return h.report(s, statistics);
      }
      Kokkos::deep_copy(space,
                        HostBytes(reinterpret_cast<char*>(&(b->statistics)),
                                  sizeof(Statistics)),
                        Bytes(reinterpret_cast<char*>(&(b->device->statistics)),
                              sizeof(Statistics)));
      space.fence();
      return h.report(s, mergeBlockStatistics(statistics, b->statistics));
    }
  }  // end of apply

  /*!
   * \return the primitive of the backend, called by the functions of the
   * interfaces (see for instance `mfront::gpmp::evaluateBatch`)
   * \tparam ExecutionSpace: execution space
   */
  template <typename ExecutionSpace>
  auto makeApply() {
    return [](auto& s, const size_type n, const auto& e, const auto& h,
              const auto& f) {
      return kokkos::apply<ExecutionSpace>(s, n, e, h, f);
    };
  }  // end of makeApply

}  // end of namespace mfront::generic_parallel::kokkos

#endif /* LIB_MFRONT_GENERICPARALLEL_KOKKOS_HXX */
