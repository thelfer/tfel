/*!
 * \file   mfront/tests/properties/NumericTypeTest.cxx
 * \brief  This file tests the material properties using the numeric type given
 * by the `@NumericType` keyword.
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

#include <cmath>
#include <limits>
#include <string>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/System/ExternalLibraryManager.hxx"
#include "MFront/GenericMaterialProperty/MaterialProperty.h"
#include "WitnessNumericType.hxx"
#include "NumericTypeTest_Callee-mfront-implementation.hxx"
#include "NumericTypeTest_Norton-mfront-implementation.hxx"

struct NumericTypeTest final : public tfel::tests::TestCase {
  NumericTypeTest()
      : tfel::tests::TestCase("MFront/GenericMaterialProperty",
                              "NumericTypeTest"),
        library([] {
          const auto* const e =
              ::getenv("MFrontNumericTypeMaterialPropertiesBuildPath");
          return e == nullptr ? std::string{} : e;
        }()) {}  // end of NumericTypeTest

  tfel::tests::TestResult execute() override {
    this->checkDescription();
    this->checkFortranReader();
    this->checkImplementation();
    this->checkValues<mfront_gmp_MaterialPropertyPtr, double>(
        "NumericTypeTest_Double", "");
    this->checkValues<mfront_gmp_MaterialPropertyPtr_float, float>(
        "NumericTypeTest_Float", "_f");
    this->checkValues<mfront_gmp_MaterialPropertyPtr_long_double, long double>(
        "NumericTypeTest_LongDouble", "_ld");
    return this->result;
  }  // end of execute

 private:
  void checkDescription() {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    TFEL_TESTS_CHECK_EQUAL(
        elm.getNumericType(this->library, "NumericTypeTest_Double"), "double");
    TFEL_TESTS_CHECK_EQUAL(
        elm.getNumericType(this->library, "NumericTypeTest_Float"), "float");
    TFEL_TESTS_CHECK_EQUAL(
        elm.getNumericType(this->library, "NumericTypeTest_LongDouble"),
        "long double");
    // a code using `double` can't call the functions using another type
    TFEL_TESTS_CHECK(elm.getGenericMaterialProperty(
                         this->library, "NumericTypeTest_Double") != nullptr);
    TFEL_TESTS_CHECK_THROW(
        elm.getGenericMaterialProperty(this->library, "NumericTypeTest_Float"),
        std::runtime_error);
    TFEL_TESTS_CHECK_THROW(elm.getGenericMaterialProperty(
                               this->library, "NumericTypeTest_LongDouble"),
                           std::runtime_error);
    TFEL_TESTS_CHECK_THROW(
        elm.getSymbolAddress(this->library, "NumericTypeTest_Float"),
        std::runtime_error);
    // the default values of the parameters always use `double`
    for (const std::string n :
         {"NumericTypeTest_Double", "NumericTypeTest_Float",
          "NumericTypeTest_LongDouble"}) {
      const auto a = *(static_cast<const double*>(
          elm.getSymbolAddress(this->library, n + "_a_ParameterDefaultValue")));
      TFEL_TESTS_CHECK_EQUAL(a, 0.5);
      TFEL_TESTS_CHECK_EQUAL(elm.getLowerBound(this->library, n, "T"), 250.5L);
    }
  }  // end of checkDescription

  /*!
   * \brief check that a `Fortran` function, whose symbol does not have the case
   * of the material property, is only returned if it uses `double`
   */
  void checkFortranReader() {
    const auto* const l =
        ::getenv("MFrontNumericTypeMaterialPropertiesFortranBuildPath");
    if (l == nullptr) {
      return;
    }
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    auto T = double{300};
    const auto f = elm.getFortranFunction1(l, "numerictypetest_double_");
    const auto f2 = reinterpret_cast<double (*)(const double* const)>(
        elm.getSymbolAddress(l, "numerictypetest_double_"));
    TFEL_TESTS_CHECK_EQUAL(f(&T), f2(&T));
    TFEL_TESTS_CHECK_THROW(elm.getFortranFunction1(l, "numerictypetest_float_"),
                           std::runtime_error);
  }  // end of checkFortranReader

  /*!
   * \brief check the function template used when a material property calls
   * another one in a function whose numeric type is a class, or on a device
   */
  void checkImplementation() {
    using tfel::tests::Witness;
    const auto expected = 1 / 300. + std::sqrt(300.);
    const auto w = mfront::NumericTypeTest_Callee(Witness(300));
    static_assert(std::is_same_v<decltype(w), const Witness>);
    TFEL_TESTS_CHECK(isClose(w.value, expected));
    TFEL_TESTS_CHECK_EQUAL(
        mfront::NumericTypeTest_Callee_checkBounds(Witness(300)), 0);
    TFEL_TESTS_CHECK_EQUAL(
        mfront::NumericTypeTest_Callee_checkBounds(Witness(-1)), -1);
    const auto f = mfront::implementation::NumericTypeTest_Callee<float>(300);
    static_assert(std::is_same_v<decltype(f), const float>);
    TFEL_TESTS_CHECK(isClose(f, static_cast<float>(expected)));
    // a constant which can't be represented by `float`
    const auto v = mfront::implementation::NumericTypeTest_Norton<float>(50e6f);
    static_assert(std::is_same_v<decltype(v), const float>);
    TFEL_TESTS_CHECK(std::abs(v / (8e-67 * std::pow(50e6, 8.2)) - 1) < 1e-6);
    // the compiled function returns `NaN` if the result is not finite
    TFEL_TESTS_CHECK(
        std::isnan(mfront::implementation::NumericTypeTest_Callee<double>(0)));
  }  // end of checkImplementation

  /*!
   * \return if two values are equal up to the precision of the numeric type: a
   * function making its computations with less digits can't satisfy this
   * criterion.
   */
  template <typename NumericType>
  static bool isClose(const NumericType v, const NumericType r) {
    return std::abs(v - r) <
           8 * std::numeric_limits<NumericType>::epsilon() * std::abs(r);
  }  // end of isClose

  template <typename NumericType>
  static NumericType evaluate(const NumericType T, const NumericType a) {
    const auto c = 1 / T + std::sqrt(T);
    return a * c + std::exp(-T / 1024) + NumericType(1) / 3;
  }  // end of evaluate

  template <typename FunctionPointer, typename NumericType>
  void checkValues(const std::string& n, const std::string& suffix) {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    const auto f = reinterpret_cast<FunctionPointer>(
        elm.getSymbolAddress(this->library, n + suffix));
    const auto check = [&, this](const NumericType a) {
      for (const auto T : {NumericType(251), NumericType(300),
                           NumericType(100000) / 111, NumericType(1000)}) {
        auto s = mfront_gmp_OutputStatus{};
        const auto y = f(&s, &T, 1, GENERIC_MATERIALPROPERTY_STRICT_POLICY);
        TFEL_TESTS_CHECK_EQUAL(s.status, 0);
        TFEL_TESTS_CHECK(isClose(y, evaluate<NumericType>(T, a)));
      }
    };
    check(NumericType(1) / 2);
    elm.setParameter(this->library, n, "a", 0.75);
    check(NumericType(3) / 4);
    elm.setParameter(this->library, n, "a", 0.5);
    // bounds
    auto s = mfront_gmp_OutputStatus{};
    auto T = NumericType(250);
    f(&s, &T, 1, GENERIC_MATERIALPROPERTY_WARNING_POLICY);
    TFEL_TESTS_CHECK_EQUAL(s.status, 1);
    TFEL_TESTS_CHECK_EQUAL(s.bounds_status, 1);
    s = mfront_gmp_OutputStatus{};
    f(&s, &T, 1, GENERIC_MATERIALPROPERTY_STRICT_POLICY);
    TFEL_TESTS_CHECK_EQUAL(s.status, -1);
    T = NumericType(-1);
    s = mfront_gmp_OutputStatus{};
    f(&s, &T, 1, GENERIC_MATERIALPROPERTY_NONE_POLICY);
    TFEL_TESTS_CHECK_EQUAL(s.status, -1);
    TFEL_TESTS_CHECK_EQUAL(s.bounds_status, -1);
  }  // end of checkValues

  //! \brief path to the library
  const std::string library;
};  // end of struct NumericTypeTest

TFEL_TESTS_GENERATE_PROXY(NumericTypeTest, "NumericTypeTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("NumericTypeTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
