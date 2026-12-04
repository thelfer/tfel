/*!
 * \file  src/Utilities/StringAlgorithms.cxx
 * \brief
 * \author Thomas Helfer
 * \brief 03 mar 2011
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

/*!
 * The conversions of a string to a floating point number in a given locale, as
 * `strtod_l`, and that of a locale, `newlocale`, are declared by the standard
 * headers of `macOS` only when the non strictly conformant interfaces are
 * requested, which is not the case with `-std=c++20`, see
 * `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS`
 */
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif /* defined(__APPLE__) && !defined(_DARWIN_C_SOURCE) */

#include <cerrno>
#include <clocale>
#include <cstdlib>
#include <sstream>
#include <algorithm>
#include <concepts>
#include <locale>
#include <stdexcept>
#include "TFEL/Raise.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"

namespace tfel::utilities {

  bool starts_with(std::string_view s1, std::string_view s2) {
    return ((s1.size() >= s2.size()) &&
            (std::equal(s2.begin(), s2.end(), s1.begin())));
  }  // end of starts_with

  bool ends_with(std::string_view s1, std::string_view s2) {
    return ((s1.size() >= s2.size()) &&
            (std::equal(s2.rbegin(), s2.rend(), s1.rbegin())));
  }  // end of ends_with

  std::vector<std::string> tokenize(std::string_view s,
                                    const char c,
                                    const bool keep_empty_strings) {
    std::vector<std::string> res;
    // leading delimiters give empty strings, which are kept only on demand
    auto b =
        keep_empty_strings ? std::string::size_type{} : s.find_first_not_of(c);
    auto e = s.find_first_of(c, b);
    while (std::string::npos != e || std::string::npos != b) {
      // Found a token, add it to the vector.
      res.emplace_back(s.substr(b, e - b));
      if (keep_empty_strings) {
        b = e == std::string::npos ? e : e + 1;
      } else {
        b = s.find_first_not_of(c, e);
      }
      e = s.find_first_of(c, b);
    }
    return res;
  }  // end of tokenize

  std::vector<std::string> tokenize(std::string_view s, std::string_view d) {
    std::vector<std::string> res;
    const auto sl = s.length();
    const auto dl = d.length();
    auto b = std::string::size_type{};
    // an empty delimiter is never found, as in replace_all
    auto e = d.empty() ? std::string::npos : s.find(d, b);
    while (e != std::string::npos) {
      res.emplace_back(s.substr(b, e - b));
      b = e + dl;
      e = s.find(d, b);
    }
    if (b != sl) {
      res.emplace_back(s.substr(b));
    }
    return res;
  }  // end of tokenize

  std::string replace_all(std::string_view s,
                          std::string_view s1,
                          std::string_view s2,
                          const std::string::size_type ps) {
    std::string r;
    replace_all(r, s, s1, s2, ps);
    return r;
  }

  void replace_all(std::string& r,
                   std::string_view s,
                   std::string_view s1,
                   std::string_view s2,
                   const std::string::size_type ps) {
    using namespace std;
    string::size_type rs;
    string::size_type pos = min(ps, s.size());
    string::size_type p;
    // the characters before the beginning of the search are kept
    r.assign(s.substr(0, pos));
    if (s.empty()) {
      return;
    }
    if (!s1.empty()) {
      p = s.find(s1, pos);
      while (p != string::npos) {
        rs = r.size();
        r.resize(rs + p - pos + s2.size());
        //	  copy(s.begin()+pos,s.begin()+p,r.begin()+rs);
        copy(&s[0] + pos, &s[0] + p, &r[0] + rs);
        copy(s2.begin(), s2.end(), &r[0] + rs + p - pos);
        pos = p + s1.size();
        p = s.find(s1, pos);
      }
    }
    rs = r.size();
    r.resize(rs + s.size() - pos);
    copy(&s[0] + pos, &s[0] + s.size(), &r[0] + rs);
  }

  std::string replace_all(std::string_view c, const char c1, const char c2) {
    std::string s(c);
    std::string::size_type p = 0u;
    if (s.empty()) {
      return "";
    }
    while ((p = s.find(c1, p)) != std::string::npos) {
      s[p] = c2;
      p += 1u;
    }
    return s;
  }

  void replace_all(std::string& s, const char c, std::string_view n) {
    std::string::size_type p = 0u;
    std::string::size_type ns = n.size();
    if (s.empty()) {
      return;
    }
    while ((p = s.find(c, p)) != std::string::npos) {
      s.replace(p, 1u, n);
      p += ns;
    }
  }

  namespace internals {

#if defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS)

#if defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__)
    //! the type of the handle of a locale of the `UC` runtime of `Windows`
    using numeric_locale = _locale_t;
    /*!
     * \return the handle of the locale in which the strings which hold a number
     * are converted, that of the `C` locale, whose decimal point is `.`
     * \return `0` if the locale could not be created
     */
    static numeric_locale create_numeric_locale() {
      return _create_locale(LC_NUMERIC, "C");
    }
#else  /* defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) */
    //! the type of the handle of a locale of a `POSIX` platform
    using numeric_locale = locale_t;
    /*!
     * \return the handle of the locale in which the strings which hold a number
     * are converted, that of the `C` locale, whose decimal point is `.`
     * \return `0` if the locale could not be created
     */
    static numeric_locale create_numeric_locale() {
      return newlocale(LC_NUMERIC_MASK, "C", static_cast<locale_t>(nullptr));
    }
#endif /* defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) */

