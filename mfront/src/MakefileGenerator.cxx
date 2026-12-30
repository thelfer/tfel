/*!
 * \file   mfront/src/MakefileGenerator.cxx
 * \brief
 * \author Thomas Helfer
 * \date 16/08/2015
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <set>
#include <array>
#include <cstring>
#include <ostream>
#include <sstream>
#include <string_view>
#include <fstream>
#include <iterator>
#include <algorithm>

#include <sys/types.h>
#include <sys/stat.h>
#if defined _WIN32 || defined _WIN64
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <conio.h>
#include <windows.h>
#include <process.h>
#ifdef small
#undef small
#endif /* small */
#else
#include <dlfcn.h>
#include <sys/wait.h>
#include <dirent.h>
#include <unistd.h>
#endif

#include "TFEL/Raise.hxx"
#include "TFEL/Config/GetInstallPath.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/System/System.hxx"
#include "MFront/MFrontHeader.hxx"
#include "MFront/ConfigurationManager.hxx"
#include "MFront/MFrontLogStream.hxx"
#include "MFront/InstallPath.hxx"
#include "MFront/SearchPathsHandler.hxx"
#include "MFront/MFrontLock.hxx"
#include "MFront/MFrontDebugMode.hxx"
#include "MFront/TargetsDescription.hxx"
#include "MFront/GeneratorOptions.hxx"
#include "MFront/MakefileGenerator.hxx"

namespace mfront {

  using OptionalCompatibilityMode = std::optional<CompatibilityMode::Version>;

  static const char* getMakeCommand() {
    const char* emake = ::getenv("MAKE");
    if (emake != nullptr) {
      return emake;
    }
#if defined _WIN32 || defined _WIN64
#if defined __MINGW32__ || defined __MINGW64__
    return "mingw32-make.exe";
#else
    return "make.exe";
#endif
#elif defined __FreeBSD__
    return "gmake";
#else
    return "make";
#endif
  }

  static std::string getLibraryLinkFlags(const TargetsDescription& t,
                                         const GeneratorOptions& o,
                                         const std::string& name) {
    tfel::raise_if(!describes(t, name),
                   "getLibraryLinkFlags : no library "
                   "named '" +
                       name + "'.\nInternal Error.");
    const auto& l = t.getLibrary(name);
    auto res = std::string{};
    for (const auto& d : l.link_directories) {
      if ((tfel::utilities::starts_with(d, "$(shell ")) ||
          (tfel::utilities::ends_with(d, ")"))) {
        res += "-L\"$(strip " + d + ")\" ";
      } else {
        res += "-L" + d + " ";
      }
    }
    for (const auto& ll : l.link_libraries) {
      if ((tfel::utilities::starts_with(ll, "$(shell ")) ||
          (tfel::utilities::ends_with(ll, ")"))) {
        res += "$(patsubst %,-l%," + ll + ") ";
      } else {
        res += "-l" + ll + " ";
      }
    }
    for (const auto& ld : l.ldflags) {
      res += ld + " ";
    }
    if (o.melt) {
      for (const auto& ldn : l.deps) {
        tfel::raise_if(!describes(t, ldn),
                       "getLibraryLinkFlags : no library "
                       "named '" +
                           ldn +
                           "' (dependency of library "
                           "'" +
                           name + "').\nInternal Error.");
        const auto& ld = t.getLibrary(ldn);
        for (const auto& d : ld.ldflags) {
          res += d + " ";
        }
      }
    }
    return res;
  }  // end of getLibraryLinkFlags(const std::string&)

