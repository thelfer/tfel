/*!
 * \file  TargetsDescription.cxx
 * \brief
 * \author Thomas Helfer
 * \date 09/05/2015
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <ostream>
#include <algorithm>
#include <stdexcept>
#include "TFEL/Raise.hxx"
#include "MFront/MFrontUtilities.hxx"
#include "MFront/TargetsDescription.hxx"

namespace mfront {

  TargetsDescription::TargetsDescription() = default;
  TargetsDescription::TargetsDescription(const TargetsDescription&) = default;
  TargetsDescription::TargetsDescription(TargetsDescription&&) noexcept =
      default;
  TargetsDescription::~TargetsDescription() = default;

  LibraryDescription& TargetsDescription::getLibrary(
      const std::string& n,
      const std::string& pr,
      const std::string& s,
      const LibraryDescription::LibraryType t) {
    auto throw_if = [](const bool b, const std::string& msg) {
      tfel::raise_if(b, "TargetsDescription::getLibrary: " + msg);
    };
    auto c = [&n](const LibraryDescription& l) { return l.name == n; };
    const auto b = this->libraries.begin();
    const auto e = this->libraries.end();
    const auto p = std::find_if(b, e, c);
    if (p == e) {
      this->libraries.emplace_back(n, pr, s, t);
      return this->libraries.back();
    }
    auto& l = *p;
    throw_if(l.prefix != pr, "unmatched library prefix for library '" + n +
                                 "'"
                                 " ('" +
                                 l.prefix + "' vs '" + pr + "')");
    throw_if(l.suffix != s, "unmatched library suffix for library '" + n +
                                "'"
                                " ('" +
                                l.suffix + "' vs '" + s + "')");
    throw_if(l.type != t, "unmatched library type for library '" + n +
                              "'"
                              " ('" +
                              convert(l.type) + "' vs '" + convert(t) + "')");
    return l;
  }

  LibraryDescription& TargetsDescription::getLibrary(const std::string& n,
                                                     const std::string& p) {
    const auto s = LibraryDescription::getDefaultLibrarySuffix(
        this->system, this->libraryType);
    return this->getLibrary(n, p, s, this->libraryType);
  }  // end of TargetsDescription::getLibrary

  LibraryDescription& TargetsDescription::getLibrary(const std::string& n,
                                                     const std::string& pr,
                                                     const std::string& s) {
    return this->getLibrary(n, pr, s, this->libraryType);
  }  // end of TargetsDescription::getLibrary

  LibraryDescription& TargetsDescription::getLibrary(const std::string& n) {
    auto c = [&n](const LibraryDescription& l) { return l.name == n; };
    const auto b = this->libraries.begin();
    const auto e = this->libraries.end();
    const auto p = std::find_if(b, e, c);
    if (p == e) {
      const auto pr = LibraryDescription::getDefaultLibraryPrefix(
          this->system, this->libraryType);
      const auto s = LibraryDescription::getDefaultLibrarySuffix(
          this->system, this->libraryType);
      this->libraries.emplace_back(n, pr, s, this->libraryType);
      return this->libraries.back();
    }
    return *p;
  }  // end of TargetsDescription::operator[]

  const LibraryDescription& TargetsDescription::getLibrary(
      const std::string& n) const {
    auto c = [&n](const LibraryDescription& l) { return l.name == n; };
    const auto b = this->libraries.begin();
    const auto e = this->libraries.end();
    const auto p = std::find_if(b, e, c);
    tfel::raise_if(p == e,
                   "TargetsDescription::operator[]: "
                   "no library named '" +
                       n + "'");
    return *p;
  }  // end of TargetsDescription::operator[]

  void mergeCompatibilityModes(TargetsDescription& d,
                               const TargetsDescription& s,
                               const std::set<std::string>& ignored_sources) {
    for (const auto& l : s.libraries) {
      for (const auto& src : l.sources) {
        if (ignored_sources.count(src) != 0) {
          continue;
        }
        const auto p = s.compatibility_modes.find(src);
        if (p != s.compatibility_modes.end()) {
          d.compatibility_modes.insert_or_assign(src, p->second);
        } else {
          // the source may have been generated previously with another mode
          d.compatibility_modes.erase(src);
        }
      }
    }
  }  // end of mergeCompatibilityModes

  std::map<std::optional<CompatibilityMode::Version>, std::vector<std::string>>
  sortSourcesByCompatibilityMode(const TargetsDescription& t,
                                 const std::vector<std::string>& sources) {
    auto r = std::map<std::optional<CompatibilityMode::Version>,
                      std::vector<std::string>>{};
    for (const auto& s : sources) {
      const auto p = t.compatibility_modes.find(s);
      if (p != t.compatibility_modes.end()) {
        r[p->second].push_back(s);
      } else {
        r[std::nullopt].push_back(s);
      }
    }
    return r;
  }  // end of sortSourcesByCompatibilityMode

  void mergeTargetsDescription(TargetsDescription& d,
                               const TargetsDescription& s,
                               const bool b) {
    // sources whose compatibility mode is kept. This set must be built before
    // merging the libraries.
    auto described_sources = std::set<std::string>{};
    if (!b) {
      for (const auto& l : d.libraries) {
        described_sources.insert(l.sources.begin(), l.sources.end());
      }
    }
    mergeCompatibilityModes(d, s, described_sources);
    for (const auto& ls : s.libraries) {
      auto& ld = d.getLibrary(ls.name, ls.prefix, ls.suffix, ls.type);
      mergeLibraryDescription(ld, ls);
    }
    for (const auto& h : s.headers) {
      if (std::find(d.headers.begin(), d.headers.end(), h) == d.headers.end()) {
        d.headers.push_back(h);
      }
    }
    for (const auto& t : s.specific_targets) {
      if (t.first == "all") {
        continue;
      }
      if (b) {
        d.specific_targets[t.first] = t.second;
      } else {
        if (d.specific_targets.find(t.first) == d.specific_targets.end()) {
          d.specific_targets[t.first] = t.second;
        }
      }
    }
    if (s.specific_targets.count("all") != 0) {
      auto& a = d.specific_targets["all"];
      const auto& as = s.specific_targets.at("all");
      for (const auto& dep : as.deps) {
        insert_if(a.deps, dep);
      }
    }
  }  // end of mergeTargetsDescription

  bool describes(const TargetsDescription& t, const std::string& n) {
    auto comp = [&n](const LibraryDescription& ld) { return ld.name == n; };
    return std::find_if(t.libraries.begin(), t.libraries.end(), comp) !=
           t.libraries.end();
  }  // end of describes

  std::ostream& operator<<(std::ostream& os, const TargetsDescription& t) {
    os << "{\n";
    for (const auto& l : t.libraries) {
      os << "library : " << l;
    }
    if (!t.headers.empty()) {
      write(os, t.headers, "headers");
    }
    if (!t.compatibility_modes.empty()) {
      os << "compatibility_modes : {\n";
      for (auto p = t.compatibility_modes.begin();
           p != t.compatibility_modes.end();) {
        os << "\"" << p->first << "\" : \"" << to_string(p->second) << "\"";
        os << (++p != t.compatibility_modes.end() ? ",\n" : "\n");
      }
      os << "};\n";
    }
    for (const auto& target : t.specific_targets) {
      os << "target : {\n";
      os << "name : \"" << target.first << "\";\n";
      write(os, target.second.deps, "dependencies");
      write(os, target.second.cmds, "commands");
      write(os, target.second.sources, "sources");
      write(os, target.second.libraries, "libraries");
      os << "};\n";
    }
    os << "};\n";
    return os;
  }

  template <>
  TargetsDescription read(
      tfel::utilities::CxxTokenizer::const_iterator& p,
      const tfel::utilities::CxxTokenizer::const_iterator pe) {
    using tfel::utilities::CxxTokenizer;
    const auto f = "read<TargetsDescription>";
    auto error = [&f](const std::string& m) {
      tfel::raise(std::string{f} + ": " + m);
    };
    auto get_vector = [&f](
                          std::vector<std::string>& v,
                          tfel::utilities::CxxTokenizer::const_iterator& pc,
                          const tfel::utilities::CxxTokenizer::const_iterator e,
                          const std::string& n) {
      tfel::raise_if(!v.empty(), std::string{f} + ": library member '" + n +
                                     "' multiply defined");
      auto c = pc;
      CxxTokenizer::readSpecifiedToken(f, ":", c, e);
      v = read<std::vector<std::string>>(c, e);
      CxxTokenizer::readSpecifiedToken(f, ";", c, e);
      pc = c;
    };
    TargetsDescription t;
    // parsing
    auto c = p;
    CxxTokenizer::readSpecifiedToken(f, "{", c, pe);
    CxxTokenizer::checkNotEndOfLine(f, c, pe);
    while ((c != pe) && (c->value != "}")) {
      if (c->value == "library") {
        ++c;
        CxxTokenizer::readSpecifiedToken(f, ":", c, pe);
        const auto l = read<LibraryDescription>(c, pe);
        CxxTokenizer::readSpecifiedToken(f, ";", c, pe);
        if (describes(t, l.name)) {
          error("library '" + l.name + "' multiply defined");
        }
        mergeLibraryDescription(
            t.getLibrary(l.name, l.prefix, l.suffix, l.type), l);
      } else if (c->value == "headers") {
        ++c;
        get_vector(t.headers, c, pe, "headers");
      } else if (c->value == "compatibility_modes") {
        if (!t.compatibility_modes.empty()) {
          error("compatibility modes multiply defined");
        }
        ++c;
        CxxTokenizer::readSpecifiedToken(f, ":", c, pe);
        CxxTokenizer::readSpecifiedToken(f, "{", c, pe);
        CxxTokenizer::checkNotEndOfLine(f, c, pe);
        while (c->value != "}") {
          const auto source = CxxTokenizer::readString(c, pe);
          CxxTokenizer::readSpecifiedToken(f, ":", c, pe);
          CxxTokenizer::checkNotEndOfLine(f, c, pe);
          t.compatibility_modes.insert_or_assign(
              source,
              CompatibilityMode::fromString(CxxTokenizer::readString(c, pe)));
          CxxTokenizer::checkNotEndOfLine(f, c, pe);
          if (c->value != "}") {
            CxxTokenizer::readSpecifiedToken(f, ",", c, pe);
            CxxTokenizer::checkNotEndOfLine(f, c, pe);
          }
        }
        CxxTokenizer::readSpecifiedToken(f, "}", c, pe);
        CxxTokenizer::readSpecifiedToken(f, ";", c, pe);
      } else if (c->value == "target") {
        auto name = std::string{};
        auto deps = std::vector<std::string>{};
        auto cmds = std::vector<std::string>{};
        auto sources = std::vector<std::string>{};
        auto libraries = std::vector<std::string>{};
        ++c;
        CxxTokenizer::readSpecifiedToken(f, ":", c, pe);
        CxxTokenizer::readSpecifiedToken(f, "{", c, pe);
        while ((c != pe) && (c->value != "}")) {
          if (c->value == "name") {
            if (!name.empty()) {
              error("target name '" + name + "' multiply defined");
            }
            ++c;
            CxxTokenizer::readSpecifiedToken(f, ":", c, pe);
            name = CxxTokenizer::readString(c, pe);
            CxxTokenizer::readSpecifiedToken(f, ";", c, pe);
          } else if (c->value == "dependencies") {
            ++c;
            get_vector(deps, c, pe, "dependencies");
          } else if (c->value == "commands") {
            ++c;
            get_vector(cmds, c, pe, "commands");
          } else if (c->value == "sources") {
            ++c;
            get_vector(sources, c, pe, "sources");
          } else if (c->value == "libraries") {
            ++c;
            get_vector(libraries, c, pe, "libraries");
          } else {
            error("unsupported tag '" + c->value +
                  "' "
                  "for specific target description");
          }
        }
        CxxTokenizer::readSpecifiedToken(f, "}", c, pe);
        CxxTokenizer::readSpecifiedToken(f, ";", c, pe);
        if (name.empty()) {
          error("unspecified specific target name");
        }
        if (t.specific_targets.find(name) != t.specific_targets.end()) {
          error("specific target '" + name + "' multiply defined");
        }
        auto& st = t.specific_targets[name];
        std::swap(st.deps, deps);
        std::swap(st.cmds, cmds);
        std::swap(st.sources, sources);
        std::swap(st.libraries, libraries);
      } else {
        error("unsupported tag '" + c->value + "'");
      }
    }
    CxxTokenizer::readSpecifiedToken(f, "}", c, pe);
    CxxTokenizer::readSpecifiedToken(f, ";", c, pe);
    p = c;
    return t;
  }  // end of read

}  // end of namespace mfront
