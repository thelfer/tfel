/*!
 * \file   mfront/tests/behaviours/generic/NumericTypeTest.cxx
 * \brief  This file tests the behaviours and the models of the `generic`
 * interface using the numeric type given by the `@NumericType` keyword.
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

#include <cmath>
#include <array>
#include <limits>
#include <string>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/System/ExternalLibraryManager.hxx"
#include "MFront/GenericBehaviour/BehaviourData.h"

/*!
 * \brief data of a material point for the tridimensional modelling hypothesis
 * \tparam BehaviourData: structure given to the behaviour
 * \tparam NumericType: numeric type
 */
template <typename BehaviourData, typename NumericType>
struct MaterialPoint {
  MaterialPoint() {
    this->d.error_message = this->error_message.data();
    this->d.dt = 1;
    this->d.K = this->K.data();
    this->d.rdt = &(this->rdt);
    this->d.speed_of_sound = &(this->speed_of_sound);
    this->d.s0.gradients = this->e0.data();
    this->d.s0.thermodynamic_forces = this->s0.data();
    this->d.s0.mass_density = &(this->mass_density);
    this->d.s0.material_properties = &(this->young);
    this->d.s0.internal_state_variables = &(this->isv0);
    this->d.s0.stored_energy = &(this->stored_energy0);
    this->d.s0.dissipated_energy = &(this->dissipated_energy0);
    this->d.s0.external_state_variables = &(this->T);
    this->d.s1.gradients = this->e1.data();
    this->d.s1.thermodynamic_forces = this->s1.data();
    this->d.s1.mass_density = &(this->mass_density);
    this->d.s1.material_properties = &(this->young);
    this->d.s1.internal_state_variables = &(this->isv1);
    this->d.s1.stored_energy = &(this->stored_energy1);
    this->d.s1.dissipated_energy = &(this->dissipated_energy1);
    this->d.s1.external_state_variables = &(this->T);
  }
  MaterialPoint(MaterialPoint&&) = delete;
  MaterialPoint(const MaterialPoint&) = delete;
  MaterialPoint& operator=(MaterialPoint&&) = delete;
  MaterialPoint& operator=(const MaterialPoint&) = delete;
  ~MaterialPoint() = default;
  std::array<NumericType, 6> e0 = {};
  std::array<NumericType, 6> e1 = {};
  std::array<NumericType, 6> s0 = {};
  std::array<NumericType, 6> s1 = {};
  std::array<NumericType, 36> K = {};
  NumericType young = 0;
  NumericType isv0 = 0;
  NumericType isv1 = 0;
  NumericType T = 293;
  NumericType mass_density = 1;
  NumericType rdt = 1;
  NumericType speed_of_sound = 0;
  NumericType stored_energy0 = 0;
  NumericType stored_energy1 = 0;
  NumericType dissipated_energy0 = 0;
  NumericType dissipated_energy1 = 0;
  std::array<char, 512> error_message = {};
  BehaviourData d;
};  // end of struct MaterialPoint

struct NumericTypeTest final : public tfel::tests::TestCase {
  NumericTypeTest()
      : tfel::tests::TestCase("MFront/GenericBehaviour", "NumericTypeTest"),
        behaviours(getLibrary("MFrontNumericTypeBehavioursBuildPath")),
        models(getLibrary("MFrontNumericTypeModelsBuildPath")) {
  }  // end of NumericTypeTest

  tfel::tests::TestResult execute() override {
    this->checkDescription(this->behaviours, "NumericTypeBehaviourTest_");
    this->checkDescription(this->models, "NumericTypeModelTest_");
    this->checkReaders();
    this->check<mfront_gb_BehaviourData, double>("Double");
    this->check<mfront_gb_BehaviourData_float, float>("Float");
    this->check<mfront_gb_BehaviourData_long_double, long double>("LongDouble");
    return this->result;
  }  // end of execute

 private:
  //! \return the path to a library, given by an environment variable
  static std::string getLibrary(const char* const n) {
    const auto* const e = ::getenv(n);
    return e == nullptr ? std::string{} : e;
  }  // end of getLibrary

  /*!
   * \return if two values are equal up to the precision of the numeric type: a
   * function making its computations with less digits can't satisfy this
   * criterion.
   */
  template <typename NumericType>
  static bool isClose(const NumericType v, const NumericType r) {
    return std::abs(v - r) <=
           8 * std::numeric_limits<NumericType>::epsilon() * std::abs(r);
  }  // end of isClose

