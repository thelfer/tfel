/*!
 * \file   tests/Material/AnisotropicEshelbyTensor.cxx
 * \brief
 * \author Thomas Helfer
 * \date 22/06/2021
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif NDEBUG

#include <limits>
#include <cstdlib>
#include <iostream>
#include "TFEL/Config/TFELTypes.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/General/ConstExprMathFunctions.hxx"
#ifndef _LIBCPP_VERSION
#include "TFEL/Material/IsotropicEshelbyTensor.hxx"
#include "TFEL/Material/LocalisationTensor.hxx"
#include "TFEL/Material/AnisotropicEshelbyTensor.hxx"
#endif /* _LIBCPP_VERSION */
#include "TFEL/Material/StiffnessTensor.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"

template <typename T>
static constexpr T my_abs(const T& v) noexcept {
  return v < T(0) ? -v : v;
}

struct AnisotropicEshelbyTensorTest final : public tfel::tests::TestCase {
  AnisotropicEshelbyTensorTest()
      : tfel::tests::TestCase("TFEL/Material", "AnisotropicEshelbyTensor") {
  }  // end of AnisotropicEshelbyTensorTest

  tfel::tests::TestResult execute() override {
    this->template test_Eshelby<double, true>();
    this->template test_Eshelby2D<double, true>();
    this->template test_localisator<double, true>();
    this->template test_Eshelby<double, false>();
    this->template test_Eshelby2D<double, false>();
    this->template test_localisator<double, false>();
    return this->result;
  }

 private:
  template <typename NumericType, bool use_qt>
  void test_Eshelby() {
#ifndef _LIBCPP_VERSION
    using namespace tfel::material::homogenization::elasticity;
    using real = NumericType;
    using lg = typename tfel::config::Types<1u, real, use_qt>::length;
    using stress = typename tfel::config::Types<1u, real, use_qt>::stress;
    static constexpr auto eps =
        tfel::math::constexpr_fct::sqrt(std::numeric_limits<real>::epsilon());
    const auto nu = real{0.3};
    const auto young = stress{150e9};
    const tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    const tfel::math::tvector<3u, real> n_b = {0., 1., 0.};
    tfel::math::st2tost2<3u, stress> C_0;
    using namespace tfel::material;
    static constexpr auto value =
        StiffnessTensorAlterationCharacteristic::UNALTERED;
    computeIsotropicStiffnessTensorII<3u, value, stress, real>(C_0, young, nu);
    const auto S1 = computeAnisotropicEshelbyTensor<stress>(
        C_0, n_a, lg{3}, n_b, lg{2}, lg{1}, 14);
    const auto S2 = computeEshelbyTensor<stress>(nu, lg{1}, lg{2}, lg{3});
    const auto S3 = computeEshelbyTensor<stress>(nu, lg{2}, lg{3}, lg{1});
    for (int i : {0, 1, 2, 3, 4, 5}) {
      for (int j : {0, 1, 2, 3, 4, 5}) {
        TFEL_TESTS_ASSERT(std::abs(S1(i, j) - S2(i, j)) < eps);
        TFEL_TESTS_ASSERT(std::abs(S1(i, j) - S3(i, j)) < eps);
        // std::cout << S1(i,j)-S2(i,j)<< " "<< eps<<'\n';
        // std::cout << S1(i,j)-S3(i,j) << " "<< eps<<'\n';
      }
    }

    const auto SAxi1 = computeAnisotropicEshelbyTensor<stress>(
        C_0, n_a, lg{30}, n_b, lg{3}, lg{3}, 14);
    const auto SAxi2 = computeEshelbyTensor<stress>(nu, lg{30}, lg{3}, lg{3});
    for (int i : {0, 1, 2, 3, 4, 5}) {
      for (int j : {0, 1, 2, 3, 4, 5}) {
        TFEL_TESTS_ASSERT(std::abs(SAxi1(i, j) - SAxi2(i, j)) < eps);
        // std::cout << SAxi1(i,j)-SAxi2(i,j) << " "<< eps <<'\n';
      }
    }

    const auto SSph1 = computeAnisotropicEshelbyTensor<stress>(
        C_0, n_a, lg{3}, n_b, lg{3}, lg{3}, 14);
    const auto SSph2 = computeEshelbyTensor<stress>(nu, lg{30}, lg{30}, lg{30});
    for (int i : {0, 1, 2, 3, 4, 5}) {
      for (int j : {0, 1, 2, 3, 4, 5}) {
        TFEL_TESTS_ASSERT(std::abs(SSph1(i, j) - SSph2(i, j)) < eps);
        // std::cout << SSph1(i,j)-SSph2(i,j) << " "<< eps <<'\n';
      }
    }
#endif /* _LIBCPP_VERSION */
  }    // end of test_Eshelby

