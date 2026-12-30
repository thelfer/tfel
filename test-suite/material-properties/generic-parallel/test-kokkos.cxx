/*!
 * \file   test-kokkos.cxx
 * \brief  This file tests the `kokkos` backend of the `generic-parallel`
 * interface for material properties. The execution space of the tested
 * libraries is given by the `MFRONT_GPMP_TEST_KOKKOS_EXECUTION_SPACE` macro
 * (`Kokkos::DefaultExecutionSpace` by default).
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
#include <type_traits>
#include <Kokkos_Core.hpp>
// runtime of the GPU of Kokkos (stack size of the threads)
#if defined(KOKKOS_ENABLE_CUDA)
#include <cuda_runtime.h>
#define MFRONT_GPMP_TEST_KOKKOS_GPU_API(f) cuda##f
#elif defined(KOKKOS_ENABLE_HIP)
#include <hip/hip_runtime.h>
#define MFRONT_GPMP_TEST_KOKKOS_GPU_API(f) hip##f
#endif

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"

#include "MFront/GenericMaterialProperty/MaterialProperty.h"
#include "MFront/GenericParallel/KokkosBackendExecutionPolicy.hxx"
#include "PoissonRatioTest-generic-parallel-kokkos.hxx"
#include "BoundsOrderTest-generic-parallel-kokkos.hxx"
#include "Inconel600_YoungModulus-generic-parallel-kokkos.hxx"
#include "Inconel600_YoungModulus_qt-generic-parallel-kokkos.hxx"
#include "UO2_YoungModulus_Martin1989-generic-parallel-kokkos.hxx"
#include "LinearDataInterpolationTest-generic-parallel-kokkos.hxx"

//! \brief name of the backend
#define MFRONT_GPMP_TEST_BACKEND_NAME "kokkos"

// execution space of the tested libraries (`execution_space` option of the
// backend)
#ifndef MFRONT_GPMP_TEST_KOKKOS_EXECUTION_SPACE
#define MFRONT_GPMP_TEST_KOKKOS_EXECUTION_SPACE Kokkos::DefaultExecutionSpace
#endif /* MFRONT_GPMP_TEST_KOKKOS_EXECUTION_SPACE */

//! \brief execution space of the tested libraries
using TestExecutionSpace = MFRONT_GPMP_TEST_KOKKOS_EXECUTION_SPACE;
//! \brief execution policy of the tested libraries
using TestExecutionPolicy =
    mfront::generic_parallel::KokkosBackendExecutionPolicy<TestExecutionSpace>;
//! \brief options of the execution policy of the tested libraries
using TestExecutionOptions =
    mfront::generic_parallel::KokkosBackendExecutionOptions<TestExecutionSpace>;

//! \brief allocator in the shared memory space of Kokkos, accessible by the
//! host and by all the execution spaces
template <typename T>
struct TestAllocator {
  using value_type = T;
  TestAllocator() = default;
  template <typename T2>
  TestAllocator(const TestAllocator<T2>&) noexcept {}
  T* allocate(const std::size_t n) {
    auto* const p = static_cast<T*>(
        Kokkos::kokkos_malloc<Kokkos::SharedSpace>(n * sizeof(T)));
    if (p == nullptr) {
      throw std::bad_alloc();
    }
    return p;
  }
  void deallocate(T* const p, const std::size_t) noexcept {
    Kokkos::kokkos_free<Kokkos::SharedSpace>(p);
  }
  template <typename T2>
  bool operator==(const TestAllocator<T2>&) const noexcept {
    return true;
  }
};

//! \brief array of values given to the material properties (shared memory)
template <typename T>
using test_vector = std::vector<T, TestAllocator<T>>;

#include "batch.hxx"

//! \return the execution of a synchronous evaluation: default policy
//! (default instance of the execution space)
static TestExecution testExecution() {
  return TestExecution{};
}  // end of testExecution

/*!
 * \return an execution policy of the `kokkos` backend on the default
 * instance of the execution space of the tests
 * \param[in] o: common options
 */
static std::unique_ptr<mfront::generic_parallel::AbstractBackendExecutionPolicy>
makeTestPolicy(
    const mfront::generic_parallel::BackendExecutionCommonPolicy& o) {
  return std::make_unique<TestExecutionPolicy>(
      TestExecutionOptions{.common_options = o});
}  // end of makeTestPolicy

/*!
 * \return an instance of the execution space of the tests created by the
 * calling code, distinct from the default instance
 */
static TestExecutionSpace makeTestExecutionSpace() {
  return Kokkos::Experimental::partition_space(TestExecutionSpace{}, 1)[0];
}  // end of makeTestExecutionSpace

#include "tests.hxx"

