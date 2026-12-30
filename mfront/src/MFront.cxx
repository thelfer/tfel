/*!
 * \file   mfront/src/MFront.cxx
 * \brief
 * \author Thomas Helfer
 * \date 09/11/2006
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <stdexcept>
#include <algorithm>
#include <stdexcept>
#include <iostream>
#include <iterator>
#include <cstdlib>
#include <cassert>
#include <fstream>
#include <sstream>
#include <cstring>
#include <string>
#include <memory>
#include <utility>

#include "TFEL/Raise.hxx"
#include "TFEL/Config/GetInstallPath.hxx"
#include "TFEL/Utilities/TerminalColors.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/System/System.hxx"
#include "TFEL/System/ExternalLibraryManager.hxx"

#include "MFront/MFrontHeader.hxx"
#include "MFront/MFrontLogStream.hxx"
#include "MFront/TargetsDescription.hxx"
#include "MFront/DSLFactory.hxx"
#include "MFront/MaterialPropertyInterfaceFactory.hxx"
#include "MFront/BehaviourInterfaceFactory.hxx"
#include "MFront/BehaviourBrickFactory.hxx"
#include "MFront/BehaviourBrick/StressPotentialFactory.hxx"
#include "MFront/BehaviourBrick/InelasticFlowFactory.hxx"
#include "MFront/BehaviourBrick/StressCriterionFactory.hxx"
#include "MFront/BehaviourBrick/IsotropicHardeningRuleFactory.hxx"
#include "MFront/BehaviourBrick/KinematicHardeningRuleFactory.hxx"
#include "MFront/ModelInterfaceFactory.hxx"
#include "MFront/MFrontLock.hxx"
#include "MFront/MFrontWarningMode.hxx"
#include "MFront/CompatibilityMode.hxx"
#include "MFront/MaterialKnowledgeDescription.hxx"
#include "MFront/MFrontDebugMode.hxx"
#include "MFront/MFrontUtilities.hxx"
#include "MFront/CMakeGenerator.hxx"
#include "MFront/MakefileGenerator.hxx"
#include "MFront/MFront.hxx"

namespace mfront {

  /*!
   * \return the path to the documentation file if available.
   * If not, an empty string is returned
   * \param[in] pn : parser name
   * \param[in] k  : keyword
   */
  static std::string getDocumentationFilePath(const std::string& pn,
                                              const std::string& k) {
    const auto root = tfel::getInstallPath();
    if (k.empty()) {
      return "";
    }
    const auto key = (k[0] == '@') ? k.substr(1) : k;
#ifdef TFEL_APPEND_SUFFIX
    auto fn =
        root + "/share/doc/mfront-" TFEL_SUFFIX "/" + pn + "/" + key + ".md";
#else  /* TFEL_APPEND_SUFFIX */
    auto fn = root + "/share/doc/mfront/" + pn + "/" + key + ".md";
#endif /* TFEL_APPEND_SUFFIX */
    std::ifstream desc{fn};
    if (desc) {
      return fn;
    }
#ifdef TFEL_APPEND_SUFFIX
    fn = root + "/share/doc/mfront-" TFEL_SUFFIX "/" + key + ".md";
#else  /* TFEL_APPEND_SUFFIX */
    fn = root + "/share/doc/mfront/" + key + ".md";
#endif /* TFEL_APPEND_SUFFIX */
    desc.open(fn);
    if (desc) {
      return fn;
    }
    return "";
  }

  [[noreturn]] static void displayList(const std::string& d,
                                       const std::vector<std::string>& names) {
    using tfel::utilities::TerminalColors;
    auto msize = std::string::size_type{};
    for (const auto& n : names) {
      msize = std::max(msize, n.size());
    }
    for (const auto& n : names) {
      const auto fp = getDocumentationFilePath(d, n);
      auto l = n;
      l.resize(msize, ' ');
      std::cout << "- " << l << " ";
      if (!fp.empty()) {
        std::cout.write(TerminalColors::Green, sizeof(TerminalColors::Green));
        std::cout << "(documented)";
      } else {
        std::cout.write(TerminalColors::Red, sizeof(TerminalColors::Red));
        std::cout << "(undocumented)";
      }
      std::cout.write(TerminalColors::Reset, sizeof(TerminalColors::Reset));
      std::cout << std::endl;
    }
    std::exit(EXIT_SUCCESS);
  }  // end of displayList

  [[noreturn]] static void displayList(const std::vector<std::string>& names) {
    for (const auto& n : names) {
      std::cout << "- " << n << "\n";
    }
    std::exit(EXIT_SUCCESS);
  }  // end of displayList

  [[noreturn]] static void displayHelpFile(const std::string& f,
                                           const std::string& t,
                                           const std::string& n) {
    if (f.empty()) {
      std::cout << "no description available for " << t << " '" << n << "'\n";
    } else {
      std::ifstream desc(f);
      if (!desc) {
        std::cout << "can't access to the description of " << t << " '" << n
                  << "'\n";
      } else {
        std::cout << desc.rdbuf();
      }
    }
    exit(EXIT_SUCCESS);
  }  // end of displayHelp

  std::string MFront::getVersionDescription() const {
    return MFrontHeader::getHeader();
  }

  std::string MFront::getUsageDescription() const {
    return "Usage: " + this->programName + " [options] [files]";
  }

  const tfel::utilities::Argument& MFront::getCurrentCommandLineArgument()
      const {
    return *(this->currentArgument);
  }

  void MFront::doNothing() {}  // end of MFront::doNothing

  void MFront::treatUnknownArgument() {
    if (!MFrontBase::treatUnknownArgumentBase()) {
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
      ArgumentParserBase<MFront>::treatUnknownArgument();
#else
      auto a = static_cast<const std::string&>(
          this->getCurrentCommandLineArgument());
      std::cerr << "mfront: unsupported option '" << a << '\'' << std::endl;
      exit(EXIT_FAILURE);
#endif /* __CYGWIN__ */
    }
  }  // end of MFront::treatUnknownArgument()

  void MFront::treatGenerator() {
    const auto g = this->currentArgument->getOption();
    if (g == "make") {
      this->generator = MAKE;
    } else if (g == "cmake") {
      this->generator = CMAKE;
    } else {
      tfel::raise(
          "MFront::treatGenerator: "
          "unsupported generator '" +
          g + "'");
    }
  }  // end of MFront::treatGenerator

  void MFront::treatMake() {
    this->genMake = true;
  }  // end of MFront::treatMake

  void MFront::treatBuild() {
    this->genMake = true;
    this->buildLibs = true;
  }  // end of MFront::treatBuild

  void MFront::treatClean() {
    this->genMake = true;
    this->cleanLibs = true;
  }  // end of MFront::treatBuild

  void MFront::treatOMake() {
    this->genMake = true;
    const auto level = this->currentArgument->getOption();
    if (!level.empty()) {
      if (level == "level2") {
        this->opts.olevel = GeneratorOptions::LEVEL2;
      } else if (level == "level0") {
        this->opts.olevel = GeneratorOptions::LEVEL0;
      } else if (level == "level1") {
        this->opts.olevel = GeneratorOptions::LEVEL1;
      } else {
        tfel::raise(
            "MFront::treatOMake: "
            "unsupported value '" +
            level + "' for the --omake option");
      }
    } else {
      this->opts.olevel = GeneratorOptions::LEVEL1;
    }
  }  // end of MFront::treatOMake

  void MFront::treatOBuild() {
    this->genMake = true;
    this->buildLibs = true;
    const auto level = this->currentArgument->getOption();
    if (!level.empty()) {
      if (level == "level2") {
        this->opts.olevel = GeneratorOptions::LEVEL2;
      } else if (level == "level0") {
        this->opts.olevel = GeneratorOptions::LEVEL0;
      } else if (level == "level1") {
        this->opts.olevel = GeneratorOptions::LEVEL1;
      } else {
        tfel::raise(
            "MFront::treatOBuild: "
            "unsupported value '" +
            level + "' for the --obuild option");
      }
    } else {
      this->opts.olevel = GeneratorOptions::LEVEL1;
    }
  }  // end of MFront::treatOBuild

  void MFront::treatListParsers() {
    std::cout << "available dsl: \n";
    auto& parserFactory = DSLFactory::getDSLFactory();
    const auto& parsers = parserFactory.getRegistredParsers();
    auto p = parsers.begin();
    while (p != parsers.end()) {
      auto tmp = "- " + *p;
      if (tmp.size() <= 32) {
        tmp.insert(tmp.size(), 32 - tmp.size(), ' ');
      }
      std::cout << tmp << ": " << parserFactory.getParserDescription(*p)
                << ".\n";
      ++p;
    }
    std::exit(EXIT_SUCCESS);
  }  // end of MFront::treatListParsers

  void MFront::treatListDSLOptions() {
    auto& f = DSLFactory::getDSLFactory();
    auto dsl = f.createNewDSL(this->currentArgument->getOption());
    for (const auto& o : dsl->getDSLOptions()) {
      auto tmp = "- " + o.name;
      if (tmp.size() <= 32) {
        tmp.insert(tmp.size(), 32 - tmp.size(), ' ');
      }
      std::cout << tmp << ": " << o.description << ".\n";
    }
    std::exit(EXIT_SUCCESS);
  }  // end of treatListDSLOptions

  void MFront::treatSilentBuild() {
    const auto& o = this->currentArgument->getOption();
    tfel::raise_if(o.empty(),
                   "MFront::treatSilentBuild: "
                   "no argument given to the "
                   "--silent-build option");
    if ((o == "on") || (o == "true")) {
      this->opts.silentBuild = true;
    } else if ((o == "off") || (o == "false")) {
      this->opts.silentBuild = false;
    } else {
      tfel::raise(
          "MFront::treatSilentBuild: "
          "unsupported argument '" +
          o + "' given to the --silent-build option");
    }
  }  // end of MFront::treatSilentBuild

  void MFront::treatSetRPATH() {
    const auto& o = this->currentArgument->getOption();
    tfel::raise_if(o.empty(),
                   "MFront::treatSetRPATH: "
                   "no argument given to the "
                   "--set-rpath option");
    if ((o == "on") || (o == "true")) {
      this->opts.setRPATH = true;
    } else if ((o == "off") || (o == "false")) {
      this->opts.setRPATH = false;
    } else {
      tfel::raise(
          "MFront::treatSetRPATH: "
          "unsupported argument '" +
          o + "' given to the --set-rpath option");
    }
  }  // end of MFront::treatSetRPATH

  void MFront::treatTarget() {
    using tfel::utilities::tokenize;
    const auto& t = tokenize(this->currentArgument->getOption(), ',');
    tfel::raise_if(t.empty(),
                   "MFront::treatTarget: "
                   "no argument given to the "
                   "--target option");
    this->specifiedTargets.insert(t.begin(), t.end());
    this->genMake = true;
    this->buildLibs = true;
  }  // end of MFront::treatTarget

  void MFront::treatOTarget() {
    tfel::raise_if(this->currentArgument == this->args.end(),
                   "MFront::treatTarget: "
                   "no argument given to the "
                   "--otarget option");
    this->opts.olevel = GeneratorOptions::LEVEL1;
    this->treatTarget();
  }  // end of MFront::treatTarget

