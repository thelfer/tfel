/*!
 * \file   tests/Math/FloatingPointClassTest.cxx
 * \brief  This file checks that a class can be used as numeric type.
 * \author Tristan Chenaille
 * \date   30/12/2026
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

#include <array>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <type_traits>
#include "WitnessNumericType.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/power.hxx"
#include "TFEL/Math/tvector.hxx"
#include "TFEL/Math/tmatrix.hxx"
#include "TFEL/Math/tensor.hxx"
#include "TFEL/Math/stensor.hxx"
#include "TFEL/Math/st2tost2.hxx"
#include "TFEL/Math/TinyMatrixSolve.hxx"
#include "TFEL/Math/General/CubicRoots.hxx"

struct FloatingPointClassTest final : public tfel::tests::TestCase {
  FloatingPointClassTest()
      : tfel::tests::TestCase("TFEL/Math", "FloatingPointClassTest") {
  }  // end of FloatingPointClassTest
  tfel::tests::TestResult execute() override {
    this->checkTraits();
    this->checkQuantities();
    this->checkMathFunctions();
    this->checkStensors();
    this->checkLinearSolver();
    return this->result;
  }  // end of execute
 private:
  using Witness = tfel::tests::Witness;
  // the compiler may contract the operations differently for each type
  static bool isClose(const double a, const double b) {
    constexpr auto eps = 16 * std::numeric_limits<double>::epsilon();
    return std::abs(a - b) <= eps * std::max(1., std::abs(b));
  }  // end of isClose
  void checkTraits() {
    using namespace tfel::typetraits;
    using tfel::math::OpDiv, tfel::math::OpMult, tfel::math::OpNeg;
    using tfel::math::result_type, tfel::math::unary_result_type;
    static_assert(!std::is_convertible_v<Witness, double>);
    static_assert(StandardArithmeticTypeConcept<Witness>);
    static_assert(StandardArithmeticTypeConcept<const Witness>);
    static_assert(IsFundamentalNumericType<Witness>::cond);
    static_assert(IsReal<Witness>::cond);
    static_assert(IsReal<const Witness>::cond);
    static_assert(isScalar<Witness>());
    static_assert(std::is_same_v<base_type<Witness>, Witness>);
    static_assert(std::is_same_v<result_type<Witness, double, OpMult>,  //
                                 Witness>);
    static_assert(std::is_same_v<result_type<int, Witness, OpDiv>, Witness>);
    static_assert(std::is_same_v<unary_result_type<Witness, OpNeg>, Witness>);
    static_assert(isAssignableTo<double, Witness>());
    static_assert(!isAssignableTo<Witness, double>());
    // standard types
    static_assert(FloatingPointTypeConcept<float>);
    static_assert(FloatingPointTypeConcept<const double>);
    static_assert(FloatingPointTypeConcept<long double>);
    static_assert(!FloatingPointTypeConcept<int>);
    static_assert(!FloatingPointClassConcept<double>);
    static_assert(StandardArithmeticTypeConcept<int>);
    static_assert(!StandardArithmeticTypeConcept<std::string>);
  }  // end of checkTraits
  void checkQuantities() {
    using namespace tfel::math;
    using stress = qt<unit::Stress, Witness>;
    using strain = qt<unit::NoUnit, Witness>;
    constexpr auto E = stress(150);
    constexpr auto e = strain(0.1);
    constexpr auto s = E * e;
    static_assert(std::is_same_v<std::remove_cv_t<decltype(s)>, stress>);
    TFEL_TESTS_ASSERT(isClose(s.getValue().value, 150 * 0.1));
    TFEL_TESTS_ASSERT(isClose((2 * s + s / 3).getValue().value,
                              2 * (150 * 0.1) + (150 * 0.1) / 3));
    TFEL_TESTS_ASSERT(
        isClose(power<3>(s).getValue().value, power<3>(150 * 0.1)));
    TFEL_TESTS_ASSERT((ieee754::isfinite(s)));
    TFEL_TESTS_ASSERT((!ieee754::isnan(s)));
  }  // end of checkQuantities
  void checkMathFunctions() {
    using namespace tfel::math;
    constexpr auto x = 1.23456;
    // the cubic root of the class shall be used, not a power
    TFEL_TESTS_ASSERT(CubicRoots::cbrt(Witness(x)).value ==
                      CubicRoots::cbrt(x));
    TFEL_TESTS_ASSERT(CubicRoots::cbrt(Witness(-x)).value ==
                      CubicRoots::cbrt(-x));
    TFEL_TESTS_ASSERT(isClose(power<4>(Witness(x)).value, power<4>(x)));
    TFEL_TESTS_ASSERT(isClose(power<-2>(Witness(x)).value, power<-2>(x)));
    TFEL_TESTS_ASSERT(isClose(power<3, 2>(Witness(x)).value, power<3, 2>(x)));
    TFEL_TESTS_ASSERT(tfel::math::abs(Witness(-x)).value == x);
    TFEL_TESTS_ASSERT(Cste<Witness>::sqrt2.value == Cste<double>::sqrt2);
    TFEL_TESTS_ASSERT(
        ieee754::isnan(std::numeric_limits<Witness>::quiet_NaN()));
    TFEL_TESTS_ASSERT(ieee754::fpclassify(Witness(0)) == FP_ZERO);
    TFEL_TESTS_ASSERT(constexpr_fct::sqrt(Witness(2)).value ==
                      constexpr_fct::sqrt(2.));
  }  // end of checkMathFunctions
  void checkStensors() {
    using namespace tfel::math;
    const auto compute = []<typename T>(const T) {
      const auto s = stensor<3u, T>{3, -1, 2, 0.5, 1.25, -2};
      const auto m = rotation_matrix<T>{0, 1, 0, -1, 0, 0, 0, 0, 1};
      const auto [vp, vecs] = s.computeEigenVectors();
      const auto D = st2tost2<3u, T>{2 * st2tost2<3u, T>::K() +
                                     T(5) * st2tost2<3u, T>::J()};
      const auto r = stensor<3u, T>{D * change_basis(s, m) + deviator(s) / 3};
      return std::array<T, 6u>{sigmaeq(s), det(s),        trace(r),
                               r(3),       r | invert(s), vp[0] + vecs(0, 1)};
    };
    const auto r = compute(double{});
    const auto w = compute(Witness{});
    for (std::size_t i = 0; i != 6; ++i) {
      TFEL_TESTS_ASSERT(isClose(w[i].value, r[i]));
    }
  }  // end of checkStensors
  void checkLinearSolver() {
    using namespace tfel::math;
    const auto compute = []<typename T>(const T) {
      auto m = tmatrix<3u, 3u, T>{4, 1, 2, 1, 5, 3, 2, 0.5, 6};
      auto b = tvector<3u, T>{1, 2, 3};
      TinyMatrixSolve<3u, T>::exe(m, b);
      return b;
    };
    const auto r = compute(double{});
    const auto w = compute(Witness{});
    for (unsigned short i = 0; i != 3; ++i) {
      TFEL_TESTS_ASSERT(isClose(w[i].value, r[i]));
    }
  }  // end of checkLinearSolver
};

TFEL_TESTS_GENERATE_PROXY(FloatingPointClassTest, "FloatingPointClassTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("FloatingPointClass.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