//! \brief tests specific to the `kokkos` backend
struct KokkosTest : public tfel::tests::TestCase {
  KokkosTest()
      : tfel::tests::TestCase("MFront/MaterialProperty/GenericParallel",
                              "KokkosTest") {}  // end of KokkosTest

  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test3();
    this->test4();
    this->test5();
    return this->result;
  }  // end of execute

 private:
  [[nodiscard]] static double fct(const double TK) noexcept {
    const double TC = TK - 273.15;
    return (-3.1636e-3 * TC * TC - 3.8654 * TC + 2.1421e+4) * 1e7;
  }  // end of fct

  void test1() {
    // the execution policy holds an instance of the execution space of the
    // library: a policy of another execution space is refused
    using Default = Kokkos::DefaultExecutionSpace;
    using Host = Kokkos::DefaultHostExecutionSpace;
    using OtherExecutionSpace =
        std::conditional_t<std::is_same_v<TestExecutionSpace, Host>, Default,
                           Host>;
    if constexpr (!std::is_same_v<TestExecutionSpace, OtherExecutionSpace>) {
      const auto other_policy =
          mfront::generic_parallel::makeKokkosBackendExecutionPolicy<
              OtherExecutionSpace>();
      auto output = mfront_gpmp_OutputStatus{};
      auto E = test_vector<double>(4);
      const auto T = test_vector<double>{300, 500, 300, 800};
      const auto args = std::array<const double*, 1u>{T.data()};
      TFEL_TESTS_CHECK_EQUAL(
          evaluate(Inconel600_YoungModulus_generic_parallel, output, E.data(),
                   1, args, contiguous<1>(), 4, mfront_gmp_OutOfBoundsPolicy{},
                   TestExecution{.policy = &other_policy}),
          -5);
      TFEL_TESTS_CHECK_EQUAL(
          std::string(output.msg),
          "the execution policy is not the one of the backend");
    }
  }

  void test2() {
    // synchronous evaluation on an instance of the execution space created
    // by the calling code
    constexpr auto eps = double{1e-2};
    const auto execution_policy =
        mfront::generic_parallel::makeKokkosBackendExecutionPolicy(
            TestExecutionOptions{.execution_space = makeTestExecutionSpace()});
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
    // asynchronous evaluation: the values and the statistics are in shared
    // memory, and the statistics are reported once the kernels of the
    // instance of the execution space are completed. The second temperature
    // is out of its physical bounds.
    constexpr auto eps = double{1e-2};
    const auto space = makeTestExecutionSpace();
    auto statistics = test_vector<mfront_gpmp_Statistics>(1);
    mfront_gpmp_initializeStatistics(statistics.data());
    auto E = test_vector<double>(4);
    const auto T = test_vector<double>{300, -1, 500, 800};
    const auto args = std::array<const double*, 1u>{T.data()};
    const auto execution_policy =
        mfront::generic_parallel::makeKokkosBackendExecutionPolicy(
            TestExecutionOptions{.common_options = {.asynchronous = true},
                                 .execution_space = space});
    const auto options = TestExecution{.statistics = statistics.data(),
                                       .policy = &execution_policy};
    auto output = mfront_gpmp_OutputStatus{};
    TFEL_TESTS_CHECK_EQUAL(evaluate(Inconel600_YoungModulus_generic_parallel,
                                    output, E.data(), 1, args, contiguous<1>(),
                                    4, mfront_gmp_OutOfBoundsPolicy{}, options),
                           0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
    space.fence();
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
    // stack size of the threads of the device. With a CUDA or HIP execution
    // space, a runtime error is reported if it is too small for the kernel
    // and preserved by the execution policy, and it is increased otherwise.
    // With the other execution spaces, the option of the execution policy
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
#if defined(MFRONT_GPMP_TEST_KOKKOS_GPU_API)
    if constexpr (!Kokkos::SpaceAccessibility<TestExecutionSpace,
                                              Kokkos::HostSpace>::accessible) {
      constexpr auto limit = MFRONT_GPMP_TEST_KOKKOS_GPU_API(LimitStackSize);
      constexpr auto success = MFRONT_GPMP_TEST_KOKKOS_GPU_API(Success);
      auto initial_stack_size = std::size_t{};
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_KOKKOS_GPU_API(DeviceGetLimit)(
                            &initial_stack_size, limit) == success);
      // the kernels require at least 1024 bytes (see
      // mfront::generic_parallel::gpu::ensureStackSize)
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_KOKKOS_GPU_API(DeviceSetLimit)(
                            limit, 256) == success);
      auto stack_size = std::size_t{};
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_KOKKOS_GPU_API(DeviceGetLimit)(
                            &stack_size, limit) == success);
      TFEL_TESTS_ASSERT(stack_size < 1024);
      TFEL_TESTS_CHECK_EQUAL(evaluate(f, output, E.data(), 1, args,
                                      contiguous<1>(), 2, policy, preserve),
                             -7);
      TFEL_TESTS_CHECK_EQUAL(output.status, -7);
      TFEL_TESTS_ASSERT(std::string(output.msg)
                            .starts_with("the stack size of the threads of the "
                                         "device must be at least"));
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_KOKKOS_GPU_API(DeviceGetLimit)(
                            &stack_size, limit) == success);
      TFEL_TESTS_ASSERT(stack_size < 1024);
      // default policy: the stack size is increased
      TFEL_TESTS_CHECK_EQUAL(
          evaluate(f, output, E.data(), 1, args, contiguous<1>(), 2, policy,
                   testExecution()),
          0);
      TFEL_TESTS_CHECK_EQUAL(output.status, 0);
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_KOKKOS_GPU_API(DeviceGetLimit)(
                            &stack_size, limit) == success);
      TFEL_TESTS_ASSERT(stack_size >= 1024);
      for (std::size_t i = 0; i != E.size(); ++i) {
        TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
      }
      TFEL_TESTS_ASSERT(MFRONT_GPMP_TEST_KOKKOS_GPU_API(DeviceSetLimit)(
                            limit, initial_stack_size) == success);
    }
