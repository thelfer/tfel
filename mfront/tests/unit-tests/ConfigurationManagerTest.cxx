/*!
 * \file   ConfigurationManagerTest.cxx
 * \brief  This file tests the `ConfigurationManager` class.
 * \author Tristan Chenaille
 * \date   11/12/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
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
#include <stdexcept>

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"

#include "MFront/ConfigurationManager.hxx"

struct ConfigurationManagerTest final : public tfel::tests::TestCase {
  ConfigurationManagerTest()
      : tfel::tests::TestCase("MFront", "ConfigurationManagerTest") {
  }  // end of ConfigurationManagerTest

  tfel::tests::TestResult execute() override {
    using mfront::ConfigurationManager;
    auto& m = ConfigurationManager::get();
    // the blanks around the compiler are ignored, for instance the one
    // which precedes an empty substitution
    m.setCompiler(ConfigurationManager::CUDA, "nvcc ");
    TFEL_TESTS_ASSERT(m.getCompiler(ConfigurationManager::CUDA) == "nvcc");
    m.setCompiler(ConfigurationManager::CUDA, "nvcc");
    m.setCompiler(ConfigurationManager::CUDA, "\tnvcc  ");
    // an empty compiler is rejected, and not recorded (the HIP language is
    // used since the CUDA compiler is already set)
    TFEL_TESTS_CHECK_THROW(m.setCompiler(ConfigurationManager::HIP, " "),
                           std::runtime_error);
    TFEL_TESTS_ASSERT(!m.getCompiler(ConfigurationManager::HIP).has_value());
    // another compiler is rejected
    TFEL_TESTS_CHECK_THROW(
        m.setCompiler(ConfigurationManager::CUDA, "nvcc -ccbin g++"),
        std::runtime_error);
    // the optimisation flags have their own category
    TFEL_TESTS_ASSERT(ConfigurationManager::getLanguageOptionsCategory(
                          "optimisation_flags") ==
                      ConfigurationManager::OPTIMISATION_FLAGS);
    return this->result;
  }  // end of execute
};

TFEL_TESTS_GENERATE_PROXY(ConfigurationManagerTest, "ConfigurationManagerTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("ConfigurationManagerTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
