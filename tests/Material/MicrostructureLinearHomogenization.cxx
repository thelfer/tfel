/*!
 * \file   tests/Material/MicrostructureLinearHomogenization.cxx
 * \brief
 * \author Antoine Martin
 * \date 23/01/2025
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
#include <cmath>
#include <iostream>
#include <typeinfo>
#include "TFEL/Config/TFELTypes.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/General/ConstExprMathFunctions.hxx"
#include "TFEL/Material/MicrostructureLinearHomogenization.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Material/StiffnessTensor.hxx"

template <typename T>
static constexpr T my_abs(const T& v) noexcept {
  return v < T(0) ? -v : v;
}

struct MicrostructureLinearHomogenizationTest final
    : public tfel::tests::TestCase {
  MicrostructureLinearHomogenizationTest()
      : tfel::tests::TestCase("TFEL/Material",
                              "MicrostructureLinearHomogenization") {
  }  // end of MicrostructureLinearHomogenizationTest

  tfel::tests::TestResult execute() override {
    using real = double;

    using stress = typename tfel::config::Types<1u, real, true>::stress;
    using length = typename tfel::config::Types<1u, real, true>::length;

    this->template test_particulate<real, stress, length>();
    this->template test_particulate<real, real, real>();

    this->template user_defined_distribution<real, stress, length>();
    this->template user_defined_distribution<real, real, real>();
    this->template test_poly<real, stress, length>();
    this->template test_poly<real, real, real>();
    this->template test_oriented_anisotropic_phases<real, stress, length>();
    this->template test_oriented_anisotropic_phases<real, real, real>();

    return this->result;
  }

 private:
  template <typename real, typename stress, typename length>
  void test_particulate() {
    static constexpr auto eps = std::numeric_limits<real>::epsilon();
    using namespace tfel::material::homogenization::elasticity;
    const auto a = length(10);
    const auto b = length(1);
    const auto c = length(1);
    tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    tfel::math::tvector<3u, real> n_b = {0., 1., 0.};

    const auto k0 = stress(1e9);
    const auto mu0 = stress(0.5e9);
    const auto ki = stress(1e10);
    const auto mui = stress(0.5e10);
    const auto KG0 = tfel::material::KGModuli(k0, mu0);
    const auto KGi = tfel::material::KGModuli(ki, mui);

    tfel::math::st2tost2<3u, stress> C_i =
        3 * ki * tfel::math::st2tost2<3u, real>::J() +
        2 * mui * tfel::math::st2tost2<3u, real>::K();

    Ellipsoid<length> ellipsoid1(a, b, c);
    Spheroid<length> spheroid1(a, b);
    IsotropicDistribution<stress> distrib1(ellipsoid1, real(0.2), KGi);
    IsotropicDistribution<stress> distrib2(spheroid1, real(0.2), KGi);

    unsigned short int index = 0;
    TransverseIsotropicDistribution<stress> distrib3(spheroid1, real(0.2), KGi,
                                                     n_b, index);
    OrientedDistribution<stress> distrib4(ellipsoid1, real(0.2), C_i, n_b, n_a);

    unsigned short int index2 = 1;
    TransverseIsotropicDistribution<stress> distrib5(ellipsoid1, real(0.2), KGi,
                                                     n_a, index2);
    TransverseIsotropicDistribution<stress> distrib6(spheroid1, real(0.2), KGi,
                                                     n_a, index2);

    ParticulateMicrostructure<3u, stress> micro1(KG0);
    std::ignore = micro1.addInclusionPhase(distrib1);
    std::ignore = micro1.addInclusionPhase(distrib3);

    ParticulateMicrostructure<3u, stress> micro2(KG0);
    std::ignore = micro2.addInclusionPhase(distrib2);
    std::ignore = micro2.addInclusionPhase(distrib4);

    auto h_s_1 = computeDilute<3u, stress>(micro1);
    auto Chom_DS_1 = h_s_1.homogenized_stiffness;
    auto h_s_2 = computeDilute<3u, stress>(micro2);
    auto Chom_DS_2 = h_s_2.homogenized_stiffness;

    for (int i = 0; i < 6; i++)
      for (int j = 0; j < 6; j++) {
        TFEL_TESTS_ASSERT(my_abs((Chom_DS_1(i, j) - Chom_DS_2(i, j)) /
                                 tfel::math::norm(Chom_DS_1)) < eps);
      }

    std::ignore = micro1.removeInclusionPhase(0);
    std::ignore = micro1.addInclusionPhase(distrib5);
    std::ignore = micro2.removeInclusionPhase(0);
    std::ignore = micro2.addInclusionPhase(distrib6);

    HomogenizationScheme<3u, stress> h_s_MT1 =
        computeMoriTanaka<3u, stress>(micro1);
    auto Chom_MT_1 = h_s_MT1.homogenized_stiffness;
    HomogenizationScheme<3u, stress> h_s_MT2 =
        computeMoriTanaka<3u, stress>(micro2);
    auto Chom_MT_2 = h_s_MT2.homogenized_stiffness;
    for (int i = 0; i < 6; i++)
      for (int j = 0; j < 6; j++) {
        TFEL_TESTS_ASSERT((my_abs(Chom_MT_1(i, j) - Chom_MT_2(i, j)) /
                           tfel::math::norm(Chom_MT_1)) < eps);
        // std::cout<<Chom_MT_1(i,j)-Chom_MT_2(i,j)<<" "<<std::endl;
      }

    std::ignore = micro2.removeInclusionPhase(0);
    std::ignore = micro2.removeInclusionPhase(0);
    IsotropicDistribution<stress> distrib20(spheroid1, real(0.0001), KGi);
    std::ignore = micro2.addInclusionPhase(distrib20);

    Sphere<length> sphere;
    SphereDistribution<stress> distrib_o(sphere, real(0.2), KGi);
    std::ignore = micro1.removeInclusionPhase(0);
    std::ignore = micro1.removeInclusionPhase(0);
    std::ignore = micro1.addInclusionPhase(distrib_o);

    bool isotropic = true;
    auto h_s_SC1 = computeAsymmetricSelfConsistent<3u, stress>(
        micro1, real(1e-6), isotropic);
    auto Chom_SC_1 = h_s_SC1.homogenized_stiffness;
    auto h_s_SC2 = computeAsymmetricSelfConsistent<3u, stress>(
        micro1, real(1e-6), !isotropic, 12);
    auto Chom_SC_2 = h_s_SC2.homogenized_stiffness;
    TFEL_TESTS_ASSERT(tfel::material::relative_error(Chom_SC_1, Chom_SC_2) <
                      1 / stress(1) * k0 * eps);

    auto h_s_SC3 = computeAsymmetricSelfConsistent<3u, stress>(
        micro2, real(1e-6), isotropic);
    auto Chom_SC_3 = h_s_SC3.homogenized_stiffness;
    auto h_s_MT3 = computeMoriTanaka<3u, stress>(micro2);
    auto Chom_MT_3 = h_s_MT3.homogenized_stiffness;
    TFEL_TESTS_ASSERT(tfel::material::relative_error(Chom_SC_3, Chom_MT_3) <
                      1e-3);
  }  // end of test_particulate

  template <typename real, typename stress, typename length>
  void user_defined_distribution() {
    static constexpr auto eps = std::numeric_limits<real>::epsilon();
    using namespace tfel::material::homogenization::elasticity;

    tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    tfel::math::tvector<3u, real> n_b = {0., 1., 0.};

    const auto J = tfel::math::st2tost2<3u, real>::J();
    const auto K = tfel::math::st2tost2<3u, real>::K();

    const auto KG0 = tfel::material::KGModuli<stress>(stress{1.}, stress(0.5));
    const auto KGi =
        tfel::material::KGModuli<stress>(stress{100.}, stress(60.));

    Spheroid<length> spheroid1(length(100), length(1));
    const tfel::math::stensor<3u, real> A2 =
        tfel::math::TransverseIsotropicWalpoleBasis<real>::p(n_a);
    const tfel::math::st2tost2<3u, real> A4 = A2 ^ A2;
    UserDefinedDistributionOfSpheroids<stress> distrib1(spheroid1, real(0.5),
                                                        KGi, A2, A4);

    OrientedDistribution<stress> distrib2(spheroid1, real(0.5), KGi, n_a, n_b);

    ParticulateMicrostructure<3u, stress> micro1(KG0);
    std::ignore = micro1.addInclusionPhase(distrib1);

    ParticulateMicrostructure<3u, stress> micro2(KG0);
    std::ignore = micro2.addInclusionPhase(distrib2);

    auto h_s_1 = computeDilute<3u, stress>(micro1);
    auto Chom_Or_1 = h_s_1.homogenized_stiffness;
    auto h_s_2 = computeDilute<3u, stress>(micro2);
    auto Chom_Or_2 = h_s_2.homogenized_stiffness;

    TFEL_TESTS_ASSERT(tfel::material::relative_error(Chom_Or_1, Chom_Or_2) <
                      10 * eps);

    std::ignore = micro1.removeInclusionPhase(0);
    std::ignore = micro2.removeInclusionPhase(0);

    const tfel::math::stensor<3u, real> A2iso =
        1. / 3 * tfel::math::stensor<3u, real>::Id();
    const tfel::math::st2tost2<3u, real> A4iso = 1. / 3 * J + 2. / 15 * K;
    UserDefinedDistributionOfSpheroids<stress> distrib3(spheroid1, real(0.5),
                                                        KGi, A2iso, A4iso);

    IsotropicDistribution<stress> distrib4(spheroid1, real(0.5), KGi);

    std::ignore = micro1.addInclusionPhase(distrib3);
    std::ignore = micro2.addInclusionPhase(distrib4);

    h_s_1 = computeDilute<3u, stress>(micro1);
    auto Chom_iso_1 = h_s_1.homogenized_stiffness;
    h_s_2 = computeDilute<3u, stress>(micro2);
    auto Chom_iso_2 = h_s_2.homogenized_stiffness;

    TFEL_TESTS_ASSERT(tfel::material::relative_error(Chom_iso_1, Chom_iso_2) <
                      10 * eps);

    std::ignore = micro1.removeInclusionPhase(0);
    std::ignore = micro2.removeInclusionPhase(0);

    const tfel::math::stensor<3u, real> A2TI =
        1. / 2 * tfel::math::TransverseIsotropicWalpoleBasis<real>::q(n_b);
    const auto E2d = tfel::math::TransverseIsotropicWalpoleBasis<real>::E2(n_b);
    const auto Fd = tfel::math::TransverseIsotropicWalpoleBasis<real>::F(n_b);
    const tfel::math::st2tost2<3u, real> A4TI = 1. / 2 * E2d + 1. / 4 * Fd;
    UserDefinedDistributionOfSpheroids<stress> distrib5(spheroid1, real(0.5),
                                                        KGi, A2TI, A4TI);

    unsigned short int index = 1;
    TransverseIsotropicDistribution<stress> distrib6(spheroid1, real(0.5), KGi,
                                                     n_b, index);

    std::ignore = micro1.addInclusionPhase(distrib5);
    std::ignore = micro2.addInclusionPhase(distrib6);

    h_s_1 = computeMoriTanaka<3u, stress>(micro1);
    auto Chom_tiso_1 = h_s_1.homogenized_stiffness;
    h_s_2 = computeMoriTanaka<3u, stress>(micro2);
    auto Chom_tiso_2 = h_s_2.homogenized_stiffness;

    TFEL_TESTS_ASSERT(tfel::material::relative_error(Chom_tiso_1, Chom_tiso_2) <
                      10 * eps);
  }  // end of user_defined_distribution

  template <typename real, typename stress, typename length>
  void test_poly() {
    static constexpr auto eps = std::numeric_limits<real>::epsilon();
    using namespace tfel::material::homogenization::elasticity;
    const auto a = length(10);
    const auto b = length(1);
    const auto c = length(1);
    tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    tfel::math::tvector<3u, real> n_b = {0., 1., 0.};

    const auto k0 = stress(1e9);
    const auto mu0 = stress(0.5e9);
    const auto ki = stress(1e10);
    const auto mui = stress(0.5e10);
    const auto KG0 = tfel::material::KGModuli(k0, mu0);
    const auto KGi = tfel::material::KGModuli(ki, mui);

    tfel::math::st2tost2<3u, stress> C_0 =
        3 * k0 * tfel::math::st2tost2<3u, real>::J() +
        2 * mu0 * tfel::math::st2tost2<3u, real>::K();

    Ellipsoid<length> ellipsoid1(a, b, c);
    Spheroid<length> spheroid1(a, b);
    Grain<stress> grain1(ellipsoid1, real(0.5), KG0, n_a, n_b);
    Grain<stress> grain2(spheroid1, real(0.5), KGi, n_a, n_b);

    const auto sph = Sphere<length>();
    Grain<stress> grain3(sph, real(0.5), KGi, n_a, n_b);

    Polycrystal<stress> poly1;
    std::ignore = poly1.addGrain(grain1);
    std::ignore = poly1.addGrain(grain2);

    auto h_s_1 = computeSelfConsistent<3u, stress>(poly1, 1e-6, C_0, true);
    auto Chom_DS_1 = h_s_1.homogenized_stiffness;

  }  // end of test_poly

  /*!
   * The elasticity of an oriented phase is given in the local basis of its
   * inclusions: a cubic crystal (copper) in a rotated basis.
   */
  template <typename real, typename stress, typename length>
  void test_oriented_anisotropic_phases() {
    using namespace tfel::math;
    using namespace tfel::material::homogenization::elasticity;
    const auto C11 = stress(168.4e9);
    const auto C12 = stress(121.4e9);
    const auto C44 = stress(75.4e9);
    auto C_loc = st2tost2<3u, stress>(stress(0));
    for (unsigned short i = 0; i != 3; ++i) {
      for (unsigned short j = 0; j != 3; ++j) {
        C_loc(i, j) = (i == j) ? C11 : C12;
      }
      C_loc(i + 3, i + 3) = 2 * C44;
    }
    const auto t = real(0.4);
    const auto p = real(1.1);
    const tvector<3u, real> n_a = {std::cos(t), std::sin(t), real(0)};
    const tvector<3u, real> n_b = {-std::sin(t) * std::cos(p),
                                   std::cos(t) * std::cos(p), std::sin(p)};
    const auto n_c = cross_product<real>(n_a, n_b);
    const rotation_matrix<real> r_glob_loc = {
        n_a[0], n_b[0], n_c[0], n_a[1], n_b[1], n_c[1], n_a[2], n_b[2], n_c[2]};
    const st2tost2<3u, stress> C_glob =
        change_basis(C_loc / stress(1), transpose(r_glob_loc)) * stress(1);
    const auto KG0 = tfel::material::KGModuli(stress(1e11), stress(4e10));
    const auto C_0 = 3 * KG0.kappa * st2tost2<3u, real>::J() +
                     2 * KG0.mu * st2tost2<3u, real>::K();
    // localisation tensor in an isotropic matrix, given by its moduli or by
    // its stiffness
    const auto A1 = computeEllipsoidLocalisationTensor<stress>(
        KG0, C_loc, n_a, length(3), n_b, length(1), length(1));
    const auto A2 = computeAnisotropicLocalisationTensor<stress>(
        C_0, C_loc, n_a, length(3), n_b, length(1), length(1));
    TFEL_TESTS_ASSERT(tfel::material::relative_error(A1, A2) < real(1e-6));
    // a polycrystal of two grains with the same orientation is the rotated
    // crystal
    const auto sph = Sphere<length>();
    Grain<stress> grain1(sph, real(0.5), C_loc, n_a, n_b);
    Grain<stress> grain2(sph, real(0.5), C_loc, n_a, n_b);
    Polycrystal<stress> poly;
    std::ignore = poly.addGrain(grain1);
    std::ignore = poly.addGrain(grain2);
    const auto h =
        computeSelfConsistent<3u, stress>(poly, real(1e-8), C_0, false);
    TFEL_TESTS_ASSERT(tfel::material::relative_error(h.homogenized_stiffness,
                                                     C_glob) < real(1e-6));
  }  // end of test_oriented_anisotropic_phases

};  // end of struct MicrostructureLinearHomogenizationTest

TFEL_TESTS_GENERATE_PROXY(MicrostructureLinearHomogenizationTest,
                          "MicrostructureLinearHomogenization");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("MicrostructureLinearHomogenization.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
