/*!
 * \file   tests/Math/UninitializedNonLinearSolverWorkspaceTest.cxx
 * \brief  tests of the constructors of the non linear solvers which leave
 * uninitialized the data members computed before being used
 * \date   20/12/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif /* NDEBUG */

#include <cmath>
#include <limits>
#include <cstdlib>
#include <iostream>
#include <type_traits>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/TinyBroydenSolver.hxx"
#include "TFEL/Math/TinyBroyden2Solver.hxx"
#include "TFEL/Math/TinyNewtonRaphsonSolver.hxx"
#include "TFEL/Math/TinyLevenbergMarquardtSolver.hxx"
#include "TFEL/Math/TinyPowellDogLegBroydenSolver.hxx"
#include "TFEL/Math/TinyPowellDogLegNewtonRaphsonSolver.hxx"

// the solvers tested. Aliases are used as the default value of the last
// template argument, i.e. the workspace, depends on the solver.
template <typename Child>
using NewtonRaphson = tfel::math::TinyNewtonRaphsonSolver<2u, double, Child>;
template <typename Child>
using LevenbergMarquardt =
    tfel::math::TinyLevenbergMarquardtSolver<2u, double, Child>;
template <typename Child>
using PowellDogLegNewtonRaphson_v5_2_0 =
    tfel::math::v5_2_0::TinyPowellDogLegNewtonRaphsonSolver<2u, double, Child>;
template <typename Child>
using PowellDogLegNewtonRaphson_v6_0_0 =
    tfel::math::v6_0_0::TinyPowellDogLegNewtonRaphsonSolver<2u, double, Child>;
template <typename Child>
using Broyden = tfel::math::TinyBroydenSolver<2u, double, Child>;
template <typename Child>
using Broyden2 = tfel::math::TinyBroyden2Solver<2u, double, Child>;
template <typename Child>
using PowellDogLegBroyden_v5_2_0 =
    tfel::math::v5_2_0::TinyPowellDogLegBroydenSolver<2u, double, Child>;
template <typename Child>
using PowellDogLegBroyden_v6_0_0 =
    tfel::math::v6_0_0::TinyPowellDogLegBroydenSolver<2u, double, Child>;