    /*!
     * \return the handle of the locale of the numeric conversions
     *
     * The locale is created when the first number is converted and is never
     * released: a number may be converted during the destruction of the static
     * objects of another translation unit, after that of the objects of this
     * one, and using a locale which would have been released by then would be
     * an error. The locale is that of the `C` locale, which is never modified
     * by the process, so that reading it concurrently is safe
     */
    static numeric_locale get_numeric_locale() {
      static const numeric_locale l = create_numeric_locale();
      return l;
    }

#endif /* TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS */

    /*!
     * \return the value of the number whose spelling `strtod` reads at the
     * given address, in the locale of the `C` locale and not in that of the
     * process
     * \param[in]     s:  beginning of the spelling of the number
     * \param[out]    pe: address of the first character which is not a part of
     *                    the number
     *
     * `strtod` uses the `LC_NUMERIC` category of the locale of the process,
     * which may require another decimal point than `.`, as a comma in the
     * French locale, whereas the spelling of a number is always that of `C++`.
     * The conversion which takes the locale to use as an argument is used when
     * it is available, see the documentation of
     * `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS`
     */
    static double convert_to_double(const char* const s, char** const pe) {
#if defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS)
      if (const auto l = get_numeric_locale()) {
#if defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__)
        return _strtod_l(s, pe, l);
#else  /* defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) */
        return strtod_l(s, pe, l);
#endif /* defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) */
      }
#endif /* TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS */
      return std::strtod(s, pe);
    }  // end of convert_to_double

    /*!
     * \return the value of the number whose spelling `strtold` reads at the
     * given address, in the locale of the `C` locale and not in that of the
     * process, see `convert_to_double`
     * \param[in]     s:  beginning of the spelling of the number
     * \param[out]    pe: address of the first character which is not a part of
     *                    the number
     */
    static long double convert_to_long_double(const char* const s,
                                              char** const pe) {
#if defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS)
      if (const auto l = get_numeric_locale()) {
#if defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__)
        return _strtold_l(s, pe, l);
#else  /* defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) */
        return strtold_l(s, pe, l);
#endif /* defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) */
      }
#endif /* TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS */
      return std::strtold(s, pe);
    }  // end of convert_to_long_double

  }  // namespace internals

  template <>
  double convert<>(const std::string& s) {
    auto throw_if = [&s](const bool b) {
      raise_if<std::invalid_argument>(b,
                                      "tfel::utilities::convert: "
                                      "could not convert '" +
                                          s +
                                          "' "
                                          "to double");
    };
    throw_if(s.empty());
    // std::stod is not used since it rejects the numbers which underflow,
    // including the subnormal ones: as the standard streams, only the
    // numbers which overflow are rejected. strtod is not used either since it
    // uses the decimal point of the locale of the process, whereas that of the
    // spelling of a number is always a dot, see the documentation of
    // convert<double>
    const auto errno_value = errno;
    errno = 0;
    char* pe = nullptr;
    const auto r = internals::convert_to_double(s.c_str(), &pe);
    // an overflow is distinguished from an underflow by the magnitude of the
    // result. Testing if the result is infinite is not reliable when the
    // compiler assumes that no infinite value exists, which is the case with
    // -ffast-math
    const auto overflow = (errno == ERANGE) && ((r > 1) || (r < -1));
    errno = errno_value;
    throw_if((pe != s.c_str() + s.size()) || overflow);
    return r;
  }

  template <>
  long double convert<>(const std::string& s) {
    auto throw_if = [&s](const bool b) {
      raise_if<std::invalid_argument>(b,
                                      "tfel::utilities::convert: "
                                      "could not convert '" +
                                          s +
                                          "' "
                                          "to long double");
    };
    throw_if(s.empty());
    // see convert<double>
    const auto errno_value = errno;
    errno = 0;
    char* pe = nullptr;
    const auto r = internals::convert_to_long_double(s.c_str(), &pe);
    const auto overflow = (errno == ERANGE) && ((r > 1) || (r < -1));
    errno = errno_value;
    throw_if((pe != s.c_str() + s.size()) || overflow);
    return r;
  }

  namespace internals {

    std::string convertNumberToString(std::floating_point auto& v) {
      std::ostringstream os;
      // the stream writes the number with the decimal point of the `C` locale,
      // which is that of the spelling of a number, and not with that of the
      // global locale of the process: the value it writes is thus read back by
      // convert<double>, whatever the locale is
      os.imbue(std::locale::classic());
      os.precision(14);
      os << std::scientific;
      os << v;
      return os.str();
    }  // end of convertNumberToString

  }  // namespace internals

  std::string convert(const float& v) {
    return internals::convertNumberToString(v);
  }  // end of convert

  std::string convert(const double& v) {
    return internals::convertNumberToString(v);
  }  // end of convert

  std::string convert(const long double& v) {
    return internals::convertNumberToString(v);
  }  // end of convert

}  // namespace tfel::utilities
