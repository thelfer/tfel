/*!
 * \file   tests/Math/stensor_eigenvalues.cxx
 * \brief
 *
 * \author Thomas Helfer
 * \date 03/06/2006
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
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
#include <cassert>
#include <cstdlib>
#include <iostream>

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/Vector/tvectorIO.hxx"
#include "TFEL/Math/stensor.hxx"

struct StensorComputeEigenValues final : public tfel::tests::TestCase {
  StensorComputeEigenValues()
      : tfel::tests::TestCase("TFEL/Math", "StensorComputeEigenValues") {
  }  // end of StensorComputeEigenValues

  tfel::tests::TestResult execute() override {
    using EigenSolver = tfel::math::stensor_common::EigenSolver;
    this->test1<float>();
    this->test1<double>();
    this->test2<float, EigenSolver::TFELEIGENSOLVER>();
    this->test2<double, EigenSolver::TFELEIGENSOLVER>();
    this->test2<float, EigenSolver::GTESYMMETRICQREIGENSOLVER>();
    this->test2<double, EigenSolver::GTESYMMETRICQREIGENSOLVER>();
    this->test2<float, EigenSolver::HARARIEIGENSOLVER>();
    this->test2<double, EigenSolver::HARARIEIGENSOLVER>();
    this->test3<double, EigenSolver::GTESYMMETRICQREIGENSOLVER>();
    this->test3<float, EigenSolver::HARARIEIGENSOLVER>();
    this->test3<double, EigenSolver::HARARIEIGENSOLVER>();
    this->test4();
    this->test5();
    this->test6<EigenSolver::FSESQLEIGENSOLVER>();
    this->test6<EigenSolver::FSESCUPPENEIGENSOLVER>();
    this->test6<EigenSolver::FSESANALYTICALEIGENSOLVER>();
    this->test6<EigenSolver::FSESHYBRIDEIGENSOLVER>();
    this->test6<EigenSolver::HARARIEIGENSOLVER>();
    return this->result;
  }  // end of execute

 private:
  template <typename T>
  void test1() {
    using namespace tfel::math;
    constexpr const auto eps = std::numeric_limits<T>::epsilon();
    constexpr auto icste = Cste<T>::isqrt2;
    constexpr auto zero = T(0);
    const stensor<3u, T> s(zero);
    const auto vp = s.computeEigenValues();
    auto vp2 = tvector<3u, T>{};
    auto m2 = tmatrix<3u, 3u, T>{};
    internals::GteSymmetricEigensolver3x3<T>::exe(vp2, m2, s[0], s[3] * icste,
                                                  s[4] * icste, s[1],
                                                  s[5] * icste, s[2], false);
    TFEL_TESTS_ASSERT(std::abs(vp(0) - zero) < eps);
    TFEL_TESTS_ASSERT(std::abs(vp(1) - zero) < eps);
    TFEL_TESTS_ASSERT(std::abs(vp(2) - zero) < eps);
    TFEL_TESTS_ASSERT(std::abs(vp2(0) - zero) < eps);
    TFEL_TESTS_ASSERT(std::abs(vp2(1) - zero) < eps);
    TFEL_TESTS_ASSERT(std::abs(vp2(2) - zero) < eps);
  }
  template <typename T, tfel::math::stensor_common::EigenSolver es>
  void test2() {
    using stensor = tfel::math::stensor<3, T>;
    constexpr const auto prec = 20 * std::numeric_limits<T>::epsilon();
    stensor s = {T(1.232),  T(2.5198), T(0.234),
                 T(1.5634), T(3.3425), T(0.9765)};
    const auto vp = s.template computeEigenValues<es>(stensor::DESCENDING);
    const auto vp2 = s.template computeEigenValues<es>(stensor::ASCENDING);
    const auto vp3 = s.template computeEigenValues<es>();
    TFEL_TESTS_ASSERT(std::abs(vp(0) - T(4.16709379934921)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp(1) - T(1.50793773158270)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp(2) + T(1.68923153093191)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp2(0) + T(1.68923153093191)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp2(1) - T(1.50793773158270)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp2(2) - T(4.16709379934921)) < prec);
    TFEL_TESTS_ASSERT((std::abs(vp3(0) + T(1.68923153093191)) < prec) ||
                      (std::abs(vp3(1) + T(1.68923153093191)) < prec) ||
                      (std::abs(vp3(2) + T(1.68923153093191)) < prec));
    TFEL_TESTS_ASSERT((std::abs(vp3(0) - T(1.50793773158270)) < prec) ||
                      (std::abs(vp3(1) - T(1.50793773158270)) < prec) ||
                      (std::abs(vp3(2) - T(1.50793773158270)) < prec));
    TFEL_TESTS_ASSERT((std::abs(vp3(0) - T(4.16709379934921)) < prec) ||
                      (std::abs(vp3(1) - T(4.16709379934921)) < prec) ||
                      (std::abs(vp3(2) - T(4.16709379934921)) < prec));
    // the determinant of the deviator is null
    const auto vp4 = stensor{T(1), T(2), T(3), T(0), T(0), T(0)}
                         .template computeEigenValues<es>(stensor::ASCENDING);
    TFEL_TESTS_ASSERT(std::abs(vp4(0) - T(1)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp4(1) - T(2)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp4(2) - T(3)) < prec);
  }
  template <typename T, tfel::math::stensor_common::EigenSolver es>
  void test3() {
    using stensor = tfel::math::stensor<3, T>;
    constexpr const auto prec = 20 * std::numeric_limits<T>::epsilon();
    const auto s =
        stensor{T(1.232), T(2.5198), T(0.234), T(1.5634), T(3.3425), T(0.9765)};
    const auto vp = s.template computeEigenValues<es>();
    const auto vp2 = tfel::math::sortEigenValues(vp, stensor::DESCENDING);
    const auto vp3 = tfel::math::sortEigenValues(vp, stensor::ASCENDING);
    TFEL_TESTS_ASSERT(std::abs(vp2(0) - T(4.16709379934921)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp2(1) - T(1.50793773158270)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp2(2) + T(1.68923153093191)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp3(0) + T(1.68923153093191)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp3(1) - T(1.50793773158270)) < prec);
    TFEL_TESTS_ASSERT(std::abs(vp3(2) - T(4.16709379934921)) < prec);
  }
  void test4() {
    constexpr auto vp = tfel::math::tvector<3u, int>{1, -1, 0};
    constexpr auto vp2 =
        tfel::math::sortEigenValues(vp, tfel::math::stensor_common::ASCENDING);
    constexpr auto vp3 =
        tfel::math::sortEigenValues(vp, tfel::math::stensor_common::DESCENDING);
    TFEL_TESTS_STATIC_ASSERT(vp2[0] == -1);
    TFEL_TESTS_STATIC_ASSERT(vp2[1] == 0);
    TFEL_TESTS_STATIC_ASSERT(vp2[2] == 1);
    TFEL_TESTS_STATIC_ASSERT(vp3[0] == 1);
    TFEL_TESTS_STATIC_ASSERT(vp3[1] == 0);
    TFEL_TESTS_STATIC_ASSERT(vp3[2] == -1);
    // double eigenvalue
    constexpr auto vp4 =
        tfel::math::sortEigenValues(tfel::math::tvector<3u, int>{0, 0, 1},
                                    tfel::math::stensor_common::ASCENDING);
    constexpr auto vp5 =
        tfel::math::sortEigenValues(tfel::math::tvector<3u, int>{1, 1, 0},
                                    tfel::math::stensor_common::DESCENDING);
    TFEL_TESTS_STATIC_ASSERT(vp4[2] == 1);
    TFEL_TESTS_STATIC_ASSERT(vp5[2] == 0);
  }
  //! \brief zero tensor and pure shear with the FSESQLEIGENSOLVER solver
  void test5() {
    using stensor = tfel::math::stensor<3u, double>;
    using EigenSolver = tfel::math::stensor_common::EigenSolver;
    constexpr auto eps = 1e-14;
    const auto vp =
        stensor(0.).computeEigenValues<EigenSolver::FSESQLEIGENSOLVER>(
            stensor::ASCENDING);
    const auto vp2 = stensor{0., 0., 0., std::sqrt(2.), 0., 0.}
                         .computeEigenValues<EigenSolver::FSESQLEIGENSOLVER>(
                             stensor::ASCENDING);
    for (unsigned short i = 0; i != 3; ++i) {
      TFEL_TESTS_ASSERT(std::abs(vp(i)) < eps);
      TFEL_TESTS_ASSERT(std::abs(vp2(i) - (i - 1.)) < eps);
    }
  }
  /*!
   * \brief single precision, magnitudes of small strains and of stresses
   * in Pa
   */
  template <tfel::math::stensor_common::EigenSolver es>
  void test6() {
    using stensor = tfel::math::stensor<3u, float>;
    constexpr const auto prec = 20 * std::numeric_limits<float>::epsilon();
    const float vp_ref[3] = {-1.68923153093191f, 1.50793773158270f,
                             4.16709379934921f};
    for (const auto scale : {1e-10f, 1e10f}) {
      const stensor s =
          scale * stensor{1.232f, 2.5198f, 0.234f, 1.5634f, 3.3425f, 0.9765f};
      const auto vp = s.template computeEigenValues<es>(stensor::ASCENDING);
      const auto [vp2, m] =
          s.template computeEigenVectors<es>(stensor::ASCENDING);
      for (unsigned short i = 0; i != 3; ++i) {
        TFEL_TESTS_ASSERT(std::abs(vp(i) / scale - vp_ref[i]) < prec);
        TFEL_TESTS_ASSERT(std::abs(vp2(i) / scale - vp_ref[i]) < prec);
      }
    }
  }
};

TFEL_TESTS_GENERATE_PROXY(StensorComputeEigenValues,
                          "StensorComputeEigenValues");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  using namespace tfel::tests;
  auto& m = TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("StensorComputeEigenValues.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
