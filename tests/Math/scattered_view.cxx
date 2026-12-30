/*!
 * \file   scattered_view.cxx
 * \brief
 * \author th202608
 * \date 24/10/2025
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif /* NDEBUG */

#include <span>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cassert>
#include <sstream>
#include <iostream>
#include <type_traits>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/Array/ScatteredView.hxx"
#include "TFEL/Math/Array/ScatteredViewsArray.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/stensor.hxx"
#include "TFEL/Math/Stensor/StensorConceptIO.hxx"
#include "TFEL/Math/tvector.hxx"
#include "TFEL/Math/Vector/tvectorIO.hxx"
#include "TFEL/Math/tmatrix.hxx"
#include "TFEL/Math/Matrix/tmatrixIO.hxx"

struct StensorScatteredViewTest final : public tfel::tests::TestCase {
  StensorScatteredViewTest()
      : tfel::tests::TestCase("TFEL/Math", "StensorScatteredViewTest") {
  }  // end of StensorScatteredViewTest
  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test2b();
    this->test3();
    this->test4();
    this->test5();
    this->test6();
    this->test7();
    this->test8();
    this->test9();
    this->test10();
    this->test11();
    this->test12();
    this->test13();
    this->test14();
    return this->result;
  }  // end of execute
 private:
  //! \brief criterion value
  static constexpr auto eps = 1e-14;
  void test1() {
    using namespace tfel::math;
    int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    std::array ptrs{&values[0], &values[2], &values[4], &values[6]};
    std::array<const int*, 4> ptrs2{&values[1], &values[3], &values[5],
                                    &values[7]};
    auto s1 = map_scattered<stensor<2u, int>>(ptrs);
    const auto s2 = map_scattered<const stensor<2u, int>>(ptrs2);
    TFEL_TESTS_ASSERT(s1[0] == 1);
    TFEL_TESTS_ASSERT(s1[1] == 2);
    TFEL_TESTS_ASSERT(s1[2] == 3);
    TFEL_TESTS_ASSERT(s1[3] == 4);
    TFEL_TESTS_ASSERT(s1(0) == 1);
    TFEL_TESTS_ASSERT(s1(1) == 2);
    TFEL_TESTS_ASSERT(s1(2) == 3);
    TFEL_TESTS_ASSERT(s1(3) == 4);
    TFEL_TESTS_ASSERT(s2[0] == 10);
    TFEL_TESTS_ASSERT(s2[1] == 20);
    TFEL_TESTS_ASSERT(s2[2] == 30);
    TFEL_TESTS_ASSERT(s2[3] == 40);
    TFEL_TESTS_ASSERT(s2(0) == 10);
    TFEL_TESTS_ASSERT(s2(1) == 20);
    TFEL_TESTS_ASSERT(s2(2) == 30);
    TFEL_TESTS_ASSERT(s2(3) == 40);
  }
  void test2() {
    using namespace tfel::math;
    constexpr auto s = []() constexpr->stensor<2, int> {
      int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
      std::array ptrs{&values[0], &values[2], &values[4], &values[6]};
      std::array ptrs2{&values[1], &values[3], &values[5], &values[7]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      auto s2 = map_scattered<stensor<2u, int>>(ptrs2);
      static_assert(StensorConcept<decltype(s1)>);
      static_assert(StensorConcept<decltype(s2)>);
      static_assert(s1.size(0) == 4);
      static_assert(s2.size(0) == 4);
      return 2 * s1 + s2;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(s[0] == 12);
    TFEL_TESTS_STATIC_ASSERT(s[1] == 24);
    TFEL_TESTS_STATIC_ASSERT(s[2] == 36);
    TFEL_TESTS_STATIC_ASSERT(s[3] == 48);
  }
  void test2b() {
    using namespace tfel::math;
    constexpr auto s = []() constexpr->stensor<2, int> {
      const int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
      std::array ptrs{&values[0], &values[2], &values[4], &values[6]};
      std::array ptrs2{&values[1], &values[3], &values[5], &values[7]};
      auto s1 = map_scattered<const stensor<2u, int>>(ptrs);
      auto s2 = map_scattered<const stensor<2u, int>>(ptrs2);
      static_assert(StensorConcept<decltype(s1)>);
      static_assert(StensorConcept<decltype(s2)>);
      static_assert(s1.size(0) == 4);
      static_assert(s2.size(0) == 4);
      return 2 * s1 + s2;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(s[0] == 12);
    TFEL_TESTS_STATIC_ASSERT(s[1] == 24);
    TFEL_TESTS_STATIC_ASSERT(s[2] == 36);
    TFEL_TESTS_STATIC_ASSERT(s[3] == 48);
  }
  void test3() {
    using namespace tfel::math;
    constexpr auto s = []() constexpr->std::array<int, 8> {
      std::array<int, 8> values = {1, 10, 2, 20, 3, 30, 4, 40};
      std::array ptrs{&values[0], &values[2], &values[4], &values[6]};
      std::array ptrs2{&values[1], &values[3], &values[5], &values[7]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      const auto s2 = map_scattered<stensor<2u, int>>(ptrs2);
      s1 = s2;
      return values;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(s[0] == 10);
    TFEL_TESTS_STATIC_ASSERT(s[1] == 10);
    TFEL_TESTS_STATIC_ASSERT(s[2] == 20);
    TFEL_TESTS_STATIC_ASSERT(s[3] == 20);
    TFEL_TESTS_STATIC_ASSERT(s[4] == 30);
    TFEL_TESTS_STATIC_ASSERT(s[5] == 30);
    TFEL_TESTS_STATIC_ASSERT(s[6] == 40);
    TFEL_TESTS_STATIC_ASSERT(s[7] == 40);
  }
  void test4() {
    using namespace tfel::math;
    constexpr auto s = []() constexpr->std::array<int, 4> {
      std::array<int, 4> values = {0, 1, 2, 3};
      std::array ptrs{&values[0], &values[1], &values[2], &values[3]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      s1 = stensor<2, int>::Id();
      return values;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(s[0] == 1);
    TFEL_TESTS_STATIC_ASSERT(s[1] == 1);
    TFEL_TESTS_STATIC_ASSERT(s[2] == 1);
    TFEL_TESTS_STATIC_ASSERT(s[3] == 0);
  }
  void test5() {
    using namespace tfel::math;
    constexpr auto s = []() constexpr->std::array<int, 4> {
      std::array<int, 4> values = {0, 1, 2, 3};
      std::array ptrs{&values[0], &values[1], &values[2], &values[3]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      s1 += stensor<2, int>::Id();
      return values;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(s[0] == 1);
    TFEL_TESTS_STATIC_ASSERT(s[1] == 2);
    TFEL_TESTS_STATIC_ASSERT(s[2] == 3);
    TFEL_TESTS_STATIC_ASSERT(s[3] == 3);
  }
  void test6() {
    using namespace tfel::math;
    constexpr auto s = []() constexpr->std::array<int, 4> {
      std::array<int, 4> values = {0, 1, 2, 3};
      std::array ptrs{&values[0], &values[1], &values[2], &values[3]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      s1 -= stensor<2, int>::Id();
      return values;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(s[0] == -1);
    TFEL_TESTS_STATIC_ASSERT(s[1] == 0);
    TFEL_TESTS_STATIC_ASSERT(s[2] == 1);
    TFEL_TESTS_STATIC_ASSERT(s[3] == 3);
  }
  void test7() {
    using namespace tfel::math;
    constexpr auto s = []() constexpr->std::array<int, 4> {
      std::array<int, 4> values = {0, 1, 2, 3};
      std::array ptrs{&values[0], &values[1], &values[2], &values[3]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      s1 *= 2;
      return values;
    }
    ();
    constexpr auto s2 = []() constexpr->std::array<int, 4> {
      std::array<int, 4> values = {0, 1, 2, 3};
      std::array ptrs{&values[0], &values[1], &values[2], &values[3]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      s1 /= 2;
      return values;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(s[0] == 0);
    TFEL_TESTS_STATIC_ASSERT(s[1] == 2);
    TFEL_TESTS_STATIC_ASSERT(s[2] == 4);
    TFEL_TESTS_STATIC_ASSERT(s[3] == 6);
    TFEL_TESTS_STATIC_ASSERT(s2[0] == 0);
    TFEL_TESTS_STATIC_ASSERT(s2[1] == 0);
    TFEL_TESTS_STATIC_ASSERT(s2[2] == 1);
    TFEL_TESTS_STATIC_ASSERT(s2[3] == 1);
  }
  void test8() {
    auto os = std::ostringstream{};
    using namespace tfel::math;
    std::array<int, 4> values = {0, 1, 2, 3};
    std::array ptrs{&values[0], &values[1], &values[2], &values[3]};
    auto s1 = map_scattered<stensor<2u, int>>(ptrs);
    os << s1;
    TFEL_TESTS_CHECK_EQUAL(os.str(), "[ 0 1 2 3 ]");
  }
  void test9() {
    auto os = std::ostringstream{};
    using namespace tfel::math;
    std::array<int, 3> values = {1, 2, 3};
    std::array ptrs{&values[0], &values[1], &values[2]};
    auto s1 = map_scattered<tvector<3u, int>>(ptrs);
    os << s1;
    TFEL_TESTS_CHECK_EQUAL(os.str(), "( 1 2 3 )");
  }
  void test10() {
    auto os = std::ostringstream{};
    using namespace tfel::math;
    std::array<int, 4> values = {0, 1, 2, 3};
    std::array ptrs{&values[0], &values[1], &values[2], &values[3]};
    auto s1 = map_scattered<tmatrix<2u, 2u, int>>(ptrs);
    os << s1;
    TFEL_TESTS_CHECK_EQUAL(os.str(), "[[0,1][2,3]]");
  }
  // arrays of scattered views
  void test11() {
    using namespace tfel::math;
    using stress = qt<unit::Stress, double>;
    // one memory area per component, each holding the values of 3 objects
    double c0[3] = {1, 2, 3};
    double c1[3] = {10, 20, 30};
    double c2[3] = {100, 200, 300};
    double c3[3] = {1000, 2000, 3000};
    const std::array<double*, 4> ptrs{c0, c1, c2, c3};
    const std::array<const double*, 4> cptrs{c0, c1, c2, c3};
    auto a = map_array_scattered<tvector<3u, stensor<2u, double>>>(ptrs);
    const auto ca =
        map_array_scattered<const tvector<3u, stensor<2u, double>>>(cptrs);
    const auto ca2 =
        map_array_scattered<const tvector<3u, stensor<2u, double>>>(ptrs);
    TFEL_TESTS_STATIC_ASSERT((std::is_same_v<decltype(ca), decltype(ca2)>));
    for (unsigned short i = 0; i != 3; ++i) {
      for (unsigned short c = 0; c != 4; ++c) {
        TFEL_TESTS_ASSERT(&(a[i][c]) == ptrs[c] + i);
        TFEL_TESTS_ASSERT(&(ca(i)[c]) == ptrs[c] + i);
        TFEL_TESTS_ASSERT(&(ca2[i][c]) == ptrs[c] + i);
      }
    }
    a[0] = 2 * ca[1];
    TFEL_TESTS_ASSERT(std::abs(c0[0] - 4) < eps);
    TFEL_TESTS_ASSERT(std::abs(c3[0] - 4000) < eps);
    a /= 2;
    TFEL_TESTS_ASSERT(std::abs(c0[0] - 2) < eps);
    TFEL_TESTS_ASSERT(std::abs(c2[2] - 150) < eps);
    // quantities are mapped on values of their base type
    auto q = map_array_scattered<tvector<3u, stensor<2u, stress>>>(ptrs);
    q[2][3] = stress(5);
    TFEL_TESTS_ASSERT(std::abs(c3[2] - 5) < eps);
    // scalars have a single component
    auto s = map_array_scattered<tvector<3u, double>>(std::array{&c1[0]});
    s[1] = 7;
    TFEL_TESTS_ASSERT(std::abs(c1[1] - 7) < eps);
  }
  // views created from spans of pointers
  void test12() {
    using namespace tfel::math;
    int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    std::array ptrs{&values[0], &values[2], &values[4], &values[6]};
    const std::array<const int*, 4> ptrs2{&values[1], &values[3], &values[5],
                                          &values[7]};
    auto s1 = map_scattered<stensor<2u, int>>(std::span<int*, 4>{ptrs});
    const auto s2 = map_scattered<const stensor<2u, int>>(
        std::span<const int* const, 4>{ptrs2});
    s1 += s2;
    TFEL_TESTS_ASSERT(values[0] == 11);
    TFEL_TESTS_ASSERT(values[2] == 22);
    TFEL_TESTS_ASSERT(values[4] == 33);
    TFEL_TESTS_ASSERT(values[6] == 44);
  }
  // methods common to all arrays
  void test13() {
    using namespace tfel::math;
    constexpr auto values = []() constexpr->std::array<int, 8> {
      std::array<int, 8> v = {1, 10, 2, 20, 3, 30, 4, 40};
      std::array ptrs{&v[0], &v[2], &v[4], &v[6]};
      std::array ptrs2{&v[1], &v[3], &v[5], &v[7]};
      auto s1 = map_scattered<stensor<2u, int>>(ptrs);
      auto s2 = map_scattered<stensor<2u, int>>(ptrs2);
      s1 = {5, 6, 7, 8};
      s2.clamp(15, 35);
      s1 += s2;
      s2.fill(3);
      return v;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(values[0] == 20);
    TFEL_TESTS_STATIC_ASSERT(values[2] == 26);
    TFEL_TESTS_STATIC_ASSERT(values[4] == 37);
    TFEL_TESTS_STATIC_ASSERT(values[6] == 43);
    TFEL_TESTS_STATIC_ASSERT(values[1] == 3);
    TFEL_TESTS_STATIC_ASSERT(values[3] == 3);
    TFEL_TESTS_STATIC_ASSERT(values[5] == 3);
    TFEL_TESTS_STATIC_ASSERT(values[7] == 3);
    // division by a scalar, including for nested objects
    using NestedObject = tvector<2u, tvector<2u, tvector<2u, double>>>;
    tvector<2u, tvector<2u, double>> values2[2];
    values2[0][0][1] = 2;
    values2[1][1][0] = 4;
    std::array ptrs{&values2[0], &values2[1]};
    auto s1 = map_scattered<NestedObject>(ptrs);
    s1 /= 2;
    TFEL_TESTS_ASSERT(std::abs(values2[0][0][1] - 1) < eps);
    TFEL_TESTS_ASSERT(std::abs(values2[1][1][0] - 2) < eps);
    double values3[4] = {2, 4, 6, 8};
    std::array ptrs2{&values3[0], &values3[1], &values3[2], &values3[3]};
    auto s2 = map_scattered<stensor<2u, double>>(ptrs2);
    s2 /= 2;
    for (int i = 0; i != 4; ++i) {
      TFEL_TESTS_ASSERT(std::abs(values3[i] - (i + 1)) < eps);
    }
  }
  // read-only views are returned if the components are read-only
  void test14() {
    using namespace tfel::math;
    using Stensor = stensor<2u, double>;
    using Array = tvector<2u, Stensor>;
    const double values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    std::array ptrs{&values[0], &values[2], &values[4], &values[6]};
    const auto s = map_scattered<Stensor>(ptrs);
    const auto s2 = map_scattered<Stensor>(std::span<const double*, 4>{ptrs});
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<decltype(s), const ScatteredView<const Stensor>>));
    TFEL_TESTS_STATIC_ASSERT((std::is_same_v<decltype(s), decltype(s2)>));
    TFEL_TESTS_ASSERT(&(s[2]) == values + 4);
    TFEL_TESTS_ASSERT(&(s2[2]) == values + 4);
    const auto a = map_array_scattered<Array>(ptrs);
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<decltype(a), decltype(map_array_scattered<const Array>(
                                         ptrs)) const>));
    TFEL_TESTS_ASSERT(&(a[1][2]) == values + 5);
  }
};

TFEL_TESTS_GENERATE_PROXY(StensorScatteredViewTest, "StensorScatteredViewTest");

int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("ScatteredView.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