  // res.first.first : true if the target has C++ source files
  // res.first.second: true if the target has CUDA source files
  // res.first.second: true if the target has CUDA source files
  // res.second.first : list of object files
  // res.second.first : list of library dependencies
  static std::pair<std::array<bool, 3u>, std::pair<std::string, std::string>>
  getLibrarySourcesAndDependencies(const TargetsDescription& t,
                                   const GeneratorOptions& o,
                                   const std::string& name) {
    const auto& l = t.getLibrary(name);
    auto res =
        std::pair<std::array<bool, 3u>, std::pair<std::string, std::string>>{};
    res.first = {false, false};
    for (const auto& s : l.sources) {
      if ((s.ends_with(".cpp")) || (s.ends_with(".cxx"))) {
        res.first[0] = true;
        res.second.first += s.substr(0, s.size() - 4) + ".o ";
      }
      if (s.ends_with(".c")) {
        res.second.first += s.substr(0, s.size() - 2) + ".o ";
      }
      if (s.ends_with(".cu")) {
        res.first[1] = true;
        res.second.first += s.substr(0, s.size() - 3) + ".o ";
      }
      if (s.ends_with(".hip")) {
        res.first[2] = true;
        res.second.first += s.substr(0, s.size() - 4) + ".o ";
      }
    }
    if (o.melt) {
      for (const auto& d : l.deps) {
        const auto rd = getLibrarySourcesAndDependencies(t, o, d);
        for (std::size_t i = 0; i != res.first.size(); ++i) {
          res.first[i] = res.first[i] || rd.first[i];
        }
        if (!res.second.first.empty()) {
          res.second.first += " ";
        }
        res.second.first += rd.second.first;
      }
    } else {
      for (const auto& d : l.deps) {
        res.second.second += " " + d;
      }
    }
    return res;
  }  // end of getLibrarySourcesAndDependencies

  static std::string getLibraryFullName(const LibraryDescription& l) {
    return l.prefix + l.name + '.' + l.suffix;
  }  // end of getLibraryFullName

  static std::string getTargetName(const TargetsDescription& t,
                                   const std::string& n) {
    for (const auto& l : t.libraries) {
      if (n == l.name) {
        return getLibraryFullName(l);
      }
    }
    for (const auto& tg : t.specific_targets) {
      if (tg.first == n) {
        return tg.first;
      }
    }
    tfel::raise("getTargetName: no target associated with '" + n + "'");
  }  // end of getTargetName

