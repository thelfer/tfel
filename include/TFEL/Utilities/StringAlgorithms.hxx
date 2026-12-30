/*!
 * \file  include/TFEL/Utilities/StringAlgorithms.hxx
 * \brief
 * \author Thomas Helfer
 * \brief 03 mar 2011
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_UTILITIES_STRINGALGORITHMS_HXX
#define LIB_TFEL_UTILITIES_STRINGALGORITHMS_HXX

#include <vector>
#include <string>
#include <string_view>
#include "TFEL/Config/TFELConfig.hxx"

/*!
 * \def TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS
 *
 * \brief Defined when the platform provides the conversion of a string to a
 * `double` in a given locale, as `strtod_l` does.
 *
 * `tfel::utilities::convert` reads the spelling of a number as `C++` writes it,
 * with a `.` as decimal point, whatever the locale of the process is, see the
 * documentation of `tfel::utilities::convert<double>`. It cannot do so with
 * `strtod` alone, which uses the locale of the process, but with the conversion
 * which takes the locale to use as an argument: `strtod_l` for the platforms
 * following `POSIX`, which declare `newlocale` too, and `_strtod_l`, with
 * `_create_locale`, for that of the `UC` runtime of `Windows`, which both
 * `Visual Studio` and `MinGW` use.
 *
 * The macro is undefined on the other platforms: the `LC_NUMERIC` category of
 * the locale of the process is then used to read a number.
 */
/*!
 * \def TFEL_UTILITIES_HAS_LOCALE_INVARIANT_LONG_DOUBLE_CONVERSIONS
 *
 * \brief Defined when the platform provides the conversion of a string to a
 * `long double` in a given locale, as `strtold_l` does, see
 * `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS`.
 *
 * The `UC` runtime declares `_strtold_l` for `Visual Studio`, whose `long
 * double` is that of a `double`. That runtime gives `MinGW` the `long double`
 * of the `x87` floating point unit, whose conversion, `strtold`, is that of the
 * `mingw` runtime, which provides no variant taking a locale to use as an
 * argument: the macro is undefined for `MinGW`, where the magnitude of a `long
 * double` is read with the decimal point of the locale of the process, see the
 * documentation of `tfel::utilities::convert<long double>`.
 */
#if defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__)
// the `UC` runtime, which both `Visual Studio` and `MinGW` use, declares
// `_create_locale` and `_strtod_l`
#define TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS
#if defined(_MSC_VER)
// `_strtold_l` is declared by `Visual Studio` only: those of `MinGW` are not,
// see the documentation of the macro
#define TFEL_UTILITIES_HAS_LOCALE_INVARIANT_LONG_DOUBLE_CONVERSIONS
#endif /* defined(_MSC_VER) */
#elif defined(__linux__) || defined(__APPLE__) || defined(__FreeBSD__) ||    \
    defined(__OpenBSD__) || defined(__NetBSD__) || defined(__DragonFly__) || \
    defined(__CYGWIN__) || defined(__sun)
// the platforms following `POSIX` declare `newlocale`, `strtod_l` and
// `strtold_l`
#define TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS
#define TFEL_UTILITIES_HAS_LOCALE_INVARIANT_LONG_DOUBLE_CONVERSIONS
#endif

namespace tfel::utilities {

  /*!
   * \param[in] s1: first string
   * \param[in] s2: second string
   * \return true if the first string starts with the second
   */
  TFELUTILITIES_VISIBILITY_EXPORT
  bool starts_with(std::string_view, std::string_view);
  /*!
   * \param[in] s1: first string
   * \param[in] s2: second string
   * \return true if the first string ends with the second
   */
  TFELUTILITIES_VISIBILITY_EXPORT
  bool ends_with(std::string_view, std::string_view);
  /*!
   * split a string into tokens using the specified delimiter
   * \param s: string to be splitted
   * \param c: delimiter
   * \param keep_empty_string: if true, the empty strings before, between
   * and after the delimiters are kept
   * \return the tokens
   */
  TFELUTILITIES_VISIBILITY_EXPORT
  std::vector<std::string> tokenize(std::string_view,
                                    const char,
                                    const bool = false);

  /*!
   * split a string into tokens using the specified delimiter
   * \param s     : string to be splitted
   * \param delim : delimiter
   * \return the tokens
   *
   * \note the empty strings before and between the delimiters are kept,
   * but not the one after the last delimiter: `tokenize(":a::b:", ":")`
   * returns `{"", "a", "", "b"}`. An empty string gives no token. If the
   * delimiter is empty, the string is not split.
   */
  TFELUTILITIES_VISIBILITY_EXPORT
  std::vector<std::string> tokenize(std::string_view, std::string_view);

  /*!
   * \brief replace all occurences of substring s1 by s2
   * \param s  : original string
   * \param s1 : substring to be changed
   * \param s2 : replacement string
   * \param ps : beginning of the search
   * \return a copy of s where all occurences of substring s1 have
   * been replaced by s2
   */
  TFELUTILITIES_VISIBILITY_EXPORT std::string replace_all(
      std::string_view,
      std::string_view,
      std::string_view,
      const std::string::size_type = 0u);

