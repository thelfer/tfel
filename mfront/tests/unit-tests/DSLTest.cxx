/*!
 * \file   DSLTest.cxx
 * \brief
 * \author Thomas Helfer
 * \date 04/09/2015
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

#include <string>
#include <vector>
#include <memory>
#include <cstdlib>
#include <iostream>
#include <algorithm>
#include <stdexcept>

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Utilities/CxxTokenizer.hxx"

#include "MFront/InitDSLs.hxx"
#include "MFront/MFrontBase.hxx"
#include "MFront/DSLFactory.hxx"
#include "MFront/AbstractBehaviourDSL.hxx"
#include "MFront/BehaviourDescription.hxx"

struct DSLTest final : public tfel::tests::TestCase {
  DSLTest() : tfel::tests::TestCase("MFront", "DSLTest") {}  // end of DSLTest

  tfel::tests::TestResult execute() override {
    // test of @Author keyword handling
    this->check("DefaultDSL", "@Author te @st1;");
    // test of @Date keyword handling
    this->check("DefaultDSL", "@Date 2/@1/2015;");
    // test of @Material keyword handling
    this->check("DefaultDSL", "@Material 1_;");
    // multiple call to @Material
    this->check("DefaultDSL",
                "@Material m;"
                "@Material m2;");
    // multiple call to @Material
    this->check("DefaultDSL",
                "@Material m;"
                "@Material m2;");
    // unknown modelling hypothesis
    this->check("DefaultDSL", "@ModellingHypothesis PlaneStran;");
    this->check("DefaultDSL", "@ModellingHypotheses {PlaneStrain,PlaneStess};");
    // invalid variable names
    this->check("DefaultDSL", "@StateVariable real 12a;");
    this->check("DefaultDSL", "@StateVariable real @12a;");
    this->check("DefaultDSL", "@StateVariable real -12a;");
    this->check("DefaultDSL", "@StateVariable real \"-12a\";");
    this->check("DefaultDSL", "@StateVariable real '1';");
    for (const auto& dsl : {"MaterialLaw", "Model"}) {
      this->check(dsl, "@Input 12a;");
      this->check(dsl, "@Input @12a;");
      this->check(dsl, "@Input -12a;");
      this->check(dsl, "@Input \"-12a\";");
      this->check(dsl, "@Input '1';");
    }
    // invalid state variable declarations
    this->check("DefaultDSL", "@StateVariable stress a, stress b;");
    // duplicated variables names
    this->check("DefaultDSL",
                "@MaterialProperty real v;"
                "@StateVariable real v;");
    this->check("DefaultDSL",
                "@MaterialProperty real v;"
                "@StaticVariable   real v = 1;",
                "name 'v' already");
    this->check("DefaultDSL",
                "@MaterialProperty real v;"
                "@Parameter v = 12;");
    for (const auto& r :
         {"eto", "sig", "deto", "T", "dT", "dt", "computeThermodynamicForces",
          "computeFinalThermodynamicForces", "temperature", "stress",
          "strain"}) {
      for (const auto& t :
           {"MaterialProperty", "StateVariable", "AuxiliaryStateVariable",
            "ExternalStateVariable"}) {
        this->check("DefaultDSL",
                    "@" + std::string(t) + " real " + std::string(r) + ";");
      }
      this->check("DefaultDSL",
                  "@StaticVariable real " + std::string(r) + " = 1;",
                  "name '" + std::string(r) + "' already");
      this->check("DefaultDSL", "@Parameter " + std::string(r) + ";");
    }
    for (const auto& t : {"MaterialProperty", "StateVariable",
                          "AuxiliaryStateVariable", "ExternalStateVariable"}) {
      this->check("Implicit", "@" + std::string(t) + " real eel;");
      this->check("RungeKutta", "@" + std::string(t) + " real eel;");
    }
    this->check("Implicit", "@StaticVariable real eel = 1;",
                "name 'eel' already");
    this->check("RungeKutta", "@StaticVariable real eel = 1;",
                "name 'eel' already");
    this->check("DefaultDSL",
                "@RequireStiffnessTensor;"
                "@MaterialProperty real D;",
                "name 'D' already");
    for (const auto& dsl : {"MaterialLaw", "Model"}) {
      this->check(dsl,
                  "@Input a;"
                  "@Input a;");
    }
    // unknown state variable method test
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "a.setGlossaryName(\"test\");");
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "a.setEntryName(\"?test\");");
    // multiple glossary/entry name definition
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "a.setGlossaryName(\"Temperature\");");
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "@StateVariable real b;"
                "a.setGlossaryName(\"Porosity\");"
                "b.setGlossaryName(\"Porosity\");");
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "@StateVariable real b;"
                "a.setEntryName(\"Porosity\");"
                "b.setEntryName(\"Porosity\");");
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "@StateVariable real b;"
                "a.setEntryName(\"InternalPorosityPressure\");"
                "b.setEntryName(\"InternalPorosityPressure\");");
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "a.setGlossaryName(\"Porosity\");"
                "a.setGlossaryName(\"AxialGrowth\");");
    this->check("DefaultDSL",
                "@StateVariable real a;"
                "a.setEntryName(\"InternalPorosityPressure\");"
                "a.setEntryName(\"InternalPorosityPressure2\");");
    for (const auto& dsl : {"MaterialLaw", "Model"}) {
      for (const auto& t : {"Input", "Output"}) {
        this->check(dsl, "@" + std::string(t) +
                             " a;"
                             "a.setGlossaryName(\"test\");");
        this->check(dsl, "@" + std::string(t) +
                             " a;"
                             "a.setEntryName(\"?test\");");
        // multiple glossary/entry name definition
        this->check(dsl,
                    "@" + std::string(t) +
                        " a;"
                        "@Input b;"
                        "a.setGlossaryName(\"Porosity\");"
                        "b.setGlossaryName(\"Porosity\");",
                    "'Porosity' already");
        this->check(dsl, "@" + std::string(t) +
                             " a;"
                             "@Input b;"
                             "a.setEntryName(\"Porosity\");"
                             "b.setEntryName(\"Porosity\");");
        this->check(dsl, "@" + std::string(t) +
                             " a;"
                             "@Input b;"
                             "a.setEntryName(\"InternalPorosityPressure\");"
                             "b.setEntryName(\"InternalPorosityPressure\");");
        this->check(dsl, "@" + std::string(t) +
                             " a;"
                             "a.setGlossaryName(\"Porosity\");"
                             "a.setGlossaryName(\"AxialGrowth\");");
        this->check(dsl, "@" + std::string(t) +
                             " a;"
                             "a.setEntryName(\"InternalPorosityPressure\");"
                             "a.setEntryName(\"InternalPorosityPressure2\");");
      }
    }
    // multiple outputs definition
    this->check("MaterialLaw", "@Output a;@Output b;");
    this->check("MaterialLaw", "@Output a,b;");
    this->check("Model", "@Output a,a;");
    // bounds on unknown variable
    this->check("DefaultDSL", "@Bounds v in [0:1];");
    // invalid bounds
    this->check("DefaultDSL", "@StateVariable real v;@Bounds v in [2:1];");
    this->check("DefaultDSL", "@StateVariable real v;@Bounds v in ]1:2];");
    this->check("DefaultDSL", "@StateVariable real v;@Bounds v in [1:2[;");
    this->check("DefaultDSL", "@StateVariable real v;@Bounds v in ]1:2[;");
    this->check("DefaultDSL", "@StateVariable real v;@Bounds v in [2:*];");
    this->check("DefaultDSL", "@StateVariable real v;@Bounds v in ]*:*[;");
    this->check("DefaultDSL", "@StateVariable real v;@Bounds v in ]-*:0];");
    this->check("DefaultDSL", "@ComputeThermalExpansion {\"test.mfront\"};");
    // variables declared for some modelling hypotheses only: the error
    // reports it (checks of BehaviourDescription::checkVariableExistence)
    this->check("IsotropicMisesCreep",
                "@Behaviour PartialParameter;"
                "@ModellingHypotheses {PlaneStrain, Tridimensional};"
                "@ElasticMaterialProperties {150e9, 0.3};"
                "@Parameter<PlaneStrain> real lambda = 1;"
                "@FlowRule{f = seq; df_dseq = 1;}",
                "is not defined for all hypotheses");
    this->check("Implicit",
                "@Behaviour PartialMaterialProperty;"
                "@ModellingHypotheses {PlaneStrain, Tridimensional};"
                "@MaterialProperty<PlaneStrain> stress young;"
                "@MaterialProperty<PlaneStrain> real nu;"
                "@Brick StandardElasticity;"
                "@Integrator{}",
                "is not declared for all specialisations");
    // variables which can't be left uninitialized
    for (const auto& t : {"MaterialProperty", "StateVariable",
                          "AuxiliaryStateVariable", "ExternalStateVariable"}) {
      this->check("Implicit",
                  "@" + std::string(t) +
                      " Stensor a;"
                      "a.setUninitialized();",
                  "only available for local variables");
    }
    this->check("Implicit",
                "@LocalVariable real a;"
                "a.setUninitialized();",
                "not available for scalar variables");
    this->check("Implicit",
                "@IntegrationVariable strain a;"
                "a.setUninitialized();",
                "not available for scalar variables");
    this->check("Implicit",
                "@LocalVariable Stensor a;"
                "a.setUninitialized();"
                "a.setUninitialized();",
                "already declared");
    this->check("Implicit",
                "@LocalVariable Stensor a;"
                "a.setUninitialized(1);",
                "Expected to read 'true' or 'false'");
    this->checkUninitializedVariables();
    this->checkUninitializedVariablesOptions();
    this->checkFinalStateAsInitialEstimateOption();
    this->checkInternalLocalVariables();
    this->checkTransmittedCompatibilityMode();
    // name of the DSL stored in the behaviour description
    for (const std::string n : {"ImplicitII", "IsotropicMisesCreep"}) {
      const auto dsl = std::dynamic_pointer_cast<mfront::AbstractBehaviourDSL>(
          mfront::DSLFactory::getDSLFactory().createNewDSL(n));
      TFEL_TESTS_ASSERT(dsl.get() != nullptr);
      TFEL_TESTS_CHECK_EQUAL(dsl->getBehaviourDescription().getDSLName(), n);
    }
    return this->result;
  }  // end of execute()
 private:
  /*!
   * \brief checks that analysing the given string throws an exception whose
   * message contains the given text
   * \param[in] n: name of the domain specific language
   * \param[in] s: string to be analysed
   * \param[in] m: text expected in the message of the exception
   */
  void check(const std::string& n, const std::string& s, const std::string& m) {
    auto& f = mfront::DSLFactory::getDSLFactory();
    auto dsl = f.createNewDSL(n);
    try {
      dsl->analyseString(s);
    } catch (std::runtime_error& e) {
      const auto msg = std::string(e.what());
      TestCase::registerResult("analysing '" + s + "' has thrown (" + msg +
                                   "), the message containing '" + m + "'",
                               msg.find(m) != std::string::npos);
      return;
    }
    TestCase::registerResult(
        "analysing '" + s + "' did *not* throw as expected", false);
  }
  void check(const std::string& n, const std::string& s) {
    auto& f = mfront::DSLFactory::getDSLFactory();
    auto dsl = f.createNewDSL(n);
    try {
      dsl->analyseString(s);
    } catch (std::runtime_error& e) {
      TestCase::registerResult("analysing '" + s +
                                   "' has thrown as expected "
                                   "(" +
                                   std::string(e.what()) + ")",
                               true);
      return;
    }
    TestCase::registerResult(
        "analysing '" + s + "' did *not* throw as expected", false);
  }
  //! \brief checks the variables flagged by the `setUninitialized` method
  void checkUninitializedVariables() {
    using mfront::VariableDescription;
    constexpr auto h = tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto dsl = std::dynamic_pointer_cast<mfront::AbstractBehaviourDSL>(
        mfront::DSLFactory::getDSLFactory().createNewDSL("Implicit"));
    TFEL_TESTS_ASSERT(dsl.get() != nullptr);
    dsl->analyseString(
        "@LocalVariable Stensor a;"
        "@LocalVariable real b[2];"
        "@LocalVariable Stensor c;"
        "@IntegrationVariable StrainStensor d;"
        "@LocalVariable Stensor e;"
        "@LocalVariable Stensor f;"
        "a.setUninitialized();"
        "b.setUninitialized();"
        "d.setUninitialized();"
        "e.setUninitialized(true);"
        "f.setUninitialized(false);");
    const auto& bd = dsl->getBehaviourDescription().getBehaviourData(h);
    auto isUninitialized = [&bd](const std::string& n) {
      return bd.getVariableDescription(n).getAttribute<bool>(
          VariableDescription::uninitialized, false);
    };
    TFEL_TESTS_ASSERT(isUninitialized("a"));
    TFEL_TESTS_ASSERT(isUninitialized("b"));
    TFEL_TESTS_ASSERT(!isUninitialized("c"));
    TFEL_TESTS_ASSERT(isUninitialized("d"));
    TFEL_TESTS_ASSERT(isUninitialized("e"));
    TFEL_TESTS_ASSERT(!isUninitialized("f"));
  }  // end of checkUninitializedVariables
  //! \brief checks the options related to uninitialized variables
  void checkUninitializedVariablesOptions() {
    using Options = mfront::AbstractDSL::DSLOptions;
    constexpr auto h = tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto create = [](const std::string& n, const Options& opts) {
      return std::dynamic_pointer_cast<mfront::AbstractBehaviourDSL>(
          mfront::DSLFactory::getDSLFactory().createNewDSL(n, opts));
    };
    // l: local variables, s: internal objects of the non linear solver
    const auto check = [this, &create](const Options& opts, const bool l,
                                       const bool s) {
      for (const auto& n : {"Implicit", "Default"}) {
        const auto dsl = create(n, opts);
        TFEL_TESTS_ASSERT(dsl.get() != nullptr);
        dsl->analyseString(
            "@LocalVariable Stensor a;"
            "@LocalVariable real b[2];"
            "@LocalVariable real c;"
            "@LocalVariable Stensor d;"
            "@LocalVariable Stensor e;"
            "d.setUninitialized(true);"
            "e.setUninitialized(false);"
            "@OrthotropicBehaviour<Pipe>;"
            "@ComputeStiffnessTensor{1, 1, 1, 0, 0, 0, 1, 1, 1};"
            "@Integrator{}");
        const auto& bd = dsl->getBehaviourDescription();
        const auto isUninitialized = [&bd](const std::string& v) {
          return bd.isLocalVariableLeftUninitialized(
              bd.getBehaviourData(h).getVariableDescription(v));
        };
        TFEL_TESTS_CHECK_EQUAL(bd.areLocalVariablesLeftUninitialized(), l);
        TFEL_TESTS_CHECK_EQUAL(bd.areInternalSolverObjectsLeftUninitialized(),
                               s);
        TFEL_TESTS_CHECK_EQUAL(isUninitialized("a"), l);
        TFEL_TESTS_CHECK_EQUAL(isUninitialized("b"), l);
        // scalar variables are not concerned
        TFEL_TESTS_CHECK_EQUAL(isUninitialized("c"), false);
        // the `setUninitialized` method has precedence over the options
        TFEL_TESTS_CHECK_EQUAL(isUninitialized("d"), true);
        TFEL_TESTS_CHECK_EQUAL(isUninitialized("e"), false);
        // the stiffness tensor is added by `MFront`
        TFEL_TESTS_CHECK_EQUAL(isUninitialized("D"), s);
      }
    };
    const auto all = std::string{"use_uninitialized_variables"};
    const auto locals = std::string{"declare_uninitialized_local_variables"};
    const auto solver =
        std::string{"declare_uninitialized_internal_solver_objects"};
    const auto mode = std::string{"compatibility_mode"};
    const auto v5_2_0 = std::string{"5.2.0"};
    // default values
    check({}, false, true);
    check({{mode, std::string{"6.0.0"}}}, false, true);
    check({{mode, std::string{"future"}}}, false, true);
    check({{mode, v5_2_0}}, false, false);
    // the general option gives the default value of the two others
    check({{all, true}}, true, true);
    check({{all, false}}, false, false);
    check({{all, true}, {mode, v5_2_0}}, true, true);
    // the specific options have precedence
    check({{locals, true}}, true, true);
    check({{solver, false}}, false, false);
    check({{solver, true}, {mode, v5_2_0}}, false, true);
    check({{all, true}, {locals, false}}, false, true);
    check({{all, true}, {solver, false}}, true, false);
    check({{all, false}, {locals, true}}, true, false);
    check({{all, false}, {solver, true}}, false, true);
    // invalid types
    for (const auto& o : {all, locals, solver}) {
      TFEL_TESTS_CHECK_THROW(create("Implicit", {{o, 1}}), std::runtime_error);
    }
  }  // end of checkUninitializedVariablesOptions
  //! \brief checks the `use_final_state_as_initial_estimate` option
  void checkFinalStateAsInitialEstimateOption() {
    const auto n = std::string{"use_final_state_as_initial_estimate"};
    const auto create = [](const mfront::AbstractDSL::DSLOptions& opts) {
      return std::dynamic_pointer_cast<mfront::AbstractBehaviourDSL>(
          mfront::DSLFactory::getDSLFactory().createNewDSL("Implicit", opts));
    };
    for (const auto b : {true, false}) {
      const auto dsl = create({{n, b}});
      TFEL_TESTS_ASSERT(dsl.get() != nullptr);
      const auto& bd = dsl->getBehaviourDescription();
      TFEL_TESTS_CHECK_EQUAL(bd.isFinalStateUsableAsInitialEstimate(), b);
    }
    for (const auto& [m, b] :
         {std::pair{"5.2.0", false}, std::pair{"future", true}}) {
      const auto dsl = create({{"compatibility_mode", std::string{m}}});
      TFEL_TESTS_ASSERT(dsl.get() != nullptr);
      const auto& bd = dsl->getBehaviourDescription();
      TFEL_TESTS_CHECK_EQUAL(bd.isFinalStateUsableAsInitialEstimate(), b);
    }
    TFEL_TESTS_CHECK_THROW(create({{n, 1}}), std::runtime_error);
  }  // end of checkFinalStateAsInitialEstimateOption
  /*!
   * \brief checks the compatibility mode of a file called by another one, which
   * transmits its own compatibility mode
   */
  void checkTransmittedCompatibilityMode() {
    using namespace mfront;
    const auto get = [](const std::string& f,
                        const tfel::utilities::DataMap& opts) {
      auto t = tfel::utilities::CxxTokenizer{};
      t.parseString(f);
      const auto dsl = MFrontBase::getDSL(t.begin(), t.end(), opts);
      return getCompatibilityMode(dsl->getMaterialKnowledgeDescription());
    };
    const auto opts =
        tfel::utilities::DataMap{{"compatibility_mode", std::string{"5.2.0"}}};
    for (const auto& n : {"Default", "DefaultModel", "MaterialProperty"}) {
      const auto dsl = "@DSL " + std::string{n};
      TFEL_TESTS_ASSERT(!get(dsl + ";", {}).has_value());
      TFEL_TESTS_ASSERT(get(dsl + ";", opts) == CompatibilityMode::v5_2_0);
      // the mode declared by the file has precedence
      TFEL_TESTS_ASSERT(get(dsl + "{compatibility_mode : \"6.0.0\"};", opts) ==
                        CompatibilityMode::v6_0_0);
    }
    // no `@DSL` keyword
    TFEL_TESTS_ASSERT(get("@Behaviour Test;", opts) ==
                      CompatibilityMode::v5_2_0);
    // the other options can't be given twice
    TFEL_TESTS_CHECK_THROW(
        get("@DSL Default{final : true};", {{"final", false}}),
        std::runtime_error);
  }  // end of checkTransmittedCompatibilityMode
  /*!
   * \brief checks that the local variables added by `MFront` are distinguished
   * from the ones declared by the user
   */
  void checkInternalLocalVariables() {
    using mfront::VariableDescription;
    constexpr auto h = tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    // u: internal variables on which the `setUninitialized` method is called
    // with `false`, which has precedence over the options
    const auto check = [this](const std::string& n, const std::string& s,
                              const std::vector<std::string>& internals,
                              const std::vector<std::string>& u = {}) {
      const auto dsl = std::dynamic_pointer_cast<mfront::AbstractBehaviourDSL>(
          mfront::DSLFactory::getDSLFactory().createNewDSL(n));
      TFEL_TESTS_ASSERT(dsl.get() != nullptr);
      dsl->analyseString("@LocalVariable Stensor a;" + s);
      const auto& mb = dsl->getBehaviourDescription();
      const auto& bd = mb.getBehaviourData(h);
      auto isInternal = [&bd](const std::string& v) {
        return bd.getVariableDescription(v).getAttribute<bool>(
            VariableDescription::internalLocalVariable, false);
      };
      TFEL_TESTS_CHECK_EQUAL(isInternal("a"), false);
      for (const auto& v : internals) {
        const auto b = std::find(u.begin(), u.end(), v) == u.end();
        TFEL_TESTS_CHECK_EQUAL(isInternal(v), true);
        TFEL_TESTS_CHECK_EQUAL(
            mb.isLocalVariableLeftUninitialized(bd.getVariableDescription(v)),
            b);
      }
    };
    const auto D = std::string{
        "@OrthotropicBehaviour<Pipe>;"
        "@ComputeStiffnessTensor{1, 1, 1, 0, 0, 0, 1, 1, 1};"};
    check("Default", D + "@Integrator{}", {"D"});
    check("RungeKutta", D + "@StateVariable StrainStensor e; @Derivative{}",
          {"D", "eto_", "deto_", "e_", "de_K1"});
    check("Implicit",
          D + "@HillTensor H{1, 1, 1, 1, 1, 1};"
              "H.setUninitialized(false);"
              "@Integrator{}",
          {"D", "H"}, {"H"});
    check("IsotropicMisesCreep", "", {"se", "n"});
  }  // end of checkInternalLocalVariables
};

TFEL_TESTS_GENERATE_PROXY(DSLTest, "DSLTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  mfront::initDSLs();
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("DSLTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