  template <typename NumericType, bool use_qt>
  void test_Eshelby2D() {
#ifndef _LIBCPP_VERSION
    using namespace tfel::material::homogenization::elasticity;
    using real = NumericType;
    using lg = typename tfel::config::Types<1u, real, use_qt>::length;
    using stress = typename tfel::config::Types<1u, real, use_qt>::stress;
    using compliance =
        typename tfel::config::Types<1u, real, use_qt>::compliance;
    static constexpr auto eps =
        tfel::math::constexpr_fct::sqrt(std::numeric_limits<real>::epsilon());
    static constexpr auto ceps = compliance(eps);
    const auto nu = real{0.3};
    const auto young = stress{150e9};
    const tfel::math::tvector<2u, real> n_a = {1., 0.};
    tfel::math::st2tost2<2u, stress> C_0;
    using namespace tfel::material;
    static constexpr auto value =
        StiffnessTensorAlterationCharacteristic::UNALTERED;
    computeIsotropicStiffnessTensorII<2u, value, stress, real>(C_0, young, nu);
    const auto S2D1 = computePlaneStrainAnisotropicEshelbyTensor<stress>(
        C_0, n_a, lg{3}, lg{2}, 14);
    const auto S2D2 = computePlaneStrainEshelbyTensor(nu, real{1.5});

    const auto P2D1 = computePlaneStrainAnisotropicHillTensor<stress>(
        C_0, n_a, lg{3}, lg{2}, 14);
    const auto P2D2 = computePlaneStrainHillTensor(
        YoungNuModuli<stress>(young, nu), n_a, lg{3}, lg{2});

    for (int i : {0, 1, 2, 3}) {
      for (int j : {0, 1, 2, 3}) {
        TFEL_TESTS_ASSERT(std::abs(S2D1(i, j) - S2D2(i, j)) < eps);
        TFEL_TESTS_ASSERT(my_abs(P2D1(i, j) - P2D2(i, j)) < ceps);
        // std::cout << S2D1(i,j) <<" " <<S2D2(i,j)<< " "<< eps<<'\n';
      }
    }

    const auto S2DCir1 = computePlaneStrainAnisotropicEshelbyTensor<stress>(
        C_0, n_a, lg{3}, lg{3}, 14);
    const auto S2DCir2 = computeDiskPlaneStrainEshelbyTensor(nu);

    for (int i : {0, 1, 2, 3}) {
      for (int j : {0, 1, 2, 3}) {
        TFEL_TESTS_ASSERT(std::abs(S2DCir1(i, j) - S2DCir2(i, j)) < eps);
        // std::cout << i <<" " << j <<" " << S2DCir1(i,j) <<" " << S2DCir2(i,j)
        // << " "<< eps <<'\n';
      }
    }

    // the same ellipse described with n_a = e_x and with n_a = e_y in an
    // orthotropic matrix
    tfel::math::st2tost2<2u, stress> C_1;
    computeOrthotropicStiffnessTensorII<2u, value, stress, real>(
        C_1, young, young / 3, young / 2, nu, real{0.2}, real{0.1}, young / 4,
        young / 5, young / 6);
    const tfel::math::tvector<2u, real> n_b = {0., 1.};
    const auto P2DOrtho1 = computePlaneStrainAnisotropicHillTensor<stress>(
        C_1, n_a, lg{3}, lg{2}, 14);
    const auto P2DOrtho2 = computePlaneStrainAnisotropicHillTensor<stress>(
        C_1, n_b, lg{2}, lg{3}, 14);

    for (int i : {0, 1, 2, 3}) {
      for (int j : {0, 1, 2, 3}) {
        TFEL_TESTS_ASSERT(my_abs(P2DOrtho1(i, j) - P2DOrtho2(i, j)) <
                          eps / young);
      }
    }

    // localisation tensors given by the functions for dimensions 2 and 3
    tfel::math::st2tost2<2u, stress> C_i;
    computeIsotropicStiffnessTensorII<2u, value, stress, real>(C_i, 10 * young,
                                                               nu);
    const std::array<lg, 2u> semiLengths = {lg{3}, lg{2}};
    const auto A2D1 = computeGeneralAnisotropicLocalisationTensor<2u, stress>(
        C_0, C_i, n_a, n_b, semiLengths, 14);
    const auto A2D2 = computeIsotropicLocalisationTensor<2u, stress>(
        YoungNuModuli<stress>(young, nu), C_i, n_a, n_b, semiLengths);

    for (int i : {0, 1, 2, 3}) {
      for (int j : {0, 1, 2, 3}) {
        TFEL_TESTS_ASSERT(std::abs(A2D1(i, j) - A2D2(i, j)) < eps);
      }
    }
#endif /* _LIBCPP_VERSION */
  }    // end of test_Eshelby2D

