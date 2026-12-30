/*!
 * \file   mfront/include/MFront/GenericParallel/ArcaneUtilities.hxx
 * \brief  This file declares the functions used by the primitive of the
 * `arcane` backend of the `generic-parallel` interfaces: check of the
 * queue, launch of the loops, memory of the statistics, current device and
 * stack size of the threads of the device.
 * \date   23/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_GENERICPARALLEL_ARCANEUTILITIES_HXX
#define LIB_MFRONT_GENERICPARALLEL_ARCANEUTILITIES_HXX

#include <string>
#include <algorithm>
#include <type_traits>
#include <arccore/base/ArccoreGlobal.h>
#include <arccore/common/MemoryUtils.h>
#include <arccore/common/IMemoryAllocator.h>
#include <arccore/common/AllocatedMemoryInfo.h>
#include <arccore/common/MemoryAllocationArgs.h>
#include <arccore/common/accelerator/RunQueue.h>
#include <arccore/common/accelerator/DeviceId.h>
#include <arccore/accelerator/RunCommandLoop.h>
#if defined(ARCCORE_COMPILING_CUDA_OR_HIP)
#include "MFront/GenericParallel/GPUStackSize.hxx"
#endif
#if defined(ARCCORE_COMPILING_SYCL)
#include <sycl/sycl.hpp>
#include <arccore/base/PlatformUtils.h>
#endif

namespace mfront::generic_parallel::arcane {

  /*!
   * \return a message explaining why the commands can't be launched on a
   * queue by the code of the generated library, or a null pointer. The
   * `Thread` and `Sequential` queues are always supported, the CUDA, HIP
   * and SYCL queues only if the library is compiled in the same mode.
   * \param[in] q: queue
   */
  inline const char* checkQueue(const ::Arcane::Accelerator::RunQueue& q) {
    using ::Arcane::Accelerator::eExecutionPolicy;
    if (q.isNull()) {
      return "the queue of the execution policy is null";
    }
    switch (q.executionPolicy()) {
      case eExecutionPolicy::Sequential:
      case eExecutionPolicy::Thread:
        return nullptr;
#if defined(ARCCORE_COMPILING_CUDA)
      case eExecutionPolicy::CUDA:
        return nullptr;
#endif
#if defined(ARCCORE_COMPILING_HIP)
      case eExecutionPolicy::HIP:
        return nullptr;
#endif
#if defined(ARCCORE_COMPILING_SYCL)
      case eExecutionPolicy::SYCL:
        return nullptr;
#endif
      default:
        break;
    }
    return "the execution policy of the queue is not supported by the "
           "library (the CUDA, HIP and SYCL queues require a library compiled "
           "in the same accelerator mode)";
  }  // end of checkQueue

#if defined(ARCCORE_COMPILING_SYCL)
  /*!
   * \brief masks the floating point exceptions during the launch of
   * commands on a SYCL queue, and restores them. The SYCL runtime may
   * compile a kernel at its launch, with the compiler of the driver (the
   * PTX compiler of NVIDIA with AdaptiveCpp), which expects them masked.
   * Arcane unmasks them at its initialization.
   */
  struct SYCLLaunchFloatingPointExceptions {
    explicit SYCLLaunchFloatingPointExceptions(
        const ::Arcane::Accelerator::RunQueue& q)
        : masked(q.executionPolicy() ==
                     ::Arcane::Accelerator::eExecutionPolicy::SYCL &&
                 ::Arcane::Platform::isFloatingExceptionEnabled()) {
      if (this->masked) {
        ::Arcane::Platform::enableFloatingException(false);
      }
    }
    SYCLLaunchFloatingPointExceptions(
        const SYCLLaunchFloatingPointExceptions&) = delete;
    SYCLLaunchFloatingPointExceptions& operator=(
        const SYCLLaunchFloatingPointExceptions&) = delete;
    ~SYCLLaunchFloatingPointExceptions() {
      if (this->masked) {
        ::Arcane::Platform::enableFloatingException(true);
      }
    }

   private:
    //! \brief if true, the exceptions were unmasked and are masked
    const bool masked;
  };
