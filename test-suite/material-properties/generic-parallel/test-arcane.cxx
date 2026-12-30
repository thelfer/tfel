/*!
 * \file   test-arcane.cxx
 * \brief  This file tests the `arcane` backend of the `generic-parallel`
 * interface for material properties. The execution policy of the queue of
 * the tests is given by the `MFRONT_GPMP_TEST_ARCANE_QUEUE` environment
 * variable (see `ArcaneTestRuntime`).
 * \date 06/12/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <new>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <arccore/common/accelerator/Runner.h>
#include <arccore/accelerator/AcceleratorInitializer.h>
#include <arccore/common/MemoryUtils.h>
#include <arccore/common/IMemoryAllocator.h>
#include <arccore/common/AllocatedMemoryInfo.h>
#include <arccore/common/MemoryAllocationArgs.h>
// runtime of the GPU of Arccore (stack size of the threads)
#if defined(ARCCORE_HAS_CUDA)
#include <cuda_runtime.h>
#define MFRONT_GPMP_TEST_ARCANE_GPU_API(f) cuda##f
#elif defined(ARCCORE_HAS_HIP)
#include <hip/hip_runtime.h>
#define MFRONT_GPMP_TEST_ARCANE_GPU_API(f) hip##f
#endif

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"

#include "MFront/GenericMaterialProperty/MaterialProperty.h"
#include "MFront/GenericParallel/ArcaneBackendExecutionPolicy.hxx"
#include "PoissonRatioTest-generic-parallel-arcane.hxx"
#include "BoundsOrderTest-generic-parallel-arcane.hxx"
#include "Inconel600_YoungModulus-generic-parallel-arcane.hxx"
#include "Inconel600_YoungModulus_qt-generic-parallel-arcane.hxx"
#include "UO2_YoungModulus_Martin1989-generic-parallel-arcane.hxx"
#include "LinearDataInterpolationTest-generic-parallel-arcane.hxx"

//! \brief name of the backend
#define MFRONT_GPMP_TEST_BACKEND_NAME "arcane"

/*!
 * \brief runtime of Arccore (accelerator runtime for the queue of the
 * accelerator, 1 or 4 threads for a `Thread` queue), runner, queue of the
 * tests, and execution policy on this queue. The execution policy of the
 * queue is given by the `MFRONT_GPMP_TEST_ARCANE_QUEUE` environment
 * variable: `cuda`, `hip`, `sycl`, `thread` or `sequential` (`cuda`, `hip`
 * or `sycl` by default if Arccore is built with CUDA, HIP or SYCL, `thread`
 * otherwise). The members are destroyed before the runtime is finalized.
 */
