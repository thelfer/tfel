/*!
 * \file   tests/Math/TinyMatrixSolveInvalidValuesTest.cxx
 * \brief  This file tests that a matrix which is not finite is rejected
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

#include <limits>
#include <cstdlib>
#include <iostream>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/tvector.hxx"
#include "TFEL/Math/tmatrix.hxx"
#include "TFEL/Math/st2tost2.hxx"
#include "TFEL/Math/TinyMatrixSolve.hxx"
#include "TFEL/Math/General/IEEE754.hxx"

struct TinyMatrixSolveInvalidValuesTest final : public tfel::tests::TestCase {
  TinyMatrixSolveInvalidValuesTest()
      : tfel::tests::TestCase("TFEL/Math", "TinyMatrixSolveInvalidValuesTest") {
  }  // end of TinyMatrixSolveInvalidValuesTest
  tfel::tests::TestResult execute() override {
    this->check<1u, double>();
    this->check<2u, double>();
    this->check<3u, double>();
    this->check<7u, double>();
    this->check<7u, float>();
    this->checkPropagation();
    return this->result;
  }  // end of execute

 private:
  template <unsigned short N, typename NumericType>
  void check() {
    using Limits = std::numeric_limits<NumericType>;
    TFEL_TESTS_ASSERT((solve<N, NumericType>(0, 0, 2)));
    for (const auto v : {Limits::quiet_NaN(), Limits::infinity()}) {
      for (unsigned short i = 0; i != N; ++i) {
        for (unsigned short j = 0; j != N; ++j) {
          TFEL_TESTS_ASSERT((!solve<N, NumericType>(i, j, v)));
        }
        TFEL_TESTS_ASSERT((!solveWithInvalidRightHandSide<N>(i, v)));
      }
    }
    // the matrix and the right-hand side are finite, the solution is not
    auto m = tfel::math::tmatrix<N, N, NumericType>(NumericType(0));
    auto b = tfel::math::tvector<N, NumericType>(NumericType(1));
    for (unsigned short i = 0; i != N; ++i) {
      m(i, i) = NumericType(1);
    }
    m(N - 1, N - 1) = NumericType(1) / 8;
    b(N - 1) = Limits::max();
    TFEL_TESTS_ASSERT(
        (!tfel::math::TinyMatrixSolve<N, NumericType, false>::exe(m, b)));
  }  // end of check
  //! \brief the determinant and the inverse of a tensor are not solutions of a
  //! linear system: the invalid values are propagated
  void checkPropagation() {
    auto t = tfel::math::st2tost2<3u, double>::Id();
    t(1, 1) = std::numeric_limits<double>::quiet_NaN();
    TFEL_TESTS_ASSERT(!tfel::math::ieee754::isfinite(tfel::math::det(t)));
    TFEL_TESTS_ASSERT(
        !tfel::math::ieee754::isfinite(tfel::math::invert(t)(1, 1)));
  }  // end of checkPropagation
  //! \brief solve a system whose matrix holds the given value
  template <unsigned short N, typename NumericType>
  static bool solve(const unsigned short i,
                    const unsigned short j,
                    const NumericType v) {
    auto m = tfel::math::tmatrix<N, N, NumericType>(NumericType(1));
    for (unsigned short k = 0; k != N; ++k) {
      m(k, k) = NumericType(N + 1);
    }
    m(i, j) = v;
    auto b = tfel::math::tvector<N, NumericType>(NumericType(1));
    return tfel::math::TinyMatrixSolve<N, NumericType, false>::exe(m, b);
  }  // end of solve
  //! \brief solve systems whose right-hand side holds the given value
  template <unsigned short N, typename NumericType>
  static bool solveWithInvalidRightHandSide(const unsigned short i,
                                            const NumericType v) {
    using Solver = tfel::math::TinyMatrixSolve<N, NumericType, false>;
    auto m = tfel::math::tmatrix<N, N, NumericType>(NumericType(0));
    for (unsigned short k = 0; k != N; ++k) {
      m(k, k) = NumericType(1);
    }
    auto m2 = m;
    auto b = tfel::math::tvector<N, NumericType>(NumericType(1));
    b(i) = v;
    auto b2 = tfel::math::tmatrix<N, 2u, NumericType>(NumericType(1));
    b2(i, 1) = v;
    return (Solver::exe(m, b)) || (Solver::exe(m2, b2));
  }  // end of solveWithInvalidRightHandSide
};

TFEL_TESTS_GENERATE_PROXY(TinyMatrixSolveInvalidValuesTest,
                          "TinyMatrixSolveInvalidValuesTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("TinyMatrixSolveInvalidValuesTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
