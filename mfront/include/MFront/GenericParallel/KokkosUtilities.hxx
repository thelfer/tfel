/*!
 * \file   mfront/include/MFront/GenericParallel/KokkosUtilities.hxx
 * \brief  This file declares the functions used by the primitive of the
 * `kokkos` backend of the `generic-parallel` interfaces: device of an
 * instance of an execution space, memory of the statistics and stack size
 * of the threads of the device.
 * \date   08/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_GENERICPARALLEL_KOKKOSUTILITIES_HXX
#define LIB_MFRONT_GENERICPARALLEL_KOKKOSUTILITIES_HXX

#include <string>
#include <cstddef>
#include <utility>
#include <type_traits>
#include <Kokkos_Core.hpp>
#if defined(KOKKOS_ENABLE_CUDA) || defined(KOKKOS_ENABLE_HIP)
#include "MFront/GenericParallel/GPUStackSize.hxx"
#endif

namespace mfront::generic_parallel::kokkos {

  /*!
   * \brief true if the kernels of an execution space run on a GPU, by the
   * runtime with which Kokkos is built (`Kokkos::Cuda` or `Kokkos::HIP`)
   * \tparam ExecutionSpace: execution space
   */
  template <typename ExecutionSpace>
  inline constexpr bool is_gpu_execution_space =
#if defined(KOKKOS_ENABLE_CUDA)
      std::is_same_v<ExecutionSpace, Kokkos::Cuda>;
#elif defined(KOKKOS_ENABLE_HIP)
      std::is_same_v<ExecutionSpace, Kokkos::HIP>;
#else
      false;
#endif

  /*!
   * \brief true if an execution space is `Kokkos::SYCL`, whose kernels run
   * on the device of a queue
   * \tparam ExecutionSpace: execution space
   */
  template <typename ExecutionSpace>
  inline constexpr bool is_sycl_execution_space =
#if defined(KOKKOS_ENABLE_SYCL)
      std::is_same_v<ExecutionSpace, Kokkos::SYCL>;
#else
      false;
#endif

  /*!
   * \brief true if the kernels of an execution space run on a device whose
   * statistics are held by a block (see `StatisticsBlock`): `Kokkos::Cuda`,
   * `Kokkos::HIP` or `Kokkos::SYCL`
   * \tparam ExecutionSpace: execution space
   */
  template <typename ExecutionSpace>
  inline constexpr bool is_device_execution_space =
      is_gpu_execution_space<ExecutionSpace> ||
      is_sycl_execution_space<ExecutionSpace>;

  /*!
   * \return the device of an instance of an execution space. The instances
   * of the CUDA and HIP execution spaces may be on different devices, and
   * the ones of the SYCL execution space on different devices and contexts:
   * the device of an instance of the SYCL execution space is identified by
   * the device and the context of its queue. The other execution spaces
   * have a single device.
   * \param[in] s: instance of the execution space
   */
  template <typename ExecutionSpace>
  auto getDevice(const ExecutionSpace& s) {
    if constexpr (is_gpu_execution_space<ExecutionSpace>) {
#if defined(KOKKOS_ENABLE_CUDA)
      return s.cuda_device();
#elif defined(KOKKOS_ENABLE_HIP)
      return s.hip_device();
#endif
    } else if constexpr (is_sycl_execution_space<ExecutionSpace>) {
#if defined(KOKKOS_ENABLE_SYCL)
      const auto& q = s.sycl_queue();
      return std::pair{q.get_device(), q.get_context()};
#endif
    } else {
      static_cast<void>(s);
      return 0;
    }
  }  // end of getDevice

  /*!
   * \return true if the device of an instance of an execution space
   * accesses the pinned memory of the host
   * (`Kokkos::SharedHostPinnedSpace`), which the CUDA and HIP devices do. A
   * SYCL device may not support the host allocations of the unified shared
   * memory.
   * \param[in] s: instance of the execution space
   */
  template <typename ExecutionSpace>
  bool accessesHostPinnedMemory(const ExecutionSpace& s) {
    if constexpr (is_sycl_execution_space<ExecutionSpace>) {
#if defined(KOKKOS_ENABLE_SYCL)
      return s.sycl_queue().get_device().has(
          ::sycl::aspect::usm_host_allocations);
#endif
    } else {
      static_cast<void>(s);
      return true;
    }
  }  // end of accessesHostPinnedMemory

  /*!
   * \return a memory space of Kokkos for the objects used by an instance
   * of an execution space. The allocations of SYCL belong to the context of
   * a queue: the memory spaces of SYCL are the ones of the queue of the
   * instance.
   * \tparam MemorySpace: memory space
   * \param[in] s: instance of the execution space
   */
  template <typename MemorySpace, typename ExecutionSpace>
  MemorySpace getMemorySpace(const ExecutionSpace& s) {
#if defined(KOKKOS_ENABLE_SYCL)
    if constexpr (is_sycl_execution_space<ExecutionSpace> &&
                  std::is_constructible_v<MemorySpace, ::sycl::queue>) {
      return MemorySpace{s.sycl_queue()};
    } else {
      static_cast<void>(s);
      return MemorySpace{};
    }
#else
    static_cast<void>(s);
    return MemorySpace{};
#endif
  }  // end of getMemorySpace

  /*!
   * \return an object allocated in a memory space of Kokkos, on the device
   * of an instance of an execution space, or a null pointer if the
   * allocation failed
   * \tparam T: type of the object, which must be trivially copyable
   * \tparam MemorySpace: memory space
   * \param[in] s: instance of the execution space
   */
  template <typename T, typename MemorySpace, typename ExecutionSpace>
  T* allocate(const ExecutionSpace& s) noexcept {
    static_assert(std::is_trivially_copyable_v<T>,
                  "the allocated objects must be trivially copyable");
    try {
      return static_cast<T*>(getMemorySpace<MemorySpace>(s).allocate(
          s, "mfront::generic_parallel::kokkos::allocate", sizeof(T)));
    } catch (...) {
    }
    return nullptr;
  }  // end of allocate

  /*!
   * \brief free an object allocated by `allocate`
   * \tparam MemorySpace: memory space in which the object was allocated
   * \tparam T: type of the object
   * \param[in] s: instance of the execution space
   * \param[in] p: object
   */
  template <typename MemorySpace, typename ExecutionSpace, typename T>
  void deallocate(const ExecutionSpace& s, T* const p) noexcept {
    try {
      // the memory spaces of Kokkos take the size of the block to free it
      getMemorySpace<MemorySpace>(s).deallocate(
          "mfront::generic_parallel::kokkos::allocate", p, sizeof(T));
    } catch (...) {
    }
  }  // end of deallocate

