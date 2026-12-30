/*!
 * \file   StensorSymmetricProductDerivative.hxx
 * \brief
 * \author Thomas Helfer
 * \date 17/08/2016
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

// this header is included by TFEL/Math/st2tost2.hxx: when
// included directly, it includes this header first
#ifndef LIB_TFEL_MATH_ST2TOST2_HXX
#include "TFEL/Math/st2tost2.hxx"
#else

#ifndef LIB_STENSORSYMMETRICPRODUCTDERIVATIVE_HXX
#define LIB_STENSORSYMMETRICPRODUCTDERIVATIVE_HXX

namespace tfel::math {

  template <unsigned short N, typename T>
  struct StensorSymmetricProductDerivative;

  template <typename T>
  struct StensorSymmetricProductDerivative<1u, T> {
    template <StensorConcept StensorType>
    TFEL_HOST_DEVICE static constexpr tfel::math::st2tost2<1u, T> exe(
        const StensorType& s) noexcept
        requires((getSpaceDimension<StensorType>() == 1u) &&
                 (isAssignableTo<numeric_type<StensorType>, T>())) {
      using real = base_type<T>;
      constexpr real zero = real(0);
      return {2 * s[0], zero, zero, zero, 2 * s[1], zero, zero, zero, 2 * s[2]};
    }
  };  // end of struct StensorSymmetricProductDerivative<1u,T>

  template <typename T>
  struct StensorSymmetricProductDerivative<2u, T> {
    template <StensorConcept StensorType>
    TFEL_HOST_DEVICE static constexpr tfel::math::st2tost2<2u, T> exe(
        const StensorType& s) noexcept
        requires((getSpaceDimension<StensorType>() == 2u) &&
                 (isAssignableTo<numeric_type<StensorType>, T>())) {
      using real = base_type<T>;
      constexpr real zero = real(0);
      return {2 * s[0], zero, zero, s[3],       zero,     2 * s[1],
              zero,     s[3], zero, zero,       2 * s[2], zero,
              s[3],     s[3], zero, s[1] + s[0]};
    }
  };  // end of struct StensorSymmetricProductDerivative<2u,T>

  template <typename T>
  struct StensorSymmetricProductDerivative<3u, T> {
    template <StensorConcept StensorType>
    TFEL_HOST_DEVICE static constexpr tfel::math::st2tost2<3u, T> exe(
        const StensorType& s) noexcept
        requires((getSpaceDimension<StensorType>() == 3u) &&
                 (isAssignableTo<numeric_type<StensorType>, T>())) {
      using real = base_type<T>;
      constexpr auto icste = Cste<T>::isqrt2;
      constexpr auto zero = real(0);
      return {2 * s[0],   zero,        zero,         s[3],         s[4],
              zero,       zero,        2 * s[1],     zero,         s[3],
              zero,       s[5],        zero,         zero,         2 * s[2],
              zero,       s[4],        s[5],         s[3],         s[3],
              zero,       s[1] + s[0], s[5] * icste, s[4] * icste, s[4],
              zero,       s[4],        s[5] * icste, s[2] + s[0],  s[3] * icste,
              zero,       s[5],        s[5],         s[4] * icste, s[3] * icste,
              s[2] + s[1]};
    }
  };  // end of struct StensorSymmetricProductDerivative<3u,T>

}  // end of namespace tfel::math

#endif /* LIB_STENSORSYMMETRICPRODUCTDERIVATIVE_HXX */

#endif /* LIB_TFEL_MATH_ST2TOST2_HXX */