//! \brief resolution of a small non linear system by the given solver
template <template <typename> typename SolverType>
struct TestSolver : public SolverType<TestSolver<SolverType>> {
  /*!
   * \brief constructor
   * \param[in] b: boolean stating if the first evaluation of the residual
   * fails
   */
  explicit TestSolver(const bool b) : invalid_evaluation(b) {
    this->initialize();
  }
  /*!
   * \brief constructor leaving uninitialized the data members which are
   * computed before being used.
   *
   * Those data members are set to `NaN`, which spoils the resolution if one
   * of them is read before being computed.
   * \param[in] b: boolean stating if the first evaluation of the residual
   * fails
   */
  TestSolver(const tfel::math::UninitializedTag t, const bool b)
      : SolverType<TestSolver<SolverType>>(t), invalid_evaluation(b) {
    constexpr auto nan = std::numeric_limits<double>::quiet_NaN();
    this->fzeros.fill(nan);
    if constexpr (requires { this->levmar_jacobian_1; }) {
      this->jacobian.fill(nan);
      this->levmar_fzeros_1.fill(nan);
      this->levmar_jacobian_1.fill(nan);
    } else if constexpr (requires { this->powell_dogleg_jacobian_1; }) {
      this->jacobian.fill(nan);
      this->powell_dogleg_fzeros_1.fill(nan);
      this->powell_dogleg_jacobian_1.fill(nan);
    } else if constexpr (computesJacobian()) {
      this->jacobian.fill(nan);
    }
    this->initialize();
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getNumberOfIterations() const noexcept { return this->iter; }

  auto getCurrentEstimate() const noexcept { return this->zeros; }

  auto getCurrentCorrection() const noexcept { return this->delta_zeros; }

  bool computeResidual() noexcept {
    if (this->invalid_evaluation) {
      this->invalid_evaluation = false;
      return false;
    }
    const auto& x = this->zeros;
    this->fzeros = {x(0) + x(1) * x(1) / 10 - 1, x(1) + x(0) * x(0) / 10 - 2};
    if constexpr (computesJacobian()) {
      this->jacobian = {1., x(1) / 5,  //
                        x(0) / 5, 1.};
    }
    return true;
  }  // end of computeResidual

 private:
  /*!
   * \return if the jacobian is computed with the residual, i.e. if the solver
   * is not based on a quasi-Newton algorithm
   */
  static constexpr bool computesJacobian() noexcept {
    return !requires(TestSolver& s) { s.fzeros_1; };
  }  // end of computesJacobian
  //! \brief set the numerical parameters and the initial jacobian, if required
  void initialize() noexcept {
    this->epsilon = 1.e-14;
    this->iterMax = 50;
    if constexpr (requires { this->levmar_mu0; }) {
      this->levmar_mu0 = 1.e-6;
      this->levmar_p0 = 1.e-4;
      this->levmar_p1 = 0.25;
      this->levmar_p2 = 0.75;
      this->levmar_m = 1.e-8;
    }
    if constexpr (requires { this->powell_dogleg_trust_region_size; }) {
      this->powell_dogleg_trust_region_size = 1;
    }
    if constexpr (requires { this->inv_jacobian; }) {
      this->inv_jacobian = tfel::math::tmatrix<2u, 2u, double>::Id();
    } else if constexpr (!computesJacobian()) {
      this->jacobian = tfel::math::tmatrix<2u, 2u, double>::Id();
    }
  }  // end of initialize
  //! \brief boolean stating if the next evaluation of the residual fails
  bool invalid_evaluation;
};  // end of struct TestSolver

struct UninitializedNonLinearSolverWorkspaceTest final
    : public tfel::tests::TestCase {
  UninitializedNonLinearSolverWorkspaceTest()
      : tfel::tests::TestCase("TFEL/Math",
                              "UninitializedNonLinearSolverWorkspaceTest") {
  }  // end of UninitializedNonLinearSolverWorkspaceTest
  tfel::tests::TestResult execute() override {
    this->check<NewtonRaphson>();
    this->check<LevenbergMarquardt>();
    this->check<PowellDogLegNewtonRaphson_v5_2_0>();
    this->check<PowellDogLegNewtonRaphson_v6_0_0>();
    this->check<Broyden>();
    this->check<Broyden2>();
    this->check<PowellDogLegBroyden_v5_2_0>();
    this->check<PowellDogLegBroyden_v6_0_0>();
    return this->result;
  }  // end of execute

 private:
  template <template <typename> typename SolverType>
  void check() {
    using Solver = SolverType<TestSolver<SolverType>>;
    static_assert(
        std::is_nothrow_constructible_v<Solver, tfel::math::UninitializedTag>);
    // the first evaluation of the residual may fail: the algorithm is then
    // restarted whereas no correction has been computed
    for (const auto b : {false, true}) {
      auto s1 = TestSolver<SolverType>{b};
      auto s2 = TestSolver<SolverType>{tfel::math::uninitialized, b};
      // the estimate of the unknowns and the correction are initially null
      for (const auto& v :
           {s2.getCurrentEstimate(), s2.getCurrentCorrection()}) {
        TFEL_TESTS_ASSERT(std::abs(v(0)) < 1e-14);
        TFEL_TESTS_ASSERT(std::abs(v(1)) < 1e-14);
      }
      TFEL_TESTS_ASSERT(s1.solve());
      TFEL_TESTS_ASSERT(s2.solve());
      TFEL_TESTS_CHECK_EQUAL(s1.getNumberOfIterations(),
                             s2.getNumberOfIterations());
      const auto x1 = s1.getCurrentEstimate();
      const auto x2 = s2.getCurrentEstimate();
      TFEL_TESTS_ASSERT(std::abs(x1(0) - x2(0)) < 1e-14);
      TFEL_TESTS_ASSERT(std::abs(x1(1) - x2(1)) < 1e-14);
    }
  }  // end of check
};

TFEL_TESTS_GENERATE_PROXY(UninitializedNonLinearSolverWorkspaceTest,
                          "UninitializedNonLinearSolverWorkspaceTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("UninitializedNonLinearSolverWorkspace.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
