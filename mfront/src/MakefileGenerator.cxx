/*!
 * \file   mfront/src/MakefileGenerator.cxx
 * \brief
 * \author Thomas Helfer
 * \date 16/08/2015
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <set>
#include <array>
#include <cctype>
#include <cstring>
#include <ostream>
#include <sstream>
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

  /*!
   * \brief split a whitespace-separated option list, honouring single
   * and double quotes and backslash escapes.
   *
   * Quotes and escapes are preserved in the returned tokens so that the
   * result can be written back to a Makefile unchanged.
   */
  static std::vector<std::string> splitShellOptions(const std::string& s) {
    auto r = std::vector<std::string>{};
    auto token = std::string{};
    char quote = '\0';
    bool escaped = false;
    for (const char c : s) {
      if (escaped) {
        token.push_back(c);
        escaped = false;
        continue;
      }
      if (c == '\\') {
        token.push_back(c);
        escaped = true;
        continue;
      }
      if (quote != '\0') {
        token.push_back(c);
        if (c == quote) {
          quote = '\0';
        }
        continue;
      }
      if ((c == '\'') || (c == '"')) {
        quote = c;
        token.push_back(c);
        continue;
      }
      if (std::isspace(static_cast<unsigned char>(c))) {
        if (!token.empty()) {
          r.push_back(token);
          token.clear();
        }
        continue;
      }
      token.push_back(c);
    }
    if (!token.empty()) {
      r.push_back(token);
    }
    return r;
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

  // res.first[0]: true if the target has C++ source files
  // res.first[1]: true if the target has Fortran source files
  // res.first[2]: true if the target has CUDA source files
  // res.first[3]: true if the target has HIP source files
  // res.second.first : list of object files
  // res.second.second: list of library dependencies
  static std::pair<std::array<bool, 4u>, std::pair<std::string, std::string>>
  getLibrarySourcesAndDependencies(const TargetsDescription& t,
                                   const GeneratorOptions& o,
                                   const std::string& name) {
    const auto& l = t.getLibrary(name);
    auto res =
        std::pair<std::array<bool, 4u>, std::pair<std::string, std::string>>{};
    res.first = {false, false, false, false};
    for (const auto& s : l.sources) {
      if ((s.ends_with(".cpp")) || (s.ends_with(".cxx"))) {
        res.first[0] = true;
        res.second.first += s.substr(0, s.size() - 4) + ".o ";
      }
      if (s.ends_with(".c")) {
        res.second.first += s.substr(0, s.size() - 2) + ".o ";
      }
      // Fortran sources (used by interfaces such as OpenRadioss)
      if (s.ends_with(".f90")) {
        res.first[1] = true;
        res.second.first += s.substr(0, s.size() - 4) + ".o ";
      }
      if (s.ends_with(".f")) {
        res.first[1] = true;
        res.second.first += s.substr(0, s.size() - 2) + ".o ";
      }
      if (s.ends_with(".cu")) {
        res.first[2] = true;
        res.second.first += s.substr(0, s.size() - 3) + ".o ";
      }
      if (s.ends_with(".hip")) {
        res.first[3] = true;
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
    auto get_compiler = [&cm](const char* const env,
                              const ConfigurationManager::Language l)
        -> std::optional<std::string> {
      const auto* const compiler = std::getenv(env);
      if (compiler != nullptr) {
        return compiler;
      }
      const auto ocompiler = cm.getCompiler(l);
      if (ocompiler.has_value()) {
        return *ocompiler;
      }
      return {};
    };
    auto get_compilation_flags =
        [&cm](const char* const env, const ConfigurationManager::Language l,
              const ConfigurationManager::LanguageOptionCategory c)
        -> std::vector<std::string> {
      const auto* const opts = std::getenv(env);
      if (opts != nullptr) {
        return std::vector<std::string>{std::string{opts}};
      }
      const auto opts2 = cm.getCompilationOptions(l, c);
      if (opts2.has_value()) {
        return *opts2;
      }
      return {};
    };
    auto get_preprocessor_flags = [&cm](const ConfigurationManager::Language l)
        -> std::vector<std::string> {
      const auto opts =
          cm.getCompilationOptions(l, ConfigurationManager::PREPROCESSOR_FLAGS);
      if (opts.has_value()) {
        return *opts;
      }
      return {};
    };
    auto get_linker_flags =
        [&cm](const char* const env,
              const ConfigurationManager::LinkerOptionCategory c)
        -> std::vector<std::string> {
      const auto* const opts = std::getenv(env);
      if (opts != nullptr) {
        return std::vector<std::string>{std::string{opts}};
      }
      const auto opts2 = cm.getLinkerOptions(c);
      if (opts2.has_value()) {
        return *opts2;
      }
      return {};
    };
    auto transform_flag = [](const std::string& flag) {
      if ((tfel::utilities::starts_with(flag, "$(shell ")) ||
          (tfel::utilities::ends_with(flag, ")"))) {
        return "$(strip " + flag + ")";
      }
      return flag;
    };
    MFrontLockGuard lock;
    const auto c_compiler = get_compiler("CC", ConfigurationManager::C);
    const auto cxx_compiler = get_compiler("CXX", ConfigurationManager::CXX);
    const auto cuda_compiler =
        get_compiler("CUDA_COMPILER", ConfigurationManager::CUDA);
    const auto hip_compiler =
        get_compiler("HIP_COMPILER", ConfigurationManager::HIP);
    // Fortran is not described by ConfigurationManager, but interfaces such
    // as OpenRadioss generate Fortran sources
    const auto env_fc = ::getenv("FC");
    const auto fflags = ::getenv("FFLAGS");
    const auto inc = ::getenv("INCLUDES");
    const auto include_paths = cm.getIncludePaths();
    const auto cxx_preprocessor_flags =
        get_preprocessor_flags(ConfigurationManager::CXX);
    const auto cxxflags =
        get_compilation_flags("CXXFLAGS", ConfigurationManager::CXX,
                              ConfigurationManager::COMPILATION_FLAGS);
    const auto c_preprocessor_flags =
        get_preprocessor_flags(ConfigurationManager::C);
    const auto cflags =
        get_compilation_flags("CFLAGS", ConfigurationManager::C,
                              ConfigurationManager::COMPILATION_FLAGS);
    const auto cuda_preprocessor_flags =
        get_preprocessor_flags(ConfigurationManager::CUDA);
    const auto cuda_flags =
        get_compilation_flags("CUDAFLAGS", ConfigurationManager::CUDA,
                              ConfigurationManager::COMPILATION_FLAGS);
    const auto hip_preprocessor_flags =
        get_preprocessor_flags(ConfigurationManager::HIP);
    const auto hip_flags =
        get_compilation_flags("HIPFLAGS", ConfigurationManager::HIP,
                              ConfigurationManager::COMPILATION_FLAGS);
    const auto ldflags =
        get_linker_flags("LDFLAGS", ConfigurationManager::LINKER_FLAGS);
    const auto sb = o.silentBuild ? "@" : "";
    const auto cc = c_compiler.value_or("$(CC)");
    const auto cxx = cxx_compiler.value_or("$(CXX)");
    const auto cuda = cuda_compiler.value_or("$(CUDA_COMPILER)");
    const auto hip = hip_compiler.value_or("$(HIP_COMPILER)");
    // Always reference the Make variable in the compilation rules: the
    // environment value, if any, is assigned to FC above, so that an FC
    // given on the make command line still wins.
    const auto fc = std::string{"$(FC)"};
    const auto tfel_config = tfel::getTFELConfigExecutableName();
    auto mfile = d + tfel::system::dirStringSeparator() + f;
    std::ofstream m(mfile);
    m.exceptions(std::ios::badbit | std::ios::failbit);
    tfel::raise_if(!m, "generateMakeFile: can't open file '" + mfile + "'");
    auto cppSources = std::set<std::string>{};
    auto cSources = std::set<std::string>{};
    auto fSources = std::set<std::string>{};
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
        if (src.ends_with(".f90")) {
          fSources.insert(src);
        }
        if (src.ends_with(".f")) {
          fSources.insert(src);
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
      m << "CUDA_COMPILER := " << *(cuda_compiler) << "\n";
    }
    if (hip_compiler.has_value()) {
      m << "HIP_COMPILER := " << *(hip_compiler) << "\n";
    }
    auto compilers_written =
        (c_compiler.has_value()) || (cxx_compiler.has_value()) ||
        (cuda_compiler.has_value()) || (hip_compiler.has_value());
    if (env_fc != nullptr) {
      m << "FC := " << env_fc << "\n";
      compilers_written = true;
    } else if (!fSources.empty()) {
      // make predefines FC=f77 (origin 'default'), which is usually not
      // installed; only replace that built-in, so that an FC given on
      // the command line or inherited from the environment still wins.
      // Note that 'FC ?= gfortran' would be a no-op here.
      m << "ifeq ($(origin FC),default)\n"
        << "FC := gfortran\n"
        << "endif\n";
      compilers_written = true;
    }
    if (compilers_written) {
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
    // Fortran include paths. Only -I entries are forwarded: INCLUDES
    // also carries the C++ preprocessor and standard flags
    // (tfel-config --cppflags --compiler-flags, i.e. -DTFEL_ARCH64
    // -std=c++...), which the Fortran compiler would reject.
    if (!fSources.empty()) {
      // the include list above may end without a trailing newline
      m << "\n";
      auto fincludes = std::vector<std::string>{};
      if (inc != nullptr) {
        // INCLUDES is a whitespace-separated list of C/C++ preprocessor
        // options. Only the -I entries make sense for Fortran: forwarding
        // the whole string would pass flags such as -std=c++20 to the
        // Fortran compiler.
        const auto flags = splitShellOptions(inc);
        for (auto i = std::vector<std::string>::size_type{}; i != flags.size();
             ++i) {
          if (flags[i] == "-I") {
            if (i + 1 != flags.size()) {
              fincludes.emplace_back("-I" + flags[++i]);
            }
          } else if ((flags[i].size() > 2u) &&
                     (flags[i].compare(0u, 2u, "-I") == 0)) {
            fincludes.emplace_back(flags[i]);
          }
        }
      }
      for (const auto& path : include_paths) {
        fincludes.emplace_back("-I\"" + transform_flag(path) + '"');
      }
      fincludes.emplace_back("-I../include");
      for (const auto& path : o.include_paths) {
        fincludes.emplace_back("-I" + path);
      }
      for (const auto& l : t.libraries) {
        for (const auto& id : l.include_directories) {
          insert_if(fincludes, "-I\"" + transform_flag(id) + '"');
        }
      }
      for (const auto& dir : SearchPathsHandler::getSearchPaths()) {
        insert_if(fincludes, "-I\"" + dir + '"');
      }
      m << "FINCLUDES :=";
      for (const auto& fi : fincludes) {
        m << " " << fi;
      }
      m << "\n";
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
    auto write_default_c_cxx_flags = [&o, &m, &tfel_config] {
      switch (o.olevel) {
        case GeneratorOptions::LEVEL2:
          m << "$(shell " << tfel_config << " --oflags --oflags2) ";
          break;
        case GeneratorOptions::LEVEL1:
          m << "$(shell " << tfel_config << " --oflags) ";
          break;
        case GeneratorOptions::LEVEL0:
          m << "$(shell " << tfel_config << " --oflags0) ";
          break;
      }
      if (o.debugFlags) {
        m << "$(shell " << tfel_config << " --debug-flags) ";
      }
    };
    // CXXFLAGS
    if (!cppSources.empty()) {
      m << "CXXFLAGS := ";
      for (const auto& flag : cxx_preprocessor_flags) {
        m << transform_flag(flag) << " ";
      }
      if (!cxxflags.empty()) {
        for (const auto& flag : cxxflags) {
          m << transform_flag(flag) << " ";
        }
      } else {
        m << "-Wall -Wfatal-errors ";
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
        m << "-ansi ";
#endif /* __CYGWIN__ */
        write_default_c_cxx_flags();
      }
      if ((o.sys == "win32") || (o.sys == "cygwin")) {
        m << "-DWIN32 -DMFRONT_COMPILING $(INCLUDES) \n\n";
      } else {
        m << "-fPIC $(INCLUDES) \n\n";
      }
    }
    // CFLAGS
    if (!cSources.empty()) {
      m << "CFLAGS := ";
      for (const auto& flag : c_preprocessor_flags) {
        m << transform_flag(flag) << " ";
      }
      if (!cflags.empty()) {
        for (const auto& flag : cflags) {
          m << transform_flag(flag) << " ";
        }
      } else {
        m << "-W -Wall -Wfatal-errors ";
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
        m << "-ansi -std=c99 ";
#endif /* __CYGWIN__ */
        write_default_c_cxx_flags();
      }
      if ((o.sys == "win32") || (o.sys == "cygwin")) {
        m << "-DWIN32 -DMFRONT_COMPILING $(INCLUDES)\n\n";
      } else {
        m << "-fPIC $(INCLUDES)\n\n";
      }
    }
    // FFLAGS (Fortran sources generated by interfaces such as OpenRadioss)
    if (!fSources.empty()) {
      m << "FFLAGS := -W -Wall -Wfatal-errors ";
      if (fflags != nullptr) {
        m << fflags << " ";
      }
      if (!((o.sys == "win32") || (o.sys == "cygwin"))) {
        m << "-fPIC ";
      }
      m << "$(FINCLUDES)\n\n";
    }
    if (!cudaSources.empty()) {
      m << "CUDAFLAGS := ";
      for (const auto& flag : cuda_preprocessor_flags) {
        m << transform_flag(flag) << " ";
      }
      if (!cuda_flags.empty()) {
        for (const auto& flag : cuda_flags) {
          m << transform_flag(flag) << " ";
        }
      }
      m << "$(INCLUDES)\n\n";
    }
    if (!hipSources.empty()) {
      m << "HIPFLAGS := ";
      for (const auto& flag : hip_preprocessor_flags) {
        m << transform_flag(flag) << " ";
      }
      if (!hip_flags.empty()) {
        for (const auto& flag : hip_flags) {
          m << transform_flag(flag) << " ";
        }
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
      const auto hasFortranSources = dep.first[1];
      const auto hasCUDASources = dep.first[2];
      const auto hasHIPSources = dep.first[3];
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
      } else if (hasFortranSources) {
        // link with the Fortran compiler driver so that the Fortran
        // runtime of the selected compiler (gfortran, flang, ifx, ...)
        // is brought in without hard-coding a library name
        m << sb << fc << " ";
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
    if (!fSources.empty()) {
      m << "%.o:%.f\n";
      m << "\t" << sb << fc << " $(FFLAGS) $< -o $@ -c\n\n";
      m << "%.o:%.f90\n";
      m << "\t" << sb << fc << " $(FFLAGS) $< -o $@ -c\n\n";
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
