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
#include <cctype>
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
     * \return the hexadecimal floating point literal which the beginning of the
     * given spelling holds, in the form of a spelling which holds no decimal
     * point, and an empty string if the spelling is not that of such a literal
     * \param[in]  s:  beginning of the spelling of a number
     * \param[out] pe: address of the first character which is not a part of the
     *                 literal, or that of the given spelling if it is not that
     *                 of a literal
     *
     * A hexadecimal floating point literal, as that of `C99`, is that of a
     * mantissa whose digits are those of the hexadecimal base, as `0x1.8p3`,
     * and of an exponent which is that of a power of two, introduced by `p`:
     * that literal is that of `1.5` multiplied by `8`. Those of `C++` are those
     * of `C99`, from which they differ by the digit separators, which the
     * compiler introduces in those of the other bases only, and by the
     * suffixes, as the `f` of `0x1.8p3f`: both of them make the spelling
     * rejected, as they do for the numbers of the other bases.
     *
     * Such a literal is never converted as its spelling is: the conversions of
     * the `C` standard library are those of the `C` library, whose decimal
     * point is hence that of the locale of the process, which some of them do
     * not honour when reading the mantissa of a hexadecimal literal, as that of
     * `msvcrt`, the `C` runtime which `wine` uses. The value of the literal is
     * thus read from the same digits, which the decimal point does not separate
     * any more, and from an exponent reduced by four for each of the digits
     * which were after it, as `0x1.8p3`, whose value is that of `0x18p-1`: the
     * spelling of the returned literal holds no character which a locale may
     * give another meaning than in the `C` locale, so that any conversion of
     * the `C` standard library reads it as that of the `C` locale does.
     *
     * The digits of the mantissa are all those the spelling holds, so that the
     * value which the conversion gives is that which it gives for the literal
     * itself, which glibc and the `UC` runtime of `Windows` round as the exact
     * value of the literal does, as the compilers of `C++` do. If the mantissa
     * holds so many digits that the exponent of the normalized spelling is out
     * of the range of a `long`, which is that of a spelling of a magnitude
     * which no one writes, that exponent is that of a number whose magnitude is
     * out of the range of the floating point types, which the conversion
     * rejects.
     */
    static std::string normalise_hexadecimal_literal(const char* const s,
                                                     char** const pe) {
      // the address of the first character which is not a part of a literal is
      // that of the spelling itself as long as none has been read
      *pe = const_cast<char*>(s);
      auto p = s;
      if ((*p == '-') || (*p == '+')) {
        ++p;
      }
      if ((p[0] != '0') || ((p[1] != 'x') && (p[1] != 'X'))) {
        return {};
      }
      p += 2u;
      // the digits of the mantissa, those which its fractional part holds being
      // counted apart, as each of them divides the value of the mantissa by
      // sixteen
      auto digits = std::string{};
      while (std::isxdigit(static_cast<unsigned char>(*p)) != 0) {
        digits += *p;
        ++p;
      }
      auto nb_digits_of_the_fractional_part = 0L;
      if (*p == '.') {
        const auto n = static_cast<long>(digits.size());
        ++p;
        while (std::isxdigit(static_cast<unsigned char>(*p)) != 0) {
          digits += *p;
          ++p;
        }
        nb_digits_of_the_fractional_part = static_cast<long>(digits.size()) - n;
      }
      if (digits.empty()) {
        // the mantissa of a literal holds at least one digit: `0xp3` and
        // `0x.p3` are not literals
        return {};
      }
      if ((*p != 'p') && (*p != 'P')) {
        // the exponent of the power of two is mandatory: `0x1.8` is not a
        // literal of `C++`, which is that of the numbers of `C99` only
        return {};
      }
      ++p;
      const auto* const beginning_of_the_exponent = p;
      if ((*p == '+') || (*p == '-')) {
        ++p;
      }
      const auto* const beginning_of_the_digits_of_the_exponent = p;
      while (std::isdigit(static_cast<unsigned char>(*p)) != 0) {
        ++p;
      }
      if (beginning_of_the_digits_of_the_exponent == p) {
        // the exponent of a literal holds at least one digit: `0x1.8p` is not a
        // literal
        return {};
      }
      if (*p != '\0') {
        // the spelling of a literal ends with those of its exponent: those
        // which hold a digit separator, or a suffix, as the `f` of `0x1.8p3f`,
        // are rejected
        return {};
      }
      // the error flag is that of the conversion of the number and not that of
      // the exponent of the spelling of the literal, which the clamp below
      // handles: the flag which the conversion of the exponent raises, if any,
      // is hence not kept
      const auto errno_value = errno;
      auto exponent = std::strtol(beginning_of_the_exponent, nullptr, 10);
      errno = errno_value;
      if ((exponent > 1000000L) || (exponent < -1000000L)) {
        // `std::strtol` gives the greatest magnitude of a `long` for a spelling
        // whose exponent is out of the range of that type: that of the exponent
        // which is used for such a literal is hence that of a number whose
        // magnitude is out of the range of the floating point types, as that
        // which the spelling holds is, whatever the digits of the mantissa are,
        // see the documentation of `convert<double>`
        exponent = (exponent > 0) ? 1000000L : -1000000L;
      }
      *pe = const_cast<char*>(p);
      auto normalised = std::string{};
      if (s[0] == '-') {
        normalised += '-';
      } else if (s[0] == '+') {
        normalised += '+';
      }
      // the exponent of the power of two which the literal introduces is that
      // which its spelling holds, reduced by four for each of the digits which
      // the fractional part of its mantissa holds
      return normalised + "0x" + digits + "p" +
             std::to_string(exponent - (4 * nb_digits_of_the_fractional_part));
    }  // end of normalise_hexadecimal_literal

    /*!
     * \return the value of the number whose spelling `strtod` reads at the
     * given address, in the locale of the `C` locale and not in that of the
     * process
     * \param[in]     s:  spelling of a number, not that of a hexadecimal
     *                    floating point literal, see `convert_to_double`
     * \param[out]    pe: address of the first character which is not a part of
     *                    the number
     *
     * `strtod` uses the `LC_NUMERIC` category of the locale of the process,
     * which may require another decimal point than `.`, as a comma in the
     * French locale, whereas that of the spelling of a number is always a dot,
     * see the documentation of `convert_to_double`.
     */
    static double convert_to_double_without_hexadecimal_literal(
        const char* const s, char** const pe) {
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
    }  // end of convert_to_double_without_hexadecimal_literal

    /*!
     * \return the value of the number whose spelling begins at the given
     * address, in the locale of the `C` locale and not in that of the process
     * \param[in]     s:  beginning of the spelling of the number
     * \param[out]    pe: address of the first character which is not a part of
     *                    the number
     *
     * The spelling is that of `C++`, whose decimal point is `.`, whatever the
     * locale of the process is, which that of `strtod` is: the conversion of
     * the `C` standard library which takes the locale to use as an argument is
     * hence used when the platform provides it, see the documentation of
     * `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS`. The hexadecimal
     * floating point literals are read from a normalised spelling, see the
     * documentation of `normalise_hexadecimal_literal`, which some of the
     * conversions which take a locale do not read at all: the conversion which
     * takes none is then used, as the spelling of the literal holds no
     * character which a locale may give another meaning than in the `C` locale.
     */
    static double convert_to_double(const char* const s, char** const pe) {
      auto e = static_cast<char*>(nullptr);
      const auto normalised = normalise_hexadecimal_literal(s, &e);
      if (normalised.empty()) {
        return convert_to_double_without_hexadecimal_literal(s, pe);
      }
      auto* q = static_cast<char*>(nullptr);
      const auto n = normalised.c_str() + normalised.size();
      const auto r =
          convert_to_double_without_hexadecimal_literal(normalised.c_str(), &q);
      if (q == n) {
        *pe = e;
        return r;
      }
      const auto r2 = std::strtod(normalised.c_str(), &q);
      if (q == n) {
        *pe = e;
        return r2;
      }
      // the conversions of the platform do not read the hexadecimal floating
      // point literals: the spelling is rejected, as it is by those of the
      // other bases when they do not read them
      *pe = const_cast<char*>(s);
      return {};
    }  // end of convert_to_double

    /*!
     * \return the value of the number whose spelling `strtold` reads at the
     * given address, in the locale of the `C` locale and not in that of the
     * process, see `convert_to_double_without_hexadecimal_literal`
     * \param[in]     s:  spelling of a number, not that of a hexadecimal
     *                    floating point literal, see `convert_to_long_double`
     * \param[out]    pe: address of the first character which is not a part of
     *                    the number
     *
     * The `UC` runtime of `Windows` declares `_strtold_l` for `Visual Studio`,
     * whereas that of `MinGW` has no such conversion: the `long double` of
     * `MinGW` is that of the `x87` floating point unit, whose conversion is
     * that of the `mingw` runtime, which takes no locale. The magnitude of the
     * number is then read with the decimal point of the locale of the process,
     * see the documentation of
     * `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_LONG_DOUBLE_CONVERSIONS`
     */
    static long double convert_to_long_double_without_hexadecimal_literal(
        const char* const s, char** const pe) {
#if defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_LONG_DOUBLE_CONVERSIONS)
      if (const auto l = get_numeric_locale()) {
#if defined(_MSC_VER)
        return _strtold_l(s, pe, l);
#else  /* defined(_MSC_VER) */
        return strtold_l(s, pe, l);
#endif /* defined(_MSC_VER) */
      }
#endif /* TFEL_UTILITIES_HAS_LOCALE_INVARIANT_LONG_DOUBLE_CONVERSIONS */
      return std::strtold(s, pe);
    }  // end of convert_to_long_double_without_hexadecimal_literal

    /*!
     * \return the value of the number whose spelling begins at the given
     * address, in the locale of the `C` locale and not in that of the process,
     * see `convert_to_double`
     * \param[in]     s:  beginning of the spelling of the number
     * \param[out]    pe: address of the first character which is not a part of
     *                    the number
     *
     * The hexadecimal floating point literals are read from a normalised
     * spelling, which holds no decimal point, see the documentation of
     * `normalise_hexadecimal_literal`: the magnitude of a `long double` is thus
     * read in the `C` locale, even on the platforms which provide no conversion
     * of a string to a `long double` in a given locale, which is that of
     * `MinGW` only. The conversion of the `mingw` runtime, which that platform
     * uses for the `long double` numbers, reads no hexadecimal number at all:
     * such a literal is rejected there, as the conversion of a `double` is not
     * used to read a number of a type whose magnitude is greater than that
     * which a `double` can hold.
     */
    static long double convert_to_long_double(const char* const s,
                                              char** const pe) {
      auto e = static_cast<char*>(nullptr);
      const auto normalised = normalise_hexadecimal_literal(s, &e);
      if (normalised.empty()) {
        return convert_to_long_double_without_hexadecimal_literal(s, pe);
      }
      auto* q = static_cast<char*>(nullptr);
      const auto n = normalised.c_str() + normalised.size();
      const auto r = convert_to_long_double_without_hexadecimal_literal(
          normalised.c_str(), &q);
      if (q == n) {
        *pe = e;
        return r;
      }
      // the conversion does not read the hexadecimal floating point
      // literals, which is that of the `mingw` runtime for the `long double`
      // numbers of `MinGW`: the spelling is rejected, as the conversion of a
      // `double` is not used to read a number of a type whose magnitude is
      // greater than that which a `double` can hold
      *pe = const_cast<char*>(s);
      return {};
    }  // end of convert_to_long_double
  }    // namespace internals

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
