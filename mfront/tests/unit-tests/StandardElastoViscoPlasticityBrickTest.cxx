/*!
 * \file   StandardElastoViscoPlasticityBrickTest.cxx
 * \brief
 * \author Thomas Helfer
 * \date 02/05/2016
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

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <iostream>
#include <stdexcept>

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"

#include "MFront/InitDSLs.hxx"
#include "MFront/DSLFactory.hxx"
#include "MFront/BehaviourData.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/AbstractBehaviourDSL.hxx"

struct StandardElastoViscoPlasticityBrickTest final
    : public tfel::tests::TestCase {
  StandardElastoViscoPlasticityBrickTest()
      : tfel::tests::TestCase("MFront",
                              "StandardElastoViscoPlasticityBrickTest") {
    mfront::initDSLs();
  }  // end of StandardElastoViscoPlasticityBrickTest

  tfel::tests::TestResult execute() override {
    // young is automatically declared and associated with the YoungModulus
    // glossary name
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@MaterialProperty stress young;\n");
    this->check(
        "@MaterialProperty stress young;\n"
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n");
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@MaterialProperty stress E;\n"
        "E.setGlossaryName(\"YoungModulus\");");
    // nu is automatically declared and associated with the PoissonRatio
    // glossary name
    this->check(
        "@MaterialProperty stress nu;\n"
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n");
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@MaterialProperty stress nu;\n");
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@MaterialProperty stress n;\n"
        "n.setGlossaryName(\"PoissonRatio\");");
    // defining the elastic properties in the brick in not compatible with the
    // use of @RequireStiffnessTensor, @ElasticMaterialProperties,
    // @ComputeStiffnessTensor
    this->check(
        "@ElasticMaterialProperties {110e9,0.3};\n"
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n");
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@ElasticMaterialProperties {110e9,0.3};\n");
    this->check(
        "@RequireStiffnessTensor;\n"
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n");
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@RequireStiffnessTensor;\n");
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@ComputeStiffnessTensor{110e9,0.3};\n");
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "stress_potential : Hooke{\n"
        "young_modulus:150e9,\n"
        "poisson_ratio:0.3\n"
        "}\n"
        "};\n"
        "@ComputeStiffnessTensor{110e9,0.3};\n");
    // a stress potential must be defined
    this->check(
        "@Brick StandardElastoViscoPlasticity{\n"
        "};\n");
    this->checkInitialGuess();
    return this->result;
  }

 private:
  //! \brief checks when the brick computes an initial guess of the increments
  void checkInitialGuess() {
    const auto getPredictor = [](const std::string& criterion,
                                 const std::string& mode,
                                 const std::string& code = "") {
      auto dsl = std::dynamic_pointer_cast<mfront::AbstractBehaviourDSL>(
          mfront::DSLFactory::getDSLFactory().createNewDSL(
              "Implicit", {{"compatibility_mode", mode}}));
      dsl->analyseString(
          "@Behaviour InitialGuess;\n"
          "@OrthotropicBehaviour<Pipe>;\n"
          "@Brick StandardElastoViscoPlasticity{\n"
          "stress_potential : \"Hooke\" {\n"
          "young_modulus : 150e9, poisson_ratio : 0.3\n"
          "},\n"
          "inelastic_flow : \"Plastic\" {\n"
          "criterion : " +
          criterion +
          ",\n"
          "isotropic_hardening : \"Linear\" {R0 : 150e6}\n"
          "}\n"
          "};\n" +
          code);
      dsl->endsInputFileProcessing();
      const auto& d = dsl->getBehaviourDescription().getBehaviourData(
          tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS);
      return d.hasCode(mfront::BehaviourData::ComputePredictor)
                 ? d.getCode(mfront::BehaviourData::ComputePredictor, "", false)
                 : std::string{};
    };
    const auto contains = [](const std::string& s, const char* const w) {
      return s.find(w) != std::string::npos;
    };
    const auto mises = std::string{"\"Mises\""};
    const auto p = getPredictor(mises, "future");
    TFEL_TESTS_ASSERT(contains(p, "this->deel = this->deto;"));
    TFEL_TESTS_ASSERT(contains(p, "mfront_correct"));
    TFEL_TESTS_ASSERT(getPredictor(mises, "5.2.0").empty());
    const auto prager =
        mises + ",\nkinematic_hardening : \"Prager\" {C : 15e9}";
    TFEL_TESTS_ASSERT(
        contains(getPredictor(prager, "future"), "mfront_correct"));
    // no initial guess if the user adds an inelastic strain
    const auto x = std::string{"@StateVariable real x;\n"};
    TFEL_TESTS_ASSERT(contains(
        getPredictor(mises, "future", x + "@Integrator{\nfx -= dt;\n}\n"),
        "mfront_correct"));
    TFEL_TESTS_ASSERT(
        getPredictor(mises, "future",
                     x + "@Integrator{\nfeel += dx * Stensor::Id();\n}\n")
            .empty());
    // the elastic prediction is not corrected with the other criteria nor with
    // the DRS kinematic hardening rule
    const auto drs =
        mises +
        ",\nkinematic_hardening : \"DRS\" {C : 15e9, D : 1e2, f : 1e-4, "
        "a0 : 1e-3, m : 3, Ec : {0.33, 0.33, 0.33, 1, 1, 1}, "
        "Rs : {0.33, 0.63, 0.33, 1, 1, 1}, Rd : {0.33, 0.33, 0.33, 1, 1, 1}}";
    for (const auto& c :
         {std::string{"\"Drucker 1949\" {c : 1.285}"},
          std::string{"\"Hill\" {F : 0.371, G : 0.629, H : 4.052, L : 1.5, M : "
                      "1.5, N : 1.5}"},
          drs}) {
      const auto p2 = getPredictor(c, "future");
      TFEL_TESTS_ASSERT(contains(p2, "this->deel = this->deto;"));
      TFEL_TESTS_ASSERT(!contains(p2, "mfront_correct"));
      TFEL_TESTS_ASSERT(getPredictor(c, "5.2.0").empty());
    }
  }  // end of checkInitialGuess
  void check(const std::string& s) {
    auto& f = mfront::DSLFactory::getDSLFactory();
    auto dsl = f.createNewDSL("Implicit");
    try {
      dsl->analyseString(s);
    } catch (std::runtime_error& e) {
      TestCase::registerResult("analysing '" + s +
                                   "' "
                                   "has thrown as expected "
                                   "(" +
                                   std::string(e.what()) + ")",
                               true);
      return;
    }
    TestCase::registerResult(
        "analysing '" + s + "' did *not* throw as expected", false);
  }
};

TFEL_TESTS_GENERATE_PROXY(StandardElastoViscoPlasticityBrickTest,
                          "StandardElastoViscoPlasticityBrickTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("StandardElastoViscoPlasticityTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