#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
  void MFront::treatWin32() {
    this->opts.sys = "win32";
  }    // end of MFront::treatWin32
#endif /* __CYGWIN__ */

  void MFront::registerArgumentCallBacks() {
    this->registerNewCallBack("--no-terminate-handler", &MFront::doNothing,
                              "don't set a terminate handler");
    this->registerNewCallBack("--no-gui", &MFront::doNothing,
                              "does not report errors by a message box");
    this->registerNewCallBack("--verbose", &MFront::treatVerbose,
                              "set verbose output", true);
    this->registerNewCallBack("--default-compatibility-mode",
                              &MFront::treatDefaultCompatibilityMode,
                              "set the compatibility mode", true);
    this->registerNewCallBack("--unicode-output", &MFront::treatUnicodeOutput,
                              "allow/disallow unicode output", true);
    this->registerNewCallBack("--list-parsers", &MFront::treatListParsers,
                              "list all available domain specific languages "
                              "(deprecated, use --list-dsl)");
    this->registerNewCallBack("--list-dsl", &MFront::treatListParsers,
                              "list all available domain specific languages");
    this->registerNewCallBack(
        "--list-dsl-options", &MFront::treatListDSLOptions,
        "list the options associated with a domain specific language", true);
    this->registerNewCallBack("--configuration-file",
                              &MFront::treatConfigurationFile,
                              "define a configuration file", true);
    this->registerNewCallBack(
        "--dsl-option", &MFront::treatDSLOption,
        "allow to define options passed to domain specific languages", true);
    this->registerNewCallBack(
        "--material-property-dsl-option",
        &MFront::treatMaterialPropertyDSLOption,
        "allow to define options passed to domain specific languages related "
        "to material properties",
        true);
    this->registerNewCallBack(
        "--behaviour-dsl-option", &MFront::treatBehaviourDSLOption,
        "allow to define options passed to domain specific languages related "
        "to behaviours",
        true);
    this->registerNewCallBack(
        "--model-dsl-option", &MFront::treatModelDSLOption,
        "allow to define options passed to domain specific languages related "
        "to models",
        true);
    this->registerNewCallBack(
        "--dsl-options-file", &MFront::treatDSLOptionsFile,
        "allow to define options passed to domain "
        "specific languages thanks to an external file in a JSON-like format",
        true);
    this->registerNewCallBack(
        "--material-property-dsl-options-file",
        &MFront::treatMaterialPropertyDSLOptionsFile,
        "allow to define options passed to domain specific languages related "
        "to material properties thanks to an external file in a JSON-like "
        "format",
        true);
    this->registerNewCallBack(
        "--behaviour-dsl-options-file", &MFront::treatBehaviourDSLOptionsFile,
        "allow to define options passed to domain specific languages related "
        "to behaviours thanks to an external file in a JSON-like format",
        true);
    this->registerNewCallBack(
        "--model-dsl-options-file", &MFront::treatModelDSLOptionsFile,
        "allow to define options passed to domain specific languages related "
        "to models thanks to an external file in a JSON-like format",
        true);
#ifdef MFRONT_HAVE_MADNEX
    this->registerNewCallBack("--material", &MFront::treatMaterialIdentifier,
                              "specify a material identifier", true);
    this->registerNewCallBack(
        "--material-property", &MFront::treatMaterialPropertyIdentifier,
        "specify a material property identifier (can be a regular expression)",
        true);
    this->registerNewCallBack(
        "--behaviour", &MFront::treatBehaviourIdentifier,
        "specify a behaviour identifier (can be a regular expression)", true);
    this->registerNewCallBack(
        "--model", &MFront::treatModelIdentifier,
        "specify a model identifier (can be a regular expression)", true);
    this->registerNewCallBack("--all-material-properties",
                              &MFront::treatAllMaterialProperties,
                              "select all material properties", true);
    this->registerNewCallBack("--all-behaviours", &MFront::treatAllBehaviours,
                              "select all behaviours", true);
    this->registerNewCallBack("--all-models", &MFront::treatAllModels,
                              "select all models", true);
#endif /* MFRONT_HAVE_MADNEX */
    this->registerNewCallBack(
        "--help-commands", &MFront::treatHelpCommands,
        "display the help associated with all the keywords for the given "
        "domain specific language and exits",
        true);
    this->registerNewCallBack(
        "--help-keywords", &MFront::treatHelpCommands,
        "display the help associated with all the keywords for the given "
        "domain specific language and exits",
        true);
    this->registerNewCallBack(
        "--help-commands-list", &MFront::treatHelpCommandsList,
        "list all keywords for the given domain specific language and exits",
        true);
    this->registerNewCallBack(
        "--help-keywords-list", &MFront::treatHelpCommandsList,
        "list all keywords for the given domain specific language and exits",
        true);
    this->registerNewCallBack("--define", "-D", &MFront::treatDefine,
                              "define a macro from the command line", true);
    this->registerNewCallBack(
        "--include", "-I", &MFront::treatSearchPath,
        "add a new path at the beginning of the search paths", true);
    this->registerNewCallBack(
        "--search-path", &MFront::treatSearchPath,
        "add a new path at the beginning of the search paths", true);
    this->registerNewCallBack("--madnex-search-path",
                              &MFront::treatMadnexSearchPath,
                              "add a mandex file to the search paths", true);
    this->registerNewCallBack("--install-path", &MFront::treatInstallPath,
                              "set the installation directory", true);
    this->registerNewCallBack("--install-prefix", &MFront::treatInstallPath,
                              "set the installation directory "
                              "(same as --install-path)",
                              true);
    this->registerNewCallBack("--help-keyword", &MFront::treatHelpCommand,
                              "display the help associated for the given "
                              "domain specific language and exits",
                              true);
    this->registerNewCallBack(
        "--help-behaviour-brick", &MFront::treatHelpBehaviourBrick,
        "display the help associated with the given behaviour brick", true);
    this->registerNewCallBack("--help-command", &MFront::treatHelpCommand,
                              "display the help associated for the given "
                              "domain specific language and exits",
                              true);
    this->registerNewCallBack("--debug", &MFront::treatDebug,
                              "set debug mode, i.e. remove references to "
                              "initial file and add information about the "
                              "local convergence of the integration algorithm");
    this->registerCallBack(
        "--ignore-safe",
        CallBack(
            "ignore the safe options for keywords or code blocks",
            []() noexcept { setIgnoreSafeOptionForWarnings(true); }, false));
    this->registerCallBack(
        "--warning", "-W",
        CallBack(
            "enable warnings", []() noexcept { setWarningMode(true); }, false));
    this->registerNewCallBack("--report-warnings", &MFront::treatReportWarnings,
                              "print warnings", true);
    this->registerCallBack(
        "-Werror", CallBack(
                       "turn warnings into errors",
                       []() noexcept { setWarningErrorMode(true); }, false));
    this->registerNewCallBack("--warning-error", &MFront::treatWarningError,
                              "turn warnings into errors", true);
    this->registerNewCallBack("--pedantic", &MFront::treatPedantic,
                              "print pedantic warning message");
    this->registerNewCallBack("--interface", "-i", &MFront::treatInterface,
                              "specify which interface to use", true);
#if (defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
    this->registerNewCallBack("--def-file", &MFront::treatDefFile,
                              "outputs def file associated with the libraries "
                              "given in arguments (separated by commas)",
                              true);
#endif
    this->registerNewCallBack("--silent-build", &MFront::treatSilentBuild,
                              "active or desactivate silent build", true);
    this->registerNewCallBack(
        "--set-rpath", &MFront::treatSetRPATH,
        "option selecting if the rapth shall be set on generated libraries. "
        "This option is only meaningful for the Makefile generator on standard "
        "unices (Linux, FreeBSD)",
        true);
    this->registerNewCallBack("--make", &MFront::treatMake,
                              "generate MakeFile (see also --build)");
    this->registerNewCallBack("--build", &MFront::treatBuild,
                              "generate MakeFile and build libraries");
    this->registerNewCallBack("--omake", "-m", &MFront::treatOMake,
                              "generate build file with optimized compilations "
                              "flags (see also --obuild)",
                              true);
    this->registerNewCallBack("--obuild", "-b", &MFront::treatOBuild,
                              "generate build file with optimized compilations "
                              "flags and build libraries",
                              true);
    this->registerCallBack(
        "-g", CallBack(
                  "add debugging symbols",
                  [this]() noexcept { this->opts.debugFlags = true; }, false));
    this->registerNewCallBack(
        "--target", "-t", &MFront::treatTarget,
        "generate build file and build the specified target", true);
    this->registerNewCallBack(
        "--otarget", &MFront::treatOTarget,
        "generate build file with optimized compilations flags "
        "and build the specified target",
        true);
    this->registerNewCallBack("--clean", &MFront::treatClean,
                              "generate build file and clean libraries");
    this->registerNewCallBack("--generator", "-G", &MFront::treatGenerator,
                              "choose build system", true);

    this->registerCallBack("--list-material-property-interfaces",
                           CallBack(
                               "list available material property interfaces",
                               [] {
                                 auto& mpif = MaterialPropertyInterfaceFactory::
                                     getMaterialPropertyInterfaceFactory();
                                 displayList(mpif.getRegistredInterfaces());
                               },
                               false));
    this->registerCallBack(
        "--list-behaviour-interfaces",
        CallBack(
            "list available behaviour interfaces",
            [] {
              auto& bif =
                  BehaviourInterfaceFactory::getBehaviourInterfaceFactory();
              displayList(bif.getRegistredInterfaces());
            },
            false));
    this->registerCallBack(
        "--list-model-interfaces",
        CallBack(
            "list available model interfaces",
            [] {
              auto& mif = ModelInterfaceFactory::getModelInterfaceFactory();
              displayList(mif.getRegistredInterfaces());
            },
            false));
    // stress potentials
    this->registerCallBack(
        "--list-stress-potentials",
        CallBack(
            "list available stress potentials",
            [] {
              auto& spf = mfront::bbrick::StressPotentialFactory::getFactory();
              displayList("stress-potentials",
                          spf.getRegistredStressPotentials());
            },
            false));
    this->registerCallBack(
        "--help-stress-potential",
        CallBack(
            "display the help associated with the given stress potential",
            [this] {
              const auto& sp = this->currentArgument->getOption();
              const auto fp = getDocumentationFilePath("stress-potentials", sp);
              displayHelpFile(fp, "stress potential", sp);
            },
            true));
    // inelastic flows
    this->registerCallBack(
        "--list-inelastic-flows",
        CallBack(
            "list available inelastic flows",
            [] {
              auto& spf = mfront::bbrick::InelasticFlowFactory::getFactory();
              displayList("inelastic-flows", spf.getRegistredInelasticFlows());
            },
            false));
    this->registerCallBack(
        "--help-inelastic-flow",
        CallBack(
            "display the help associated with the given inelastic flow",
            [this] {
              const auto& sp = this->currentArgument->getOption();
              const auto fp = getDocumentationFilePath("inelastic-flows", sp);
              displayHelpFile(fp, "inelastic flow", sp);
            },
            true));
    // stress criteria
    this->registerCallBack(
        "--list-stress-criteria",
        CallBack(
            "list available stress criteria",
            [] {
              auto& spf = mfront::bbrick::StressCriterionFactory::getFactory();
              displayList("stress-criteria", spf.getRegistredStressCriteria());
            },
            false));
    this->registerCallBack(
        "--help-stress-criterion",
        CallBack(
            "display the help associated with the given stress criterion",
            [this] {
              const auto& sp = this->currentArgument->getOption();
              const auto fp = getDocumentationFilePath("stress-criteria", sp);
              displayHelpFile(fp, "stress criterion", sp);
            },
            true));
    // isotropic hardening rule
    this->registerCallBack(
        "--list-isotropic-hardening-rules",
        CallBack(
            "list available isotropic hardening rules",
            [] {
              auto& spf =
                  mfront::bbrick::IsotropicHardeningRuleFactory::getFactory();
              displayList("isotropic-hardening-rules",
                          spf.getRegistredIsotropicHardeningRules());
            },
            false));
    this->registerCallBack(
        "--help-isotropic-hardening-rule",
        CallBack(
            "display the help associated with the given isotropic "
            "hardening rule",
            [this] {
              const auto& sp = this->currentArgument->getOption();
              const auto fp =
                  getDocumentationFilePath("isotropic-hardening-rules", sp);
              displayHelpFile(fp, "isotropic hardening rule", sp);
            },
            true));
    // kinematic hardening rule
    this->registerCallBack(
        "--list-kinematic-hardening-rules",
        CallBack(
            "list available kinematic hardening rules",
            [] {
              auto& spf =
                  mfront::bbrick::KinematicHardeningRuleFactory::getFactory();
              displayList("kinematic-hardening-rules",
                          spf.getRegistredKinematicHardeningRules());
            },
            false));
    this->registerCallBack(
        "--help-kinematic-hardening-rule",
        CallBack(
            "display the help associated with the given kinematic "
            "hardening rule",
            [this] {
              const auto& sp = this->currentArgument->getOption();
              const auto fp =
                  getDocumentationFilePath("kinematic-hardening-rules", sp);
              displayHelpFile(fp, "kinematic hardening rule", sp);
            },
            true));

    this->registerCallBack(
        "--list-behaviour-bricks",
        CallBack(
            "list available behaviour bricks",
            [] {
              auto& bbf = BehaviourBrickFactory::getFactory();
              displayList("bricks", bbf.getRegistredBricks());
            },
            false));
#if (defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
    this->registerNewCallBack("--nodeps", &MFront::treatNoDeps,
                              "don't generate compilation dependencies");
#endif /* __CYGWIN__ */
    this->registerNewCallBack("--nomelt", &MFront::treatNoMelt,
                              "don't melt librairies sources");
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
    this->registerNewCallBack("--win32", &MFront::treatWin32,
                              "specify that the target system is win32");
#endif /* __CYGWIN__ */
  }    // end of MFront::registerArgumentCallBacks

  MFront::MFront() = default;

  MFront::MFront(const int argc, const char* const* const argv) : MFront() {
    this->setArguments(argc, argv);
    this->registerArgumentCallBacks();
    this->parseArguments();
    this->finalizeArgumentsParsing();
  }  // end of MFront::MFront

  void MFront::treatDefine() {
    const auto& o = this->currentArgument->getOption();
    tfel::raise_if(o.empty(),
                   "MFront::treatDefine: "
                   "no macro definition given");
    this->defines.insert(o);
  }  // end of MFront::treatDefine

  void MFront::treatHelpCommandsList() {
    using tfel::utilities::TerminalColors;
    auto& f = DSLFactory::getDSLFactory();
    const auto& o = this->currentArgument->getOption();
    tfel::raise_if(o.empty(),
                   "MFront::treatHelpCommandsList: "
                   "no parser name given");
    const auto p = f.createNewDSL(o);
    std::vector<std::string> keys;
    p->getKeywordsList(keys);
    for (auto& k : keys) {
      if (k.empty()) {
        continue;
      }
    }
    displayList(o, keys);
  }  // end of MFront::treatHelpCommandsList

  void MFront::treatHelpCommands() {
    auto& f = DSLFactory::getDSLFactory();
    const auto& o = this->currentArgument->getOption();
    tfel::raise_if(o.empty(),
                   "MFront::treatHelpCommandsList: "
                   "no parser name given");
    auto keys = std::vector<std::string>{};
    f.createNewDSL(o)->getKeywordsList(keys);
    std::cout << "% `" << o << "` keywords\n\n";
    for (const auto& k : keys) {
      const auto fp = getDocumentationFilePath(o, k.substr(1));
      std::cout << "\n# The `" << k << "` keyword\n\n";
      if (!fp.empty()) {
        std::ifstream desc{fp};
        if (!desc) {
          // note, this shall never append...
          std::cout
              << "Internal error: can't access to the description of keyword '"
              << k << '\n';
        } else {
          std::cout << desc.rdbuf();
        }
      } else {
        std::cout << "The keyword `" << k << "` is not documented yet\n";
      }
    }
    exit(EXIT_SUCCESS);
  }  // end of MFront::treatHelpCommands

  void MFront::treatHelpCommand() {
    auto& f = DSLFactory::getDSLFactory();
    const auto& o = this->currentArgument->getOption();
    tfel::raise_if(o.empty(),
                   "MFront::treatHelpCommand: "
                   "no argument given");
    const auto pos = o.rfind(':');
    tfel::raise_if((pos == std::string::npos) || (pos + 1 == o.size()),
                   "MFront::treatHelpCommand: "
                   "ill-formed argument, expected "
                   "'parser:@keyword'");
    const auto pn = o.substr(0, pos);  // parser name
    const auto k = o.substr(pos + 1);  // key
    tfel::raise_if((pn.empty()) || (k.empty()),
                   "MFront::treatHelpCommand: "
                   "ill-formed argument, expected "
                   "'parser:@keyword'");
    tfel::raise_if(k[0] != '@',
                   "MFront::treatHelpCommand: "
                   "ill-formed argument, expected "
                   "'parser:@keyword'");
    auto p = f.createNewDSL(pn);
    std::vector<std::string> keys;
    p->getKeywordsList(keys);
    tfel::raise_if(std::find(keys.begin(), keys.end(), k) == keys.end(),
                   "MFront::treatHelpCommand: "
                   "keyword '" +
                       k + "' is not declared ");
    const auto fp = getDocumentationFilePath(pn, k.substr(1));
    displayHelpFile(fp, "keyword", k);
  }  // end of MFront::treatHelpCommand

  void MFront::treatHelpBehaviourBrick() {
    const auto& b = this->currentArgument->getOption();
    const auto fp = getDocumentationFilePath("bricks", b);
    displayHelpFile(fp, "behaviour brick", b);
  }  // end of MFront::treatHelpBehaviourBrick

  void MFront::treatNoDeps() {
    this->opts.nodeps = true;
  }  // end of MFront::treatNoDeps

  void MFront::treatNoMelt() {
    this->opts.melt = false;
  }  // end of MFront::treatNoMelt

