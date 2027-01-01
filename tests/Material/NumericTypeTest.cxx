/*!
 * \file   tests/Material/NumericTypeTest.cxx
 * \brief  This file checks that some functionalities of the TFEL/Material
 * library can be used with all the standard floating-point types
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

// this header shall not rely on the headers included below
#include "TFEL/Material/IsotropicEshelbyTensor.hxx"
#include <array>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <iostream>
#include <type_traits>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/Quantity/qtIO.hxx"
#include "TFEL/Math/stensor.hxx"
#include "TFEL/Math/st2tost2.hxx"
#include "TFEL/Config/TFELTypes.hxx"
#include "TFEL/Material/RambergOsgood.hxx"
#include "TFEL/Material/StiffnessTensor.hxx"
#include "TFEL/Material/OrientationAverages.hxx"
#include "TFEL/Material/InverseLangevinFunction.hxx"
#include "TFEL/Material/PolyCrystalsSlidingSystems.hxx"
#include "TFEL/Material/PowerLawStrainBasedNucleationModel.hxx"
#include "TFEL/Material/HarmonicSumOfNortonHoffViscoplasticFlows.hxx"
#include "WitnessNumericType.hxx"

struct NumericTypeTest final : public tfel::tests::TestCase {
  NumericTypeTest()
      : tfel::tests::TestCase("TFEL/Material", "NumericTypeTest") {
  }  // end of NumericTypeTest
  tfel::tests::TestResult execute() override {
    this->check<float, false>();
    this->check<double, false>();
    this->check<long double, false>();
    this->check<float, true>();
    this->check<double, true>();
    this->check<long double, true>();
    this->checkClass();
    return this->result;
  }  // end of execute
 private:
  /*!
   * \brief check that a class storing a `double` gives the results of `double`
   * for the Eshelby tensors, whose tolerance depends on the numeric type
   */
  void checkClass() {
    using namespace tfel::material::homogenization::elasticity;
    using tfel::tests::Witness;
    // several digits are lost close to the sphere: the results depend on the
    // contraction of the operations made by the compiler, which differs for a
    // class. The use of the tolerance of `float` leads to a difference of
    // about 1e-3.
    const auto check = [this](const auto& w, const auto& d) {
      for (unsigned short i = 0; i != 6; ++i) {
        for (unsigned short j = 0; j != 6; ++j) {
          TFEL_TESTS_ASSERT(std::abs(w(i, j).value - d(i, j)) < 1e-8);
        }
      }
    };
    check(computeAxisymmetricalEshelbyTensor<Witness>(0.3, 1.004),
          computeAxisymmetricalEshelbyTensor<double>(0.3, 1.004));
#ifndef _LIBCPP_VERSION
    check(computeEshelbyTensor<Witness>(0.3, 1, 2, 3),
          computeEshelbyTensor<double>(0.3, 1, 2, 3));
#endif /* _LIBCPP_VERSION */
    this->checkClassInLocalisationTensors<false>();
    this->checkClassInLocalisationTensors<true>();
  }  // end of checkClass
  /*!
   * \brief check that a class storing a `double` gives the results of `double`
   * for the tensors used by the homogenization schemes
   */
  template <bool use_qt>
  void checkClassInLocalisationTensors() {
    using tfel::tests::Witness;
    const auto w = this->computeLocalisationTensors<Witness, use_qt>();
    const auto d = this->computeLocalisationTensors<double, use_qt>();
    for (std::size_t i = 0; i != d.size(); ++i) {
      TFEL_TESTS_ASSERT(std::abs(w[i].value - d[i]) < 1e-10 * std::abs(d[i]));
    }
  }  // end of checkClassInLocalisationTensors
  //! \return some components of the tensors used by the homogenization schemes
  template <typename NumericType, bool use_qt>
  static auto computeLocalisationTensors() {
    using namespace tfel::material::homogenization::elasticity;
    using Types = tfel::config::Types<3u, NumericType, use_qt>;
    using stress = typename Types::stress;
    using length = typename Types::length;
    using real = typename Types::real;
    using Localisator = EllipsoidMeanLocalisator<3u, stress>;
    const auto E0 = stress(1e9);
    const auto Ei = stress(1e8);
    const auto nu0 = real(0.3);
    const auto nui = real(0.2);
    const tfel::math::tvector<3u, real> n = {real(0), real(0), real(1)};
    const auto P = computeAxisymmetricalHillPolarisationTensor<stress>(
        E0, nu0, n, real(2));
    // the first inclusion is almost a sphere
    const auto s = Localisator::Isotropic(E0, nu0, Ei, nui, length(1),
                                          length(1), length(1.0001));
    const auto a = Localisator::Isotropic(E0, nu0, Ei, nui, length(1),
                                          length(1), length(3));
    const auto t = Localisator::TransverseIsotropic(
        E0, nu0, Ei, nui, n, length(1), length(1), length(3));
    return std::array<NumericType, 6>{tfel::math::base_type_cast(P(0, 0)),
                                      tfel::math::base_type_cast(s.first),
                                      tfel::math::base_type_cast(s.second),
                                      tfel::math::base_type_cast(a.first),
                                      tfel::math::base_type_cast(a.second),
                                      tfel::math::base_type_cast(t(0, 0))};
  }  // end of computeLocalisationTensors
  //! \brief minimal description of a set of sliding systems
  struct SlidingSystem {
    static constexpr unsigned short Nss = 1;
  };
  template <typename NumericType, bool use_qt>
  void check() {
    this->checkStiffnessTensor<NumericType, use_qt>();
    this->checkDeviatorDeterminantDerivative<NumericType, use_qt>();
    this->checkFunctionsUsingQuantities<NumericType, use_qt>();
    if constexpr (!use_qt) {
      this->checkSlidingSystems<NumericType>();
      this->checkElementaryFunctions<NumericType>();
    }
  }  // end of check
  template <typename NumericType, bool use_qt>
  void checkStiffnessTensor() {
    using namespace tfel::material;
    using Types = tfel::config::Types<3u, NumericType, use_qt>;
    using real = typename Types::real;
    using stress = typename Types::stress;
    constexpr auto eps = 100 * std::numeric_limits<NumericType>::epsilon();
    const auto E = stress(150000);
    const auto nu = real(0.25);
    typename Types::StiffnessTensor D;
    computeIsotropicStiffnessTensorII<
        3u, StiffnessTensorAlterationCharacteristic::UNALTERED>(D, E, nu);
    // for this Poisson ratio, lambda and mu are equal to 2 * E / 5
    TFEL_TESTS_ASSERT(tfel::math::abs(D(0, 1) - stress(60000)) <
                      eps * stress(60000));
    TFEL_TESTS_ASSERT(tfel::math::abs(D(3, 3) - stress(120000)) <
                      eps * stress(120000));
  }  // end of checkStiffnessTensor
  template <typename NumericType, bool use_qt>
  void checkDeviatorDeterminantDerivative() {
    using Types = tfel::config::Types<1u, NumericType, use_qt>;
    using stress = typename Types::stress;
    using stress2 = tfel::math::result_type<stress, stress, tfel::math::OpMult>;
    constexpr auto eps = 100 * std::numeric_limits<NumericType>::epsilon();
    const auto s =
        typename Types::StressStensor{stress(3), stress(-1), stress(2)};
    auto dJ = tfel::math::stensor<1u, stress2>{};
    tfel::math::computeDeviatorDeterminantDerivative(dJ, s);
    TFEL_TESTS_ASSERT(tfel::math::abs(9 * dJ[0] + stress2(1)) < stress2(eps));
    TFEL_TESTS_ASSERT(tfel::math::abs(9 * dJ[1] - stress2(23)) < stress2(eps));
    TFEL_TESTS_ASSERT(tfel::math::abs(9 * dJ[2] + stress2(22)) < stress2(eps));
  }  // end of checkDeviatorDeterminantDerivative
  /*!
   * \brief check that some functions can be called using numbers and quantities
   */
  template <typename NumericType, bool use_qt>
  void checkFunctionsUsingQuantities() {
    using namespace tfel::material;
    using Types = tfel::config::Types<1u, NumericType, use_qt>;
    using real = typename Types::real;
    using stress = typename Types::stress;
    constexpr auto eps = 100 * std::numeric_limits<NumericType>::epsilon();
    const auto isClose = [](const real a, const real b) {
      constexpr auto e = 100 * std::numeric_limits<NumericType>::epsilon();
      return tfel::math::abs(a - b) < e * tfel::math::abs(b);
    };
    // inverse Langevin function: f = c1 * tan(c2 * y) + c3 * y
    const auto y = real(NumericType(1) / 3);
    const auto c1 = real(1.31446);
    const auto c2 = real(1.58986);
    const auto c3 = real(0.91209);
    const auto [f, df] =
        computeBergstromBoyce1998ApproximateInverseLangevinFunctionAndDerivative(
            y);
    const auto t = real((f - c3 * y) / c1);
    TFEL_TESTS_ASSERT(isClose(df, c1 * c2 * (1 + t * t) + c3));
    // Ramberg-Osgood parameters: log(4) / log(2) and
    // 0.002 * (E / Rp02) * (E / Rp02)
    auto K = real{};
    auto n = real{};
    computeRambergOsgoodParameters(K, n, real(200000), real(200), real(400),
                                   real(NumericType(1) / 125));
    TFEL_TESTS_ASSERT(isClose(n, real(2)));
    TFEL_TESTS_ASSERT(isClose(K, real(2000)));
    // stiffness tensor in axisymmetrical generalised plane strain
    constexpr auto H =
        ModellingHypothesis::AXISYMMETRICALGENERALISEDPLANESTRAIN;
    auto C = typename Types::StiffnessTensor{};
    computeIsotropicStiffnessTensor<
        H, StiffnessTensorAlterationCharacteristic::UNALTERED, stress, real>(
        C, stress(2), real(NumericType(1) / 4));
    TFEL_TESTS_ASSERT(tfel::math::abs(C(0, 0) - stress(NumericType(12) / 5)) <
                      stress(10 * eps));
    TFEL_TESTS_ASSERT(tfel::math::abs(C(0, 1) - stress(NumericType(4) / 5)) <
                      stress(10 * eps));
  }  // end of checkFunctionsUsingQuantities
  /*!
   * \brief check that the elementary functions are evaluated using the numeric
   * type: their results are compared to the ones of the arithmetic operations
   */
  template <typename NumericType>
  void checkElementaryFunctions() {
    using namespace tfel::material;
    constexpr auto eps = 50 * std::numeric_limits<NumericType>::epsilon();
    const auto isClose = [](const NumericType a, const NumericType b) {
      return std::abs(a - b) < eps * std::abs(b);
    };
    const auto A = NumericType(2);
    const auto K = NumericType(3);
    const auto n = NumericType(3);
    const auto r = 1 / K;
    // harmonic sum of two identical flows
    using Array = tfel::math::fsarray<2u, NumericType>;
    const auto [v, dv] =
        computeEquivalentStrainRateAndDerivativeOfHarmonicSumOfNortonHoffViscoplasticFlows<
            2u, NumericType, NumericType, NumericType>(
            Array{A, A}, Array{K, K}, Array{n, n}, NumericType(1));
    TFEL_TESTS_ASSERT(isClose(v, A * r * r * r / 2));
    TFEL_TESTS_ASSERT(isClose(dv, 3 * A * r * r * r / 2));
    TFEL_TESTS_ASSERT(isClose(
        computeEquivalentStrainRateOfHarmonicSumOfNortonHoffViscoplasticFlows<
            2u, NumericType, NumericType, NumericType>(
            Array{A, A}, Array{K, K}, Array{n, n}, NumericType(1)),
        v));
    // nucleation: the strain is lower than its threshold at the beginning
    const auto params =
        PowerLawStrainBasedNucleationModelParameters<NumericType>{
            .fn = A, .en = K, .m = NumericType(2)};
    const auto [F, dF] =
        computePowerLawStrainBasedNucleationModelPorosityIncrementAndDerivative<
            NumericType>(params, 0, 4);
    TFEL_TESTS_ASSERT(isClose(F, A * K * r * r * r / 3));
    TFEL_TESTS_ASSERT(isClose(dF, A * r * r));
    TFEL_TESTS_ASSERT(isClose(
        computePowerLawStrainBasedNucleationModelPorosityIncrement<NumericType>(
            params, 0, 4),
        F));
    // inverse Langevin function: f = c1 * tan(c2 * y) + c3 * y
    const auto c1 = NumericType(1.31446);
    const auto c2 = NumericType(1.58986);
    const auto c3 = NumericType(0.91209);
    const auto [f, df] =
        computeBergstromBoyce1998ApproximateInverseLangevinFunctionAndDerivative(
            r);
    const auto t = (f - c3 * r) / c1;
    TFEL_TESTS_ASSERT(isClose(df, c1 * c2 * (1 + t * t) + c3));
  }  // end of checkElementaryFunctions
  template <typename NumericType>
  void checkSlidingSystems() {
    using SlidingSystems =
        tfel::material::PolyCrystalsSlidingSystems<1u, SlidingSystem,
                                                   NumericType>;
    using StrainStensor = typename SlidingSystems::StrainStensor;
    static_assert(
        std::is_same_v<tfel::math::numeric_type<StrainStensor>, NumericType>);
  }  // end of checkSlidingSystems
};

TFEL_TESTS_GENERATE_PROXY(NumericTypeTest, "NumericTypeTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("NumericType.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
