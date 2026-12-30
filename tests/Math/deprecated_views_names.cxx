/*!
 * \file   deprecated_views_names.cxx
 * \brief  This file checks that the former names of the scattered views and the
 * overloads of `map` creating them, which are deprecated, can still be used.
 * \author Tristan Chenaille
 * \date 24/11/2026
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

// the former names and the former headers are deprecated
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#pragma clang diagnostic ignored "-W#pragma-messages"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#pragma warning(disable : 4996)
#endif

#include <span>
#include <array>
#include <cstdlib>
#include <iostream>
#include <type_traits>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/stensor.hxx"
#include "TFEL/Math/Array/CoalescedView.hxx"
#include "TFEL/Math/Array/StridedView.hxx"

//! \brief a metafunction specialised using the former names
template <typename T>
struct IsCoalescedView : std::false_type {};

template <tfel::math::MappableMathObjectUsingCoalescedViewConcept MappedType,
          typename IndexingPolicyType>
struct IsCoalescedView<
    tfel::math::CoalescedView<MappedType, IndexingPolicyType>>
    : std::true_type {};

struct DeprecatedViewsNamesTest final : public tfel::tests::TestCase {
  DeprecatedViewsNamesTest()
      : tfel::tests::TestCase("TFEL/Math", "DeprecatedViewsNamesTest") {
  }  // end of DeprecatedViewsNamesTest
  tfel::tests::TestResult execute() override {
    using namespace tfel::math;
    using Stensor = stensor<2u, int>;
    // the former names are aliases of the new ones
    static_assert(
        std::is_same_v<CoalescedView<Stensor>, ScatteredView<Stensor>>);
    static_assert(std::is_same_v<ConstCoalescedView<Stensor>,
                                 ConstScatteredView<Stensor>>);
    static_assert(MappableMathObjectUsingCoalescedViewConcept<Stensor>);
    static_assert(MappableMutableMathObjectUsingCoalescedViewConcept<Stensor>);
    static_assert(
        MappableImmutableMathObjectUsingCoalescedViewConcept<const Stensor>);
    static_assert(IsCoalescedView<ScatteredView<Stensor>>::value);
    static_assert(!IsCoalescedView<StridedView<Stensor>>::value);
    int values[8] = {1, 10, 2, 20, 3, 30, 4, 40};
    std::array ptrs{&values[0], &values[2], &values[4], &values[6]};
    const std::array<const int*, 4> ptrs2{&values[1], &values[3], &values[5],
                                          &values[7]};
    const CoalescedView<Stensor> s1{ptrs};
    TFEL_TESTS_ASSERT(s1[2] == 3);
    // `map` was the former name of `map_scattered`
    auto s2 = map<Stensor>(ptrs);
    const auto s3 = map<const Stensor>(ptrs2);
    const auto s4 = map<Stensor>(std::span<int*, 4>{ptrs});
    const auto s5 = map<const Stensor>(std::span<const int* const, 4>{ptrs2});
    static_assert(std::is_same_v<decltype(s2), ScatteredView<Stensor>>);
    static_assert(
        std::is_same_v<decltype(s3), const ScatteredView<const Stensor>>);
    s2[2] = 5;
    TFEL_TESTS_ASSERT(values[4] == 5);
    TFEL_TESTS_ASSERT(s3[2] == 30);
    TFEL_TESTS_ASSERT(s4[2] == 5);
    TFEL_TESTS_ASSERT(s5[3] == 40);
    return this->result;
  }  // end of execute
};

TFEL_TESTS_GENERATE_PROXY(DeprecatedViewsNamesTest, "DeprecatedViewsNamesTest");

int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("DeprecatedViewsNames.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
