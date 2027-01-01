/*!
 * \file   tests/Math/newton_raphson.cxx
 *
 * \brief
 * \author Thomas Helfer
 * \date 02/08/2006
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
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
#include <stdexcept>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/General/MathConstants.hxx"
#include "TFEL/Math/vector.hxx"
#include "TFEL/Math/matrix.hxx"
#include "TFEL/Math/LUSolve.hxx"
#include "TFEL/Math/TinyNewtonRaphsonSolver.hxx"

struct NewtonRaphsonSolver
    : public tfel::math::
          TinyNewtonRaphsonSolver<2u, double, NewtonRaphsonSolver> {
  NewtonRaphsonSolver() {
    this->zeros = {0., 0.};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getCurrentEstimate() const noexcept { return this->zeros; }

  //
  bool computeResidual() noexcept {
    constexpr double a = 1.;
    constexpr double b = 10.;
    auto& f = this->fzeros;
    auto& x = this->zeros;
    auto& J = this->jacobian;
    f(0) = a * (1 - x(0));
    f(1) = b * (x(1) - x(0) * x(0));
    J(0, 0) = -a;
    J(0, 1) = 0.;
    J(1, 0) = -2 * b * x(0);
    J(1, 1) = b;
    return true;
  }  // end of computeResidual

};  // end of struct NewtonRaphsonSolver

struct NewtonRaphsonSolver2
    : public tfel::math::
          TinyNewtonRaphsonSolver<1u, double, NewtonRaphsonSolver2> {
  NewtonRaphsonSolver2() {
    this->zeros = {100};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getCurrentEstimate() const noexcept { return this->zeros(0); }

  bool computeResidual() noexcept {
    auto& f = this->fzeros(0);
    auto& x = this->zeros(0);
    auto& J = this->jacobian(0, 0);
    f = x * x - 2.;
    J = 2 * x;
    return true;
  }  // end of computFdF
};   // end of struct NewtonRaphsonSolver2

struct NewtonRaphsonSolver3
    : public tfel::math::
          TinyNewtonRaphsonSolver<2u, double, NewtonRaphsonSolver3> {
  NewtonRaphsonSolver3() {
    this->zeros = {0.5, 0.5};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getCurrentEstimate() const noexcept { return this->zeros; }

  bool computeResidual() noexcept {
    auto& x = this->zeros;
    auto& f = this->fzeros;
    auto& J = this->jacobian;
    f = {1 - x(0), 100 * (x(1) - x(0) * x(0))};
    J = {-1., 0.,  //
         -200 * x(0), 100.};
    return true;
  }  // end of computFdF
};   // end of struct NewtonRaphsonSolver3

template <unsigned short N, typename NumericType>
struct HeapAllocatedWorkspace {
  HeapAllocatedWorkspace()
      : fzeros(N), zeros(N), delta_zeros(N), jacobian(N, N) {}
  //! \brief residual vector
  tfel::math::vector<NumericType> fzeros;
  //! \brief current estimate of the unknowns
  tfel::math::vector<NumericType> zeros;
  //! \brief current correction
  tfel::math::vector<NumericType> delta_zeros;
  //! \brief jacobian matrix
  tfel::math::matrix<NumericType> jacobian;
};

struct NewtonRaphsonSolver4
    : public tfel::math::TinyNewtonRaphsonSolver<2u,
                                                 double,
                                                 NewtonRaphsonSolver4,
                                                 HeapAllocatedWorkspace> {
  NewtonRaphsonSolver4() {
    this->zeros = {0.5, 0.5};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getCurrentEstimate() const noexcept { return this->zeros; }

  bool computeResidual() noexcept {
    auto& x = this->zeros;
    auto& f = this->fzeros;
    auto& J = this->jacobian;
    f = {1 - x(0), 100 * (x(1) - x(0) * x(0))};
    J = {-1., 0.,  //
         -200 * x(0), 100.};
    return true;
  }  // end of computFdF

  bool solveLinearSystem(tfel::math::matrix<double>& m,
                         tfel::math::vector<double>& v) const noexcept {
    try {
      tfel::math::LUSolve::exe(m, v);
    } catch (...) {
      return false;
    }
    return true;
  }

};  // end of struct NewtonRaphsonSolver4

template <unsigned short N, typename NumericType>
struct ExternallyAllocatedWorkspace {
  ExternallyAllocatedWorkspace(NumericType* const v)
      : fzeros(v), zeros(v + N), delta_zeros(v + 2 * N), jacobian(v + 3 * N) {}
  //! \brief residual vector
  tfel::math::View<tfel::math::tvector<N, NumericType>> fzeros;
  //! \brief current estimate of the unknowns
  tfel::math::View<tfel::math::tvector<N, NumericType>> zeros;
  //! \brief current correction
  tfel::math::View<tfel::math::tvector<N, NumericType>> delta_zeros;
  //! \brief jacobian matrix
  tfel::math::View<tfel::math::tmatrix<N, N, NumericType>> jacobian;
};

struct NewtonRaphsonSolver5;
using TinyNewtonRaphsonSolver5 =
    tfel::math::TinyNewtonRaphsonSolver<2u,
                                        double,
                                        NewtonRaphsonSolver5,
                                        ExternallyAllocatedWorkspace>;

struct NewtonRaphsonSolver5 : public TinyNewtonRaphsonSolver5 {
  NewtonRaphsonSolver5(double* const buffer)
      : TinyNewtonRaphsonSolver5(buffer) {
    this->zeros = {0.5, 0.5};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getCurrentEstimate() const noexcept { return this->zeros; }

  bool computeResidual() noexcept {
    auto& x = this->zeros;
    auto& f = this->fzeros;
    auto& J = this->jacobian;
    f = {1 - x(0), 100 * (x(1) - x(0) * x(0))};
    J = {-1., 0.,  //
         -200 * x(0), 100.};
    return true;
  }  // end of computFdF

};  // end of struct NewtonRaphsonSolver5

struct NewtonRaphsonSolver6;
using TinyNewtonRaphsonSolver6 =
    tfel::math::TinyNewtonRaphsonSolver<4u,
                                        double,
                                        NewtonRaphsonSolver6,
                                        ExternallyAllocatedWorkspace>;

struct NewtonRaphsonSolver6 : public TinyNewtonRaphsonSolver6 {
  NewtonRaphsonSolver6(double* const buffer)
      : TinyNewtonRaphsonSolver6(buffer) {
    this->zeros = {0.5, 0.5, 1., 1.};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getCurrentEstimate() const noexcept { return this->zeros; }

  bool computeResidual() noexcept {
    auto& x = this->zeros;
    auto& f = this->fzeros;
    auto& J = this->jacobian;
    f = {1 - x(0), 100 * (x(1) - x(0) * x(0)), x(2), x(3)};
    J = {
        -1.,         0.,   0., 0.,  //
        -200 * x(0), 100., 0., 0.,  //
        0.,          0.,   1., 0.,  //
        0.,          0.,   0., 1.   //
    };
    return true;
  }  // end of computFdF

};  // end of struct NewtonRaphsonSolver6

/*!
 * \brief a solver whose `updateOrCheckJacobian` method reports that the
 * jacobian can't be computed
 */