  /*!
   * \brief replace all occurences of substring s1 by s2
   * \param r  : result
   * \param s  : original string
   * \param s1 : substring to be changed
   * \param s2 : replacement string
   * \param ps : beginning of the search
   */
  TFELUTILITIES_VISIBILITY_EXPORT void replace_all(
      std::string&,
      std::string_view,
      std::string_view,
      std::string_view,
      const std::string::size_type = 0u);

  /*!
   * \brief replace all occurences of character c1 by c2
   * \param c  : original string
   * \param c1 : character to be changed
   * \param c2 : replacement character
   * \return a copy of c where all occurences of c1 have
   * been replaced by c2
   */
  TFELUTILITIES_VISIBILITY_EXPORT std::string replace_all(std::string_view,
                                                          const char,
                                                          const char);

  /*!
   * \brief replace all occurences of character c by n
   * \param[in,out] s : original string
   * \param[in]     c : character to be changed
   * \param[in]     n : replacement character
   * \return a copy of c where all occurences of c have
   * been replaced by n
   */
  TFELUTILITIES_VISIBILITY_EXPORT void replace_all(std::string&,
                                                   const char,
                                                   std::string_view);
  /*!
   * \brief convert a string to the given type
   * \param[in] s: string to be converted
   */
  template <typename T>
  T convert(const std::string&);
  /*!
   * \brief partial specialisation for double
   * \param[in] s: string holding the spelling of a number
   * \return the value of that number
   * \throw std::invalid_argument if the given string is not the spelling of a
   * number or if it is that of a number whose magnitude is out of the range of
   * the type
   *
   * The spelling of the number is that of `C++`: the decimal point is `.`, the
   * exponent is introduced by `e` or `E` and the hexadecimal numbers are those
   * of `C99`, as `0x1.8p3`. The thousands separators are never a part of a
   * number: `1'000` and `1.000,5` are rejected.
   *
   * A hexadecimal number is read from the spelling of a number of the same
   * value whose mantissa holds no decimal point, as `0x18p-1` for `0x1.8p3`:
   * that spelling holds no character which a locale may give another meaning
   * than in the `C` locale, so that the conversion which takes the locale to
   * use as an argument reads it as the `C` locale does, and that which takes no
   * locale can be used if the former reads no hexadecimal numbers at all, as
   * that of `msvcrt`, the `C` runtime which `wine` uses.
   *
   * The conversion does not depend on the locale of the process, although
   * `strtod`, which is that of the `C` standard library used to read the
   * number, does: the current locale may require a comma as the decimal point,
   * as in the French locale, where `1,5` is the spelling of `1.5`. `1.5` is
   * hence always accepted and `1,5` always rejected, see the documentation of
   * `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS` for the platforms where
   * the locale of the process is nonetheless used.
   *
   * An underflow is not an error: the subnormal numbers are read as such and
   * that of a number whose magnitude is smaller than that of the smallest
   * subnormal number is zero. Only an overflow is rejected.
   */
  template <>
  TFELUTILITIES_VISIBILITY_EXPORT double convert<>(const std::string&);
  /*!
   * \brief partial specialisation for long double
   * \param[in] s: string holding the spelling of a number
   * \return the value of that number
   * \throw std::invalid_argument if the given string is not the spelling of a
   * number or if it is that of a number whose magnitude is out of the range of
   * the type
   *
   * The rules of `convert<double>` apply, `strtold` being used instead of
   * `strtod`. The magnitude of the number is read in the `C` locale too, except
   * on the platforms which provide no conversion of a string to a `long double`
   * in a given locale, which is that of `MinGW` only, see the documentation of
   * `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_LONG_DOUBLE_CONVERSIONS`. The
   * hexadecimal numbers are read from a spelling which holds no decimal point
   * on those platforms too, which the conversion of the `mingw` runtime reads
   * for the numbers of the other bases only: a hexadecimal literal is thus
   * rejected for a `long double` on `MinGW`, as the conversion of a `double` is
   * not used to read a number of another type.
   */
  template <>
  TFELUTILITIES_VISIBILITY_EXPORT long double convert<>(const std::string&);
  /*!
   * \brief convert a float to string using scientific notation and a 14 digit
   * precision.
   * \param[in] v: string to be converted
   */
  TFELUTILITIES_VISIBILITY_EXPORT std::string convert(const float&);
  /*!
   * \brief convert a double to string using scientific notation and a 14 digit
   * precision.
   * \param[in] v: string to be converted
   */
  TFELUTILITIES_VISIBILITY_EXPORT std::string convert(const double&);
  /*!
   * \brief convert a long double to string using scientific notation and a 14
   * digit precision. \param[in] v: string to be converted
   */
  TFELUTILITIES_VISIBILITY_EXPORT std::string convert(const long double&);

}  // end of namespace tfel::utilities

#endif /* LIB_TFEL_UTILITIES_STRINGALGORITHMS_HXX */
