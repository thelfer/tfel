/*!
 * \file   IEEE754.hxx
 * \brief
 * \author Thomas Helfer
 * \date 13/03/2017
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
#include "TFEL/TypeTraits/IsFundamentalNumericType.hxx"

namespace tfel::math::internals::class_functions {

  // those declarations hide the functions of the global namespace: the
  // functions called below are only searched in the namespace of the class.
  // They are not deleted since `gcc 11` would refuse the calls below.
  void fpclassify();
  void isnan();
  void isfinite();

  template <typename T>
  TFEL_HOST_DEVICE constexpr int callFpclassify(const T& x) noexcept {
    return fpclassify(x);
  }

  template <typename T>
  TFEL_HOST_DEVICE constexpr bool callIsnan(const T& x) noexcept {
    return isnan(x);
  }

  template <typename T>
  TFEL_HOST_DEVICE constexpr bool callIsfinite(const T& x) noexcept {
    return isfinite(x);
  }

}  // end of namespace tfel::math::internals::class_functions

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
  /*!
   * \brief overload for a class behaving as a floating-point type. The
   * `fpclassify` function defined in the namespace of this class is called.
   * \param[in] x: value to be tested
   */
  template <tfel::typetraits::FloatingPointClassConcept T>
  TFEL_HOST_DEVICE constexpr int fpclassify(const T& x) noexcept {
    return tfel::math::internals::class_functions::callFpclassify(x);
  }
  /*!
   * \brief overload for a class behaving as a floating-point type. The
   * `isnan` function defined in the namespace of this class is called.
   * \param[in] x: value to be tested
   */
  template <tfel::typetraits::FloatingPointClassConcept T>
  TFEL_HOST_DEVICE constexpr bool isnan(const T& x) noexcept {
    return tfel::math::internals::class_functions::callIsnan(x);
  }
  /*!
   * \brief overload for a class behaving as a floating-point type. The
   * `isfinite` function defined in the namespace of this class is called.
   * \param[in] x: value to be tested
   */
  template <tfel::typetraits::FloatingPointClassConcept T>
  TFEL_HOST_DEVICE constexpr bool isfinite(const T& x) noexcept {
    return tfel::math::internals::class_functions::callIsfinite(x);
  }

}  // end of namespace tfel::math::ieee754

#ifdef _GLIBCXX_RELEASE
#if _GLIBCXX_RELEASE < 11
// version of libstdc++ prior to 11 lacks std::bit_cast
// see Issue 918 for details: https://github.com/thelfer/tfel/issues/918
#define TFEL_MATH_IEEE754_USE_LEGACY_IMPLEMENTATION
#endif
#endif

#ifdef TFEL_MATH_IEEE754_USE_LEGACY_IMPLEMENTATION
#include "TFEL/Math/General/IEEE754-legacy.ixx"
#else
#include "TFEL/Math/General/IEEE754.ixx"
#endif

#endif /* LIB_TFEL_MATH_IEEE754_HXX */