#endif /* defined(MFRONT_GPMP_TEST_KOKKOS_GPU_API) */
    TFEL_TESTS_CHECK_EQUAL(evaluate(f, output, E.data(), 1, args,
                                    contiguous<1>(), 2, policy, preserve),
                           0);
    TFEL_TESTS_CHECK_EQUAL(output.status, 0);
    for (std::size_t i = 0; i != E.size(); ++i) {
      TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
    }
  }
  void test5() {
#if defined(KOKKOS_ENABLE_SYCL)
    this->testQueue<TestExecutionSpace>();
#endif /* defined(KOKKOS_ENABLE_SYCL) */
  }
#if defined(KOKKOS_ENABLE_SYCL)
  /*!
   * \brief instance of the SYCL execution space on a queue of the calling
   * code, in a context which is not the one of the default instance: the
   * values are allocated in this context, as is the block holding the
   * statistics of the device. The second temperature is out of its physical
   * bounds: the second evaluation uses a block reset after an event.
   * \tparam ExecutionSpace: execution space of the tested libraries, the
   * test being performed if it is `Kokkos::SYCL`
   */
  template <typename ExecutionSpace>
  void testQueue() {
    if constexpr (std::is_same_v<ExecutionSpace, Kokkos::SYCL>) {
      constexpr auto eps = double{1e-2};
      const auto device = ExecutionSpace{}.sycl_queue().get_device();
      auto q = sycl::queue{sycl::context{device}, device,
                           sycl::property::queue::in_order{}};
      TFEL_TESTS_ASSERT(q.get_context() !=
                        ExecutionSpace{}.sycl_queue().get_context());
      const auto execution_policy =
          mfront::generic_parallel::makeKokkosBackendExecutionPolicy(
              mfront::generic_parallel::KokkosBackendExecutionOptions<
                  ExecutionSpace>{.execution_space = ExecutionSpace{q}});
      const auto options = TestExecution{.policy = &execution_policy};
      auto* const E = sycl::malloc_shared<double>(4, q);
      auto* const T = sycl::malloc_shared<double>(4, q);
      TFEL_TESTS_ASSERT((E != nullptr) && (T != nullptr));
      if ((E != nullptr) && (T != nullptr)) {
        const auto values = std::array<double, 4u>{300, -1, 500, 800};
        for (std::size_t i = 0; i != values.size(); ++i) {
          T[i] = values[i];
        }
        const auto args = std::array<const double*, 1u>{T};
        for (int n = 0; n != 2; ++n) {
          auto output = mfront_gpmp_OutputStatus{};
          TFEL_TESTS_CHECK_EQUAL(
              evaluate(Inconel600_YoungModulus_generic_parallel, output, E, 1,
                       args, contiguous<1>(), 4, mfront_gmp_OutOfBoundsPolicy{},
                       options),
              -1);
          TFEL_TESTS_CHECK_EQUAL(output.status, -1);
          TFEL_TESTS_CHECK_EQUAL(output.bounds_status, -1);
          TFEL_TESTS_CHECK_EQUAL(output.number_of_failures,
                                 mfront_gmp_size_type{1});
          TFEL_TESTS_CHECK_EQUAL(output.first_failure_index,
                                 mfront_gmp_size_type{1});
          TFEL_TESTS_ASSERT(std::isnan(E[1]));
          for (const auto i : {0, 2, 3}) {
            TFEL_TESTS_ASSERT(std::abs(E[i] - fct(T[i])) < eps);
          }
        }
      }
      sycl::free(E, q);
      sycl::free(T, q);
    }
  }
#endif /* defined(KOKKOS_ENABLE_SYCL) */
};

TFEL_TESTS_GENERATE_PROXY(KokkosTest, "KokkosTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main(const int argc, const char* const* argv) {
  if (argc != 2) {
    std::cerr << "no test name given on the command line (argc: " << argc
              << ")";
    return EXIT_FAILURE;
  }
  // Kokkos is initialized by the calling code
  const auto kokkos = Kokkos::ScopeGuard{};
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput(std::string{argv[1]} + ".xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