  //! \return the version of the interface of a behaviour or of a model
  static unsigned short getAPIVersion(const std::string& l,
                                      const std::string& n) {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    return *(static_cast<const unsigned short*>(
        elm.getSymbolAddress(l, n + "_api_version")));
  }  // end of getAPIVersion

  /*!
   * \brief check that the functions associated with a behaviour are only given
   * to a calling code using `double` if they use this type
   */
  void checkReaders() {
    using tfel::system::ExternalLibraryManager;
    auto& elm = ExternalLibraryManager::getExternalLibraryManager();
    const auto check = [this](const auto& get) {
      TFEL_TESTS_CHECK(get("NumericTypeBehaviourTest_Double") != nullptr);
      TFEL_TESTS_CHECK_THROW(get("NumericTypeBehaviourTest_Float"),
                             std::runtime_error);
      TFEL_TESTS_CHECK_THROW(get("NumericTypeBehaviourTest_LongDouble"),
                             std::runtime_error);
    };
    const auto h = std::string{"Tridimensional"};
    check([&](const std::string& n) {
      return elm.getGenericBehaviourInitializeFunction(this->behaviours, n, h,
                                                       "StressFromPressure");
    });
    check([&](const std::string& n) {
      return elm.getGenericBehaviourPostProcessingFunction(this->behaviours, n,
                                                           h, "Pressure");
    });
    const auto check_rotation = [&](const auto& get, const std::string& r) {
      check([&](const std::string& n) {
        return (elm.*get)(this->behaviours, n + "_" + h + "_rotate" + r);
      });
    };
    using ELM = ExternalLibraryManager;
    check_rotation(&ELM::getGenericBehaviourRotateGradientsFunction,
                   "Gradients");
    check_rotation(&ELM::getGenericBehaviourRotateArrayOfGradientsFunction,
                   "ArrayOfGradients");
    check_rotation(&ELM::getGenericBehaviourRotateThermodynamicForcesFunction,
                   "ThermodynamicForces");
    check_rotation(
        &ELM::getGenericBehaviourRotateArrayOfThermodynamicForcesFunction,
        "ArrayOfThermodynamicForces");
    check_rotation(&ELM::getGenericBehaviourRotateTangentOperatorBlocksFunction,
                   "TangentOperatorBlocks");
    check_rotation(
        &ELM::getGenericBehaviourRotateArrayOfTangentOperatorBlocksFunction,
        "ArrayOfTangentOperatorBlocks");
  }  // end of checkReaders

  void checkDescription(const std::string& l, const std::string& n) {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    TFEL_TESTS_CHECK_EQUAL(elm.getNumericType(l, n + "Double"), "double");
    TFEL_TESTS_CHECK_EQUAL(elm.getNumericType(l, n + "Float"), "float");
    TFEL_TESTS_CHECK_EQUAL(elm.getNumericType(l, n + "LongDouble"),
                           "long double");
    // a calling code which only knows the functions using `double` refuses
    // the other ones
    TFEL_TESTS_CHECK_EQUAL(getAPIVersion(l, n + "Double"), 1);
    TFEL_TESTS_CHECK_EQUAL(getAPIVersion(l, n + "Float"), 2);
    TFEL_TESTS_CHECK_EQUAL(getAPIVersion(l, n + "LongDouble"), 2);
    const auto h = std::string{"_Tridimensional"};
    TFEL_TESTS_CHECK(elm.getGenericBehaviourFunction(l, n + "Double" + h) !=
                     nullptr);
    TFEL_TESTS_CHECK_THROW(elm.getGenericBehaviourFunction(l, n + "Float" + h),
                           std::runtime_error);
    TFEL_TESTS_CHECK_THROW(
        elm.getGenericBehaviourFunction(l, n + "LongDouble" + h),
        std::runtime_error);
  }  // end of checkDescription

  template <typename BehaviourData, typename NumericType>
  void check(const std::string& n) {
    this->checkBehaviour<BehaviourData, NumericType>(
        "NumericTypeBehaviourTest_" + n + "_Tridimensional");
    this->checkModel<BehaviourData, NumericType>("NumericTypeModelTest_" + n +
                                                 "_Tridimensional");
  }  // end of check

