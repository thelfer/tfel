/*!
 * \file   mfront/tests/behaviours/generic/FinalStateAsInitialEstimateTest.cxx
 * \brief  This file tests the use of the state variables given at the end of
 * the time step as initial estimate, when the calling solver requests it: the
 * results shall not depend on those values.
 * \author Tristan Chenaille
 * \date   31/12/2026
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights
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
#include <array>
#include <limits>
#include <string>
#include <vector>
#include <cstdlib>
#include <iostream>
#include <algorithm>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/System/ExternalLibraryManager.hxx"
#include "MFront/GenericBehaviour/BehaviourData.h"

struct FinalStateAsInitialEstimateTest final : public tfel::tests::TestCase {
  FinalStateAsInitialEstimateTest()
      : tfel::tests::TestCase("MFront/GenericBehaviour",
                              "FinalStateAsInitialEstimateTest"),
        library([] {
          const auto e = ::getenv("MFrontGenericBehavioursBuildPath");
          return e == nullptr ? std::string{} : e;
        }()) {}  // end of FinalStateAsInitialEstimateTest

  tfel::tests::TestResult execute() override {
    const auto e = std::vector<double>{4e-3, -1e-3, -1e-3, 2e-3, 0, 1e-3};
    const auto F =
        std::vector<double>{1.004, 0.999, 0.999, 2e-3, 0, 1e-3, 0, 0, 3e-4};
    // analytical jacobian
    this->check("FinalStateAsInitialEstimateTest", std::vector<double>(6), e,
                19);
    // numerical jacobian, finite strain
    this->check("FinalStateAsInitialEstimateTest2", {1, 1, 1, 0, 0, 0, 0, 0, 0},
                F, 7);
    // StandardElastoViscoPlasticity brick. The computation of the eigenvalues
    // of a stress which is not finite is an error in debug mode
    this->check("FinalStateAsInitialEstimateTest3", std::vector<double>(6), e,
                7, false);
    this->checkRequest();
    this->checkDecreasingCumulatedStrain();
    this->checkOppositeIncrement();
    this->checkFailureAfterFracture();
    this->checkStatus();
    return this->result;
  }  // end of execute

 private:
  //! \brief results of an integration
  struct Results {
    //! \brief status
    int status;
    //! \brief stress, consistent tangent operator, internal state variables
    std::array<std::vector<double>, 3> values;
  };  // end of struct Results
  /*!
   * \brief integrate a behaviour
   * \param[in] n: name of the behaviour
   * \param[in] g0: gradients at the beginning of the time step
   * \param[in] g1: gradients at the end of the time step
   * \param[in] sig0: stress at the beginning of the time step
   * \param[in] isvs0: state variables at the beginning of the time step
   * \param[in] isvs1: state variables given at the end of the time step
   * \param[in] request: true if the resolution shall start from `isvs1`
   */
  Results integrate(const std::string& n,
                    const std::vector<double>& g0,
                    const std::vector<double>& g1,
                    const std::vector<double>& sig0,
                    const std::vector<double>& isvs0,
                    const std::vector<double>& isvs1,
                    const bool request = true) const {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    const auto f =
        elm.getGenericBehaviourFunction(this->library, n + "_Tridimensional");
    auto r = Results{};
    auto& [sig, K, isvs] = r.values;
    sig.resize(6);
    K.resize(6 * g0.size());
    K[0] = request ? 1004 : 4;
    isvs = isvs1;
    const auto T = 293.15;
    const auto rho = 1.;
    auto rdt = 1.;
    auto v = 0.;
    auto psi_s0 = 0.;
    auto psi_d0 = 0.;
    auto psi_s1 = 0.;
    auto psi_d1 = 0.;
    auto d = mfront_gb_BehaviourData{};
    d.dt = 1;
    d.K = K.data();
    d.rdt = &rdt;
    d.speed_of_sound = &v;
    d.s0 = {g0.data(),    sig0.data(), &rho,    nullptr,
            isvs0.data(), &psi_s0,     &psi_d0, &T};
    d.s1 = {g1.data(),   sig.data(), &rho,    nullptr,
            isvs.data(), &psi_s1,    &psi_d1, &T};
    r.status = f(&d);
    return r;
  }  // end of integrate
  /*!
   * \brief check that the results of a loading and of an unloading do not
   * depend on the given final state
   * \param[in] n: name of the behaviour
   * \param[in] g0: gradients at the beginning of the loading
   * \param[in] g1: largest gradients
   * \param[in] size: number of values of the state variables
   * \param[in] non_finite_stress: true if states leading to a stress which is
   * not finite are tested
   */
  void check(const std::string& n,
             const std::vector<double>& g0,
             const std::vector<double>& g1,
             const std::size_t size,
             const bool non_finite_stress = true) {
    // loading, up to a given fraction of the final gradients, followed by a
    // partial unloading. After a small loading, the null state is close to the
    // solution of the unloading
    for (const auto f : {1., 0.05}) {
      auto g = g1;
      auto gu = g1;
      for (std::size_t i = 0; i != g1.size(); ++i) {
        g[i] = g0[i] + f * (g1[i] - g0[i]);
        gu[i] = g0[i] + f * (g1[i] - g0[i]) / 20;
      }
      const auto r = this->check(n, g0, g, std::vector<double>(6),
                                 std::vector(size, 0.), non_finite_stress);
      this->check(n, g, gu, r.values[0], r.values[2], non_finite_stress);
    }
  }  // end of check
  //! \brief check a time step and return its results
  Results check(const std::string& n,
                const std::vector<double>& g0,
                const std::vector<double>& g1,
                const std::vector<double>& sig0,
                const std::vector<double>& isvs0,
                const bool non_finite_stress) {
    const auto size = isvs0.size();
    // first iteration of the calling solver
    const auto reference = this->integrate(n, g0, g1, sig0, isvs0, isvs0);
    TFEL_TESTS_ASSERT(reference.status == 1);
    const auto compare = [&](const std::vector<double>& isvs1,
                             const double eps) {
      const auto r = this->integrate(n, g0, g1, sig0, isvs0, isvs1);
      TFEL_TESTS_ASSERT(r.status == 1);
      for (std::size_t i = 0; i != r.values.size(); ++i) {
        const auto& a = r.values[i];
        const auto& b = reference.values[i];
        auto max = 0.;
        auto error = 0.;
        for (std::size_t j = 0; j != a.size(); ++j) {
          max = std::max(max, std::abs(b[j]));
          error = std::max(error, std::abs(a[j] - b[j]));
        }
        TFEL_TESTS_ASSERT(error <= eps * max);
      }
    };
    // next iterations: the given state is the solution or close to it
    const auto& isvs = reference.values[2];
    for (const auto c : {1., 1.01, 0.5}) {
      auto isvs1 = isvs;
      for (auto& v : isvs1) {
        v *= c;
      }
      compare(isvs1, 1e-8);
    }
    // meaningless states
    for (const auto v : {0., 1., -1.e3}) {
      compare(std::vector<double>(size, v), 1e-8);
    }
    if (non_finite_stress) {
      for (const auto v : {1e300, std::numeric_limits<double>::quiet_NaN()}) {
        compare(std::vector<double>(size, v), 1e-8);
      }
    }
    return reference;
  }  // end of check
  /*!
   * \brief the given final state is only used if the behaviour supports it and
   * if the calling solver requests it
   */
  void checkRequest() {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    const auto z = std::vector<double>(6);
    const auto e = std::vector<double>{4e-3, -1e-3, -1e-3, 2e-3, 0, 1e-3};
    const auto isvs0 = std::vector<double>(7);
    for (const auto& [n, supported] :
         {std::pair{"FinalStateAsInitialEstimateTest3", true},
          std::pair{"FinalStateAsInitialEstimateTest6", false}}) {
      TFEL_TESTS_ASSERT(
          elm.contains(this->library, std::string{n} + "_Tridimensional" +
                                          "_usesFinalStateAsInitialEstimate"));
      const auto reference = this->integrate(n, z, e, z, isvs0, isvs0, false);
      TFEL_TESTS_ASSERT(reference.status == 1);
      auto isvs1 = reference.values[2];
      for (auto& v : isvs1) {
        v *= 1.01;
      }
      const auto r1 = this->integrate(n, z, e, z, isvs0, isvs1, false);
      TFEL_TESTS_ASSERT(r1.values == reference.values);
      const auto r2 = this->integrate(n, z, e, z, isvs0, isvs1, true);
      TFEL_TESTS_ASSERT((r2.values == reference.values) == !supported);
    }
  }  // end of checkRequest
  //! \brief an estimate in which the cumulated strain decreases is not used
  void checkDecreasingCumulatedStrain() {
    const auto n = "FinalStateAsInitialEstimateTest3";
    const auto z = std::vector<double>(6);
    const auto e = std::vector<double>{1.2e-3, -3e-4, -3e-4, 6e-4, 0, 3e-4};
    const auto isvs0 = std::vector<double>(7);
    const auto reference = this->integrate(n, z, e, z, isvs0, isvs0);
    TFEL_TESTS_ASSERT(reference.status == 1);
    auto isvs1 = reference.values[2];
    TFEL_TESTS_ASSERT(isvs1[6] > 0);
    isvs1[6] = -isvs1[6];
    const auto r = this->integrate(n, z, e, z, isvs0, isvs1);
    TFEL_TESTS_ASSERT(r.status == 1);
    TFEL_TESTS_ASSERT(r.values == reference.values);
  }  // end of checkDecreasingCumulatedStrain
  /*!
   * \brief an elastic estimate, computed for an increment in the opposite
   * direction, shall not lead to a solution in which the equivalent plastic
   * strain decreases. This variable has no glossary name in this behaviour.
   */
  void checkOppositeIncrement() {
    const auto n = "JohnsonCook_s";
    const auto z = std::vector<double>(6);
    const auto isvs0 = std::vector<double>(7);
    const auto strain = [](const double e) {
      return std::vector<double>{e, -e / 2, -e / 2, 0, 0, 0};
    };
    // loading up to the plastic flow
    const auto g0 = strain(2e-3);
    const auto r0 = this->integrate(n, z, g0, z, isvs0, isvs0);
    TFEL_TESTS_ASSERT(r0.status == 1);
    const auto& sig0 = r0.values[0];
    const auto& isvs = r0.values[2];
    for (const auto& [de, f] : {std::pair{3e-4, -3}, std::pair{2e-4, -4}}) {
      const auto g1 = strain(2e-3 + de);
      const auto reference = this->integrate(n, g0, g1, sig0, isvs, isvs);
      const auto estimate =
          this->integrate(n, g0, strain(2e-3 + f * de), sig0, isvs, isvs);
      const auto r = this->integrate(n, g0, g1, sig0, isvs, estimate.values[2]);
      TFEL_TESTS_ASSERT(reference.status == 1);
      TFEL_TESTS_ASSERT(estimate.status == 1);
      TFEL_TESTS_ASSERT(r.status == 1);
      TFEL_TESTS_ASSERT(r.values[2][6] > isvs[6]);
      TFEL_TESTS_ASSERT(std::abs(r.values[0][0] - reference.values[0][0]) <
                        1e-8 * std::abs(reference.values[0][0]));
    }
  }  // end of checkOppositeIncrement
  /*!
   * \brief the `broken` variable, set by a resolution which fails afterwards,
   * is restored
   */
  void checkFailureAfterFracture() {
    const auto n = "FinalStateAsInitialEstimateTest4";
    const auto z = std::vector<double>(6);
    // elastic strain, porosity, equivalent plastic strain, broken
    const auto isvs0 = std::vector<double>{0, 0, 0, 0, 0, 0, 0.0975, 0, 0};
    const auto integrate = [&](const double f,
                               const std::vector<double>& isvs1) {
      const auto e = std::vector<double>{4 * f, -f, -f, 2 * f, 0, f};
      return this->integrate(n, z, e, z, isvs0, isvs1);
    };
    const auto previous = integrate(8e-4, isvs0);
    const auto reference = integrate(8.5e-4, isvs0);
    const auto r = integrate(8.5e-4, previous.values[2]);
    TFEL_TESTS_ASSERT(previous.values[2][8] < 0.5);
    TFEL_TESTS_ASSERT(reference.values[2][8] > 0.5);
    TFEL_TESTS_ASSERT(r.status == 1);
    TFEL_TESTS_ASSERT(r.values == reference.values);
  }  // end of checkFailureAfterFracture
  /*!
   * \brief the resolution started from the solution of a larger increment
   * changes the status of the material, which is restored
   */
  void checkStatus() {
    const auto n = "FinalStateAsInitialEstimateTest5";
    const auto z = std::vector<double>(6);
    // elastic strain, equivalent plastic strain, consolidation pressure. The
    // material is initially compressed
    const auto eel = -4e-4;
    const auto isvs0 = std::vector<double>{eel, eel, eel, 0, 0, 0, 0, 2.015e5};
    const auto integrate = [&](const double f,
                               const std::vector<double>& isvs1) {
      const auto e =
          std::vector<double>{-0.024 * f, 0, -0.004 * f, 0.02 * f, 0, 0};
      return this->integrate(n, z, e, z, isvs0, isvs1);
    };
    const auto reference = integrate(1, isvs0);
    TFEL_TESTS_ASSERT(reference.status == 1);
    TFEL_TESTS_ASSERT(reference.values[2][6] > 1e-2);
    for (const auto f : {1.1, 1.5}) {
      const auto r = integrate(1, integrate(f, isvs0).values[2]);
      TFEL_TESTS_ASSERT(r.status == 1);
      for (std::size_t i = 0; i != 6; ++i) {
        TFEL_TESTS_ASSERT(std::abs(r.values[0][i] - reference.values[0][i]) <
                          1e-6 * std::abs(reference.values[0][0]));
      }
    }
  }  // end of checkStatus
  //! \brief path to the library
  const std::string library;
};  // end of struct FinalStateAsInitialEstimateTest

TFEL_TESTS_GENERATE_PROXY(FinalStateAsInitialEstimateTest,
                          "FinalStateAsInitialEstimateTest");

int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("FinalStateAsInitialEstimateTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