#if (defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
  void MFront::treatDefFile() {
    const auto& o = this->getCurrentCommandLineArgument().getOption();
    tfel::raise_if(o.empty(),
                   "MFrontBase::treatDefFile: "
                   "no option given to the "
                   "'--def-file' argument");
    for (const auto& l : tfel::utilities::tokenize(o, ',')) {
      tfel::raise_if(l.empty(),
                     "MFrontBase::treatDefFile: "
                     "empty library specified.");
      this->defs.insert(l);
    }
  }    // end of void MFront::treatDefFile
#endif /* (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__) */

  /*!
   * \brief check that a file is not treated twice by the same interface with
   * different compatibility modes. This happens when this file does not declare
   * its compatibility mode and is called by files using different ones. As the
   * names of the generated files do not depend on the compatibility mode, the
   * result would depend on the order in which the files are treated.
   * \param[in] f: file name
   * \param[in] interfaces: interfaces
   * \param[in] m: compatibility mode
   */
  static void checkCompatibilityModeUniqueness(
      const std::string& f,
      const std::set<std::string>& interfaces,
      const CompatibilityMode::Version& m) {
    // compatibility modes of the files already treated, by path and interface.
    // This map is static as each called file is treated by its own instance of
    // the `MFront` class, see `DSLBase::callMFront`.
    static auto modes = std::map<std::pair<std::string, std::string>,
                                 CompatibilityMode::Version>{};
    const auto path = [&f] {
      try {
        return tfel::system::systemCall::getAbsolutePath(f);
      } catch (std::exception&) {
        // implementation stored in a `madnex` file
        return f;
      }
    }();
    for (const auto& i : interfaces) {
      const auto p = modes.insert({{path, i}, m}).first;
      tfel::raise_if(
          p->second != m,
          "MFront::treatFile: the file '" + f + "' is used with the '" +
              to_string(p->second) + "' and the '" + to_string(m) +
              "' compatibility modes, which would generate the same sources. "
              "Either declare the compatibility mode of this file, which will "
              "then be used by all the files which call it, or treat the files "
              "using different compatibility modes in separate directories.");
    }
  }  // end of checkCompatibilityModeUniqueness

  TargetsDescription MFront::treatFile(
      const std::string& f, const tfel::utilities::DataMap& dsl_options) const {
    if (getVerboseMode() >= VERBOSE_LEVEL2) {
      getLogStream() << "Treating file: '" << f << "'" << std::endl;
    }
    auto dsl = MFrontBase::getDSL(f, dsl_options);
    if (!this->interfaces.empty()) {
      dsl->setInterfaces(this->interfaces);
    }
    dsl->analyseFile(f, this->ecmds, this->substitutions);
    checkCompatibilityModeUniqueness(
        f, this->interfaces,
        getEffectiveCompatibilityMode(dsl->getMaterialKnowledgeDescription()));
    {
      // The output files associated with an external mfront file (used
      // by the '@Law', '@ComputeThermalExpansion', '@ElasticMaterialProperties'
      // keywords, ...) are generated in the current directory by every
      // process treating a file which uses it. When several mfront
      // processes are run in parallel in the same directory (which is
      // the case when several behaviours using the same external mfront
      // file are compiled in parallel), this can lead to data races on
      // these files, which causes random failures, in particular on
      // Windows. The output files generation is thus performed while
      // holding the great mfront lock, which serializes this phase
      // between the mfront processes of a given user.
      const MFrontLockGuard lock;
      dsl->generateOutputFiles();
    }
    auto td = dsl->getTargetsDescription();
    for (auto& l : td.libraries) {
      for (const auto& d : this->defines) {
#ifndef _MSC_VER
        insert_if(l.cppflags, "-D " + d);
#else  /* _MSC_VER */
        insert_if(l.cppflags, "/D " + d);
#endif /* _MSC_VER */
      }
    }
    return td;
  }  // end of MFront::treatFile()

  void MFront::analyseTargetsFile() {
    using tfel::system::dirStringSeparator;
    MFrontLockGuard lock;
    const auto file = "src" + dirStringSeparator() + "targets.lst";
    const std::ifstream test{file};
    if (!test) {
      return;
    }
    try {
      tfel::utilities::CxxTokenizer tokenizer{file};
      auto c = tokenizer.begin();
      const auto t = read<TargetsDescription>(c, tokenizer.end());
      if (getVerboseMode() >= VERBOSE_LEVEL2) {
        getLogStream() << t << std::endl;
      }
      mergeTargetsDescription(this->targets, t, false);
    } catch (std::exception& e) {
      getLogStream() << "can't read file '" << file << "': " << e.what()
                     << '\n';
    } catch (...) {
      getLogStream() << "can't read file '" << file << "'\n";
    }
  }

  void MFront::buildLibraries(const std::string& target) {
    if (this->generator == CMAKE) {
      callCMake(target);
    } else {
      callMake(target);
    }
  }  // end of MFront::buildLibraries

  void MFront::cleanLibraries() {
    if (this->generator == CMAKE) {
      //      callCMake("clean");
    } else {
      callMake("clean");
    }
  }  // end of MFront::cleanLibraries

