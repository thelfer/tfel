/*!
 * \file   include/TFEL/TypeTraits/IsFundamentalNumericType.hxx
 * \brief  This file declares the IsFundamentalNumericType traits
 * class and specialises it for standard numerical types.
 * \author Thomas Helfer
 * \date 05/06/2006
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_TYPETRAITS_ISFUNDAMENTALNUMERICTYPE_HXX
#define LIB_TFEL_TYPETRAITS_ISFUNDAMENTALNUMERICTYPE_HXX

#include <type_traits>
#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/Math/Forward/Complex.hxx"

namespace tfel::typetraits {

  /*!
   * \brief traits class stating if a type is a floating-point type or a class
   * which behaves as such.
   *
   * This class can be specialised to use a class as numeric type.
   *
   * \tparam T: type tested, without cv-qualifiers
   * \see `TFEL/Math/General/FloatingPointClass.hxx`
   */
  template <typename T>
  struct IsFloatingPointType {
    //! \brief result
    static constexpr bool cond = std::is_floating_point_v<T>;
  };

  //! \brief concept associated with the `IsFloatingPointType` traits class
  template <typename T>
  concept FloatingPointTypeConcept =
      IsFloatingPointType<std::remove_cv_t<T>>::cond;

  /*!
   * \brief concept satisfied by the classes for which `IsFloatingPointType` is
   * specialised
   */
  template <typename T>
  concept FloatingPointClassConcept = FloatingPointTypeConcept<T> &&
      (!std::is_floating_point_v<T>);

  /*!
   * \brief concept satisfied by the standard arithmetic types and by the
   * classes which behave as a floating-point type
   */
  template <typename T>
  concept StandardArithmeticTypeConcept =
      std::is_arithmetic_v<T> || FloatingPointTypeConcept<T>;

  /*!
   * \brief Traits class which says if its argument is one of the
   * standard numerical types
   *
   * \param  T, type to be tested.
   * \return bool cond, true if T is one of the standard numerical
   * types, false otherwise.
   *
   * \see IsReal, IsComplex
   *
   * \author Thomas Helfer
   * \date 04/07/2006
   */
  template <typename T>
  struct IsFundamentalNumericType {
    //! \brief result
    static constexpr bool cond = false;
  };

  //! \brief partial specialisation for standard arithmetic types
  template <StandardArithmeticTypeConcept T>
  struct IsFundamentalNumericType<T> {
    //! \brief result
    static constexpr bool cond = true;
  };

  //! \brief partial specialisation for `tfel::math::Complex`
  template <typename T>
  struct IsFundamentalNumericType<tfel::math::Complex<T>> {
    //! \brief result
    static constexpr bool cond = StandardArithmeticTypeConcept<T>;
  };

  //! \brief partial specialisation for `const tfel::math::Complex`
  template <typename T>
  struct IsFundamentalNumericType<const tfel::math::Complex<T>> {
    //! \brief result
    static constexpr bool cond = StandardArithmeticTypeConcept<T>;
  };

  /*!
   * \brief a simple helper function
   * \tparam T: type tested
   */
  template <typename T>
  TFEL_HOST_DEVICE constexpr bool isFundamentalNumericType() {
    return IsFundamentalNumericType<std::decay_t<T>>::cond;
  }

  template <typename T>
  concept FundamentalNumericTypeConcept =
      IsFundamentalNumericType<std::decay_t<T>>::cond;

}  // end of namespace tfel::typetraits

#endif /* LIB_TFEL_TYPETRAITS_ISFUNDAMENTALNUMERICTYPE_HXX */