#if defined(KOKKOS_ENABLE_CUDA) || defined(KOKKOS_ENABLE_HIP)

  /*!
   * \brief kernel which is never launched: its attributes give the stack
   * size required by the kernel of Kokkos applying a function object at the
   * points of a range (see `Kokkos::parallel_for`).
   *
   * Kokkos does not increase the stack size of the threads, which may be
   * too small by default (see `gpu::ensureStackSize`), and gives no access
   * to its kernels. As them, this kernel takes the function object by value
   * and applies it at an index computed from the coordinates of the thread.
   *
   * \tparam Function: function object applied at one point by the loop
   */
  template <typename Function>
  __global__ void stackSizeProbe(const Function f) {
    f(blockDim.x * blockIdx.x + threadIdx.x);
  }  // end of stackSizeProbe

#endif /* defined(KOKKOS_ENABLE_CUDA) || defined(KOKKOS_ENABLE_HIP) */

  /*!
   * \brief increase the stack size of the threads of the device of an
   * instance of an execution space if the given function object, applied at
   * the points of a range in a CUDA or HIP execution space, requires it (see
   * `stackSizeProbe`). As Kokkos does before its own calls to the runtime,
   * the device of the instance is made the current device of the calling
   * thread. Nothing is done for the other execution spaces.
   * \return an error message, empty on success
   * \tparam Function: function object applied at one point by the loop
   * \param[in] s: instance of the execution space
   * \param[in] preserve: if true, the stack size is not modified, and an
   * error is returned if it is too small
   */
  template <typename Function, typename ExecutionSpace>
  std::string ensureStackSize(const ExecutionSpace& s, const bool preserve) {
    static_cast<void>(s);
    static_cast<void>(preserve);
#if defined(KOKKOS_ENABLE_CUDA) || defined(KOKKOS_ENABLE_HIP)
    if constexpr (is_gpu_execution_space<ExecutionSpace>) {
      const auto e = MFRONT_GENERIC_PARALLEL_GPU_API(SetDevice)(getDevice(s));
      if (e != MFRONT_GENERIC_PARALLEL_GPU_API(Success)) {
        return MFRONT_GENERIC_PARALLEL_GPU_API(GetErrorString)(e);
      }
      const auto r = gpu::ensureStackSize<stackSizeProbe<Function>>(preserve);
      if (!r.succeeded()) {
        return r.getErrorMessage();
      }
    }
#endif
    return {};
  }  // end of ensureStackSize

}  // end of namespace mfront::generic_parallel::kokkos

#endif /* LIB_MFRONT_GENERICPARALLEL_KOKKOSUTILITIES_HXX */
