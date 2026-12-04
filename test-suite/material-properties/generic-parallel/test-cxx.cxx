/*!
 * \file   test-cxx.cxx
 * \brief
 * \author Thomas Helfer
 * \date 22/04/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <array>
#include <cmath>
#include <memory>
#include <vector>
#include <iostream>
#include <string>
#include <string_view>
#ifdef MFRONT_GPMP_TEST_USE_ARCANE
#include <new>
#include <cstdlib>
#include <stdexcept>
#include <arccore/common/accelerator/Runner.h>
#include <arccore/accelerator/AcceleratorInitializer.h>
#include <arccore/common/MemoryUtils.h>
#include <arccore/common/IMemoryAllocator.h>
#include <arccore/common/AllocatedMemoryInfo.h>
#include <arccore/common/MemoryAllocationArgs.h>
#include "MFront/GenericParallel/ArcaneBackendExecutionPolicy.hxx"
// runtime of the GPU of Arccore (stack size of the threads)
#if defined(ARCCORE_HAS_CUDA)
#include <cuda_runtime.h>
#define MFRONT_GPMP_TEST_ARCANE_GPU_API(f) cuda##f
#elif defined(ARCCORE_HAS_HIP)
#include <hip/hip_runtime.h>
#define MFRONT_GPMP_TEST_ARCANE_GPU_API(f) hip##f
#endif
#endif /* MFRONT_GPMP_TEST_USE_ARCANE */
#include "MFront/GenericParallel/ParallelSTLBackendExecutionPolicy.hxx"

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"

#include "MFront/GenericMaterialProperty/MaterialProperty.h"

// This test is shared by the `stlpar` and `arcane` backends, selected by the
// `MFRONT_GPMP_TEST_BACKEND` macro (`stlpar` by default). The arrays are
// allocated by `std::vector` (on the host, or in managed memory with
// `nvc++ -gpu=mem:managed`), in the unified memory of Arccore if the
// `MFRONT_GPMP_TEST_USE_ARCANE` macro is defined. With Arcane, the execution
// policy of the queue of the tests is given by the
// `MFRONT_GPMP_TEST_ARCANE_QUEUE` environment variable (see
// `ArcaneTestRuntime`).
#ifndef MFRONT_GPMP_TEST_BACKEND
#define MFRONT_GPMP_TEST_BACKEND stlpar
#endif /* MFRONT_GPMP_TEST_BACKEND */
#define MFRONT_GPMP_TEST_STRINGIFY2(x) #x
#define MFRONT_GPMP_TEST_STRINGIFY(x) MFRONT_GPMP_TEST_STRINGIFY2(x)
// the name of the header must not be formatted: the spaces would appear
// in it
// clang-format off
#define MFRONT_GPMP_TEST_HEADER(name) \
  MFRONT_GPMP_TEST_STRINGIFY(name-generic-parallel-MFRONT_GPMP_TEST_BACKEND.hxx)
// clang-format on

#include MFRONT_GPMP_TEST_HEADER(PoissonRatioTest)
#include MFRONT_GPMP_TEST_HEADER(BoundsOrderTest)
#include MFRONT_GPMP_TEST_HEADER(Inconel600_YoungModulus)
#include MFRONT_GPMP_TEST_HEADER(Inconel600_YoungModulus_qt)
#include MFRONT_GPMP_TEST_HEADER(UO2_YoungModulus_Martin1989)
#include MFRONT_GPMP_TEST_HEADER(LinearDataInterpolationTest)

#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
/*!
 * \brief accelerator runtime of Arccore (4 threads for the `Thread` queues),
 * runner and queue of the tests, and execution policy on this queue. The
 * execution policy of the queue is given by the
 * `MFRONT_GPMP_TEST_ARCANE_QUEUE` environment variable: `cuda`, `hip`,
 * `sycl`, `thread` or `sequential` (`cuda`, `hip` or `sycl` by default if
 * Arccore is built with CUDA, HIP or SYCL, `thread` otherwise). The members
 * are destroyed before the runtime is finalized.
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
  ArcaneTestRuntime()
      : runner(getExecutionPolicy()),
        queue(Arcane::Accelerator::makeQueue(this->runner)),
        policy(this->queue) {
    ArcaneTestRuntime::current = this;
  }
  ArcaneTestRuntime(ArcaneTestRuntime&&) = delete;
  ArcaneTestRuntime(const ArcaneTestRuntime&) = delete;
  ArcaneTestRuntime& operator=(ArcaneTestRuntime&&) = delete;
  ArcaneTestRuntime& operator=(const ArcaneTestRuntime&) = delete;
  ~ArcaneTestRuntime() { ArcaneTestRuntime::current = nullptr; }
  Arcane::Accelerator::AcceleratorInitializer initializer{true, 4};
  Arcane::Accelerator::Runner runner;
  Arcane::Accelerator::RunQueue queue;
  mfront::generic_parallel::ArcaneBackendExecutionPolicy policy;
  //! \brief runtime of the tests, created by `main`
  static inline ArcaneTestRuntime* current = nullptr;
};
//! \brief allocator in the unified memory of Arccore, accessible by all
//! the queues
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
#else  /* defined(MFRONT_GPMP_TEST_USE_ARCANE) */
template <typename T>
using TestAllocator = std::allocator<T>;
#endif /* defined(MFRONT_GPMP_TEST_USE_ARCANE) */

