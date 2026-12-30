/*!
 * \file   tests/Material/MicrostructureDescription.cxx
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
#include <iostream>
#include <typeinfo>
#include "TFEL/Config/TFELTypes.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/General/ConstExprMathFunctions.hxx"
#include "TFEL/Material/MicrostructureDescription.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Material/StiffnessTensor.hxx"
#include "TFEL/Math/ST2toST2/WalpoleBasis.hxx"

template <typename T>
static constexpr T my_abs(const T& v) noexcept {
  return v < T(0) ? -v : v;
}

struct MicrostructureDescriptionTest final : public tfel::tests::TestCase {
  MicrostructureDescriptionTest()
      : tfel::tests::TestCase("TFEL/Material", "MicrostructureDescription") {
  }  // end of MicrostructureDescriptionTest

  tfel::tests::TestResult execute() override {
    using real = double;
    using stress = typename tfel::config::Types<1u, real, true>::stress;
    using length = typename tfel::config::Types<1u, real, true>::length;
    const auto a = length(10);
    const auto b = length(1);
    const auto c = length(1);
    const auto k0 = stress(1e9);
    const auto mu0 = stress(0.5e9);
    const auto ki = stress(1e10);
    const auto mui = stress(0.5e10);
    using namespace tfel::material::homogenization::elasticity;
    const Ellipsoid ellipsoid1(a, b, c);
    const Spheroid spheroid1(a, b);

    this->template test_particulate<real, stress, length>(
        k0, mu0, ki, mui, ellipsoid1, spheroid1);
    this->template user_defined_distribution<real, stress, length>();
    this->template test_poly<real, stress, length>(k0, mu0, ki, mui, ellipsoid1,
                                                   spheroid1);
    this->template test_poly_fraction<real, stress, length>(k0, mu0);

    return this->result;
  }

 private:
  template <typename real, typename stress, typename length>
  void test_particulate(
      const stress& k0,
      const stress& mu0,
      const stress& ki,
      const stress& mui,
      const tfel::material::homogenization::elasticity::Ellipsoid<length>&
          ellipsoid1,
      const tfel::material::homogenization::elasticity::Spheroid<length>&
          spheroid1) {
    static constexpr auto eps = std::numeric_limits<real>::epsilon();
    using namespace tfel::material::homogenization::elasticity;
    tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    tfel::math::tvector<3u, real> n_b = {0., 1., 0.};

    const auto KG0 = tfel::material::KGModuli(k0, mu0);
    const auto KGi = tfel::material::KGModuli(ki, mui);

    tfel::math::st2tost2<3u, stress> C_0 =
        3 * k0 * tfel::math::st2tost2<3u, real>::J() +
        2 * mu0 * tfel::math::st2tost2<3u, real>::K();
    tfel::math::st2tost2<3u, stress> C_i =
        3 * ki * tfel::math::st2tost2<3u, real>::J() +
        2 * mui * tfel::math::st2tost2<3u, real>::K();

    IsotropicDistribution<stress> distrib1(ellipsoid1, real(0.5), KGi);
    IsotropicDistribution<stress> distrib2(spheroid1, real(0.5), KGi);
    const auto sph = Sphere<length>();
    SphereDistribution<stress> distrib21(sph, real(0.5), KGi);
    const auto A_iso21 = distrib21.computeMeanLocalisator(C_0);
    const auto A_iso22 = distrib21.computeMeanLocalisator(KG0);

    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_iso21, A_iso22) / k0 <
                      10 * eps / stress(1));

    const auto A_iso1 = distrib1.computeMeanLocalisator(KG0);
    const auto A_iso2 = distrib2.computeMeanLocalisator(KG0);

    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_iso1, A_iso2) / k0 <
                      eps / stress(1));

    unsigned short int index = 0;
    TransverseIsotropicDistribution<stress> distrib3(spheroid1, real(0.5), KGi,
                                                     n_b, index);
    OrientedDistribution<stress> distrib4(ellipsoid1, real(0.5), C_i, n_b, n_a);
    const auto A_Or_1 = distrib3.computeMeanLocalisator(KG0);
    const auto A_Or_2 = distrib4.computeMeanLocalisator(KG0);

    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_Or_1, A_Or_2) / k0 <
                      eps / stress(1));

    unsigned short int index2 = 1;
    TransverseIsotropicDistribution<stress> distrib5(ellipsoid1, real(0.5), KGi,
                                                     n_a, index2);
    TransverseIsotropicDistribution<stress> distrib6(spheroid1, real(0.5), KGi,
                                                     n_a, index2);
    const auto A_TI_1 = distrib5.computeMeanLocalisator(KG0);
    const auto A_TI_2 = distrib6.computeMeanLocalisator(KG0);

    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_TI_1, A_TI_2) / k0 <
                      eps / stress(1));

    ParticulateMicrostructure<3u, stress> micro1(C_0);
    std::ignore = micro1.addInclusionPhase(distrib1);
    TFEL_TESTS_ASSERT(not(micro1.isIsotropicMatrix()));
    micro1.changeElasticityOfMatrixPhase(KG0);
    TFEL_TESTS_ASSERT(micro1.isIsotropicMatrix());
    std::ignore = micro1.changeElasticityOfInclusionPhase(0, 10 * C_0);
    auto phasei = micro1.getInclusionPhase(0);
    auto Ci = (*phasei).getElasticityOfPhase();
    tfel::math::st2tost2<3u, stress> C = 10 * C_0;
    TFEL_TESTS_ASSERT(tfel::material::relative_error(Ci, C) < eps);
    auto iso = (*phasei).isIsotropic();
    TFEL_TESTS_ASSERT(not(iso));
    std::ignore = micro1.changeElasticityOfInclusionPhase(0, KG0);
    phasei = micro1.getInclusionPhase(0);
    Ci = (*phasei).getElasticityOfPhase();
    TFEL_TESTS_ASSERT(tfel::material::relative_error(Ci, C_0) < eps);
    iso = (*phasei).isIsotropic();
    TFEL_TESTS_ASSERT(iso);
    std::ignore = micro1.changeFractionOfInclusionPhase(0, real(0.2));
    TFEL_TESTS_ASSERT(my_abs(micro1.getMatrixFraction() - real(0.8)) < eps);
    phasei = micro1.getInclusionPhase(0);
    auto fr = (*phasei).fraction;
    TFEL_TESTS_ASSERT(my_abs(fr - real(0.2)) < eps);
  }

  template <typename real, typename stress, typename length>
  void user_defined_distribution() {
    static constexpr auto eps = std::numeric_limits<real>::epsilon();
    using namespace tfel::material::homogenization::elasticity;
    const auto a = length(100);
    const auto b = length(1);
    tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    tfel::math::tvector<3u, real> n_b = {0., 1., 0.};

    const auto k0 = stress{1.};
    const auto mu0 = stress(0.5);
    const auto ki = stress{100.};
    const auto mui = stress(60.);
    const auto J = tfel::math::st2tost2<3u, real>::J();
    const auto K = tfel::math::st2tost2<3u, real>::K();

    const auto KG0 = tfel::material::KGModuli<stress>(k0, mu0);
    const auto KGi = tfel::material::KGModuli<stress>(ki, mui);

    Spheroid<length> spheroid1(a, b);
    const tfel::math::stensor<3u, real> A2 =
        tfel::math::TransverseIsotropicWalpoleBasis<real>::p(n_a);
    const tfel::math::st2tost2<3u, real> A4 = A2 ^ A2;
    UserDefinedDistributionOfSpheroids<stress> distrib1(spheroid1, real(0.5),
                                                        KGi, A2, A4);
    const auto A_orient = distrib1.computeMeanLocalisator(KG0);
    const auto Aref_orient =
        computeAxisymmetricalEllipsoidLocalisationTensor<stress>(KG0, KGi, n_a,
                                                                 a / b);

    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_orient, Aref_orient) /
                          mu0 <
                      eps / stress(1));

    IsotropicDistribution<stress> distrib2(spheroid1, real(0.5), KGi);
    const tfel::math::stensor<3u, real> A2iso =
        1. / 3 * tfel::math::stensor<3u, real>::Id();
    const tfel::math::st2tost2<3u, real> A4iso = 1. / 3 * J + 2. / 15 * K;
    UserDefinedDistributionOfSpheroids<stress> distrib3(spheroid1, real(0.5),
                                                        KGi, A2iso, A4iso);

    const auto Aref_iso = distrib2.computeMeanLocalisator(KG0);
    const auto A_iso = distrib3.computeMeanLocalisator(KG0);
    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_iso, Aref_iso) / mu0 <
                      10 * eps / stress(1));

    unsigned short int index = 1;
    TransverseIsotropicDistribution<stress> distrib4(spheroid1, real(0.5), KGi,
                                                     n_b, index);
    const tfel::math::stensor<3u, real> A2TI =
        1. / 2 * tfel::math::TransverseIsotropicWalpoleBasis<real>::q(n_b);
    const auto E2d = tfel::math::TransverseIsotropicWalpoleBasis<real>::E2(n_b);
    const auto Fd = tfel::math::TransverseIsotropicWalpoleBasis<real>::F(n_b);
    const tfel::math::st2tost2<3u, real> A4TI = 1. / 2 * E2d + 1. / 4 * Fd;
    UserDefinedDistributionOfSpheroids<stress> distrib5(spheroid1, real(0.5),
                                                        KGi, A2TI, A4TI);

    const auto A_TI_ref = distrib4.computeMeanLocalisator(KG0);
    const auto A_TI = distrib5.computeMeanLocalisator(KG0);

    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_TI, A_TI_ref) / mu0 <
                      10 * eps / stress(1));
  }

  template <typename real, typename stress, typename length>
  void test_poly(
      const stress& k0,
      const stress& mu0,
      const stress& ki,
      const stress& mui,
      const tfel::material::homogenization::elasticity::Ellipsoid<length>&
          ellipsoid1,
      const tfel::material::homogenization::elasticity::Spheroid<length>&
          spheroid1) {
    static constexpr auto eps = std::numeric_limits<real>::epsilon();
    using namespace tfel::material::homogenization::elasticity;
    tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    tfel::math::tvector<3u, real> n_b = {0., 1., 0.};

    const auto KG0 = tfel::material::KGModuli(k0, mu0);
    const auto KGi = tfel::material::KGModuli(ki, mui);

    tfel::math::st2tost2<3u, stress> C_0 =
        3 * k0 * tfel::math::st2tost2<3u, real>::J() +
        2 * mu0 * tfel::math::st2tost2<3u, real>::K();
    tfel::math::st2tost2<3u, stress> C_i =
        3 * ki * tfel::math::st2tost2<3u, real>::J() +
        2 * mui * tfel::math::st2tost2<3u, real>::K();

    Grain<stress> grain1(ellipsoid1, real(0.5), KGi, n_a, n_b);
    Grain<stress> grain2(spheroid1, real(0.5), KGi, n_a, n_b);
    const auto A_iso1 = grain1.computeMeanLocalisator(KG0);
    const auto A_iso2 = grain2.computeMeanLocalisator(KG0);
    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_iso1, A_iso2) / k0 <
                      eps / stress(1));

    const auto sph = Sphere<length>();
    Grain<stress> grain21(sph, real(0.5), KGi, n_a, n_b);
    const auto A_iso21 = grain21.computeMeanLocalisator(C_0);
    const auto A_iso22 = grain21.computeMeanLocalisator(KG0);
    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_iso21, A_iso22) / k0 <
                      10 * eps / stress(1));

    OrientedDistribution<stress> distrib1(ellipsoid1, real(0.5), C_i, n_a, n_b);
    const auto A_Or_1 = distrib1.computeMeanLocalisator(KG0);
    const auto A_Or_2 = grain1.computeMeanLocalisator(KG0);
    TFEL_TESTS_ASSERT(tfel::material::relative_error(A_Or_1, A_Or_2) / k0 <
                      eps / stress(1));

    Polycrystal<stress> poly1;
    std::ignore = poly1.addGrain(grain1);
    auto KGm = tfel::material::KGModuli<stress>(10 * k0, 10 * mu0);
    std::ignore = poly1.changeElasticityOfGrain(0, KGm);
    auto phasei = poly1.getGrain(0);
    auto Ci = (*phasei).getElasticityOfPhase();
    tfel::math::st2tost2<3u, stress> C = 10. * C_0;
    TFEL_TESTS_ASSERT(tfel::material::relative_error(Ci, C) < eps);
    auto iso = (*phasei).isIsotropic();
    TFEL_TESTS_ASSERT(iso);
    std::ignore = poly1.changeElasticityOfGrain(0, KG0);
    phasei = poly1.getGrain(0);
    Ci = (*phasei).getElasticityOfPhase();
    TFEL_TESTS_ASSERT(tfel::material::relative_error(Ci, C_0) < eps);
    iso = (*phasei).isIsotropic();
    TFEL_TESTS_ASSERT(iso);
    std::ignore = poly1.changeFractionOfGrain(0, real(0.2));
    TFEL_TESTS_ASSERT(my_abs(poly1.getTotalFraction() - real(0.2)) < eps);
    phasei = poly1.getGrain(0);
    auto fr = (*phasei).fraction;
    TFEL_TESTS_ASSERT(my_abs(fr - real(0.2)) < eps);
    std::ignore = poly1.addGrain(grain1);
    std::ignore = poly1.addGrain(grain2);
    TFEL_TESTS_ASSERT(my_abs(poly1.getTotalFraction() - real(0.7)) < eps);
    grain2.fraction = 0.3;
    std::ignore = poly1.addGrain(grain2);
    TFEL_TESTS_ASSERT(my_abs(poly1.getTotalFraction() - real(1.)) < eps);
    std::ignore = poly1.removeGrain(2);
    TFEL_TESTS_ASSERT(my_abs(poly1.getNumberOfGrains() - 2) < eps);
  }

  //! \brief change the fraction of a grain of a full polycrystal
  template <typename real, typename stress, typename length>
  void test_poly_fraction(const stress& k0, const stress& mu0) {
    static constexpr auto eps = std::numeric_limits<real>::epsilon();
    using namespace tfel::material::homogenization::elasticity;
    const auto KG0 = tfel::material::KGModuli(k0, mu0);
    tfel::math::tvector<3u, real> n_a = {1., 0., 0.};
    tfel::math::tvector<3u, real> n_b = {0., 1., 0.};
    const auto sph = Sphere<length>();
    Grain<stress> grain1(sph, real(0.5), KG0, n_a, n_b);
    Grain<stress> grain2(sph, real(0.5), KG0, n_a, n_b);
    Polycrystal<stress> poly;
    std::ignore = poly.addGrain(grain1);
    std::ignore = poly.addGrain(grain2);
    TFEL_TESTS_ASSERT(my_abs(poly.getTotalFraction() - real(1)) < eps);
    TFEL_TESTS_ASSERT(poly.changeFractionOfGrain(0, real(0.4)) == 1);
    TFEL_TESTS_ASSERT(my_abs((*(poly.getGrain(0))).fraction - real(0.4)) < eps);
    TFEL_TESTS_ASSERT(my_abs(poly.getTotalFraction() - real(0.9)) < 10 * eps);
    TFEL_TESTS_ASSERT(poly.changeFractionOfGrain(0, real(0.5)) == 1);
    TFEL_TESTS_ASSERT(my_abs(poly.getTotalFraction() - real(1)) < 10 * eps);
    TFEL_TESTS_ASSERT(poly.changeFractionOfGrain(0, real(0.6)) == 0);
    TFEL_TESTS_ASSERT(my_abs((*(poly.getGrain(0))).fraction - real(0.5)) < eps);
  }  // end of test_poly_fraction

};  // end of struct MicrostructureDescriptionTest

TFEL_TESTS_GENERATE_PROXY(MicrostructureDescriptionTest,
                          "MicrostructureDescription");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("MicrostructureDescription.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
