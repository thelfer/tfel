/*!
 * \file   include/TFEL/Math/General/FloatingPointClass.hxx
 * \brief  This file allows a class to be used as numeric type.
 * \author Tristan Chenaille
 * \date   30/12/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_FLOATINGPOINTCLASS_HXX
#define LIB_TFEL_MATH_FLOATINGPOINTCLASS_HXX

#include <type_traits>
#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/TypeTraits/IsReal.hxx"
#include "TFEL/TypeTraits/IsScalar.hxx"
#include "TFEL/TypeTraits/AbsType.hxx"
#include "TFEL/TypeTraits/BaseType.hxx"
#include "TFEL/TypeTraits/Promote.hxx"
#include "TFEL/TypeTraits/RealPartType.hxx"
#include "TFEL/TypeTraits/IsAssignableTo.hxx"
#include "TFEL/TypeTraits/IsFundamentalNumericType.hxx"
#include "TFEL/Math/power.hxx"
#include "TFEL/Math/General/BasicOperations.hxx"
#include "TFEL/Math/General/IEEE754.hxx"

/*!
 * A class can be used as numeric type if it specialises the
 * `tfel::typetraits::IsFloatingPointType` traits class, after having included
 * this file, as follows:
 *
 * \code{.cpp}
 * template <>
 * struct tfel::typetraits::IsFloatingPointType<MyReal> {
 *   static constexpr bool cond = true;
 * };
 * \endcode
 *
 * This class shall:
 *
 * - be implicitly constructible from the standard arithmetic types;
 * - not be implicitly convertible to those types: the type of an expression
 *   using this class and `double` would be ambiguous;
 * - define the arithmetic and comparison operators, which shall also accept
 *   the standard arithmetic types. These constructors and operators shall be
 *   usable in constant expressions, since `TFEL` defines constants;
 * - define in its namespace the mathematical functions used (`abs`, `sqrt`,
 *   `exp`, `pow`, etc.), the `fpclassify`, `isnan` and `isfinite` functions
 *   and, if the bounds of variables are checked, the `to_string` function. If
 *   quantities are used, these functions shall not be templates: a quantity
 *   without unit is converted to this class when they are called;
 * - specialise `std::numeric_limits` and the mathematical constants of the
 *   `std::numbers` namespace.
 *
 * This class shall have the precision and the range of `double`, since some
 * algorithms are only adapted to `float`: for instance, the Eshelby tensors are
 * then computed using `double` and some solvers scale the tensors before
 * computing their eigen values.
 *
 * The `TDLS` library, which can be used by `MFront` to solve the linear systems
 * of the implicit schemes, only supports the standard floating-point types.
 * With a class, the `Default` linear solver shall be selected by the
 * `@LinearSystemSolver` keyword if `TDLS` is the default one.
 *
 * The specialisations of the traits classes of `TFEL` are deduced here.
 */
namespace tfel::typetraits {

  //! \brief partial specialisation for classes used as numeric type
  template <FloatingPointClassConcept T>
  struct IsReal<T> {
    //! \brief result
    static constexpr bool cond = true;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <FloatingPointClassConcept T>
  struct IsScalar<T> {
    //! \brief result
    static constexpr bool cond = true;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <FloatingPointClassConcept T>
  struct BaseType<T> {
    //! \brief result
    using type = T;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <FloatingPointClassConcept T>
  struct AbsType<T> {
    //! \brief result
    using type = T;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <FloatingPointClassConcept T>
  struct RealPartType<T> {
    //! \brief result
    using type = T;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <FloatingPointClassConcept T>
  struct Promote<T, T> {
    //! \brief result
    using type = T;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <FloatingPointClassConcept T1, typename T2>
  requires(std::is_arithmetic_v<T2>) struct Promote<T1, T2> {
    //! \brief result
    using type = T1;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <typename T1, FloatingPointClassConcept T2>
  requires(std::is_arithmetic_v<T1>) struct Promote<T1, T2> {
    //! \brief result
    using type = T2;
  };

  /*!
   * \brief partial specialisation for classes used as numeric type
   *
   * As for the standard types, only the conversions which do not lose
   * information are allowed.
   */
  template <typename T1, FloatingPointClassConcept T2>
  requires(std::is_arithmetic_v<T1> || std::is_same_v<T1, T2>)  //
      struct IsAssignableTo<T1, T2> {
    //! \brief result
    static constexpr bool value = true;
    //! \brief result
    static constexpr bool cond = true;
  };

}  // end of namespace tfel::typetraits

namespace tfel::math {

  //! \brief partial specialisation for classes used as numeric type
  template <StandardArithmeticTypeConcept T1,
            StandardArithmeticTypeConcept T2,
            BasicScalarBinaryOperationConcept Op>
  requires(tfel::typetraits::FloatingPointClassConcept<T1> ||
           tfel::typetraits::FloatingPointClassConcept<T2>)  //
      struct ComputeBinaryOperationResult<ScalarTag, ScalarTag, T1, T2, Op> {
    //! \brief result
    using type = typename tfel::typetraits::Promote<T1, T2>::type;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <tfel::typetraits::FloatingPointClassConcept T>
  struct ComputeUnaryOperationResult<ScalarTag, UnaryOperatorTag, T, OpNeg> {
    //! \brief result
    using type = T;
  };

  //! \brief partial specialisation for classes used as numeric type
  template <tfel::typetraits::FloatingPointClassConcept T,
            int N,
            unsigned int D>
  requires(D != 0) struct UnaryResultType<T, Power<N, D>> {
    //! \brief result
    using type = T;
  };

  /*!
   * \brief true if one of the given types is a class used as numeric type, or a
   * quantity holding such a class
   * \tparam Types: types tested
   */
  template <typename... Types>
  inline constexpr auto hasFloatingPointClass =
      (tfel::typetraits::FloatingPointClassConcept<
           tfel::typetraits::base_type<Types>> ||
       ...);

  //! \brief metafunction returning the first class used as numeric type
  template <typename T, typename... Types>
  struct FirstFloatingPointClass : FirstFloatingPointClass<Types...> {};

  //! \brief partial specialisation ending the search
  template <typename T, typename... Types>
  requires(hasFloatingPointClass<T>)  //
      struct FirstFloatingPointClass<T, Types...> {
    //! \brief result
    using type = tfel::typetraits::base_type<T>;
  };

  /*!
   * \brief first class used as numeric type in the given types, as is or in a
   * quantity
   * \tparam Types: types tested
   */
  template <typename... Types>
  using floating_point_class = typename FirstFloatingPointClass<Types...>::type;

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_FLOATINGPOINTCLASS_HXX */