  void generateMakeFile(const TargetsDescription& t,
                        const GeneratorOptions& o,
                        const std::string& d,
                        const std::string& f) {
    if (getVerboseMode() >= VERBOSE_LEVEL2) {
      getLogStream() << "generating Makefile\n";
    }
    const auto& cm = ConfigurationManager::get();
    // compiler given by the environment variable `env`, if not blank,
    // without the blanks around it, or by the configuration files
    auto get_compiler = [&cm](const char* const env,
                              const ConfigurationManager::Language l)
        -> std::optional<std::string> {
      const auto* const value = std::getenv(env);
      const auto compiler = std::string_view{value != nullptr ? value : ""};
      const auto b = compiler.find_first_not_of(" \t");
      if (b == std::string_view::npos) {
        return cm.getCompiler(l);
      }
      return std::string{
          compiler.substr(b, compiler.find_last_not_of(" \t") - b + 1)};
    };
    auto get_compilation_flags =
        [&cm](const ConfigurationManager::Language l,
              const ConfigurationManager::LanguageOptionCategory c)
        -> std::vector<std::string> {
      const auto opts = cm.getCompilationOptions(l, c);
      if (opts.has_value()) {
        return *opts;
      }
      return {};
    };
    // flags replacing the default flags of mfront for a language: the value
    // of the environment variable `env`, if defined, or else the
    // `optimisation_flags` of the configuration files, if they give
    // compilation or optimisation flags for this language
    auto get_optimisation_flags = [&get_compilation_flags](
                                      const char* const env,
                                      const ConfigurationManager::Language l)
        -> std::optional<std::vector<std::string>> {
      const auto* const flags = std::getenv(env);
      if (flags != nullptr) {
        return std::vector<std::string>{std::string{flags}};
      }
      auto oflags =
          get_compilation_flags(l, ConfigurationManager::OPTIMISATION_FLAGS);
      if (oflags.empty() &&
          get_compilation_flags(l, ConfigurationManager::COMPILATION_FLAGS)
              .empty()) {
        return std::nullopt;
      }
      return oflags;
    };
    auto transform_flag = [](const std::string& flag) {
      if ((tfel::utilities::starts_with(flag, "$(shell ")) ||
          (tfel::utilities::ends_with(flag, ")"))) {
        return "$(strip " + flag + ")";
      }
      return flag;
    };
    // C++ sources may be compiled by `nvcc` (see the `arcane` backend of the
    // `generic-parallel` interface with an Arccore built by `nvcc`)
    auto is_nvcc = [](const std::optional<std::string>& compiler) {
      if (!compiler.has_value()) {
        return false;
      }
      const auto pos = compiler->find_last_of('/');
      return compiler->substr(pos == std::string::npos ? 0 : pos + 1) == "nvcc";
    };
    MFrontLockGuard lock;
    const auto c_compiler =
        get_compiler("MFRONT_C_COMPILER", ConfigurationManager::C);
    const auto cxx_compiler =
        get_compiler("MFRONT_CXX_COMPILER", ConfigurationManager::CXX);
    const auto cuda_compiler =
        get_compiler("MFRONT_CUDA_COMPILER", ConfigurationManager::CUDA);
    const auto hip_compiler =
        get_compiler("MFRONT_HIP_COMPILER", ConfigurationManager::HIP);
    const auto inc = ::getenv("INCLUDES");
    const auto include_paths = cm.getIncludePaths();
    const auto cxx_preprocessor_flags = get_compilation_flags(
        ConfigurationManager::CXX, ConfigurationManager::PREPROCESSOR_FLAGS);
    const auto cxx_flags = get_compilation_flags(
        ConfigurationManager::CXX, ConfigurationManager::COMPILATION_FLAGS);
    const auto cxx_optimisation_flags =
        get_optimisation_flags("CXXFLAGS", ConfigurationManager::CXX);
    const auto c_preprocessor_flags = get_compilation_flags(
        ConfigurationManager::C, ConfigurationManager::PREPROCESSOR_FLAGS);
    const auto c_flags = get_compilation_flags(
        ConfigurationManager::C, ConfigurationManager::COMPILATION_FLAGS);
    const auto c_optimisation_flags =
        get_optimisation_flags("CFLAGS", ConfigurationManager::C);
    const auto cuda_preprocessor_flags = get_compilation_flags(
        ConfigurationManager::CUDA, ConfigurationManager::PREPROCESSOR_FLAGS);
    const auto cuda_flags = get_compilation_flags(
        ConfigurationManager::CUDA, ConfigurationManager::COMPILATION_FLAGS);
    const auto cuda_optimisation_flags =
        get_optimisation_flags("MFRONT_CUDA_FLAGS", ConfigurationManager::CUDA);
    const auto hip_preprocessor_flags = get_compilation_flags(
        ConfigurationManager::HIP, ConfigurationManager::PREPROCESSOR_FLAGS);
    const auto hip_flags = get_compilation_flags(
        ConfigurationManager::HIP, ConfigurationManager::COMPILATION_FLAGS);
    const auto hip_optimisation_flags =
        get_optimisation_flags("MFRONT_HIP_FLAGS", ConfigurationManager::HIP);
    // the linker flags given by the `LDFLAGS` environment variable follow
    // the ones of the configuration files
    auto ldflags = cm.getLinkerOptions(ConfigurationManager::LINKER_FLAGS)
                       .value_or(std::vector<std::string>{});
    const auto* const env_ldflags = std::getenv("LDFLAGS");
    if (env_ldflags != nullptr) {
      ldflags.emplace_back(env_ldflags);
    }
    const auto sb = o.silentBuild ? "@" : "";
    const auto cc = c_compiler.value_or("$(CC)");
    const auto cxx = cxx_compiler.value_or("$(CXX)");
    const auto cuda = cuda_compiler.value_or("$(CUDACXX)");
    const auto hip = hip_compiler.value_or("$(HIPCXX)");
    const auto tfel_config = tfel::getTFELConfigExecutableName();
    auto mfile = d + tfel::system::dirStringSeparator() + f;
    std::ofstream m(mfile);
    m.exceptions(std::ios::badbit | std::ios::failbit);
    tfel::raise_if(!m, "generateMakeFile: can't open file '" + mfile + "'");
    auto cppSources = std::set<std::string>{};
    auto cSources = std::set<std::string>{};
    auto cudaSources = std::set<std::string>{};
    auto hipSources = std::set<std::string>{};
    for (const auto& l : t.libraries) {
      for (const auto& src : l.sources) {
        if ((src.ends_with(".cpp")) || (src.ends_with(".cxx"))) {
          cppSources.insert(src);
        }
        if (src.ends_with(".c")) {
          cSources.insert(src);
        }
        if (src.ends_with(".cu")) {
          cudaSources.insert(src);
        }
        if (src.ends_with(".hip")) {
          hipSources.insert(src);
        }
      }
    }
    if ((!cudaSources.empty()) && (!hipSources.empty())) {
      tfel::raise(
          "generateMakeFile: can't mix CUDA and HIP "
          "sources in the same library");
    }
    m << "# Makefile generated by mfront.\n"
      << MFrontHeader::getHeader("# ") << "\n";
    m << "export LD_LIBRARY_PATH:=$(CURDIR):$(LD_LIBRARY_PATH)\n\n";
    // COMPILERS
    if (c_compiler.has_value()) {
      m << "CC := " << *(c_compiler) << "\n";
    }
    if (cxx_compiler.has_value()) {
      m << "CXX := " << *(cxx_compiler) << "\n";
    }
    if (cuda_compiler.has_value()) {
      m << "CUDACXX := " << *(cuda_compiler) << "\n";
    }
    if (hip_compiler.has_value()) {
      m << "HIPCXX := " << *(hip_compiler) << "\n";
    }
    if ((c_compiler.has_value()) || (cxx_compiler.has_value()) ||
        (cuda_compiler.has_value())) {
      m << '\n';
    }
    // INCLUDES
    m << "INCLUDES := ";
    if (inc != nullptr) {
      m << inc << " ";
    }
    if (!include_paths.empty()) {
      for (const auto& path : include_paths) {
        m << "-I" << path << ' ';
      }
    }
    if (inc != nullptr) {
      m << inc << ' ';
    }
    m << "-I../include";
    for (const auto& path : o.include_paths) {
      m << " -I" << path;
    }
    // cpp flags
    std::vector<std::string> cppflags;
    for (const auto& l : t.libraries) {
      for (const auto& flag : l.cppflags) {
        insert_if(cppflags, transform_flag(flag));
      }
      for (const auto& id : l.include_directories) {
        insert_if(cppflags, "-I\"" + transform_flag(id) + '\"');
      }
    }
    if (!cppflags.empty()) {
      m << " \\\n";
      for (auto p7 = cppflags.begin(); p7 != cppflags.end();) {
        m << "\t     " << *p7;
        if (++p7 != cppflags.end()) {
          m << " \\\n";
        }
      }
    }
    // adding the mfront search path to the include files
    if (!SearchPathsHandler::getSearchPaths().empty()) {
      auto first = cppflags.empty();
      for (const auto& dir : SearchPathsHandler::getSearchPaths()) {
        if (!first) {
          m << "\\\n";
          first = false;
        }
        m << "\t     -I\"" << dir << '"';
      }
    }
    //
    m << "\n\n";
    // LDFLAGS
    if (!ldflags.empty()) {
      m << "LDFLAGS :=";
      for (const auto& flag : ldflags) {
        m << " " << transform_flag(flag);
      }
      m << " \n";
    }
    auto write_flags =
        [&m, &transform_flag](const std::vector<std::string>& flags) {
          for (const auto& flag : flags) {
            m << transform_flag(flag) << " ";
          }
        };
    auto write_default_c_cxx_flags =
        [&o, &m, &tfel_config](const OptionalCompatibilityMode& v) {
          const auto cmode =
              v.has_value() ? " --compatibility-mode=" + to_string(*v) : "";
          switch (o.olevel) {
            case GeneratorOptions::LEVEL2:
              m << "$(shell " << tfel_config << " --oflags --oflags2" << cmode
                << ") ";
              break;
            case GeneratorOptions::LEVEL1:
              m << "$(shell " << tfel_config << " --oflags" << cmode << ") ";
              break;
            case GeneratorOptions::LEVEL0:
              m << "$(shell " << tfel_config << " --oflags0" << cmode << ") ";
              break;
          }
          if (o.debugFlags) {
            m << "$(shell " << tfel_config << " --debug-flags) ";
          }
        };
    // The default optimisation flags depend on the compatibility mode. The
    // sources generated from a file declaring a mode have their own flags,
    // given by a target-specific value of the variable `n`.
    auto write_compatibility_modes_flags =
        [&m, &t](const std::string& n, const std::set<std::string>& sources,
                 const auto& write_variable) {
          for (const auto& [v, vsources] : sortSourcesByCompatibilityMode(
                   t, {sources.begin(), sources.end()})) {
            if (!v.has_value()) {
              continue;
            }
            auto vn = n + "_" + to_string(*v);
            std::replace(vn.begin(), vn.end(), '.', '_');
            write_variable(vn, v);
            for (const auto& s : vsources) {
              const auto basename = s.substr(0, s.find_last_of('.'));
              m << basename << ".o " << basename << ".d ";
            }
            m << ": " << n << " := $(" << vn << ")\n\n";
          }
        };
    // CXXFLAGS
    auto write_cxxflags = [&](const std::string& n,
                              const OptionalCompatibilityMode& v) {
      m << n << " := ";
      write_flags(cxx_preprocessor_flags);
      write_flags(cxx_flags);
      if (cxx_optimisation_flags.has_value()) {
        write_flags(*cxx_optimisation_flags);
      } else {
        m << "-Wall -Wfatal-errors ";
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
        m << "-ansi ";
#endif /* __CYGWIN__ */
        write_default_c_cxx_flags(v);
      }
      if ((o.sys == "win32") || (o.sys == "cygwin")) {
        m << "-DWIN32 -DMFRONT_COMPILING $(INCLUDES) \n\n";
      } else if (is_nvcc(cxx_compiler)) {
        // `nvcc` does not understand `-fPIC`, which is forwarded to the C++
        // compiler it calls
        m << "-Xcompiler -fPIC $(INCLUDES) \n\n";
      } else {
        m << "-fPIC $(INCLUDES) \n\n";
      }
    };
    if (!cppSources.empty()) {
      write_cxxflags("CXXFLAGS", {});
      if (!cxx_optimisation_flags.has_value()) {
        write_compatibility_modes_flags("CXXFLAGS", cppSources, write_cxxflags);
      }
    }
    // CFLAGS
    auto write_cflags = [&](const std::string& n,
                            const OptionalCompatibilityMode& v) {
      m << n << " := ";
      write_flags(c_preprocessor_flags);
      write_flags(c_flags);
      if (c_optimisation_flags.has_value()) {
        write_flags(*c_optimisation_flags);
      } else {
        m << "-W -Wall -Wfatal-errors ";
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
        m << "-ansi -std=c99 ";
#endif /* __CYGWIN__ */
        write_default_c_cxx_flags(v);
      }
      if ((o.sys == "win32") || (o.sys == "cygwin")) {
        m << "-DWIN32 -DMFRONT_COMPILING $(INCLUDES)\n\n";
      } else {
        m << "-fPIC $(INCLUDES)\n\n";
      }
    };
    if (!cSources.empty()) {
      write_cflags("CFLAGS", {});
      if (!c_optimisation_flags.has_value()) {
        write_compatibility_modes_flags("CFLAGS", cSources, write_cflags);
      }
    }
    if (!cudaSources.empty()) {
      m << "CUDAFLAGS := ";
      write_flags(cuda_preprocessor_flags);
      write_flags(cuda_flags);
      if (cuda_optimisation_flags.has_value()) {
        write_flags(*cuda_optimisation_flags);
      }
      m << "$(INCLUDES)\n\n";
    }
    if (!hipSources.empty()) {
      m << "HIPFLAGS := ";
      write_flags(hip_preprocessor_flags);
      write_flags(hip_flags);
      if (hip_optimisation_flags.has_value()) {
        write_flags(*hip_optimisation_flags);
      }
      m << "$(INCLUDES)\n\n";
    }
    // sources list
    if (!cppSources.empty()) {
      m << "SRCCXX = ";
      auto p4 = cppSources.begin();
      while (p4 != cppSources.end()) {
        m << *p4;
        if (++p4 != cppSources.end()) {
          m << " ";
        }
      }
      m << "\n\n";
    }
    if (!cSources.empty()) {
      m << "SRC = ";
      auto p4 = cSources.begin();
      while (p4 != cSources.end()) {
        m << *p4;
        if (++p4 != cSources.end()) {
          m << " ";
        }
      }
      m << "\n\n";
    }
    if (!cudaSources.empty()) {
      m << "SRCCUDA = ";
      auto p4 = cudaSources.begin();
      while (p4 != cudaSources.end()) {
        m << *p4;
        if (++p4 != cudaSources.end()) {
          m << " ";
        }
      }
      m << "\n\n";
    }
    if (!hipSources.empty()) {
      m << "SRCHIP = ";
      auto p4 = hipSources.begin();
      while (p4 != hipSources.end()) {
        m << *p4;
        if (++p4 != hipSources.end()) {
          m << " ";
        }
      }
      m << "\n\n";
    }
    if (!o.nodeps) {
      if (!cppSources.empty()) {
        m << "makefiles1 = $(SRCCXX:.cxx=.d)\n";
        m << "makefiles2 = $(makefiles1:.cpp=.d)\n";
      }
      if (!cSources.empty()) {
        m << "makefiles3 = $(SRC:.c=.d)\n";
      }
      if (!cudaSources.empty()) {
        m << "makefiles4 = $(SRCCUDA:.cu=.d)\n";
      }
      if (!hipSources.empty()) {
        m << "makefiles5 = $(SRCHIP:.hip=.d)\n";
      }
      m << "makefiles  =";
      if (!cppSources.empty()) {
        m << " $(makefiles2)";
      }
      if (!cSources.empty()) {
        m << " $(makefiles3)";
      }
      if (!cudaSources.empty()) {
        m << " $(makefiles4)";
      }
      if (!hipSources.empty()) {
        m << " $(makefiles5)";
      }
    }
    m << "\n\n";
    m << ".PHONY = ";
    m << "all install clean";
    for (const auto& l : t.libraries) {
      if ((l.name != "MFrontMaterialLaw") && (l.name != "MFrontBehaviour")) {
        m << " " << getLibraryFullName(l);
      }
    }
    for (const auto& target : t.specific_targets) {
      if ((target.first != "all") && (target.first != "clean")) {
        m << " " << target.first;
      }
    }
    m << "\n\n";
    m << "all : ";
    for (const auto& l : t.libraries) {
      if ((l.name != "MFrontMaterialLaw") && (l.name != "MFrontBehaviour")) {
        m << getLibraryFullName(l) << " ";
      }
    }
    auto p5 = t.specific_targets.find("all");
    if (p5 != t.specific_targets.end()) {
      std::copy(p5->second.deps.begin(), p5->second.deps.end(),
                std::ostream_iterator<std::string>(m, " "));
      m << "\n";
      for (const auto& cmd : p5->second.cmds) {
        m << "\t" << cmd << "\n";
      }
    }
    m << "\n\n";
    for (const auto& target : t.specific_targets) {
      if ((target.first != "all") && (target.first != "clean")) {
        m << target.first << " :";
        for (const auto& dependency : target.second.deps) {
          m << " " << getTargetName(t, dependency);
        }
        for (const auto& source : target.second.sources) {
          m << " " << source;
        }
        m << '\n';
        for (const auto& cmd : target.second.cmds) {
          m << "\t" << cmd << '\n';
        }
        m << "\n";
      }
    }
    for (const auto& l : t.libraries) {
      if ((l.name == "MFrontMaterialLaw") || (l.name == "MFrontBehaviour")) {
        continue;
      }
      m << getLibraryFullName(l) << " : ";
      auto dep = getLibrarySourcesAndDependencies(t, o, l.name);
      const auto hasCxxSources = dep.first[0];
      const auto hasCUDASources = dep.first[1];
      const auto hasHIPSources = dep.first[2];
      if (hasCUDASources && hasHIPSources) {
        tfel::raise(
            "generateMakeFile: can't mix HIP and CUDA sources in library '" +
            getLibraryFullName(l) + "'");
      }
      if (!dep.second.first.empty()) {
        m << dep.second.first;
      }
      if (!dep.second.second.empty()) {
        auto sl = dep.second.second;
        m << sl;
      }
      m << "\n\t";
      if (hasCUDASources) {
        m << sb << cuda << " ";
      } else if (hasHIPSources) {
        m << sb << hip << " ";
      } else if (hasCxxSources) {
        m << sb << cxx << " ";
      } else {
        m << sb << cc << " ";
      }
      if (o.sys == "win32") {
        m << "-shared -Wl,--add-stdcall-alias,--out-implib,lib" << l.name
          << "_dll.a,-no-undefined ";
      } else if (o.sys == "cygwin") {
        m << "-shared -Wl,--add-stdcall-alias,--out-implib,cyg" << l.name
          << "_dll.a,-no-undefined ";
      } else if (o.sys == "apple") {
        m << "-bundle -Wl,-headerpad_max_install_names ";
      } else {
        m << "-shared ";
      }
      m << "$^  -o $@ ";
      m << getLibraryLinkFlags(t, o, l.name);
      if (o.sys == "default") {
        // as on macOS (see below), the library looks for TFEL' libraries
        // in the installation directory of TFEL. `-Xlinker` is understood
        // by all the compilers linking the libraries, including `nvcc` and
        // `hipcc` (libraries with CUDA or HIP sources), which do not
        // understand `-Wl`.
        if (o.setRPATH) {
          m << "-Xlinker -rpath -Xlinker \"$(strip $(shell " << tfel_config
            << " --library-path))\" ";
        }
      }
      // the linker flags may contain libraries (for instance `-ltbb`) which
      // must be given after the object files, otherwise they are ignored by
      // linkers using the `--as-needed` policy
      if (!ldflags.empty()) {
        m << " $(LDFLAGS)";
      }
      m << "\n";
      if (o.sys == "apple") {
        m << "\tinstall_name_tool -add_rpath  $(shell " << tfel_config
          << " --library-path)  $@\n";
      }
      m << "\n";
    }
    // install target
    auto get_install_path = [](const LibraryDescription& l) {
      const auto ipath =
          l.install_path.empty() ? getInstallPath() : l.install_path;
      if ((tfel::utilities::starts_with(ipath, "$(env ")) ||
          (tfel::utilities::ends_with(ipath, ")"))) {
        return "$(" + ipath.substr(6, ipath.size() - 7) + ")";
      }
      return ipath;
    };
    m << "install : ";
    for (const auto& l : t.libraries) {
      const auto ipath = get_install_path(l);
      if (!ipath.empty()) {
        m << " " << getLibraryFullName(l);
      }
    }
    // creating installation directories
    auto install_paths = std::set<std::string>{};
    for (const auto& l : t.libraries) {
      const auto ipath = get_install_path(l);
      if ((!ipath.empty()) && (install_paths.count(ipath) == 0)) {
        m << "\n\t" << sb << "mkdir -p " << ipath;
        install_paths.insert(ipath);
      }
    }
    // copying links
    for (const auto& l : t.libraries) {
      const auto ipath = get_install_path(l);
      if (!ipath.empty()) {
        m << "\n\t" << sb << "cp " << getLibraryFullName(l) << " " << ipath;
      }
    }
    m << "\n\n";
    // clean target
    m << "clean : ";
    p5 = t.specific_targets.find("clean");
    if (p5 != t.specific_targets.end()) {
      std::copy(p5->second.deps.begin(), p5->second.deps.end(),
                std::ostream_iterator<std::string>(m, " "));
    }
    m << "\n";
    if ((o.sys == "win32") || (o.sys == "cygwin")) {
      m << "\t" << sb << "rm -f *.o *.dll *.d *.d.*\n";
    } else if (o.sys == "apple") {
      m << "\t" << sb << "rm -f *.o *.bundle *.d *.d*\n";
    } else {
      m << "\t" << sb << "rm -f *.o *.so *.d *.d.*\n";
    }
    if (p5 != t.specific_targets.end()) {
      for (const auto& cmd : p5->second.cmds) {
        m << "\t" << sb << cmd << '\n';
      }
    }
    m << "\n";
    if (!o.nodeps) {
      m << "-include $(makefiles)\n\n";
    }
    // generic rules for objects file generation
    if (!cppSources.empty()) {
      m << "%.o:%.cxx\n";
      m << "\t" << sb << cxx << " $(CXXFLAGS) $< -o $@ -c\n\n";
      m << "%.o:%.cpp\n";
      m << "\t" << sb << cxx << " $(CXXFLAGS) $< -o $@ -c\n\n";
    }
    if (!cSources.empty()) {
      m << "%.o:%.c\n";
      m << "\t" << sb << cc << " $(CFLAGS) $< -o $@ -c\n\n";
    }
    if (!cudaSources.empty()) {
      m << "%.o:%.cu\n";
      m << "\t" << sb << cuda << " $(CUDAFLAGS) $< -o $@ -c\n\n";
    }
    if (!hipSources.empty()) {
      m << "%.o:%.hip\n";
      m << "\t" << sb << hip << " $(HIPFLAGS) $< -o $@ -c\n\n";
    }
    if (!o.nodeps) {
      if (!cudaSources.empty()) {
        m << "%.d:%.cu\n";
        m << "\t" << sb << "set -e; rm -f $@;	    \\\n";
        m << "\t" << cuda << " -M $(CUDAFLAGS) $< > $@.$$$$; \\\n";
        m << "\tsed 's,\\($*\\)\\.o[ :]*,\\1.o $@ : ,g' < $@.$$$$ > $@; "
             "\\\n";
        m << "\trm -f $@.$$$$\n\n";
      }
      if (!hipSources.empty()) {
        m << "%.d:%.hip\n";
        m << "\t" << sb << "set -e; rm -f $@;	    \\\n";
        m << "\t" << hip << " -M $(HIPFLAGS) $< > $@.$$$$; \\\n";
        m << "\tsed 's,\\($*\\)\\.o[ :]*,\\1.o $@ : ,g' < $@.$$$$ > $@; "
             "\\\n";
        m << "\trm -f $@.$$$$\n\n";
      }
      if (!cppSources.empty()) {
        m << "%.d:%.cxx\n";
        m << "\t" << sb << "set -e; rm -f $@;	    \\\n";
        m << "\t$(CXX) -M $(CXXFLAGS) $< > $@.$$$$; \\\n";
        m << "\tsed 's,\\($*\\)\\.o[ :]*,\\1.o $@ : ,g' < $@.$$$$ > $@; "
             "\\\n";
        m << "\trm -f $@.$$$$\n\n";
        m << "%.d:%.cpp\n";
        m << "\t" << sb << "set -e; rm -f $@;       \\\n";
        m << "\t$(CXX) -M $(CXXFLAGS) $< > $@.$$$$; \\\n";
        m << "\tsed 's,\\($*\\)\\.o[ :]*,\\1.o $@ : ,g' < $@.$$$$ > $@; "
             "\\\n";
        m << "\trm -f $@.$$$$\n\n";
      }
      if (!cSources.empty()) {
        m << "%.d:%.c\n";
        m << "\t" << sb << "set -e; rm -f $@;    \\\n";
        m << "\t$(CC) -M $(CFLAGS) $< > $@.$$$$; \\\n";
        m << "\tsed 's,\\($*\\)\\.o[ :]*,\\1.o $@ : ,g' < $@.$$$$ > $@; "
             "\\\n";
        m << "\trm -f $@.$$$$\n";
      }
    }
    m.close();
  }