#if (defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
  void MFront::generateDefsFiles() {
    MFrontLockGuard lock;
    for (const auto& d : this->defs) {
      tfel::raise_if(!describes(this->targets, d),
                     "MFront::generateDefsFile: "
                     "libray '" +
                         d + "' is not handled");
      const auto f = "src" + tfel::system::dirStringSeparator() + d + ".def";
      std::ofstream def{f};
      def.exceptions(std::ios::badbit | std::ios::failbit);
      tfel::raise_if(!def,
                     "MFront::generateDefsFile: "
                     "can't open file '" +
                         f + "'");
      def << "LIBRARY " << d << "\n"
          << "EXPORTS\n";
      const auto& l = this->targets.getLibrary(d);
      std::copy(l.epts.begin(), l.epts.end(),
                std::ostream_iterator<std::string>(def, "\n"));
    }
  }    // end of MFront::generateDefsFile
#endif /* (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__) */

  void MFront::writeTargetsDescription() const {
    using tfel::system::dirStringSeparator;
    MFrontLockGuard lock;
    const auto fn = "src" + dirStringSeparator() + "targets.lst";
    auto t = this->targets;
    // sources previously generated with another compatibility mode
    auto modified_sources = std::set<std::string>{};
    // other mfront processes may have updated the file since it was
    // read at the beginning of the session: merge its current contents
    // to avoid losing their modifications (no other process can modify
    // the file while the lock is held)
    {
      const std::ifstream test{fn};
      if (test) {
        try {
          tfel::utilities::CxxTokenizer tokenizer{fn};
          auto c = tokenizer.begin();
          const auto current_targets =
              read<TargetsDescription>(c, tokenizer.end());
          mergeTargetsDescription(t, current_targets, false);
          // the other sources may have been generated again with another
          // compatibility mode
          mergeCompatibilityModes(t, current_targets, this->generated_sources);
          const auto get_mode = [](const TargetsDescription& td,
                                   const std::string& s) {
            const auto p = td.compatibility_modes.find(s);
            return p != td.compatibility_modes.end()
                       ? p->second
                       : getGreatestCompatibilityMode();
          };
          for (const auto& l : current_targets.libraries) {
            for (const auto& s : l.sources) {
              if ((this->generated_sources.count(s) != 0) &&
                  (get_mode(t, s) != get_mode(current_targets, s))) {
                modified_sources.insert(s);
              }
            }
          }
        } catch (std::exception& e) {
          getLogStream() << "can't read file '" << fn << "': " << e.what()
                         << '\n';
        } catch (...) {
          getLogStream() << "can't read file '" << fn << "'\n";
        }
      }
    }
    std::ofstream file{fn};
    file.exceptions(std::ios::badbit | std::ios::failbit);
    if (!file) {
      getLogStream() << "can't open file '" << fn << "'";
      return;
    }
    file << t;
    file.close();
    if (!modified_sources.empty()) {
      auto msg = std::string{
          "the compatibility mode of the following sources has changed since "
          "their previous generation:"};
      for (const auto& s : modified_sources) {
        msg += " '" + s + "'";
      }
      msg +=
          ". If this is not intended, these sources are generated by files "
          "using different modes, for instance because they call the same "
          "file, which does not declare its own mode.";
      reportWarning(msg);
    }
  }  // end of MFront::writeTargetDescription

  void MFront::exe() {
    tfel::system::systemCall::mkdir("src");
    tfel::system::systemCall::mkdir("include");
    if (this->specifiedTargets.empty()) {
      this->specifiedTargets.insert("all");
    }
    bool w = !this->inputs.empty();  //< something to be done
    w = w || this->genMake;
#if (defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
    w = w || (!this->defs.empty());
#endif /* (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__) */
    tfel::raise_if(!w,
                   "MFront::exe: no file name specified "
                   "and nothing to be done\n" +
                       this->getUsageDescription());
    // get file generated by previous sessions
    this->analyseTargetsFile();
    auto errors = std::vector<std::pair<std::string, std::string>>{};
    if (!this->inputs.empty()) {
      for (const auto& i : this->inputs) {
        try {
          const auto td = this->treatFile(i);
          mergeTargetsDescription(this->targets, td, true);
          for (const auto& l : td.libraries) {
            this->generated_sources.insert(l.sources.begin(), l.sources.end());
          }
        } catch (std::exception& e) {
          errors.push_back({i, e.what()});
        }
      }
      for (auto& t : this->targets.specific_targets) {
        auto tmp = std::vector<std::string>{};
        for (auto p2 = t.second.deps.cbegin(); p2 != t.second.deps.cend();
             ++p2) {
          const auto p4 = p2 + 1;
          if (find(p4, t.second.deps.cend(), *p2) == t.second.deps.cend()) {
            tmp.push_back(*p2);
          }
        }
        t.second.deps.swap(tmp);
        tmp.clear();
        for (auto p2 = t.second.cmds.cbegin(); p2 != t.second.cmds.cend();
             ++p2) {
          const auto p4 = p2 + 1;
          if (find(p4, t.second.cmds.cend(), *p2) == t.second.cmds.cend()) {
            tmp.push_back(*p2);
          }
        }
        t.second.cmds.swap(tmp);
      }
      // save all
      try {
        this->writeTargetsDescription();
      } catch (std::exception& e) {
        errors.push_back({"src/targets.lst", e.what()});
      }
    }
    if (!errors.empty()) {
      auto msg = std::string{};
      auto p6 = errors.begin();
      while (p6 != errors.end()) {
        msg += "Error while treating file '" + p6->first + "'\n";
        msg += p6->second;
        if (++p6 != errors.end()) {
          msg += "\n\n";
        }
      }
      tfel::raise(msg);
    }
#if (defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
    this->generateDefsFiles();
#endif /* (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__) */
    const auto has_libs =
        this->targets.libraries.begin() != this->targets.libraries.end();
    if ((this->genMake) &&
        ((has_libs) || (!this->targets.specific_targets.empty()))) {
      if (this->generator == CMAKE) {
        generateCMakeListsFile(this->targets, this->opts);
      } else {
        generateMakeFile(this->targets, this->opts);
      }
    }
    if (this->cleanLibs) {
      this->cleanLibraries();
    }
    if ((this->buildLibs) &&
        ((has_libs) || (!this->targets.specific_targets.empty()))) {
      auto& log = getLogStream();
      for (const auto& t : this->specifiedTargets) {
        if (getVerboseMode() >= VERBOSE_LEVEL0) {
          log << "Treating target '" << t << "'" << std::endl;
        }
        this->buildLibraries(t);
      }
      if (getVerboseMode() >= VERBOSE_LEVEL0) {
        if (has_libs) {
          if (this->targets.libraries.end() - this->targets.libraries.begin() ==
              1) {
            log << "The following library has been built :\n";
          } else {
            log << "The following libraries have been built :\n";
          }
          for (const auto& l : this->targets.libraries) {
            if ((l.name == "MFrontMaterialLaw") ||
                (l.name == "MFrontBehaviours")) {
              continue;
            }
            log << "- " << l.prefix << l.name << "." << l.suffix << " : ";
            for (const auto& pts : l.epts) {
              log << " " << pts;
            }
            log << std::endl;
          }
        }
        if (!this->targets.specific_targets.empty()) {
          auto pt2 = this->targets.specific_targets.find("all");
          if (pt2 != this->targets.specific_targets.end()) {
            if (pt2->second.deps.size() == 1) {
              log << "The following main target has been build :\n";
            } else {
              log << "The following main targets have been build :\n";
            }
            for (const auto& t : pt2->second.deps) {
              log << "- " << t << std::endl;
            }
          }
        }
      }
    }
  }  // end of MFront::exe

  MFront::~MFront() = default;

}  // end of namespace mfront
