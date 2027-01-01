/*!
 * \file   tests/Math/NonLinearSolverFailuresTest.cxx
 * \brief  This file tests how the non linear solvers handle a failure
 * \author Tristan Chenaille
 * \date   30/12/2026
 * \copyright Copyright (C) 2006-2026 CEA/DEN, EDF R&D. All rights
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
#include <cstdlib>
#include <iostream>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/TinyBroydenSolver.hxx"
#include "TFEL/Math/TinyNewtonRaphsonSolver.hxx"

/*!
 * \brief solver of the equation \(\log(x)=0\), which can't be evaluated if the
 * unknown is negative.
 *
 * The variable `y` is updated with the corrections, as if it was eliminated by
 * static condensation: it must remain equal to the unknown.
 */
struct LogarithmSolver
    : public tfel::math::TinyNewtonRaphsonSolver<1u, double, LogarithmSolver> {
  explicit LogarithmSolver(const double x0) : y(x0) {
    this->zeros(0) = x0;
    this->epsilon = 1.e-14;
    this->iterMax = 50;
  }
  bool solve() { return this->solveNonLinearSystem(); }
  bool computeResidual() noexcept {
    const auto x = this->zeros(0);
    if (x <= 0) {
      return false;
    }
    this->fzeros(0) = std::log(x);
    this->jacobian(0, 0) = 1 / x;
    return true;
  }
  void processNewCorrection() noexcept {
    ++(this->applied_corrections);
    this->y += this->delta_zeros(0);
  }
  void rejectCurrentCorrection() noexcept {
    ++(this->rejected_corrections);
    this->y -= this->delta_zeros(0);
  }
  double y;
  int applied_corrections = 0;
  int rejected_corrections = 0;
};  // end of struct LogarithmSolver

/*!
 * \brief solver for which the system is changed after a first convergence, and
 * can then only be evaluated for small values of the unknown.
 */
struct ActiveSetSolver
    : public tfel::math::TinyNewtonRaphsonSolver<1u, double, ActiveSetSolver> {
  ActiveSetSolver() {
    this->zeros(0) = 0;
    this->epsilon = 1.e-14;
    this->iterMax = 50;
  }
  bool solve() { return this->solveNonLinearSystem(); }
  bool computeResidual() noexcept {
    const auto x = this->zeros(0);
    if ((this->active) && (x > 6)) {
      return false;
    }
    this->fzeros(0) = this->active ? x - 1 : x - 10;
    this->jacobian(0, 0) = 1;
    return true;
  }
  bool checkConvergence(const double e) noexcept {
    const auto converged = e < this->epsilon;
    if ((converged) && (!this->active)) {
      this->active = true;
      this->is_delta_zeros_defined = false;
      return false;
    }
    return converged;
  }
  bool active = false;
};  // end of struct ActiveSetSolver

/*!
 * \brief solver whose initial estimate is null and for which each failed
 * evaluation activates a mechanism.
 */
struct MechanismsSolver
    : public tfel::math::TinyNewtonRaphsonSolver<1u, double, MechanismsSolver> {
  MechanismsSolver() {
    this->zeros(0) = 0;
    this->epsilon = 1.e-14;
    this->iterMax = 50;
  }
  bool solve() { return this->solveNonLinearSystem(); }
  bool computeResidual() noexcept {
    if (this->active_mechanisms != 3) {
      ++(this->active_mechanisms);
      return false;
    }
    this->fzeros(0) = this->zeros(0) - this->active_mechanisms;
    this->jacobian(0, 0) = 1;
    return true;
  }
  int active_mechanisms = 0;
};  // end of struct MechanismsSolver

/*!
 * \brief quasi-Newton solver of the equation `x = 1`, which can only be
 * evaluated for `x` lower than 3.
 */
struct QuasiNewtonSolver
    : public tfel::math::TinyBroydenSolver<1u, double, QuasiNewtonSolver> {
  QuasiNewtonSolver() {
    this->zeros(0) = 8;
    this->jacobian(0, 0) = 1;
    this->epsilon = 1.e-14;
    this->iterMax = 50;
  }
  bool solve() { return this->solveNonLinearSystem(); }
  bool computeResidual() noexcept {
    ++(this->evaluations);
    this->fzeros(0) = this->zeros(0) - 1;
    return this->zeros(0) < 3;
  }
  int evaluations = 0;
};  // end of struct QuasiNewtonSolver

struct NonLinearSolverFailuresTest final : public tfel::tests::TestCase {
  NonLinearSolverFailuresTest()
      : tfel::tests::TestCase("TFEL/Math", "NonLinearSolverFailuresTest") {
  }  // end of NonLinearSolverFailuresTest
  tfel::tests::TestResult execute() override {
    this->testRejectedCorrections();
    this->testChangeOfSystem();
    this->testNullEstimate();
    this->testQuasiNewton();
    return this->result;
  }  // end of execute

 private:
  void testRejectedCorrections() {
    // the first correction is halved twice, the next one is halved once
    auto s = LogarithmSolver{20};
    TFEL_TESTS_ASSERT(s.solve());
    TFEL_TESTS_ASSERT(std::abs(s.zeros(0) - 1) < 1e-13);
    TFEL_TESTS_ASSERT(std::abs(s.y - s.zeros(0)) < 1e-13);
    TFEL_TESTS_CHECK_EQUAL(s.rejected_corrections, 3);
    TFEL_TESTS_ASSERT(s.applied_corrections > s.rejected_corrections);
  }
  void testChangeOfSystem() {
    // the whole estimate is halved, since the last correction is null
    auto s = ActiveSetSolver{};
    TFEL_TESTS_ASSERT(s.solve());
    TFEL_TESTS_ASSERT(std::abs(s.zeros(0) - 1) < 1e-13);
  }
  void testNullEstimate() {
    auto s = MechanismsSolver{};
    TFEL_TESTS_ASSERT(s.solve());
    TFEL_TESTS_ASSERT(std::abs(s.zeros(0) - 3) < 1e-13);
  }
  void testQuasiNewton() {
    // the initial estimate is halved twice, which shall not modify the
    // approximation of the jacobian
    auto s = QuasiNewtonSolver{};
    TFEL_TESTS_ASSERT(s.solve());
    TFEL_TESTS_ASSERT(std::abs(s.zeros(0) - 1) < 1e-13);
    TFEL_TESTS_CHECK_EQUAL(s.evaluations, 4);
  }
};

TFEL_TESTS_GENERATE_PROXY(NonLinearSolverFailuresTest,
                          "NonLinearSolverFailuresTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("NonLinearSolverFailuresTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