struct ArcaneTestRuntime {
  //! \return the execution policy of the queue of the tests
  static Arcane::Accelerator::eExecutionPolicy getExecutionPolicy() {
    using Arcane::Accelerator::eExecutionPolicy;
    const auto* const e = std::getenv("MFRONT_GPMP_TEST_ARCANE_QUEUE");
#if defined(ARCCORE_HAS_CUDA)
    const auto q = std::string_view{e == nullptr ? "cuda" : e};
#elif defined(ARCCORE_HAS_HIP)
    const auto q = std::string_view{e == nullptr ? "hip" : e};
#elif defined(ARCCORE_HAS_SYCL)
    const auto q = std::string_view{e == nullptr ? "sycl" : e};
#else
    const auto q = std::string_view{e == nullptr ? "thread" : e};
#endif
    if (q == "cuda") {
      return eExecutionPolicy::CUDA;
    }
    if (q == "hip") {
      return eExecutionPolicy::HIP;
    }
    if (q == "sycl") {
      return eExecutionPolicy::SYCL;
    }
    if (q == "sequential") {
      return eExecutionPolicy::Sequential;
    }
    if (q != "thread") {
      throw std::runtime_error("invalid queue '" + std::string{q} + "'");
    }
    return eExecutionPolicy::Thread;
  }
  ArcaneTestRuntime() : ArcaneTestRuntime(getExecutionPolicy()) {}
  /*!
   * \brief initialize the runtime of Arccore for a queue of the given
   * execution policy. The accelerator runtime, which requires a device, and
   * the multi-threaded one, which requires TBB, are only initialized for the
   * queues using them.
   * \param[in] p: execution policy
   */
  explicit ArcaneTestRuntime(const Arcane::Accelerator::eExecutionPolicy p)
      : initializer(Arcane::Accelerator::isAcceleratorPolicy(p),
                    p == Arcane::Accelerator::eExecutionPolicy::Thread
                        ? MFRONT_GPMP_ARCANE_THREADS
                        : 1),
        runner(p),
        queue(Arcane::Accelerator::makeQueue(this->runner)),
        policy(this->queue) {
    ArcaneTestRuntime::current = this;
  }
  ArcaneTestRuntime(ArcaneTestRuntime&&) = delete;
  ArcaneTestRuntime(const ArcaneTestRuntime&) = delete;
  ArcaneTestRuntime& operator=(ArcaneTestRuntime&&) = delete;
  ArcaneTestRuntime& operator=(const ArcaneTestRuntime&) = delete;
  ~ArcaneTestRuntime() { ArcaneTestRuntime::current = nullptr; }
  Arcane::Accelerator::AcceleratorInitializer initializer;
  Arcane::Accelerator::Runner runner;
  Arcane::Accelerator::RunQueue queue;
  mfront::generic_parallel::ArcaneBackendExecutionPolicy policy;
  //! \brief runtime of the tests, created by `main`
  static inline ArcaneTestRuntime* current = nullptr;
};

//! \brief allocator in the unified memory of Arccore, accessible by all
//! the queues (in host memory if its accelerator runtime is not
//! initialized)
template <typename T>
struct TestAllocator {
  using value_type = T;
  TestAllocator() = default;
  template <typename T2>
  TestAllocator(const TestAllocator<T2>&) noexcept {}
  T* allocate(const std::size_t n) {
    auto* const p = static_cast<T*>(
        getAllocator()
            ->allocate(Arcane::MemoryAllocationArgs{},
                       static_cast<Arcane::Int64>(n * sizeof(T)))
            .baseAddress());
    if (p == nullptr) {
      throw std::bad_alloc();
    }
    return p;
  }
  void deallocate(T* const p, const std::size_t n) noexcept {
    // the allocators of Arccore take the size of the block to free it
    getAllocator()->deallocate(
        Arcane::MemoryAllocationArgs{},
        Arcane::AllocatedMemoryInfo(p,
                                    static_cast<Arcane::Int64>(n * sizeof(T))));
  }
  template <typename T2>
  bool operator==(const TestAllocator<T2>&) const noexcept {
    return true;
  }

 private:
  static Arcane::IMemoryAllocator* getAllocator() {
    return Arcane::MemoryUtils::getAllocator(
        Arcane::eMemoryResource::UnifiedMemory);
  }
};

//! \brief array of values given to the material properties (unified memory)
template <typename T>
using test_vector = std::vector<T, TestAllocator<T>>;

//! \return the queue of the synchronous evaluations
static Arcane::Accelerator::RunQueue& getTestQueue() {
  return ArcaneTestRuntime::current->queue;
}  // end of getTestQueue

#include "batch.hxx"

//! \return the execution of a synchronous evaluation
static TestExecution testExecution() {
  return TestExecution{.policy = &(ArcaneTestRuntime::current->policy)};
}  // end of testExecution

/*!
 * \return an execution policy of the `arcane` backend on the queue of the
 * tests
 * \param[in] o: common options
 */
static std::unique_ptr<mfront::generic_parallel::AbstractBackendExecutionPolicy>
makeTestPolicy(
    const mfront::generic_parallel::BackendExecutionCommonPolicy& o) {
  return std::make_unique<
      mfront::generic_parallel::ArcaneBackendExecutionPolicy>(getTestQueue(),
                                                              o);
}  // end of makeTestPolicy

#include "tests.hxx"