#endif

  /*!
   * \brief launch the commands applying a function at the points `[0, n[`
   * on a queue.
   *
   * The loops of Arccore have 32 bits indices, and the kernels of Arccore
   * compute the index of a thread on 32 bits: the ranges are split in
   * commands of at most `2^30` points, so that the index of a thread of the
   * grid of a command never overflows. The commands are launched
   * asynchronously, whatever the asynchronous state of the queue, which is
   * restored afterwards: the calling code waits for their completion
   * (`barrier`) if needed. With the `Thread` and `Sequential` queues, the
   * commands are completed on return. If the launch of a command fails, the
   * commands already launched are completed before the exception is
   * propagated, so that the memory they access may be released. With a
   * SYCL queue, the floating point exceptions are masked during the launch
   * (see `SYCLLaunchFloatingPointExceptions`).
   *
   * \tparam Index: type of the indices taken by the function
   * \param[in] q: queue
   * \param[in] n: number of points
   * \param[in] f: function, copied by the commands
   */
  template <typename Index, typename Function>
  void launch(::Arcane::Accelerator::RunQueue& q,
              const Index n,
              const Function& f) {
    using ::Arcane::Int32;
    using ::Arcane::Int64;
    constexpr auto chunk = Int64{1} << 30;
    const auto size = static_cast<Int64>(n);
    ::Arcane::Accelerator::RunQueue::ScopedAsync asynchronous_launch(&q);
#if defined(ARCCORE_COMPILING_SYCL)
    const auto floating_point_exceptions = SYCLLaunchFloatingPointExceptions(q);
#endif
    try {
      for (auto offset = Int64{}; offset < size; offset += chunk) {
        const auto m = static_cast<Int32>(std::min(chunk, size - offset));
        auto command = ::Arcane::Accelerator::makeCommand(q);
        command << RUNCOMMAND_LOOP1(iter, m) {
          auto [i] = iter();
          f(static_cast<Index>(offset + i));
        };
      }
    } catch (...) {
      try {
        q.barrier();
      } catch (...) {
      }
      throw;
    }
  }  // end of launch

  /*!
   * \return the allocator of the memory of the accelerators, or a null
   * pointer if it is not available. The memory is allocated on the current
   * device of the calling thread.
   */
  inline ::Arcane::IMemoryAllocator* getDeviceMemoryAllocator() noexcept {
    try {
      return ::Arcane::MemoryUtils::getAllocator(
          ::Arcane::eMemoryResource::Device);
    } catch (...) {
    }
    return nullptr;
  }  // end of getDeviceMemoryAllocator

  /*!
   * \return the allocator of the pinned memory of the host, accessible by
   * the accelerators, or a null pointer if it is not available
   */
  inline ::Arcane::IMemoryAllocator* getPinnedMemoryAllocator() noexcept {
    try {
      return ::Arcane::MemoryUtils::getAllocator(
          ::Arcane::eMemoryResource::HostPinned);
    } catch (...) {
    }
    return nullptr;
  }  // end of getPinnedMemoryAllocator

  /*!
   * \return an object allocated by an allocator of Arccore, or a null
   * pointer if the allocator is null or if the allocation failed
   * \tparam T: type of the object, which must be trivially copyable
   * \param[in] a: allocator
   */
  template <typename T>
  T* allocate(::Arcane::IMemoryAllocator* const a) noexcept {
    static_assert(std::is_trivially_copyable_v<T>,
                  "the allocated objects must be trivially copyable");
    if (a == nullptr) {
      return nullptr;
    }
    try {
      const auto m = a->allocate(::Arcane::MemoryAllocationArgs{},
                                 static_cast<::Arcane::Int64>(sizeof(T)));
      return static_cast<T*>(m.baseAddress());
    } catch (...) {
    }
    return nullptr;
  }  // end of allocate

  /*!
   * \brief free an object allocated by `allocate`
   * \tparam T: type of the object
   * \param[in] a: allocator which allocated the object
   * \param[in] p: object
   */
  template <typename T>
  void deallocate(::Arcane::IMemoryAllocator* const a, T* const p) noexcept {
    try {
      // the allocators of Arccore take the size of the block to free it
      a->deallocate(::Arcane::MemoryAllocationArgs{},
                    ::Arcane::AllocatedMemoryInfo(
                        p, static_cast<::Arcane::Int64>(sizeof(T))));
    } catch (...) {
    }
  }  // end of deallocate

