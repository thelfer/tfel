/*!
 * \file   IEEE754.hxx
 * \brief
 * \author Thomas Helfer
 * \date   13 mars 2017
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_IEEE754_HXX
#define LIB_TFEL_MATH_IEEE754_HXX

#include <cmath>
#include "TFEL/Config/TFELConfig.hxx"

namespace tfel::math::ieee754 {

  /*!
   * \brief a portable implementation of the std::fpclassify
   * function based on the MUSL library (https://www.musl-libc.org).
   * \return the class of the floatting point value according to the
   * IEEE754 standard.
   * Possible return values are:
   * - FP_NORMAL: standard floatting point value
   * - FP_SUBNORMAL: subnormal floatting point value
   * - FP_NAN: NaN value
   * - FP_INFINITE: +Inf or -Inf value
   * \param[in] x: value to be tested
   */
  TFEL_HOST_DEVICE constexpr int fpclassify(const float) noexcept;
  /*!
   * \brief a portable implementation of the std::fpclassify
   * function based on the MUSL library (https://www.musl-libc.org)
   * \return the class of the floatting point value according to the
   * IEEE754 standard.
   * Possible return values are:
   * - FP_NORMAL: standard floatting point value
   * - FP_SUBNORMAL: subnormal floatting point value
   * - FP_NAN: NaN value
   * - FP_INFINITE: +Inf or -Inf value
   * \param[in] x: value to be tested
   */
  TFEL_HOST_DEVICE constexpr int fpclassify(const double) noexcept;
  /*!
   * \brief a portable implementation of the std::fpclassify
   * function based on the MUSL library (https://www.musl-libc.org)
   * \return the class of the floatting point value according to the
   * IEEE754 standard.
   * Possible return values are:
   * - FP_NORMAL: standard floatting point value
   * - FP_SUBNORMAL: subnormal floatting point value
   * - FP_NAN: NaN value
   * - FP_INFINITE: +Inf or -Inf value
   * \param[in] x: value to be tested
   */
  TFEL_HOST_DEVICE constexpr int fpclassify(const long double) noexcept;
  /*!
   * \brief Determines if the given floating point number arg is a
   * not-a-number (NaN) value.
   * \param[in] x: value to be tested
   * \return true if the given floating point number arg is a
   * not-a-number (NaN) value.
   */
  TFEL_HOST_DEVICE constexpr bool isnan(const float) noexcept;
  /*!
   * \brief Determines if the given floating point number arg is a
   * not-a-number (NaN) value.
   * \param[in] x: value to be tested
   * \return true if the given floating point number arg is a
   * not-a-number (NaN) value.
   */
  TFEL_HOST_DEVICE constexpr bool isnan(const double) noexcept;
  /*!
   * \brief Determines if the given floating point number arg is a
   * not-a-number (NaN) value.
   * \param[in] x: value to be tested
   * \return true if the given floating point number arg is a
   * not-a-number (NaN) value.
   */
  TFEL_HOST_DEVICE constexpr bool isnan(const long double) noexcept;
  /*!
   * \brief Determines if the given floating point number arg has
   * finite value i.e. it is normal, subnormal or zero, but not
   * infinite or NaN.
   * \param[in] x: value to be tested
   * \return true if if the given floating point number arg has
   * finite value i.e. it is normal, subnormal or zero, but not
   * infinite or NaN.
   */
  TFEL_HOST_DEVICE constexpr bool isfinite(const float) noexcept;
  /*!
   * \brief Determines if the given floating point number arg has
   * finite value i.e. it is normal, subnormal or zero, but not
   * infinite or NaN.
   * \param[in] x: value to be tested
   * \return true if if the given floating point number arg has
   * finite value i.e. it is normal, subnormal or zero, but not
   * infinite or NaN.
   */
  TFEL_HOST_DEVICE constexpr bool isfinite(const double) noexcept;
  /*!
   * \brief Determines if the given floating point number arg has
   * finite value i.e. it is normal, subnormal or zero, but not
   * infinite or NaN.
   * \param[in] x: value to be tested
   * \return true if if the given floating point number arg has
   * finite value i.e. it is normal, subnormal or zero, but not
   * infinite or NaN.
   */
  TFEL_HOST_DEVICE constexpr bool isfinite(const long double) noexcept;

}  // end of namespace tfel::math::ieee754

// std::bit_cast requires C++-20, but the builtin function on which it is based
// can be used in C++-17. It is available in gcc since version 11, in clang
// since version 9 and in Visual Studio since version 16.7.
#ifdef __has_builtin
#if !__has_builtin(__builtin_bit_cast)
#define TFEL_MATH_IEEE754_USE_LEGACY_IMPLEMENTATION
#endif
#elif !(defined _MSC_VER) || (_MSC_VER < 1927)
#define TFEL_MATH_IEEE754_USE_LEGACY_IMPLEMENTATION
#endif

#ifdef TFEL_MATH_IEEE754_USE_LEGACY_IMPLEMENTATION
#include "TFEL/Math/General/IEEE754-legacy.ixx"
#else
#include "TFEL/Math/General/IEEE754.ixx"
#endif

#endif /* LIB_TFEL_MATH_IEEE754_HXX */
