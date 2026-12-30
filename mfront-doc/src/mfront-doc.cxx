/*!
 * \file  mfront-doc.cxx
 * \brief
 * \author Thomas Helfer
 * \date 22/03/2015
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#if defined _WIN32 || defined _WIN64 || defined __CYGWIN__
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef small
#undef small
#endif /* small */
#endif /* __CYGWIN__ */

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include "TFEL/Raise.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "MFront/InitDSLs.hxx"
#include "MFront/InitInterfaces.hxx"
#include "MFront/MFrontHeader.hxx"
#include "MFront/MFrontBase.hxx"
#include "MFront/CompatibilityMode.hxx"
#include "MFront/ConfigurationManager.hxx"
#include "MFront/AbstractDSL.hxx"
#include "MFront/AbstractBehaviourDSL.hxx"
#include "MFront/MaterialPropertyDSL.hxx"
#include "MFront/DocumentationGeneratorBase.hxx"
#include "MFront/BehaviourDocumentationGenerator.hxx"
#include "MFront/MaterialPropertyDocumentationGenerator.hxx"
#include "MFront/PathSpecifier.hxx"
#include "MFront/SearchPathsHandler.hxx"

#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
[[noreturn]] static void mfront_doc_terminate_handler() {
  if (auto pe = std::current_exception()) {
    // we have an exception
    try {
      std::rethrow_exception(pe);
    } catch (const std::exception& e) {
      // additional action
      std::cerr << e.what() << std::endl;
    } catch (...) {
      std::cerr << "unknown exception thrown" << std::endl;
    }
  }
  ::exit(EXIT_FAILURE);
}
#endif /* ! (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__) */

/* coverity [UNCAUGHT_EXCEPT]*/
int main(const int argc, const char* const* const argv) {
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
  auto find = [argv, argc](const char* v) {
    for (const auto* a = argv; a != argv + argc; ++a) {
      if (::strcmp(*a, v) == 0) {
        return true;
      }
    }
    return false;
  };
  if (!find("--no-terminate-handler")) {
    std::set_terminate(mfront_doc_terminate_handler);
  }
#endif /* ! (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__)  */
  using namespace mfront;
  initDSLs();
  initInterfaces();
  auto current_path_specifier = mfront::PathSpecifier{};
  auto path_specifiers = std::vector<mfront::PathSpecifier>{};
  auto untreated_arguments = std::vector<const char*>(1u, argv[0]);
#if defined _WIN32 || defined _WIN64 || defined __CYGWIN__
  try {
#endif /* __CYGWIN__ */
    for (auto pa = argv + 1; pa != argv + argc; ++pa) {
      auto a = std::string(*pa);
      if (mfront::parsePathSpecifierArguments(path_specifiers,
                                              current_path_specifier, a)) {
      } else if ((a == "--help") || (a == "-h")) {
        std::cout << "Usage : " << argv[0] << " [options] [files]" << std::endl;
        std::cout << "Available options are :" << std::endl
                  << "--help,-h : print this message" << std::endl
                  << "--usage   : show how to use " << argv[0] << std::endl;
        ::exit(EXIT_SUCCESS);
      } else if ((a == "--version") || (a == "-v")) {
        std::cout << MFrontHeader::getHeader();
        exit(EXIT_SUCCESS);
      } else if (a == "--usage") {
        std::cout << "Usage : " << argv[0] << " [options] [files]" << std::endl;
        exit(EXIT_SUCCESS);
      } else if (tfel::utilities::starts_with(
                     a, "--default-compatibility-mode=")) {
        // the default mode is read when the domain specific language is built
        setDefaultCompatibilityMode(
            a.substr(std::strlen("--default-compatibility-mode=")));
      } else if (tfel::utilities::starts_with(a, "--dsl-option=")) {
        MFrontBase::addDSLOption(a.substr(std::strlen("--dsl-option=")));
      } else if (tfel::utilities::starts_with(
                     a, "--material-property-dsl-option=")) {
        MFrontBase::addMaterialPropertyDSLOption(
            a.substr(std::strlen("--material-property-dsl-option=")));
      } else if (tfel::utilities::starts_with(a, "--behaviour-dsl-option=")) {
        MFrontBase::addBehaviourDSLOption(
            a.substr(std::strlen("--behaviour-dsl-option=")));
      } else if (tfel::utilities::starts_with(a, "--model-dsl-option=")) {
        MFrontBase::addModelDSLOption(
            a.substr(std::strlen("--model-dsl-option=")));
      } else if (tfel::utilities::starts_with(a, "--dsl-options-file=")) {
        MFrontBase::parseDSLOptionsFile(
            a.substr(std::strlen("--dsl-options-file=")));
      } else if (tfel::utilities::starts_with(
                     a, "--material-property-dsl-options-file=")) {
        MFrontBase::parseMaterialPropertyDSLOptionsFile(
            a.substr(std::strlen("--material-property-dsl-options-file=")));
      } else if (tfel::utilities::starts_with(
                     a, "--behaviour-dsl-options-file=")) {
        MFrontBase::parseBehaviourDSLOptionsFile(
            a.substr(std::strlen("--behaviour-dsl-options-file=")));
      } else if (tfel::utilities::starts_with(a, "--model-dsl-options-file=")) {
        MFrontBase::parseModelDSLOptionsFile(
            a.substr(std::strlen("--model-dsl-options-file=")));
      } else if (tfel::utilities::starts_with(a, "--configuration-file=")) {
        mfront::parseConfigurationFile(
            a.substr(std::strlen("--configuration-file=")));
      } else {
        untreated_arguments.push_back(*pa);
      }
    }
    mfront::finalizePathSpecifierArgumentsParsing(path_specifiers,
                                                  current_path_specifier);
    const auto implementations =
        mfront::getImplementationsPaths(path_specifiers);
    SearchPathsHandler::addSearchPathsFromImplementationPaths(implementations);
    //
    auto bgens =
        std::vector<std::shared_ptr<BehaviourDocumentationGenerator>>{};
    auto mpgens =
        std::vector<std::shared_ptr<MaterialPropertyDocumentationGenerator>>{};
    for (const auto& f : implementations) {
      auto dsl = MFrontBase::getDSL(f);
      if (dsl->getTargetType() == AbstractDSL::BEHAVIOURDSL) {
        auto b = std::dynamic_pointer_cast<AbstractBehaviourDSL>(dsl);
        tfel::raise_if(!b, "mfront-doc: invalid dsl implementation");
        bgens.push_back(std::make_shared<BehaviourDocumentationGenerator>(
            untreated_arguments.size(), untreated_arguments.data(), b, f));
      } else if (dsl->getTargetType() == AbstractDSL::MATERIALPROPERTYDSL) {
        auto b = std::dynamic_pointer_cast<MaterialPropertyDSL>(dsl);
        tfel::raise_if(!b, "mfront-doc: invalid dsl implementation");
        mpgens.push_back(
            std::make_shared<MaterialPropertyDocumentationGenerator>(
                untreated_arguments.size(), untreated_arguments.data(), b, f));
      } else {
        tfel::raise("mfront-doc: unsupported dsl type");
      }
    }
    //
    for (const auto& q : bgens) {
      q->exe();
    }
    for (const auto& q : mpgens) {
      q->exe();
    }
#if defined _WIN32 || defined _WIN64 || defined __CYGWIN__
  } catch (std::exception& e) {
    MessageBox(nullptr, e.what(), "mfront", 0);
    return EXIT_FAILURE;
  } catch (...) {
    return EXIT_FAILURE;
  }
#endif /* __CYGWIN__ */
  return EXIT_SUCCESS;
}