#if defined(ARCCORE_COMPILING_CUDA_OR_HIP)

  /*!
   * \brief kernel which is never launched: its attributes give the stack
   * size required by the kernel of Arccore applying a function object at
   * the points of a loop (see `launch`).
   *
   * Arccore does not increase the stack size of the threads, which may be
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

  /*!
   * \brief make the device of a CUDA or HIP queue the current device of the
   * calling thread, and restore the previous current device at destruction.
   * The stack size of the threads and the memory allocated by the runtimes
   * of CUDA and HIP are the ones of the current device.
   */
  struct CurrentDeviceGuard {
    //! \brief constructor
    explicit CurrentDeviceGuard(const ::Arcane::Accelerator::RunQueue& q) {
      if (!q.isAcceleratorPolicy()) {
        return;
      }
      const auto d = q.deviceId().asInt32();
      if (MFRONT_GENERIC_PARALLEL_GPU_API(GetDevice)(&(this->previous)) !=
          MFRONT_GENERIC_PARALLEL_GPU_API(Success)) {
        this->failed = true;
        return;
      }
      if (this->previous == d) {
        return;
      }
      if (MFRONT_GENERIC_PARALLEL_GPU_API(SetDevice)(d) !=
          MFRONT_GENERIC_PARALLEL_GPU_API(Success)) {
        this->failed = true;
        return;
      }
      this->restore = true;
    }
    CurrentDeviceGuard(const CurrentDeviceGuard&) = delete;
    CurrentDeviceGuard& operator=(const CurrentDeviceGuard&) = delete;
    //! \brief destructor
    ~CurrentDeviceGuard() {
      if (this->restore) {
        static_cast<void>(
            MFRONT_GENERIC_PARALLEL_GPU_API(SetDevice)(this->previous));
      }
    }
    //! \brief true if the device of the queue can't be made current
    bool failed = false;

   private:
    //! \brief previous current device
    int previous = 0;
    //! \brief if true, the previous current device is restored
    bool restore = false;
  };

#else /* defined(ARCCORE_COMPILING_CUDA_OR_HIP) */

  //! \brief nothing to do: the device of a SYCL queue is held by the queue
  struct CurrentDeviceGuard {
    explicit CurrentDeviceGuard(const ::Arcane::Accelerator::RunQueue&) {}
    CurrentDeviceGuard(const CurrentDeviceGuard&) = delete;
    CurrentDeviceGuard& operator=(const CurrentDeviceGuard&) = delete;
    //! \brief always false
    bool failed = false;
  };

#endif /* defined(ARCCORE_COMPILING_CUDA_OR_HIP) */

  /*!
   * \brief increase the stack size of the threads of the current device of
   * the calling thread (made the device of the queue by
   * `CurrentDeviceGuard`) if the given function object, applied at the
   * points of a loop on a CUDA or HIP queue, requires it (see
   * `stackSizeProbe`).
   * Nothing is done for the other queues (SYCL gives no way to set it).
   * \return an error message, empty on success
   * \tparam Function: function object applied at one point by the loop
   * \param[in] q: queue
   * \param[in] preserve: if true, the stack size is not modified, and an
   * error is returned if it is too small
   */
  template <typename Function>
  std::string ensureStackSize(const ::Arcane::Accelerator::RunQueue& q,
                              const bool preserve) {
    static_cast<void>(q);
    static_cast<void>(preserve);
#if defined(ARCCORE_COMPILING_CUDA_OR_HIP)
    if (q.isAcceleratorPolicy()) {
      const auto r = gpu::ensureStackSize<stackSizeProbe<Function>>(preserve);
      if (!r.succeeded()) {
        return r.getErrorMessage();
      }
    }
#endif
    return {};
  }  // end of ensureStackSize

}  // end of namespace mfront::generic_parallel::arcane

#endif /* LIB_MFRONT_GENERICPARALLEL_ARCANEUTILITIES_HXX */