//! \brief array of values given to the material properties
template <typename T>
using test_vector = std::vector<T, TestAllocator<T>>;

//! \brief name of the backend
#define MFRONT_GPMP_TEST_BACKEND_NAME \
  MFRONT_GPMP_TEST_STRINGIFY(MFRONT_GPMP_TEST_BACKEND)

#include "batch.hxx"

/*!
 * \return the execution of a synchronous evaluation: default policy, or
 * policy on the queue of the tests with Arcane (the `arcane` backend has no
 * default policy)
 */
static TestExecution testExecution() {
#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
  return TestExecution{.policy = &(ArcaneTestRuntime::current->policy)};
#else
  return TestExecution{};
#endif
}  // end of testExecution

/*!
 * \return an execution policy of the tested backend: queue of the tests
 * with Arcane, common options only otherwise
 * \param[in] o: common options
 */
static std::unique_ptr<mfront::generic_parallel::AbstractBackendExecutionPolicy>
makeTestPolicy(
    const mfront::generic_parallel::BackendExecutionCommonPolicy& o) {
  using namespace mfront::generic_parallel;
#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
  return std::make_unique<ArcaneBackendExecutionPolicy>(
      ArcaneTestRuntime::current->queue, o);
#else
  return std::make_unique<ParallelSTLBackendExecutionPolicy>(o);
#endif
}  // end of makeTestPolicy

#include "tests.hxx"

//! \brief tests specific to the backends based on the C++ programming model
struct BackendTest : public tfel::tests::TestCase {
  BackendTest()
      : tfel::tests::TestCase("MFront/MaterialProperty/GenericParallel",
                              "BackendTest") {}  // end of BackendTest

  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test3();
#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
    this->test4();
#endif
    return this->result;
  }  // end of execute

 private:
  [[nodiscard]] static double fct(const double TK) noexcept {
    const double TC = TK - 273.15;
    return (-3.1636e-3 * TC * TC - 3.8654 * TC + 2.1421e+4) * 1e7;
  }  // end of fct

  void test1() {
    // execution policy given explicitly: queue created by the test with
    // Arcane, common options only otherwise
    constexpr auto eps = double{1e-2};
#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
    const auto execution_policy =
        mfront::generic_parallel::makeArcaneBackendExecutionPolicy(
            Arcane::Accelerator::makeQueue(ArcaneTestRuntime::current->runner));
#else
    const auto execution_policy_holder = makeTestPolicy({});
    const auto& execution_policy = *execution_policy_holder;
#endif
    const auto execution = TestExecution{.policy = &execution_policy};
    auto output = mfront_gpmp_OutputStatus{};
    auto E = test_vector<double>(4);
    const auto T = test_vector<double>{300, 500, 300, 800};
    const auto args = std::array<const double*, 1u>{T.data()};
    const auto r = evaluate(Inconel600_YoungModulus_generic_parallel, output,
                            E.data(), 1, args, contiguous<1>(), 4,
                            mfront_gmp_OutOfBoundsPolicy{}, execution);
    TFEL_TESTS_CHECK_EQUAL(r, 0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
    for (std::size_t i = 0; i != E.size(); ++i) {
      TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
    }
  }

  void test2() {
    // asynchronous evaluation: the statistics are given by the calling code,
    // the output status only reports the errors of the batch, and the result
    // is given by the report function once the computations are completed
    // (the backends computing on the host compute synchronously). The second
    // temperature is out of its physical bounds.
    constexpr auto eps = double{1e-2};
    auto statistics = test_vector<mfront_gpmp_Statistics>(1);
    mfront_gpmp_initializeStatistics(statistics.data());
#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
    auto queue = ArcaneTestRuntime::current->queue;
    const auto execution_policy =
        mfront::generic_parallel::makeArcaneBackendExecutionPolicy(
            queue, {.asynchronous = true});
#else
    const auto execution_policy_holder = makeTestPolicy({.asynchronous = true});
    const auto& execution_policy = *execution_policy_holder;
#endif
    const auto execution = TestExecution{.statistics = statistics.data(),
                                         .policy = &execution_policy};
    auto output = mfront_gpmp_OutputStatus{};
    auto E = test_vector<double>(4);
    const auto T = test_vector<double>{300, -1, 500, 800};
    const auto args = std::array<const double*, 1u>{T.data()};
    const auto r = evaluate(Inconel600_YoungModulus_generic_parallel, output,
                            E.data(), 1, args, contiguous<1>(), 4,
                            mfront_gmp_OutOfBoundsPolicy{}, execution);
    TFEL_TESTS_CHECK_EQUAL(r, 0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
    queue.barrier();
#endif
    const auto r2 = Inconel600_YoungModulus_generic_parallel_report(
        &output, statistics.data());
    TFEL_TESTS_CHECK_EQUAL(r2, -1);
    TFEL_TESTS_CHECK_EQUAL(output.status, -1);
    TFEL_TESTS_CHECK_EQUAL(output.bounds_status, -1);
    TFEL_TESTS_CHECK_EQUAL(output.number_of_failures, mfront_gmp_size_type{1});
    TFEL_TESTS_CHECK_EQUAL(output.first_failure_index, mfront_gmp_size_type{1});
    TFEL_TESTS_ASSERT(std::isnan(E[1]));
    for (const auto i : {0, 2, 3}) {
      TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
    }
  }

  void test3() {
    // stack size of the threads of the device preserved by the execution
    // policy. With a CUDA or HIP queue of Arccore, a runtime error is
    // reported if it is too small for the kernel. On the host, the option
    // has no effect.
    constexpr auto eps = double{1e-2};
    auto output = mfront_gpmp_OutputStatus{};
    auto E = test_vector<double>(2);
    const auto T = test_vector<double>{300, 500};
    const auto args = std::array<const double*, 1u>{T.data()};
    const auto policy = mfront_gmp_OutOfBoundsPolicy{};
    const auto preserve_policy = makeTestPolicy({.preserve_stack_size = true});
    const auto preserve = TestExecution{.policy = preserve_policy.get()};
    const auto f = Inconel600_YoungModulus_generic_parallel;
#if defined(MFRONT_GPMP_TEST_USE_ARCANE) && \
    defined(MFRONT_GPMP_TEST_ARCANE_GPU_API)
    if (ArcaneTestRuntime::current->queue.isAcceleratorPolicy()) {
      auto initial_stack_size = std::size_t{};
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceGetLimit)(
                            &initial_stack_size,
                            MFRONT_GPMP_TEST_ARCANE_GPU_API(LimitStackSize)) ==
                        MFRONT_GPMP_TEST_ARCANE_GPU_API(Success));
      // the kernels require at least 1024 bytes (see
      // mfront::generic_parallel::gpu::ensureStackSize)
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceSetLimit)(
                            MFRONT_GPMP_TEST_ARCANE_GPU_API(LimitStackSize),
                            256) == MFRONT_GPMP_TEST_ARCANE_GPU_API(Success));
      TFEL_TESTS_CHECK_EQUAL(evaluate(f, output, E.data(), 1, args,
                                      contiguous<1>(), 2, policy, preserve),
                             -7);
      TFEL_TESTS_ASSERT(std::string(output.msg)
                            .starts_with("the stack size of the threads of the "
                                         "device must be at least"));
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_ARCANE_GPU_API(DeviceSetLimit)(
                            MFRONT_GPMP_TEST_ARCANE_GPU_API(LimitStackSize),
                            initial_stack_size) ==
                        MFRONT_GPMP_TEST_ARCANE_GPU_API(Success));
    }