  void callMake(const std::string& t,
                const std::string& d,
                const std::string& f) {
    const char* make = getMakeCommand();
    const char* silent = getDebugMode() ? nullptr : "-s";
    const char* const argv[] = {make,      "-C",      d.c_str(), "-f",
                                f.c_str(), t.c_str(), silent,    nullptr};
    auto error = [&argv, &t](const std::string& e) {
      auto msg = "callMake: can't build target '" + t + "'\n";
      if (!e.empty()) {
        msg += e + '\n';
      }
      msg += "Command was: ";
      for (const char* const* a = argv; *a != nullptr; ++a) {
        msg += *a;
        msg += ' ';
      }
      tfel::raise(msg);
    };
    tfel::raise_if(::strlen(make) == 0u, "callMake: empty make command");
#if (defined _WIN32 || defined _WIN64) && (!defined __CYGWIN__)
    if (_spawnvp(_P_WAIT, make, argv) != 0) {
      error("");
    }
#else
    const auto child_pid = fork();
    if (child_pid != 0) {
      int status;
      if (wait(&status) == -1) {
        error(
            "something went wrong while "
            "waiting end of make process");
      }
      if (status != 0) {
        error(
            "Libraries building went wrong. "
            "This may be due to an error in your implementation.\n"
            "In rarer cases, this may be due to a "
            "incompatibility with a previous run of MFront and you "
            "may want to remove to the 'include' and 'src' directories. "
            "You may also invoke MFront with the `--verbose=debug` flag for "
            "more (hopefully helpful) information.");
      }
    } else {
      execvp(make, const_cast<char* const*>(argv));
      ::exit(EXIT_FAILURE);
    }
#endif
  }

}  // end of namespace mfront