  template <typename NumericType, bool use_qt>
  void test_localisator() {
#ifndef _LIBCPP_VERSION
    using namespace tfel::material::homogenization::elasticity;
    using real = NumericType;
    using lg = typename tfel::config::Types<1u, real, use_qt>::length;
    using stress = typename tfel::config::Types<1u, real, use_qt>::stress;

    static constexpr auto eps =
        tfel::math::constexpr_fct::sqrt(std::numeric_limits<real>::epsilon());
    const auto nu = real{0.3};
    const auto young = stress{1e9};
    const auto young_i = stress{150e9};
    const auto nu_i = real{0.1};
    const tfel::math::tvector<3u, real> n_a = {0., 0., 1.};
    const tfel::math::tvector<3u, real> n_b = {1., 0., 0.};
    tfel::math::st2tost2<3u, stress> C_0;
    tfel::math::st2tost2<3u, stress> C_i;
    using namespace tfel::material;
    static constexpr auto value =
        StiffnessTensorAlterationCharacteristic::UNALTERED;
    computeIsotropicStiffnessTensorII<3u, value, stress, real>(C_0, young, nu);
    computeIsotropicStiffnessTensorII<3u, value, stress, real>(C_i, young_i,
                                                               nu_i);

    const auto AAxis_0 = computeAnisotropicLocalisationTensor<stress>(
        C_0, C_i, n_a, lg{20}, n_b, lg{2}, lg{1});
    const auto AAxis_1 = computeEllipsoidLocalisationTensor<stress>(
        young, nu, young_i, nu_i, n_a, lg{20}, n_b, lg{2}, lg{1});
    for (int i : {0, 1, 2, 3, 4, 5}) {
      for (int j : {0, 1, 2, 3, 4, 5}) {
        TFEL_TESTS_ASSERT(std::abs(AAxis_0(i, j) - AAxis_1(i, j)) < eps);
        // std::cout << AAxis_0(i,j)-AAxis_1(i,j) << " "<< eps<<'\n';
      }
    }
#endif /* _LIBCPP_VERSION */
  }    // end of test_localisator

};  // end of struct AnisotropicEshelbyTensorTest

TFEL_TESTS_GENERATE_PROXY(AnisotropicEshelbyTensorTest,
                          "AnisotropicEshelbyTensor");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("AnisotropicEshelbyTensor.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
