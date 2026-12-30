/*!
 * \file   strided_view.cxx
 * \brief
 * \author Tristan Chenaille
 * \date 15/01/2026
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

#include <cmath>
#include <limits>
#include <cstdlib>
#include <cassert>
#include <sstream>
#include <iostream>
#include <type_traits>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/Array/StridedView.hxx"
#include "TFEL/Math/Array/StridedViewsArray.hxx"
#include "TFEL/Math/Array/ViewsArrayIO.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/stensor.hxx"
#include "TFEL/Math/Stensor/StensorConceptIO.hxx"
#include "TFEL/Math/fsarray.hxx"
#include "TFEL/Math/runtime_array.hxx"
#include "TFEL/Math/vector.hxx"
#include "TFEL/Math/tvector.hxx"
#include "TFEL/Math/Vector/tvectorIO.hxx"
#include "TFEL/Math/tmatrix.hxx"
#include "TFEL/Math/Matrix/tmatrixIO.hxx"

//! \brief concept satisfied by objects which can be assigned to an empty list
template <typename T>
concept AssignableToEmptyList = requires(T& v) {
  v = {};
};

struct StensorStridedViewTest final : public tfel::tests::TestCase {
  StensorStridedViewTest()
      : tfel::tests::TestCase("TFEL/Math", "StensorStridedViewTest") {
  }  // end of StensorStridedViewTest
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
    this->test15();
    this->test16();
    this->test17();
    this->test18();
    this->test19();
    return this->result;
  }  // end of execute
 private:
  //! \brief criterion value
  static constexpr auto eps = 1e-14;
  void test1() {
    using namespace tfel::math;
    // SoA layout: [s0_c0, s1_c0, s0_c1, s1_c1, s0_c2, s1_c2, s0_c3, s1_c3]
    int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    auto s1 = map_strided<stensor<2u, int>>(&values[0], 2);
    const auto s2 = map_strided<const stensor<2u, int>>(&values[1], 2);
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
      // SoA layout: [s0_c0, s1_c0, s0_c1, s1_c1, s0_c2, s1_c2, s0_c3, s1_c3]
      int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
      auto s1 = map_strided<stensor<2u, int>>(&values[0], 2);
      auto s2 = map_strided<stensor<2u, int>>(&values[1], 2);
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
      // SoA layout: [s0_c0, s1_c0, s0_c1, s1_c1, s0_c2, s1_c2, s0_c3, s1_c3]
      const int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
      auto s1 = map_strided<const stensor<2u, int>>(&values[0], 2);
      auto s2 = map_strided<const stensor<2u, int>>(&values[1], 2);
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
      // SoA layout: [s0_c0, s1_c0, s0_c1, s1_c1, s0_c2, s1_c2, s0_c3, s1_c3]
      std::array<int, 8> values = {1, 10, 2, 20, 3, 30, 4, 40};
      auto s1 = map_strided<stensor<2u, int>>(&values[0], 2);
      const auto s2 = map_strided<stensor<2u, int>>(&values[1], 2);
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
      auto s1 = map_strided<stensor<2u, int>>(&values[0], 1);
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
      auto s1 = map_strided<stensor<2u, int>>(&values[0], 1);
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
      auto s1 = map_strided<stensor<2u, int>>(&values[0], 1);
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
      auto s1 = map_strided<stensor<2u, int>>(&values[0], 1);
      s1 *= 2;
      return values;
    }
    ();
    constexpr auto s2 = []() constexpr->std::array<int, 4> {
      std::array<int, 4> values = {0, 1, 2, 3};
      auto s1 = map_strided<stensor<2u, int>>(&values[0], 1);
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
    auto s1 = map_strided<stensor<2u, int>>(&values[0], 1);
    os << s1;
    TFEL_TESTS_CHECK_EQUAL(os.str(), "[ 0 1 2 3 ]");
  }
  void test9() {
    auto os = std::ostringstream{};
    using namespace tfel::math;
    std::array<int, 3> values = {1, 2, 3};
    auto s1 = map_strided<tvector<3u, int>>(&values[0], 1);
    os << s1;
    TFEL_TESTS_CHECK_EQUAL(os.str(), "( 1 2 3 )");
  }
  void test10() {
    auto os = std::ostringstream{};
    using namespace tfel::math;
    std::array<int, 4> values = {0, 1, 2, 3};
    auto s1 = map_strided<tmatrix<2u, 2u, int>>(&values[0], 1);
    os << s1;
    TFEL_TESTS_CHECK_EQUAL(os.str(), "[[0,1][2,3]]");
  }
  void test11() {
    // Test StridedViewsArray
    using namespace tfel::math;
    // SoA layout for 3 stensor<2>: 3 objects with 4 components each
    // Memory: [c0_s0, c0_s1, c0_s2, c1_s0, c1_s1, c1_s2, ...]
    std::array<int, 12> values = {1,   2,   3,   10,   20,   30,
                                  100, 200, 300, 1000, 2000, 3000};
    auto arr = StridedViewsFixedSizeVector<stensor<2u, int>, unsigned short, 3>(
        {&values[0], 3});
    // Check object 0: components at indices 0, 3, 6, 9
    TFEL_TESTS_ASSERT(arr[0][0] == 1);
    TFEL_TESTS_ASSERT(arr[0][1] == 10);
    TFEL_TESTS_ASSERT(arr[0][2] == 100);
    TFEL_TESTS_ASSERT(arr[0][3] == 1000);
    // Check object 1: components at indices 1, 4, 7, 10
    TFEL_TESTS_ASSERT(arr[1][0] == 2);
    TFEL_TESTS_ASSERT(arr[1][1] == 20);
    TFEL_TESTS_ASSERT(arr[1][2] == 200);
    TFEL_TESTS_ASSERT(arr[1][3] == 2000);
    // Check object 2: components at indices 2, 5, 8, 11
    TFEL_TESTS_ASSERT(arr[2][0] == 3);
    TFEL_TESTS_ASSERT(arr[2][1] == 30);
    TFEL_TESTS_ASSERT(arr[2][2] == 300);
    TFEL_TESTS_ASSERT(arr[2][3] == 3000);
    // Test modification through view
    arr[1] = stensor<2, int>::Id();
    TFEL_TESTS_ASSERT(values[1] == 1);   // c0_s1
    TFEL_TESTS_ASSERT(values[4] == 1);   // c1_s1
    TFEL_TESTS_ASSERT(values[7] == 1);   // c2_s1
    TFEL_TESTS_ASSERT(values[10] == 0);  // c3_s1
    // Test a view of constant data
    const auto& cvalues = values;
    const auto carr = map_array_strided<const tvector<3u, stensor<2u, int>>>(
        cvalues.data(), 3);
    TFEL_TESTS_ASSERT(carr[1][0] == 1);
    TFEL_TESTS_ASSERT(carr[2][1] == 30);
    // map the last two objects only
    const auto part = map_array_strided<const tvector<2u, stensor<2u, int>>>(
        cvalues.data() + 1, 3);
    for (unsigned short i = 0; i != 2; ++i) {
      for (unsigned short c = 0; c != 4; ++c) {
        TFEL_TESTS_ASSERT(&(part[i][c]) == &(carr[i + 1][c]));
      }
    }
  }
  void test12() {
    // Test StridedViewsArray with quantities, which are mapped on
    // values of their base type
    using namespace tfel::math;
    using stress = qt<unit::Stress, double>;
    // SoA layout for 2 stensor<2>: [c0_s0, c0_s1, c1_s0, c1_s1, ...]
    std::array<double, 8> values = {1, 2, 10, 20, 100, 200, 1000, 2000};
    auto arr =
        map_array_strided<tvector<2u, stensor<2u, stress>>>(values.data(), 2);
    TFEL_TESTS_ASSERT(std::abs(arr[1][2].getValue() - 200) < eps);
    arr[0] = 2 * arr[1];
    TFEL_TESTS_ASSERT(std::abs(values[0] - 4) < eps);
    TFEL_TESTS_ASSERT(std::abs(values[2] - 40) < eps);
    TFEL_TESTS_ASSERT(std::abs(values[4] - 400) < eps);
    TFEL_TESTS_ASSERT(std::abs(values[6] - 4000) < eps);
    const auto& cvalues = values;
    const auto carr = map_array_strided<const tvector<2u, stensor<2u, stress>>>(
        cvalues.data(), 2);
    TFEL_TESTS_ASSERT(std::abs(carr[0][3].getValue() - 4000) < eps);
    // scalar quantities
    auto sarr = map_array_strided<tvector<8u, stress>>(values.data(), 8);
    sarr[1] = stress(3);
    TFEL_TESTS_ASSERT(std::abs(values[1] - 3) < eps);
    const auto csarr =
        map_array_strided<const tvector<8u, stress>>(cvalues.data(), 8);
    TFEL_TESTS_ASSERT(std::abs(csarr[7].getValue() - 2000) < eps);
  }
  void test13() {
    // Test StridedViewsArray with a memory indexing policy whose
    // stride is not one
    using namespace tfel::math;
    std::array<int, 5> values = {1, 2, 3, 4, 5};
    auto arr =
        StridedViewsArray<int,
                          FixedSizeVectorIndexingPolicy<unsigned short, 3, 2>>(
            {&values[0], 5});
    TFEL_TESTS_ASSERT(arr[1] == 3);
    TFEL_TESTS_ASSERT(arr(1) == 3);
    TFEL_TESTS_ASSERT(arr[2] == 5);
    TFEL_TESTS_ASSERT(arr(2) == 5);
  }
  void test14() {
    // the stride is not converted to the size type of the indexing policy
    using namespace tfel::math;
    constexpr auto stride = std::numeric_limits<std::size_t>::max();
    int value = 0;
    const auto s = map_strided<stensor<2u, int>>(&value, stride);
    const auto cs = map_strided<const stensor<2u, int>>(&value, stride);
    TFEL_TESTS_ASSERT(s.data().second == stride);
    TFEL_TESTS_ASSERT(cs.data().second == stride);
  }
  // arrays of arity 2 and assignment of an array of strided views
  void test15() {
    using namespace tfel::math;
    using MemoryIndexingPolicy =
        FixedSizeRowMajorMatrixIndexingPolicy<unsigned int, 2, 3>;
    std::array<int, 6> values = {1, 2, 3, 4, 5, 6};
    const auto a = ViewsArray<int, MemoryIndexingPolicy>(values.data());
    const auto b =
        StridedViewsArray<int, MemoryIndexingPolicy>({values.data(), 6});
    for (unsigned int i = 0; i != 2; ++i) {
      for (unsigned int j = 0; j != 3; ++j) {
        TFEL_TESTS_ASSERT(a(i, j) == values[3 * i + j]);
        TFEL_TESTS_ASSERT(b(i, j) == values[3 * i + j]);
      }
    }
    // views whose sizes are only known at run time
    const auto c =
        ViewsArray<tfel::math::vector<int>,
                   FixedSizeVectorIndexingPolicy<unsigned int, 2, 3>>(
            values.data());
    TFEL_TESTS_ASSERT(c(1, 3).size() == 3);
    TFEL_TESTS_ASSERT(c(1, 3)[2] == 6);
    TFEL_TESTS_ASSERT(c(1u, 3u)[2] == 6);
    auto os = std::ostringstream{};
    os << b;
    TFEL_TESTS_CHECK_EQUAL(os.str(), "[[ 1 2 3 ], [ 4 5 6 ] ]");
    auto a2 = ViewsArray<int, MemoryIndexingPolicy>(values.data());
    auto b2 = StridedViewsArray<int, MemoryIndexingPolicy>({values.data(), 6});
    a2(0u, 1u) = 7;
    b2(1u, 2u) = 8;
    TFEL_TESTS_ASSERT(values[1] == 7);
    TFEL_TESTS_ASSERT(values[5] == 8);
    const std::array<int, 8> values2 = {1, 10, 2, 20, 3, 30, 4, 40};
    const auto v = fsarray<2u, stensor<2u, int>>(
        map_array_strided<const tvector<2u, stensor<2u, int>>>(values2.data(),
                                                               2));
    for (unsigned short i = 0; i != 4; ++i) {
      TFEL_TESTS_ASSERT(v[0][i] == i + 1);
      TFEL_TESTS_ASSERT(v[1][i] == 10 * (i + 1));
    }
    auto v2 = runtime_array<stensor<2u, int>>(2);
    v2 = map_array_strided<const tvector<2u, stensor<2u, int>>>(values2.data(),
                                                                2);
    for (unsigned short i = 0; i != 4; ++i) {
      TFEL_TESTS_ASSERT(v2[0][i] == i + 1);
      TFEL_TESTS_ASSERT(v2[1][i] == 10 * (i + 1));
    }
  }
  // methods common to all arrays
  void test16() {
    using namespace tfel::math;
    constexpr auto values = []() constexpr->std::array<int, 8> {
      std::array<int, 8> v = {1, 10, 2, 20, 3, 30, 4, 40};
      auto s1 = map_strided<stensor<2u, int>>(&v[0], 2);
      auto s2 = map_strided<stensor<2u, int>>(&v[1], 2);
      s1 = {5, 6, 7, 8};
      s2.clamp(15, 35);
      return v;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(values[0] == 5);
    TFEL_TESTS_STATIC_ASSERT(values[1] == 15);
    TFEL_TESTS_STATIC_ASSERT(values[2] == 6);
    TFEL_TESTS_STATIC_ASSERT(values[3] == 20);
    TFEL_TESTS_STATIC_ASSERT(values[4] == 7);
    TFEL_TESTS_STATIC_ASSERT(values[5] == 30);
    TFEL_TESTS_STATIC_ASSERT(values[6] == 8);
    TFEL_TESTS_STATIC_ASSERT(values[7] == 35);
    TFEL_TESTS_STATIC_ASSERT(
        (!AssignableToEmptyList<StridedView<stensor<2u, int>>>));
    TFEL_TESTS_STATIC_ASSERT(
        (!AssignableToEmptyList<StridedView<const stensor<2u, int>>>));
    int values3[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    map_strided<tmatrix<2u, 2u, int>>(&values3[1], 2) = {50, 60, 70, 80};
    TFEL_TESTS_ASSERT(values3[1] == 50);
    TFEL_TESTS_ASSERT(values3[3] == 60);
    TFEL_TESTS_ASSERT(values3[5] == 70);
    TFEL_TESTS_ASSERT(values3[7] == 80);
    TFEL_TESTS_ASSERT(values3[0] == 1);
    using stress = qt<unit::Stress, double>;
    double values2[4] = {1, 2, 3, 4};
    map_strided<stensor<2u, stress>>(&values2[0], 1).fill(stress{12});
    for (const auto v : values2) {
      TFEL_TESTS_ASSERT(std::abs(v - 12) < eps);
    }
  }
  // the division by a scalar gives the same results as with the `View` class
  void test17() {
    using namespace tfel::math;
    constexpr auto success = []() constexpr->bool {
      for (int k = 1; k != 100; ++k) {
        const auto v = static_cast<double>(k);
        double values[4] = {v, v / 7, v / 3, v * 1.1};
        double values2[4] = {v, v / 7, v / 3, v * 1.1};
        auto s1 = map<stensor<2u, double>>(&values[0]);
        auto s2 = map_strided<stensor<2u, double>>(&values2[0], 1);
        s1 /= 49.;
        s2 /= 49.;
        for (int i = 0; i != 4; ++i) {
          if ((values[i] < values2[i]) || (values2[i] < values[i])) {
            return false;
          }
        }
      }
      return true;
    }
    ();
    TFEL_TESTS_STATIC_ASSERT(success);
  }
  // an immutable view gives a read-only access to the components
  void test18() {
    using namespace tfel::math;
    double values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    auto s = map_strided<stensor<2u, double>>(&values[1], 2);
    const auto& cs = s;
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<decltype(s.data().first), double*>));
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<decltype(cs.data().first), const double*>));
    const auto [p, stride] = cs.data();
    TFEL_TESTS_ASSERT(p == &values[1]);
    TFEL_TESTS_ASSERT(stride == 2);
  }
  // read-only views are returned if the components are read-only
  void test19() {
    using namespace tfel::math;
    using Stensor = stensor<2u, double>;
    using Array = tvector<2u, Stensor>;
    const double values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    const auto s = map_strided<Stensor>(&values[1], 2);
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<decltype(s), const StridedView<const Stensor>>));
    TFEL_TESTS_ASSERT(&(s[2]) == values + 5);
    const auto a = map_array_strided<Array>(values, 2);
    TFEL_TESTS_STATIC_ASSERT(
        (std::is_same_v<decltype(a), decltype(map_array_strided<const Array>(
                                         values, 2)) const>));
    TFEL_TESTS_ASSERT(&(a[1][2]) == values + 5);
  }
};

TFEL_TESTS_GENERATE_PROXY(StensorStridedViewTest, "StensorStridedViewTest");

int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("StridedView.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
