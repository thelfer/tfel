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

#include <string>
#include <vector>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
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
