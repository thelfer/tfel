/*!
 * \file   tests/Math/qt.cxx
 * \brief
 *
 * \author Helfer thomas
 * \date 06/06/2006
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cmath>
#include <cstdlib>
#include <cassert>
#include <iostream>
#include "TFEL/Math/qt.hxx"
#include "TFEL/PhysicalConstants.hxx"
#include "TFEL/Config/TFELTypes.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"

template <typename T>
static constexpr T my_abs(const T& v) noexcept {
  return v < T(0) ? -v : v;
}

struct qtTest final : public tfel::tests::TestCase {
  qtTest() : tfel::tests::TestCase("TFEL/Math", "qt") {}  // end of qtTest
  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test3();
    this->test4();
    this->test5();
    this->test6();
    this->test7();
    this->test8();
    this->test9();
    return this->result;
  }  // end of execute
 private:
  void test1() {
    using namespace tfel::math;
    constexpr qt<unit::Mass> m1(100.);
    constexpr qt<unit::Mass> m2(100.);
    constexpr qt<unit::Mass> m3 = m1 + 0.5 * m2;
    constexpr qt<unit::Acceleration, unsigned short> a(2);
    constexpr qt<unit::Force> f = m1 * a;
    const auto value = qt<unit::NoUnit>(3);
    TFEL_TESTS_STATIC_ASSERT((unit::areUnitsEqual<unit::Mass, unit::Mass>));
    TFEL_TESTS_STATIC_ASSERT(!isQuantity<double>());
    TFEL_TESTS_STATIC_ASSERT(isQuantity<qt<unit::Mass>>());
    TFEL_TESTS_STATIC_ASSERT(my_abs(m3.getValue() - 150.) < 1.e-14);
    TFEL_TESTS_STATIC_ASSERT(my_abs(f.getValue() - 200.) < 1.e-14);
    TFEL_TESTS_ASSERT(
        (my_abs(std::cos(qt<unit::NoUnit>(12.)) - std::cos(12.)) < 1.e-14));
    TFEL_TESTS_ASSERT((my_abs(pow(value, 3.) - 27) < 1.e-14));
    // units of the elementary charge and of the Faraday constant
    using PhysicalConstants = tfel::PhysicalConstants<double, true>;
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_convertible_v<decltype(PhysicalConstants::e /
                                        qt<unit::Time>(1.)),
                               qt<unit::Ampere>>));
    TFEL_TESTS_STATIC_ASSERT((
        std::is_convertible_v<decltype(PhysicalConstants::F *
                                       qt<unit::Mole>(1.) / qt<unit::Time>(1.)),
                              qt<unit::Ampere>>));
    // the names which do not mention a compatibility mode give the values of
    // the mode of the current version
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<PhysicalConstants,
                        tfel::v6_0_0::PhysicalConstants<double, true>>));
    TFEL_TESTS_STATIC_ASSERT(tfel::constants::R<double> ==
                             tfel::constants::v6_0_0::R<double>);
  }  // end of test1
  void test2() {
    using namespace tfel::math;
    using RootSquareMass = UnaryResultType<qt<unit::Mass>, Power<1, 2>>::type;
    constexpr RootSquareMass v1(1.5);
    constexpr qt<unit::Mass> v2 = v1 * v1;
    TFEL_TESTS_STATIC_ASSERT(my_abs(v2.getValue() - 2.25) < 1.e-14);
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<decltype(square_root(v2)), RootSquareMass>));
    TFEL_TESTS_ASSERT(my_abs(square_root(v2).getValue() - 1.5) < 1.e-14);
  }  // end of test2
  void test3() {
    using namespace tfel::math;
    constexpr qt<unit::Mass, int> a(-12);
    constexpr qt<unit::Mass, int> b(14);
    TFEL_TESTS_STATIC_ASSERT(a <= b);
    TFEL_TESTS_STATIC_ASSERT(a < b);
    TFEL_TESTS_STATIC_ASSERT(b > a);
    TFEL_TESTS_STATIC_ASSERT(b >= a);
    TFEL_TESTS_STATIC_ASSERT(b != a);
    TFEL_TESTS_STATIC_ASSERT(!(b == a));
    TFEL_TESTS_STATIC_ASSERT(abs(a).getValue() == 12);
  }  // end of test3
  void test4() {
    using namespace tfel::math;
    using time = qt<unit::Time, double>;
    auto time_value = double(1);
    auto getTime = [&time_value]() -> double& { return time_value; };
    auto t = time(getTime());
    TFEL_TESTS_ASSERT(my_abs(t.getValue() - 1) < 1.e-14);
  }
  //! Test if implicit conversion works as expected
  void test5() {
    using namespace tfel::math;
    auto d = [](const qt<unit::NoUnit, double>& v) constexpr {
      return 2 * v.getValue();
    };
    TFEL_TESTS_STATIC_ASSERT(my_abs(d(12) - 24) < 1.e-14);
  }
  // tests related to class template argument deduction
  void test6() {
    using namespace tfel::math;
    using time = qt<unit::Time>;
    constexpr qt t = time{1.2};
    TFEL_TESTS_STATIC_ASSERT((std::is_same_v<decltype(t), const time>));
    TFEL_TESTS_STATIC_ASSERT(my_abs(t.getValue() - 1.2) < 1e-15);
  }
  void test7() {
    using namespace tfel::math;
    auto check_assignement = [this]<typename Unit1, typename Unit2, bool b>() {
      constexpr auto can_assign =
          requires(qt<Unit1> & lhs, const qt<Unit2>& rhs) {
        lhs = rhs;
      };
      TFEL_TESTS_STATIC_ASSERT(can_assign == b);
      constexpr auto can_assign1 =
          requires(qt<Unit1> & lhs, const qt<Unit2>& rhs) {
        lhs += rhs;
      };
      TFEL_TESTS_STATIC_ASSERT(can_assign1 == b);
      constexpr auto can_assign2 =
          requires(qt<Unit1> & lhs, const qt<Unit2>& rhs) {
        lhs -= rhs;
      };
      TFEL_TESTS_STATIC_ASSERT(can_assign2 == b);
    };
    check_assignement.operator()<unit::NoUnit, unit::NoUnit, true>();
    check_assignement.operator()<unit::NoUnit, unit::Time, false>();
    check_assignement.operator()<unit::Time, unit::NoUnit, false>();
  }  // end of test7
  void test8() {
    using namespace tfel::math;
    auto check_assignement =
        [this]<typename Unit1, typename ValueType, bool b>() {
          constexpr auto can_assign =
              requires(qt<Unit1, ValueType> & lhs, const ValueType& rhs) {
            lhs = rhs;
          };
          TFEL_TESTS_STATIC_ASSERT(can_assign == b);
          constexpr auto can_assign1 =
              requires(ValueType & lhs, const qt<Unit1, ValueType>& rhs) {
            lhs = rhs;
          };
          TFEL_TESTS_STATIC_ASSERT(can_assign1 == b);
          constexpr auto can_assign2 =
              requires(qt<Unit1, ValueType> & lhs, const ValueType& rhs) {
            lhs += rhs;
          };
          TFEL_TESTS_STATIC_ASSERT(can_assign2 == b);
          constexpr auto can_assign3 =
              requires(ValueType & lhs, const qt<Unit1, ValueType>& rhs) {
            lhs += static_cast<const ValueType&>(rhs);
          };
          TFEL_TESTS_STATIC_ASSERT(can_assign3 == b);
          constexpr auto can_assign4 =
              requires(qt<Unit1, ValueType> & lhs, const ValueType& rhs) {
            lhs -= rhs;
          };
          TFEL_TESTS_STATIC_ASSERT(can_assign4 == b);
          constexpr auto can_assign5 =
              requires(ValueType & lhs, const qt<Unit1, ValueType>& rhs) {
            lhs -= static_cast<const ValueType&>(rhs);
          };
          TFEL_TESTS_STATIC_ASSERT(can_assign5 == b);
        };
    check_assignement.operator()<unit::NoUnit, double, true>();
    check_assignement.operator()<unit::Time, float, false>();
  }  // end of test8
  void test9() {
    using namespace tfel::math;
    TFEL_TESTS_STATIC_ASSERT(StandardArithmeticTypeConcept<double>);
    TFEL_TESTS_STATIC_ASSERT((QuantityConcept<qt<unit::NoUnit, double>>));
    TFEL_TESTS_STATIC_ASSERT(
        (std::same_as<result_type<qt<unit::NoUnit, double>, double, OpPlus>,
                      qt<unit::NoUnit, double>>));
    TFEL_TESTS_STATIC_ASSERT(
        (std::same_as<result_type<qt<unit::NoUnit, float>, double, OpMinus>,
                      qt<unit::NoUnit, double>>));
  }
};

TFEL_TESTS_GENERATE_PROXY(qtTest, "qtTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("qt.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