#endif /* defined(MFRONT_GPMP_TEST_USE_ARCANE) && \
          defined(MFRONT_GPMP_TEST_ARCANE_GPU_API) */
    const auto r = evaluate(f, output, E.data(), 1, args, contiguous<1>(), 2,
                            policy, preserve);
    TFEL_TESTS_CHECK_EQUAL(r, 0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
    for (std::size_t i = 0; i != E.size(); ++i) {
      TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
    }
  }

#if defined(MFRONT_GPMP_TEST_USE_ARCANE)
  void test4() {
    // the `arcane` backend has no default policy: a null policy and a policy
    // holding a null queue are invalid arguments
    auto output = mfront_gpmp_OutputStatus{};
    auto E = test_vector<double>(2);
    const auto T = test_vector<double>{300, 500};
    const auto args = std::array<const double*, 1u>{T.data()};
    const auto policy = mfront_gmp_OutOfBoundsPolicy{};
    const auto f = Inconel600_YoungModulus_generic_parallel;
    TFEL_TESTS_CHECK_EQUAL(
        evaluate(f, output, E.data(), 1, args, contiguous<1>(), 2, policy,
                 TestExecution{}),
        -5);
    TFEL_TESTS_ASSERT(std::string_view(output.msg)
                          .ends_with("the arcane backend requires a queue"));
    const auto null_queue =
        mfront::generic_parallel::makeArcaneBackendExecutionPolicy(
            Arcane::Accelerator::RunQueue{});
    TFEL_TESTS_CHECK_EQUAL(
        evaluate(f, output, E.data(), 1, args, contiguous<1>(), 2, policy,
                 TestExecution{.policy = &null_queue}),
        -5);
    TFEL_TESTS_ASSERT(
        std::string_view(output.msg)
            .ends_with("the queue of the execution policy is null"));
  }
#endif /* defined(MFRONT_GPMP_TEST_USE_ARCANE) */
};

TFEL_TESTS_GENERATE_PROXY(BackendTest, "BackendTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main(const int argc, const char* const* argv) {
  if (argc != 2) {
    std::cerr << "no test name given on the command line (argc: " << argc
              << ")";
    return EXIT_FAILURE;
  }
#ifdef MFRONT_GPMP_TEST_USE_ARCANE
  const auto arcane = ArcaneTestRuntime{};
#endif /* MFRONT_GPMP_TEST_USE_ARCANE */
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput(std::string{argv[1]} + ".xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
