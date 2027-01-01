/*!
 * \file   include/TFEL/MATH/FischerBurmeister.ixx
 * \brief
 * \author Thomas Helfer
 * \date   29/05/2019
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_FISCHERBURMEISTER_IXX
#define LIB_TFEL_MATH_FISCHERBURMEISTER_IXX

#include "TFEL/Math/General/IEEE754.hxx"

namespace tfel::math {

  template <typename real>
  real regularisedFischerBurmeisterFunction(const real& x,
                                            const real& y,
                                            const real& e) {
    using std::sqrt;
    return x + y - sqrt(x * x + y * y + e * e);
  }  // end of FischerBurmeisterFunction

  template <typename real>
  std::tuple<real, real> regularisedFischerBurmeisterFunctionFirstDerivatives(
      const real& x, const real& y, const real& e) {
    using std::sqrt;
    const auto is = 1 / sqrt(x * x + y * y + e * e);
    return {1 - x * is, 1 - y * is};
  }  // end of regularisedFischerBurmeisterFunctionFirstDerivatives

  template <typename real>
  real squaredFischerBurmeisterFunction(const real& x, const real& y) {
    const auto f = regularisedFischerBurmeisterFunction(x, y, real(0));
    return f * f;
  }  // end of squaredFischerBurmeisterFunction

  template <typename real>
  std::tuple<real, real> squaredFischerBurmeisterFunctionFirstDerivatives(
      const real& x, const real& y) {
    using std::sqrt;
    constexpr auto zero = real{0};
    const auto s = sqrt(x * x + y * y);
    if (tfel::math::ieee754::fpclassify(s) == FP_ZERO) {
      return {zero, zero};
    }
    const auto f = x + y - s;
    return {2 * (1 - x / s) * f, 2 * (1 - y / s) * f};
  }  // end of squaredFischerBurmeisterFunctionFirstDerivatives

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_FISCHERBURMEISTER_IXX */