//! \brief tests specific to the `arcane` backend
struct ArcaneTest : public tfel::tests::TestCase {
  ArcaneTest()
      : tfel::tests::TestCase("MFront/MaterialProperty/GenericParallel",
                              "ArcaneTest") {}  // end of ArcaneTest

  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test3();
    this->test4();
    return this->result;
  }  // end of execute

 private:
  [[nodiscard]] static double fct(const double TK) noexcept {
    const double TC = TK - 273.15;
    return (-3.1636e-3 * TC * TC - 3.8654 * TC + 2.1421e+4) * 1e7;
  }  // end of fct

  void test1() {
    // Arcane has no default queue: an execution policy holding a queue must
    // be given, and the queue must not be null
    auto output = mfront_gpmp_OutputStatus{};
    auto E = test_vector<double>(4);
    const auto T = test_vector<double>{300, 500, 300, 800};
    const auto args = std::array<const double*, 1u>{T.data()};
    TFEL_TESTS_CHECK_EQUAL(
        evaluate(Inconel600_YoungModulus_generic_parallel, output, E.data(), 1,
                 args, contiguous<1>(), 4, mfront_gmp_OutOfBoundsPolicy{}),
        -5);
    TFEL_TESTS_CHECK_EQUAL(
        std::string(output.msg),
        "no execution policy given: the arcane backend requires a queue");
    const auto null_queue =
        mfront::generic_parallel::makeArcaneBackendExecutionPolicy(
            Arcane::Accelerator::RunQueue{});
    TFEL_TESTS_CHECK_EQUAL(
        evaluate(Inconel600_YoungModulus_generic_parallel, output, E.data(), 1,
                 args, contiguous<1>(), 4, mfront_gmp_OutOfBoundsPolicy{},
                 TestExecution{.policy = &null_queue}),
        -5);
    TFEL_TESTS_CHECK_EQUAL(std::string(output.msg),
                           "the queue of the execution policy is null");
  }

  void test2() {
    // synchronous evaluation on a queue created by the calling code
    constexpr auto eps = double{1e-2};
    const auto execution_policy =
        mfront::generic_parallel::makeArcaneBackendExecutionPolicy(
            Arcane::Accelerator::makeQueue(ArcaneTestRuntime::current->runner));
    const auto options = TestExecution{.policy = &execution_policy};
    auto output = mfront_gpmp_OutputStatus{};
    auto E = test_vector<double>(4);
    const auto T = test_vector<double>{300, 500, 300, 800};
    const auto args = std::array<const double*, 1u>{T.data()};
    TFEL_TESTS_CHECK_EQUAL(evaluate(Inconel600_YoungModulus_generic_parallel,
                                    output, E.data(), 1, args, contiguous<1>(),
                                    4, mfront_gmp_OutOfBoundsPolicy{}, options),
                           0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
    for (std::size_t i = 0; i != E.size(); ++i) {
      TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
    }
  }

  void test3() {
    // asynchronous evaluation: the values and the statistics are in unified
    // memory, and the statistics are reported once the queue is
    // synchronized. The second temperature is out of its physical bounds.
    constexpr auto eps = double{1e-2};
    auto Q = Arcane::Accelerator::makeQueue(ArcaneTestRuntime::current->runner);
    auto statistics = test_vector<mfront_gpmp_Statistics>(1);
    mfront_gpmp_initializeStatistics(statistics.data());
    auto E = test_vector<double>(4);
    const auto T = test_vector<double>{300, -1, 500, 800};
    const auto args = std::array<const double*, 1u>{T.data()};
    const auto execution_policy =
        mfront::generic_parallel::makeArcaneBackendExecutionPolicy(
            Q, {.asynchronous = true});
    const auto options = TestExecution{.statistics = statistics.data(),
                                       .policy = &execution_policy};
    auto output = mfront_gpmp_OutputStatus{};
    TFEL_TESTS_CHECK_EQUAL(evaluate(Inconel600_YoungModulus_generic_parallel,
                                    output, E.data(), 1, args, contiguous<1>(),
                                    4, mfront_gmp_OutOfBoundsPolicy{}, options),
                           0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
    Q.barrier();
    TFEL_TESTS_CHECK_EQUAL(Inconel600_YoungModulus_generic_parallel_report(
                               &output, statistics.data()),
                           -1);
    TFEL_TESTS_CHECK_EQUAL(output.status, -1);
    TFEL_TESTS_CHECK_EQUAL(output.bounds_status, -1);
    TFEL_TESTS_CHECK_EQUAL(output.number_of_failures, mfront_gmp_size_type{1});
    TFEL_TESTS_CHECK_EQUAL(output.first_failure_index, mfront_gmp_size_type{1});
    TFEL_TESTS_ASSERT(std::isnan(E[1]));
    for (const auto i : {0, 2, 3}) {
      TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
    }
  }

  void test4() {
    // stack size of the threads of the device. With a CUDA or HIP queue, a
    // runtime error is reported if it is too small for the kernel and
    // preserved by the execution policy, and it is increased otherwise. With
    // the other queues, the option of the execution policy has no effect.
    constexpr auto eps = double{1e-2};
    auto output = mfront_gpmp_OutputStatus{};
    auto E = test_vector<double>(2);
    const auto T = test_vector<double>{300, 500};
    const auto args = std::array<const double*, 1u>{T.data()};
    const auto policy = mfront_gmp_OutOfBoundsPolicy{};
    const auto preserve_policy = makeTestPolicy({.preserve_stack_size = true});
    const auto preserve = TestExecution{.policy = preserve_policy.get()};
    const auto f = Inconel600_YoungModulus_generic_parallel;
#if defined(MFRONT_GPMP_TEST_ARCANE_GPU_API)
    if (getTestQueue().isAcceleratorPolicy()) {
      constexpr auto limit = MFRONT_GPMP_TEST_ARCANE_GPU_API(LimitStackSize);
      constexpr auto success = MFRONT_GPMP_TEST_ARCANE_GPU_API(Success);
      auto initial_stack_size = std::size_t{};
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceGetLimit)(
                            &initial_stack_size, limit) == success);
      // the kernels require at least 1024 bytes (see
      // mfront::generic_parallel::gpu::ensureStackSize)
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceSetLimit)(
                            limit, 256) == success);
      auto stack_size = std::size_t{};
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceGetLimit)(
                            &stack_size, limit) == success);
      TFEL_TESTS_ASSERT(stack_size < 1024);
      TFEL_TESTS_CHECK_EQUAL(evaluate(f, output, E.data(), 1, args,
                                      contiguous<1>(), 2, policy, preserve),
                             -7);
      TFEL_TESTS_CHECK_EQUAL(output.status, -7);
      TFEL_TESTS_ASSERT(std::string(output.msg)
                            .starts_with("the stack size of the threads of the "
                                         "device must be at least"));
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceGetLimit)(
                            &stack_size, limit) == success);
      TFEL_TESTS_ASSERT(stack_size < 1024);
      // policy of the tests: the stack size is increased
      TFEL_TESTS_CHECK_EQUAL(
          evaluate(f, output, E.data(), 1, args, contiguous<1>(), 2, policy,
                   testExecution()),
          0);
      TFEL_TESTS_CHECK_EQUAL(output.status, 0);
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceGetLimit)(
                            &stack_size, limit) == success);
      TFEL_TESTS_ASSERT(stack_size >= 1024);
      for (std::size_t i = 0; i != E.size(); ++i) {
        TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
      }
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceSetLimit)(
                            limit, initial_stack_size) == success);
    }
#endif /* defined(MFRONT_GPMP_TEST_ARCANE_GPU_API) */
    TFEL_TESTS_CHECK_EQUAL(evaluate(f, output, E.data(), 1, args,
                                    contiguous<1>(), 2, policy, preserve),
                           0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
    for (std::size_t i = 0; i != E.size(); ++i) {
      TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
    }
  }
};

TFEL_TESTS_GENERATE_PROXY(ArcaneTest, "ArcaneTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main(const int argc, const char* const* argv) {
  if (argc != 2) {
    std::cerr << "no test name given on the command line (argc: " << argc
              << ")";
    return EXIT_FAILURE;
  }
  const auto arcane = ArcaneTestRuntime{};
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput(std::string{argv[1]} + ".xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