  template <typename BehaviourData, typename NumericType>
  void checkBehaviour(const std::string& n) {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    const auto f = reinterpret_cast<int (*)(BehaviourData* const)>(
        elm.getSymbolAddress(this->behaviours, n));
    auto p = MaterialPoint<BehaviourData, NumericType>{};
    p.young = 150e9f;
    p.isv0 = NumericType(1) / 7;
    p.isv1 = p.isv0;
    for (std::size_t i = 0; i != 6; ++i) {
      p.e1[i] = NumericType(i + 1) / 3000;
    }
    // integration, with the computation of the consistent tangent operator
    p.K[0] = 4;
    TFEL_TESTS_CHECK_EQUAL(f(&(p.d)), 1);
    const auto damage = p.isv0 + NumericType(1) / 3;
    const auto E = p.young / 2 / (1 + damage);
    TFEL_TESTS_CHECK(isClose(p.isv1, damage));
    auto energy = NumericType{};
    for (std::size_t i = 0; i != 6; ++i) {
      const auto Ei = i == 2 ? 3 * E : E;
      TFEL_TESTS_CHECK(isClose(p.s1[i], Ei * p.e1[i]));
      energy += Ei * p.e1[i] * p.e1[i] / 2;
      for (std::size_t j = 0; j != 6; ++j) {
        TFEL_TESTS_CHECK(isClose(p.K[6 * i + j], i == j ? Ei : 0));
      }
    }
    TFEL_TESTS_CHECK(isClose(p.stored_energy1, energy));
    // post-processing
    const auto pressure =
        reinterpret_cast<int (*)(NumericType* const, BehaviourData* const)>(
            elm.getSymbolAddress(this->behaviours,
                                 n + "_PostProcessing_Pressure"));
    auto pr = NumericType{};
    p.s0 = p.s1;
    p.e0 = p.e1;
    p.isv0 = p.isv1;
    TFEL_TESTS_CHECK_EQUAL(pressure(&pr, &(p.d)), 0);
    TFEL_TESTS_CHECK(isClose(pr, (p.s1[0] + p.s1[1] + p.s1[2]) / 3));
    // initialize function
    const auto initialize = reinterpret_cast<int (*)(BehaviourData* const,
                                                     const NumericType* const)>(
        elm.getSymbolAddress(this->behaviours,
                             n + "_InitializeFunction_StressFromPressure"));
    pr = 100;
    TFEL_TESTS_CHECK_EQUAL(initialize(&(p.d), &pr), 0);
    TFEL_TESTS_CHECK(isClose(p.s1[0], NumericType(100) / 3));
    // rotation of the gradients: a quarter turn around the third axis
    const auto rotate =
        reinterpret_cast<void (*)(NumericType* const, const NumericType* const,
                                  const NumericType* const)>(
            elm.getSymbolAddress(this->behaviours, n + "_rotateGradients"));
    const auto r = std::array<NumericType, 9>{0, -1, 0, 1, 0, 0, 0, 0, 1};
    auto e = std::array<NumericType, 6>{};
    rotate(e.data(), p.e1.data(), r.data());
    TFEL_TESTS_CHECK(isClose(e[0], p.e1[1]));
    TFEL_TESTS_CHECK(isClose(e[1], p.e1[0]));
    TFEL_TESTS_CHECK(isClose(e[2], p.e1[2]));
  }  // end of checkBehaviour

  template <typename BehaviourData, typename NumericType>
  void checkModel(const std::string& n) {
    auto& elm =
        tfel::system::ExternalLibraryManager::getExternalLibraryManager();
    const auto f = reinterpret_cast<int (*)(BehaviourData* const)>(
        elm.getSymbolAddress(this->models, n));
    auto p = MaterialPoint<BehaviourData, NumericType>{};
    p.isv0 = NumericType(1) / 7;
    TFEL_TESTS_CHECK_EQUAL(f(&(p.d)), 1);
    const auto x = p.isv0 + std::exp(-p.T / 1024) / 6 + NumericType(1) / 4;
    TFEL_TESTS_CHECK(isClose(p.isv1, x));
  }  // end of checkModel

  //! \brief path to the library containing the behaviours
  const std::string behaviours;
  //! \brief path to the library containing the models
  const std::string models;
};  // end of struct NumericTypeTest

TFEL_TESTS_GENERATE_PROXY(NumericTypeTest, "NumericTypeTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("NumericTypeBehaviourTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
