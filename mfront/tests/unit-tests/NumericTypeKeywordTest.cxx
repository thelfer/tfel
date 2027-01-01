/*!
 * \file   mfront/tests/unit-tests/NumericTypeKeywordTest.cxx
 * \brief  This file tests the treatment of the `@NumericType` keyword.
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

#include <map>
#include <string>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include "TFEL/Math/Evaluator.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "MFront/InitDSLs.hxx"
#include "MFront/InitInterfaces.hxx"
#include "MFront/DSLFactory.hxx"
#include "MFront/ModelInterfaceFactory.hxx"
#include "MFront/BehaviourInterfaceFactory.hxx"
#include "MFront/MaterialPropertyInterfaceFactory.hxx"
#include "MFront/MaterialKnowledgeDescription.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/CodeGeneratorUtilities.hxx"
#include "MFront/DSLUtilities.hxx"
#include "MFront/CompatibilityMode.hxx"
#include "MFront/MFrontLogStream.hxx"
#include "MFront/MFrontWarningMode.hxx"

struct NumericTypeKeywordTest final : public tfel::tests::TestCase {
  NumericTypeKeywordTest()
      : tfel::tests::TestCase("MFront", "NumericTypeKeywordTest") {
    mfront::initDSLs();
    mfront::initInterfaces();
  }  // end of NumericTypeKeywordTest

  tfel::tests::TestResult execute() override {
    for (const auto* const dsl :
         {"MaterialLaw", "Model", "DefaultModel", "DefaultDSL", "Implicit",
          "RungeKutta", "IsotropicMisesCreep"}) {
      this->checkKeyword(dsl);
    }
    this->checkSuffix();
    this->checkInterfaces();
    this->checkCalledFiles();
    this->checkConstants();
    this->checkConstantsOfCodeBlocks();
    return this->result;
  }  // end of execute

 private:
  void checkKeyword(const std::string& dsl) {
    TFEL_TESTS_CHECK_EQUAL(getNumericType(dsl, ""), "double");
    TFEL_TESTS_CHECK_EQUAL(getNumericType(dsl, "@NumericType float;"), "float");
    TFEL_TESTS_CHECK_EQUAL(getNumericType(dsl, "@NumericType double;"),
                           "double");
    TFEL_TESTS_CHECK_EQUAL(getNumericType(dsl, "@NumericType long double;"),
                           "long double");
    for (const auto* const s :
         {"@NumericType;", "@NumericType half;", "@NumericType long;",
          "@NumericType int;", "@NumericType float",
          "@NumericType double double;",
          // the numeric type can only be defined once
          "@NumericType float; @NumericType float;",
          "@NumericType double; @NumericType float;"}) {
      TFEL_TESTS_CHECK_THROW(getNumericType(dsl, s), std::runtime_error);
    }
  }  // end of checkKeyword

  void checkSuffix() {
    TFEL_TESTS_CHECK_EQUAL(getNumericTypeSuffix("float"), "_f");
    TFEL_TESTS_CHECK_EQUAL(getNumericTypeSuffix("double"), "");
    TFEL_TESTS_CHECK_EQUAL(getNumericTypeSuffix("long double"), "_ld");
  }  // end of checkSuffix

  /*!
   * \brief the interfaces which don't declare the numeric types they support
   * only support `double`
   */
  void checkInterfaces() {
    auto& mpf = mfront::MaterialPropertyInterfaceFactory::
        getMaterialPropertyInterfaceFactory();
    auto& bf =
        mfront::BehaviourInterfaceFactory::getBehaviourInterfaceFactory();
    auto& mf = mfront::ModelInterfaceFactory::getModelInterfaceFactory();
    const auto only_double = std::vector<std::string>{"double"};
    const auto all = std::vector<std::string>{"float", "double", "long double"};
    const auto float_double = std::vector<std::string>{"float", "double"};
    const auto check = [this, &mpf](const std::vector<const char*>& interfaces,
                                    const std::vector<std::string>& types) {
      for (const auto* const i : interfaces) {
        if (mpf.exists(i)) {
          TFEL_TESTS_CHECK(mpf.getInterface(i)->getSupportedNumericTypes() ==
                           types);
        }
      }
    };
    check({"generic", "c", "c++", "cpptest", "mfront", "python", "octave",
           "fortran03", "gnuplot"},
          all);
    check({"java", "fortran", "excel", "excel-internal"}, float_double);
    check({"castem"}, only_double);
    for (const auto* const i : {"generic", "mfront"}) {
      TFEL_TESTS_CHECK(bf.getInterface(i)->getSupportedNumericTypes() == all);
      TFEL_TESTS_CHECK(mf.getInterface(i)->getSupportedNumericTypes() == all);
    }
    for (const auto* const i :
         {"abaqus", "ansys", "aster", "castem", "calculix", "cyrano"}) {
      if (bf.exists(i)) {
        TFEL_TESTS_CHECK(bf.getInterface(i)->getSupportedNumericTypes() ==
                         only_double);
      }
    }
    auto d = mfront::MaterialKnowledgeDescription{};
    d.setNumericType("float");
    TFEL_TESTS_CHECK_THROW(mfront::checkNumericType(d, "castem", only_double),
                           std::runtime_error);
    mfront::checkNumericType(d, "generic", all);
  }  // end of checkInterfaces

  /*!
   * \brief a warning is reported if a file calls another one which uses another
   * numeric type
   */
  void checkCalledFiles() {
    const auto files = std::map<std::string, std::string>{
        {"MaterialLaw",
         "@DSL MaterialLaw;\n"
         "@Law NumericTypeCallee;\n"
         "@Input x;\n"
         "@Output y;\n"
         "@Function { y = 2 * x; }\n"},
        {"Model",
         "@DSL Model;\n"
         "@Model NumericTypeCallee;\n"
         "@StateVariable real x;\n"
         "x.setEntryName(\"NumericTypeCalleeVariable\");\n"
         "x.setDepth(1);\n"
         "@ExternalStateVariable temperature T;\n"
         "T.setGlossaryName(\"Temperature\");\n"
         "@Function f { x = x_1 + T; }\n"},
        {"Behaviour",
         "@DSL Default;\n"
         "@Behaviour NumericTypeCallee;\n"
         "@Integrator { sig = eto + deto; }\n"}};
    const auto calls = std::map<std::string, std::string>{
        {"MaterialLaw",
         "@MaterialLaw \"NumericTypeCallee-MaterialLaw.mfront\";"},
        {"Model", "@Model \"NumericTypeCallee-Model.mfront\";"},
        {"Behaviour",
         "@BehaviourVariable b {"
         "file : \"NumericTypeCallee-Behaviour.mfront\", store_gradients : "
         "false, store_thermodynamic_forces : false, "
         "shared_external_state_variables : {\".+\"}};"}};
    const auto behaviour = std::string{"@Behaviour NumericTypeCaller;\n"};
    const auto headers = std::map<std::string, std::string>{
        {"MaterialLaw", "@Law NumericTypeCaller;\n"},
        {"Model", "@Model NumericTypeCaller;\n"},
        {"DefaultDSL", behaviour},
        {"Implicit", behaviour}};
    const auto contents = std::map<std::string, std::string>{
        {"MaterialLaw", "@Output y;\n@Function { y = 1; }\n"},
        {"Model",
         "@StateVariable real x;\n"
         "x.setEntryName(\"NumericTypeCallerVariable\");\n"
         "x.setDepth(1);\n"
         "@Function f { x = x_1; }\n"},
        {"DefaultDSL", "@Integrator { sig = eto + deto; }\n"},
        {"Implicit", "@Integrator { feel -= deto; }\n"}};
    const auto keyword = [](const std::string& t) {
      return t.empty() ? "" : "@NumericType " + t + ";\n";
    };
    // returns the warnings reported on the numeric types
    const auto warnings = [&](const std::string& dsl, const std::string& kind,
                              const std::string& caller,
                              const std::string& callee, const bool first) {
      const auto n = "NumericTypeCallee-" + kind + ".mfront";
      const auto& c = files.at(kind);
      const auto pos = c.find('\n') + 1;
      std::ofstream{n} << c.substr(0, pos) << keyword(callee) << c.substr(pos);
      const auto caller_file = std::string{"NumericTypeCaller.mfront"};
      std::ofstream{caller_file} << headers.at(dsl)
                                 << (first ? keyword(caller) + calls.at(kind)
                                           : calls.at(kind) + keyword(caller))
                                 << contents.at(dsl);
      const auto d = mfront::DSLFactory::getDSLFactory().createNewDSL(dsl);
      auto os = std::ostringstream{};
      mfront::setLogStream(os);
      try {
        d->analyseFile(caller_file, {}, {});
      } catch (...) {
        mfront::setLogStream(std::cout);
        throw;
      }
      mfront::setLogStream(std::cout);
      const auto msg = os.str();
      return msg.find("the numeric type of the file '" + n + "'") !=
             std::string::npos;
    };
    const auto cases = std::vector<std::pair<std::string, std::string>>{
        {"MaterialLaw", "MaterialLaw"}, {"Model", "MaterialLaw"},
        {"DefaultDSL", "MaterialLaw"},  {"DefaultDSL", "Model"},
        {"Implicit", "Model"},          {"DefaultDSL", "Behaviour"}};
    for (const auto& [dsl, kind] : cases) {
      // the keyword may be placed before or after the call
      for (const auto first : {true, false}) {
        TFEL_TESTS_ASSERT(!warnings(dsl, kind, "", "", first));
        TFEL_TESTS_ASSERT(!warnings(dsl, kind, "double", "", first));
        TFEL_TESTS_ASSERT(!warnings(dsl, kind, "", "double", first));
        TFEL_TESTS_ASSERT(!warnings(dsl, kind, "float", "float", first));
        TFEL_TESTS_ASSERT(warnings(dsl, kind, "float", "", first));
        TFEL_TESTS_ASSERT(warnings(dsl, kind, "", "float", first));
        TFEL_TESTS_ASSERT(warnings(dsl, kind, "float", "double", first));
        TFEL_TESTS_ASSERT(warnings(dsl, kind, "double", "float", first));
        TFEL_TESTS_ASSERT(warnings(dsl, kind, "long double", "", first));
      }
      // the warning is an error if required
      mfront::setWarningErrorMode(true);
      TFEL_TESTS_CHECK_THROW(warnings(dsl, kind, "float", "", true),
                             std::runtime_error);
      mfront::setWarningErrorMode(false);
    }
  }  // end of checkCalledFiles

  /*!
   * \brief the constants added by `MFront` use the numeric type, except with
   * the `5.2.0` compatibility mode if the `@NumericType` keyword is not used
   */
  void checkConstants() {
    const auto formula = tfel::math::Evaluator{"min(x,2)"};
    const auto m = std::map<std::string, std::string>{{"x", "x"}};
    const auto check = [&](const std::string& mode, const std::string& type,
                           const bool use_double) {
      auto bd = mfront::BehaviourDescription{tfel::utilities::DataMap{}};
      if (!mode.empty()) {
        bd.setAttribute(mfront::MaterialKnowledgeDescription::compatibilityMode,
                        mode, false);
      }
      if (!type.empty()) {
        bd.setNumericType(type);
      }
      const auto c = mfront::getNumericTypeConversion(bd);
      const auto c2 = mfront::getNumericTypeConversion(bd, "stress");
      const auto f = mfront::getCxxFormula(bd, formula, m);
      TFEL_TESTS_CHECK_EQUAL(mfront::usesDoubleConstants(bd), use_double);
      TFEL_TESTS_CHECK_EQUAL(c.first, (use_double ? "" : "NumericType("));
      TFEL_TESTS_CHECK_EQUAL(c.second, (use_double ? "" : ")"));
      TFEL_TESTS_CHECK_EQUAL(c2.first, (use_double ? "" : "stress("));
      TFEL_TESTS_ASSERT((f == formula.getCxxFormula(m)) == use_double);
    };
    check("", "", false);
    check("6.0.0", "", false);
    check("future", "", false);
    check("5.2.0", "", true);
    check("5.2.0", "float", false);
    check("5.2.0", "double", false);
    check("", "float", false);
  }  // end of checkConstants

  /*!
   * \brief a warning is reported if a constant makes an operation use `double`
   * in a file using `float`
   */
  void checkConstantsOfCodeBlocks() {
    const auto constants = [](const std::string& c) {
      auto t = tfel::utilities::CxxTokenizer{};
      t.parseString(c);
      auto r = std::string{};
      for (const auto& v :
           mfront::getDoublePrecisionConstants(t.begin(), t.end())) {
        r += v.value + " ";
      }
      return r;
    };
    // constants used in an operation or in a call
    for (const auto& [code, expected] : std::map<std::string, std::string>{
             {"y = 1.5 * x;", "1.5 "},
             {"y = x - 1.5;", "1.5 "},
             {"y *= 1.5;", "1.5 "},
             {"y = pow(x, 1.5) * 1.e-3;", "1.5 1.e-3 "},
             {"y = 2. / 3 * (x + 1);", "2. "},
             {"if(T < 293.15){ y = 0.; }", "293.15 "},
             {"y = x > exp(1.5) ? x : y;", "1.5 "},
             {"const auto a = 1.5;", "1.5 "},
             {"constexpr double a = 1.5;", "1.5 "},
             {"y = real(1.5 * x);", "1.5 "},
             {"y = real(1.5) * x + 2.5;", "2.5 "},
             {"y = real(exp(1.5));", "1.5 "},
             {"y = 1.5L * x;", "1.5L "},
             {"y = 1e3 * x;", "1e3 "},
             {"y = x > (1.5) ? x : y;", "1.5 "},
             {"y = x > (2. / 3) ? x : y;", "2. "},
             {"y = (1.5) * x;", "1.5 "},
             {"y = double(1.5) * x;", "1.5 "},
             {"y = static_cast<double>(1.5) * x;", "1.5 "},
             {"const double a(1.5);", "1.5 "},
             {"const double a{1.5};", "1.5 "},
             {"double a[2] = {1.5, 2.5};", "1.5 2.5 "},
             {"auto a = {1.5, 2.5};", "1.5 2.5 "},
             {"real a[2] = {1.5 * x, 2.5};", "1.5 "},
             {"y = x > 1.5 ? 2.5 : 3.5;", "1.5 "},
             {"y = (x > 0 ? 2.5 : 3.5) * x;", "2.5 3.5 "},
             {"if(x < 0){ y = 1.5; } else { y = 1.5 * x; }", "1.5 "},
             {"auto f = [](const real v){ return 2.5; };", "2.5 "},
             {"auto f = [] { return 2.5; };", "2.5 "},
             {"auto f = [](const real v) mutable { return 2.5; };", "2.5 "},
             {"auto f = [](const real v) noexcept { return 2.5; };", "2.5 "},
             {"auto f = [](const real v) -> double { return 2.5; };", "2.5 "},
             {"double f(const real v) { return 2.5; }", "2.5 "},
             {"auto f(const real v) const { return 2.5; }", "2.5 "},
             {"double a(1.5), b(2.5);", "1.5 2.5 "},
             {"y = (x > 0 ? 1.5 : x) * x;", "1.5 "},
             {"y = (x > 3.5 ? 1.5 : 2.5);", "3.5 "},
             {"auto f = [](const real v){ if(v < 0){ return 3.5; } };", "3.5 "},
             {"auto f = [](const real v){ return 1.5 * v; };", "1.5 "},
             {"real f(const real v){ y = 0.; } y = 2.5 * x;", "2.5 "}}) {
      TFEL_TESTS_CHECK_EQUAL(constants(code), expected);
    }
    // constants which are only converted
    for (const auto* const code :
         {"y = 1.5;",
          "y = -2. / 3;",
          "y(0, 0) = 1.5;",
          "real a = 1.5, b = 2.5;",
          "constexpr stress s = 1.5e6;",
          "y = real(1.5) * x;",
          "y = real(-1.5) * x;",
          "y = real(2. / 3) * x;",
          "y = strain{1.5} * x;",
          "y = NumericType(1.5) * x;",
          "y = static_cast<real>(1.5) * x;",
          "const auto a = real(1.5);",
          "const real a(1.5);",
          "real a{1.5};",
          "stensor<3u, real> s(1.5);",
          "real a[2] = {1.5, 2.5};",
          "real a[2]{1.5, 2.5};",
          "tmatrix<2u, 2u> m = {1., 2., 3., 4.};",
          "for(real a = 0.; a < 1; ++a){}",
          "y = 1.5f * x;",
          "y = 2 * x;",
          "y = 0xe * x;",
          "tvector<3u, real> n = {nx, ny, 0.};",
          "real a[2] = {real(1.5), 2.5};",
          "y = std::max<real>(x, 1.e-3);",
          "return {false, 0.5};",
          "return 0.5;",
          "auto f = [](const real v) -> real { return 0.5; };",
          "real f(){ return 0.5; }",
          "y = (real) 1.5 * x;",
          "y = x > 0 ? 1.5 : 2.5;",
          "y = real(x > 0 ? 1.5 : 2.5);",
          "tvector<3u, qt<NoUnit, real>> n(1.5);",
          "y = (1.5);",
          "tmatrix<2u, 2u> m = {{1., 2.}, {3., 4.}};",
          "real a(1.5), b(2.5);",
          "tmatrix<3u, 3u, real> m(0.), n(0.);",
          "y = (x > 0 ? 1.5 : 2.5);",
          "y = x > 0 ? 1.5 : (x > -1 ? 2.5 : 3.5);",
          "strain a, b = 1.5;",
          "if(x < 0){ y = 1.5; } else { y = 2.5; }"}) {
      TFEL_TESTS_CHECK_EQUAL(constants(code), "");
    }
    // the warning
    const auto warnings = [](const std::string& dsl, const std::string& c) {
      const auto n = std::string{"NumericTypeConstants.mfront"};
      std::ofstream{n} << c;
      const auto d = mfront::DSLFactory::getDSLFactory().createNewDSL(dsl);
      auto os = std::ostringstream{};
      mfront::setLogStream(os);
      try {
        d->analyseFile(n, {}, {});
      } catch (...) {
        mfront::setLogStream(std::cout);
        throw;
      }
      mfront::setLogStream(std::cout);
      const auto msg = os.str();
      const auto pos = msg.find("- file '" + n + "'");
      if (pos == std::string::npos) {
        return std::string{};
      }
      // other warnings may follow
      return msg.substr(pos, msg.find("[warning]", pos) - pos);
    };
    const auto law = [](const std::string& t, const std::string& c) {
      return t + "\n@Law NumericTypeConstants;\n@Input x;\n@Output y;\n" +
             "@Function {\n  y = " + c + " * x;\n}\n";
    };
    const auto expected = std::string{
        "- file 'NumericTypeConstants.mfront':\n  - line 6: '1.5'\n"};
    TFEL_TESTS_CHECK_EQUAL(warnings("MaterialLaw", law("", "1.5")), "");
    TFEL_TESTS_CHECK_EQUAL(
        warnings("MaterialLaw", law("@NumericType double;", "1.5")), "");
    TFEL_TESTS_CHECK_EQUAL(
        warnings("MaterialLaw", law("@NumericType float;", "1.5")), expected);
    TFEL_TESTS_CHECK_EQUAL(
        warnings("MaterialLaw", law("@NumericType float;", "real(1.5)")), "");
    TFEL_TESTS_CHECK_EQUAL(
        warnings("MaterialLaw", law("@NumericType float;", "(x -2.5) * 1e3")),
        "- file 'NumericTypeConstants.mfront':\n  - line 6: '2.5', '1e3'\n");
    TFEL_TESTS_CHECK_EQUAL(
        warnings("Model",
                 "@NumericType float;\n@Model NumericTypeConstants;\n"
                 "@StateVariable real x;\n@Function f {\n\nx = 1.5 * x_1;\n}"),
        expected);
    const auto behaviour = [](const std::string& o, const std::string& k) {
      return "@NumericType float;\n@Behaviour NumericTypeConstants;\n"
             "@StateVariable real p;\n@" +
             k + o +
             "{\n\n"
             "p = min(1.5, p);\nsig = eto + deto;\n}\n" +
             (k == "Integrator" ? "" : "@Integrator<safe>{ sig = eto; }\n");
    };
    TFEL_TESTS_CHECK_EQUAL(
        warnings("DefaultDSL", behaviour("", "InitLocalVariables")), expected);
    TFEL_TESTS_CHECK_EQUAL(warnings("DefaultDSL", behaviour("", "Integrator")),
                           expected);
    // the `safe` option
    TFEL_TESTS_CHECK_EQUAL(
        warnings("DefaultDSL", behaviour("<safe>", "Integrator")), "");
    // the constants of the included code are ignored
    TFEL_TESTS_CHECK_EQUAL(
        warnings("MaterialLaw", law("@NumericType float;"
                                    "@Includes { inline double f(){"
                                    "return 1.5; } }",
                                    "2")),
        "");
  }  // end of checkConstantsOfCodeBlocks

  static std::string getNumericType(const std::string& dsl,
                                    const std::string& s) {
    auto& f = mfront::DSLFactory::getDSLFactory();
    const auto d = f.createNewDSL(dsl);
    // the name of a model is mandatory
    d->analyseString((dsl == "Model" ? "@Model Test;" : "") + s);
    return d->getMaterialKnowledgeDescription().getNumericType();
  }  // end of getNumericType

  static std::string getNumericTypeSuffix(const std::string& t) {
    auto d = mfront::MaterialKnowledgeDescription{};
    d.setNumericType(t);
    return mfront::getNumericTypeSuffix(d);
  }  // end of getNumericTypeSuffix
};

TFEL_TESTS_GENERATE_PROXY(NumericTypeKeywordTest, "NumericTypeKeywordTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("NumericTypeKeywordTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
