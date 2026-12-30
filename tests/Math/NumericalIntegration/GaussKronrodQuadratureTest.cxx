/*!
 * \file   tests/Math/NumericalIntegration/GaussKronrodQuadratureTest.cxx
 * \brief
 * \author Thomas Helfer
 * \date 08/10/2025
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <cstdlib>
#include <iostream>
#include "WitnessNumericType.hxx"
#include "TFEL/Config/TFELTypes.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/General/DerivativeType.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/tvector.hxx"
#include "TFEL/Math/NumericalIntegration/GaussKronrodQuadrature.hxx"

struct GaussKronrodQuadratureTest final : public tfel::tests::TestCase {
  GaussKronrodQuadratureTest()
      : tfel::tests::TestCase("TFEL/Math/NumericalIntegration",
                              "GaussKronrodQuadrature") {}
  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test3();
    this->test4();
    this->test5();
    this->test6();
    this->test7();
    return this->result;
  }

 private:
  void test1() {
    constexpr auto a = double{};
    constexpr auto b = std::numbers::pi_v<double> / 4;
    const auto or1 = tfel::math::gauss_kronrod_integrate(
        [](const double x) noexcept { return std::sin(x); }, a, b);
    TFEL_TESTS_ASSERT(or1.has_value());
    TFEL_TESTS_ASSERT(std::abs(std::get<0>(*or1) + std::cos(b) - 1) < 1e-14);
    TFEL_TESTS_ASSERT(std::abs(std::get<1>(*or1)) < 1e-14);
    // no refinement is needed
    const auto oi = tfel::math::gauss_kronrod_integrate(
        [](const double x) noexcept { return std::sin(x); }, a, b,
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 0});
    TFEL_TESTS_ASSERT(oi.has_value());
  }  // end of test1
  void test2() {
    constexpr auto a = double{};
    constexpr auto b = double{10};
    const auto oi = tfel::math::gauss_kronrod_integrate(
        [](const double x) noexcept { return std::exp(-x * x); }, a, b,
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_ASSERT(oi.has_value());
    // comparison with octave's result
    if (oi.has_value()) {
      TFEL_TESTS_ASSERT(std::abs(*oi - 0.8862269254528) < 1e-11);
    }
  }  // end of test2
  void test3() {
    const auto local_abs = [](const double e) { return e > 0 ? e : -e; };
    // left unbounded integral
    constexpr auto f1 = [](const double t) { return 1 / (1 + t * t); };
#ifdef _MSC_VER
    const auto or2 = tfel::math::gauss_kronrod_integrate(
        f1, -std::numeric_limits<double>::max(), double{},
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_ASSERT(or2.has_value());
    TFEL_TESTS_ASSERT(local_abs(*or2 - std::numbers::pi_v<double> / 2) < 1e-12);
    // right unbounded integral
    const auto or3 = tfel::math::gauss_kronrod_integrate(
        f1, double{}, std::numeric_limits<double>::max(),
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_ASSERT(or3.has_value());
    TFEL_TESTS_ASSERT(local_abs(*or3 - std::numbers::pi_v<double> / 2) < 1e-12);
    // unbounded integral
    const auto or4 = tfel::math::gauss_kronrod_integrate(
        f1, -std::numeric_limits<double>::max(),
        std::numeric_limits<double>::max(),
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_ASSERT(or4.has_value());
    TFEL_TESTS_ASSERT(local_abs(*or4 - std::numbers::pi_v<double>) < 1e-12);
#else
    constexpr auto or2 = tfel::math::gauss_kronrod_integrate(
        f1, -std::numeric_limits<double>::max(), double{},
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_STATIC_ASSERT(or2.has_value());
    TFEL_TESTS_STATIC_ASSERT(local_abs(*or2 - std::numbers::pi_v<double> / 2) <
                             1e-12);
    // right unbounded integral
    constexpr auto or3 = tfel::math::gauss_kronrod_integrate(
        f1, double{}, std::numeric_limits<double>::max(),
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_STATIC_ASSERT(or3.has_value());
    TFEL_TESTS_STATIC_ASSERT(local_abs(*or3 - std::numbers::pi_v<double> / 2) <
                             1e-12);
    // unbounded integral
    constexpr auto or4 = tfel::math::gauss_kronrod_integrate(
        f1, -std::numeric_limits<double>::max(),
        std::numeric_limits<double>::max(),
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_STATIC_ASSERT(or4.has_value());
    TFEL_TESTS_STATIC_ASSERT(local_abs(*or4 - std::numbers::pi_v<double>) <
                             1e-12);
#endif
    // left unbounded integral without refinement
    const auto or5 = tfel::math::gauss_kronrod_integrate(
        f1, -std::numeric_limits<double>::max(), double{});
    TFEL_TESTS_ASSERT(or5.has_value());
    if (or5.has_value()) {
      const auto [i, e] = *or5;
      TFEL_TESTS_ASSERT(local_abs(i - std::numbers::pi_v<double> / 2) < e);
    }
  }  // end of test3
  void test4() {
    constexpr auto a = double{};
    constexpr auto b = std::numbers::pi_v<double> / 4;
    const auto or1 = tfel::math::gauss_kronrod_integrate(
        [](const double x) noexcept -> tfel::math::tvector<2u> {
          return {std::sin(x), std::cos(x)};
        },
        a, b);
    TFEL_TESTS_ASSERT(or1.has_value());
    if (or1.has_value()) {
      const auto i = std::get<0>(*or1);
      TFEL_TESTS_ASSERT(std::abs(i[0] + std::cos(b) - 1) < 1e-14);
      TFEL_TESTS_ASSERT(std::abs(i[1] - std::sin(b)) < 1e-14);
      TFEL_TESTS_ASSERT(std::abs(std::get<1>(*or1)) < 1e-14);
    }
  }  // end of test4
  void test5() {
    constexpr auto a = double{};
    constexpr auto b = std::numbers::pi_v<double> / 4;
    const auto or1 = tfel::math::gauss_kronrod_integrate(
        [](const double x) noexcept -> tfel::math::tvector<2u, double> {
          return {std::sin(x), std::cos(x)};
        },
        a, b,
        {.absolute_tolerance = 1e-12, .maximum_number_of_refinements = 8});
    TFEL_TESTS_ASSERT(or1.has_value());
    if (or1.has_value()) {
      TFEL_TESTS_ASSERT(std::abs((*or1)[0] + std::cos(b) - 1) < 1e-14);
      TFEL_TESTS_ASSERT(std::abs((*or1)[1] - std::sin(b)) < 1e-14);
    }
  }  // end of test5
  void test6() {
    using time = tfel::config::ScalarTypes<double, true>::time;
    using strain = tfel::config::ScalarTypes<double, true>::strain;
    using strainrate = tfel::config::ScalarTypes<double, true>::strainrate;
    constexpr auto a = time{};
    constexpr auto b = time{3600};
    constexpr auto c = tfel::math::derivative_type<strainrate, time>{2.3e-5};
    const auto or1 = tfel::math::gauss_kronrod_integrate(
        [c](const time t) noexcept { return c * t; }, a, b);
    TFEL_TESTS_ASSERT(or1.has_value());
    if (or1.has_value()) {
      const auto v = c * b * b / 2;
      TFEL_TESTS_ASSERT(tfel::math::abs(std::get<0>(*or1) - v) < strain{1e-12});
    }
    // adaptative version: the tolerance has the unit of the integral
    const auto oi = tfel::math::gauss_kronrod_integrate(
        [c](const time t) noexcept { return c * t; }, a, b,
        {.absolute_tolerance = strain{1e-12},
         .maximum_number_of_refinements = 8});
    TFEL_TESTS_ASSERT(oi.has_value());
    if (oi.has_value()) {
      TFEL_TESTS_ASSERT(tfel::math::abs(*oi - c * b * b / 2) < strain{1e-12});
    }
  }  // end of test6
  //! \brief check that a class storing a `double` gives the results of `double`
  void test7() {
    using tfel::tests::Witness;
    const auto w = GaussKronrodQuadratureTest::computeIntegrals<Witness>();
    const auto d = GaussKronrodQuadratureTest::computeIntegrals<double>();
    for (std::size_t i = 0; i != d.size(); ++i) {
      TFEL_TESTS_ASSERT(std::abs(w[i].value - d[i]) < 1e-12 * std::abs(d[i]));
    }
  }  // end of test7
  /*!
   * \return the values of an integral on a bounded interval, without and with
   * refinements, on an unbounded interval, and using quantities
   */
  template <typename NumericType>
  static std::array<NumericType, 4> computeIntegrals() {
    using Types = tfel::config::ScalarTypes<NumericType, true>;
    using time = typename Types::time;
    using real = typename Types::real;
    const auto params =
        tfel::math::GaussKronrodQuadrature::NumericalParameters<NumericType>{
            .absolute_tolerance = NumericType(1e-12),
            .maximum_number_of_refinements = 8};
    const auto f = [](const NumericType x) { return 1 / (1 + x * x); };
    const auto a = NumericType(0);
    const auto b = NumericType(10);
    const auto i1 = tfel::math::gauss_kronrod_integrate(f, a, b);
    const auto i2 = tfel::math::gauss_kronrod_integrate(f, a, b, params);
    const auto i3 = tfel::math::gauss_kronrod_integrate(
        f, a, std::numeric_limits<NumericType>::max(), params);
    const auto i4 = tfel::math::gauss_kronrod_integrate(
        [](const time t) { return real(1) / (time(1) + t); }, time(a), time(b),
        {.absolute_tolerance = real(1e-12),
         .maximum_number_of_refinements = 8});
    return {std::get<0>(i1.value()), i2.value(), i3.value(),
            tfel::math::base_type_cast(i4.value())};
  }  // end of computeIntegrals
};

TFEL_TESTS_GENERATE_PROXY(GaussKronrodQuadratureTest,
                          "GaussKronrodQuadratureTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("gausskronrodquadrature.xml");
  const auto r = m.execute();
  return r.success() ? EXIT_SUCCESS : EXIT_FAILURE;
}