struct NewtonRaphsonSolver7
    : public tfel::math::
          TinyNewtonRaphsonSolver<1u, double, NewtonRaphsonSolver7> {
  NewtonRaphsonSolver7() {
    this->zeros = {100};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  bool computeResidual() noexcept {
    this->fzeros(0) = this->zeros(0) * this->zeros(0) - 2.;
    this->jacobian(0, 0) = 2 * this->zeros(0);
    return true;
  }  // end of computeResidual

  bool updateOrCheckJacobian() noexcept { return false; }
};  // end of struct NewtonRaphsonSolver7

/*!
 * \brief a solver of `x + x * x * x = 10`, whose solution is 2, which can start
 * from an estimate which is given up if it proves to be bad.
 */
struct NewtonRaphsonSolver8
    : public tfel::math::
          TinyNewtonRaphsonSolver<1u, double, NewtonRaphsonSolver8> {
  NewtonRaphsonSolver8(const double x, const bool b) : revocable(b) {
    this->zeros = {x};
    this->epsilon = 1.e-14;
    this->iterMax = 20;
  }

  bool solve() { return this->solveNonLinearSystem(); }

  auto getCurrentEstimate() const noexcept { return this->zeros(0); }

  bool isInitialEstimateRevocable() const noexcept { return this->revocable; }

  void revokeInitialEstimate() noexcept {
    this->zeros = {0};
    this->revocable = false;
  }

  bool computeResidual() {
    const auto x = this->zeros(0);
    ++(this->evaluations);
    if (x > 1000) {
      throw std::runtime_error("invalid estimate");
    }
    this->fzeros(0) = x + x * x * x - 10;
    this->jacobian(0, 0) = 1 + 3 * x * x;
    // the residual is undefined between two bounds
    return !((x > 20) && (x < 80));
  }  // end of computeResidual

  //! \brief true if the initial estimate can be given up
  bool revocable;
  //! \brief number of evaluations of the residual
  int evaluations = 0;
};  // end of struct NewtonRaphsonSolver8

struct TinyNewtonRaphsonSolverTest final : public tfel::tests::TestCase {
  TinyNewtonRaphsonSolverTest()
      : tfel::tests::TestCase("TFEL/Math", "TinyNewtonRaphsonSolverTest") {
  }  // end of TinyNewtonRaphsonSolverTest
  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test3();
    this->test4();
    this->test5();
    this->test6();
    this->test7();
    this->test8();
    return this->result;
  }  // end of execute
 private:
  void test1() {
    auto nr = NewtonRaphsonSolver{};
    TFEL_TESTS_ASSERT(nr.solve());
    const auto x = nr.getCurrentEstimate();
    TFEL_TESTS_ASSERT(std::abs(x(0) - 1) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(x(1) - 1) < 1e-14);
  }
  void test2() {
    using namespace tfel::math;
    auto nr = NewtonRaphsonSolver2{};
    TFEL_TESTS_ASSERT(nr.solve());
    const auto x = nr.getCurrentEstimate();
    TFEL_TESTS_ASSERT(std::abs(x - Cste<double>::sqrt2) < 1e-14);
  }
  void test3() {
    auto nr = NewtonRaphsonSolver3{};
    TFEL_TESTS_ASSERT(nr.solve());
    const auto x = nr.getCurrentEstimate();
    TFEL_TESTS_ASSERT(std::abs(x(0) - 1) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(x(1) - 1) < 1e-14);
  }
  void test4() {
    auto nr = NewtonRaphsonSolver4{};
    TFEL_TESTS_ASSERT(nr.solve());
    const auto x = nr.getCurrentEstimate();
    TFEL_TESTS_ASSERT(std::abs(x(0) - 1) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(x(1) - 1) < 1e-14);
  }
  void test5() {
    auto buffer = std::vector<double>{};
    buffer.resize(10);
    auto nr = NewtonRaphsonSolver5{buffer.data()};
    TFEL_TESTS_ASSERT(nr.solve());
    const auto x = nr.getCurrentEstimate();
    TFEL_TESTS_ASSERT(std::abs(x(0) - 1) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(x(1) - 1) < 1e-14);
  }
  void test6() {
    auto buffer = std::vector<double>{};
    buffer.resize(28);
    auto nr = NewtonRaphsonSolver6{buffer.data()};
    TFEL_TESTS_ASSERT(nr.solve());
    const auto x = nr.getCurrentEstimate();
    TFEL_TESTS_ASSERT(std::abs(x(0) - 1) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(x(1) - 1) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(x(2)) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(x(3)) < 1e-14);
  }
  void test7() {
    // the failure reported by updateOrCheckJacobian stops the resolution
    auto nr = NewtonRaphsonSolver7{};
    TFEL_TESTS_ASSERT(!nr.solve());
  }
  void test8() {
    auto reference = NewtonRaphsonSolver8{0, false};
    TFEL_TESTS_ASSERT(reference.solve());
    const auto x = reference.getCurrentEstimate();
    TFEL_TESTS_ASSERT(std::abs(x - 2) < 1e-14);
    // good estimates, which are corrected at least once
    for (const auto x0 : {2., 2.01, 1.99}) {
      auto nr = NewtonRaphsonSolver8{x0, true};
      TFEL_TESTS_ASSERT(nr.solve());
      TFEL_TESTS_ASSERT(std::abs(nr.getCurrentEstimate() - 2) < 1e-14);
      TFEL_TESTS_ASSERT(nr.isInitialEstimateRevocable());
      TFEL_TESTS_ASSERT(nr.evaluations > 1);
      TFEL_TESTS_ASSERT(nr.evaluations < reference.evaluations);
    }
    // the first correction is too large, invalid, or an exception is thrown
    for (const auto x0 :
         {0.1, 50., std::numeric_limits<double>::quiet_NaN(), 2000.}) {
      auto nr = NewtonRaphsonSolver8{x0, true};
      TFEL_TESTS_ASSERT(nr.solve());
      TFEL_TESTS_ASSERT(std::abs(nr.getCurrentEstimate() - x) < 1e-14);
      TFEL_TESTS_ASSERT(!nr.isInitialEstimateRevocable());
      TFEL_TESTS_ASSERT(nr.evaluations == reference.evaluations + 1);
    }
    // the resolution fails later: the next estimates are undefined
    auto nr = NewtonRaphsonSolver8{90, true};
    TFEL_TESTS_ASSERT(nr.solve());
    TFEL_TESTS_ASSERT(std::abs(nr.getCurrentEstimate() - x) < 1e-14);
    TFEL_TESTS_ASSERT(!nr.isInitialEstimateRevocable());
    TFEL_TESTS_ASSERT(nr.evaluations > reference.evaluations + 1);
  }
};

TFEL_TESTS_GENERATE_PROXY(TinyNewtonRaphsonSolverTest,
                          "TinyNewtonRaphsonSolverTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("TinyNewtonRaphsonSolver.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}
