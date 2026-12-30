/*!
 * \file   include/TFEL/Math/ExpressionTemplates/SparseProductExpr.hxx
 * \brief  This file declares the `SparsityPattern` metafunction and the
 * expression describing the product of two objects when some of their
 * components are null by construction.
 * \author Tristan Chenaille
 * \date   22/11/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_EXPRESSIONTEMPLATES_SPARSEPRODUCTEXPR_HXX
#define LIB_TFEL_MATH_EXPRESSIONTEMPLATES_SPARSEPRODUCTEXPR_HXX

#include <cstddef>
#include <utility>
#include <type_traits>
#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/Math/fsarray.hxx"
#include "TFEL/Math/Forward/Expr.hxx"
#include "TFEL/Math/General/BasicOperations.hxx"
#include "TFEL/Math/General/IEEE754.hxx"
#include "TFEL/Math/General/ConceptRebind.hxx"
#include "TFEL/Math/General/ComputeObjectTag.hxx"
#include "TFEL/Math/General/MathObjectTraits.hxx"
#include "TFEL/Math/General/EmptyRunTimeProperties.hxx"

namespace tfel::math {

  /*!
   * \brief a metafunction describing the components of a mathematical object
   * which are null by construction, i.e. whatever the values of the objects
   * used to build it.
   *
   * The terms associated with those components are not computed by the
   * products of fourth order tensors, see `SparseProductExpr` for details.
   * By default, no component is known to be null.
   *
   * \tparam T: type of the mathematical object
   */
  template <typename T>
  struct SparsityPattern {
    //! \brief boolean stating if some components are null by construction
    static constexpr bool isSparse = false;
    /*!
     * \return true if the component whose row and column indices are given is
     * null by construction
     */
    [[nodiscard]] static constexpr bool isNull(const unsigned short,
                                               const unsigned short) noexcept {
      return false;
    }
  };  // end of struct SparsityPattern

  /*!
   * \brief partial specialisation of the `SparsityPattern` metafunction for
   * the opposite of an object, whose null components are the ones of this
   * object.
   */
  template <typename ResultType, typename T1>
  struct SparsityPattern<Expr<ResultType, UnaryOperation<T1, OpNeg>>>
      : SparsityPattern<std::decay_t<T1>> {};

  /*!
   * \brief partial specialisation of the `SparsityPattern` metafunction for
   * the product of a scalar and an object, whose null components are the
   * ones of this object.
   */
  template <typename ResultType, typename T1, typename T2>
  struct SparsityPattern<
      Expr<ResultType, ScalarObjectOperation<T1, T2, OpMult>>>
      : SparsityPattern<std::decay_t<T2>> {};

  /*!
   * \brief partial specialisation of the `SparsityPattern` metafunction for
   * the product and the division of an object by a scalar, whose null
   * components are the ones of this object.
   */
  template <typename ResultType, typename T1, typename T2, typename Op>
  struct SparsityPattern<Expr<ResultType, ObjectScalarOperation<T1, T2, Op>>>
      : SparsityPattern<std::decay_t<T1>> {};

  namespace internals {

    /*!
     * \return the size of a mathematical object along the given dimension
     * \tparam T: type of the mathematical object
     * \param[in] d: dimension
     */
    template <typename T>
    [[nodiscard]] TFEL_HOST_DEVICE constexpr unsigned short getSize(
        const unsigned short d) noexcept {
      return typename EvaluationResult<T>::indexing_policy().size(d);
    }  // end of getSize

  }  // end of namespace internals

  /*!
   * \brief sparsity pattern of an expression built from a single argument.
   *
   * The components which are null by construction are the null components of
   * the expression built from an argument whose components are all equal to
   * one. This assumes that the other components do not vanish for this
   * argument, which is the case when each of them is proportional to a
   * component of the argument.
   *
   * \tparam ExprType: type of the expression
   * \tparam ArgumentType: type of the argument
   */
  template <typename ExprType, typename ArgumentType>
  struct SingleArgumentExprSparsityPattern {
    //! \brief boolean stating if some components are null by construction
    static constexpr bool isSparse = true;
    /*!
     * \return true if the given component is null by construction
     * \param[in] i: row index
     * \param[in] j: column index
     */
    [[nodiscard]] static constexpr bool isNull(
        const unsigned short i, const unsigned short j) noexcept {
      return pattern.null[i][j];
    }

   private:
    //! \brief number of rows
    static constexpr auto rows = internals::getSize<ExprType>(0);
    //! \brief number of columns
    static constexpr auto columns = internals::getSize<ExprType>(1);
    //! \brief boolean associated with each component
    struct Pattern {
      bool null[rows][columns] = {};
    };
    /*!
     * \return the null components of the expression built from an argument
     * filled with ones.
     *
     * This expression is a local variable because nvcc rejects a constexpr
     * expression before its version 12.3. The argument is filled component by
     * component because nvcc rejects its constructor from a value before its
     * version 12.2.
     */
    [[nodiscard]] static constexpr Pattern build() noexcept {
      auto a = ArgumentType{};
      for (unsigned short i = 0; i != a.size(); ++i) {
        a[i] = 1;
      }
      const auto e = ExprType(a);
      auto p = Pattern{};
      for (unsigned short i = 0; i != rows; ++i) {
        for (unsigned short j = 0; j != columns; ++j) {
          p.null[i][j] = tfel::math::ieee754::fpclassify(e(i, j)) == FP_ZERO;
        }
      }
      return p;
    }  // end of build
    //! \brief null components
    static constexpr auto pattern = build();
  };  // end of struct SingleArgumentExprSparsityPattern

  /*!
   * \brief empty structure used for partial specialisation of the `Expr`
   * class.
   *
   * The associated expression describes the product of two objects with
   * matrix-like access operators, such as the fourth order tensors, when some
   * components of one of them at least are null by construction (see
   * `SparsityPattern`). The terms associated with those components are not
   * computed. The other terms are summed in the same order as in the standard
   * product, the first two being swapped when this leads a compiler
   * contracting floating-point expressions to the operations of the standard
   * product, which does not change their sum. The results are thus the same,
   * except that:
   *
   * - a non finite value of one object is only propagated by the terms which
   *   are computed.
   * - a null result may have a different sign.
   * - a compiler contracting floating-point expressions may fuse different
   *   multiplications and additions.
   */
  struct SparseProductExpr {};

  /*!
   * \brief a simple alias giving the operation describing the product of two
   * objects: `SparseProductExpr` if some components of one of those objects at
   * least are null by construction, the given operation otherwise.
   * \tparam A: type of the left hand side
   * \tparam B: type of the right hand side
   * \tparam StandardProductExpr: operation describing the standard product
   */
  template <typename A, typename B, typename StandardProductExpr>
  using ProductOperation =
      std::conditional_t<SparsityPattern<std::decay_t<A>>::isSparse ||
                             SparsityPattern<std::decay_t<B>>::isSparse,
                         SparseProductExpr,
                         StandardProductExpr>;

  namespace internals {

    /*!
     * \brief a structure listing, for each component of the product of two
     * objects, the terms a(i, k) * b(k, j) which are not null by construction,
     * in the order in which they are summed.
     * \tparam A: type of the left hand side
     * \tparam B: type of the right hand side
     */
    template <typename A, typename B>
    struct SparseProductTerms {
      //! \brief number of rows of the product
      static constexpr auto rows = getSize<A>(0);
      //! \brief number of columns of the product
      static constexpr auto columns = getSize<B>(1);
      //! \brief maximum number of terms of a component
      static constexpr auto n = getSize<A>(1);
      //! \brief default constructor
      constexpr SparseProductTerms() noexcept {
        for (unsigned short i = 0; i != rows; ++i) {
          for (unsigned short j = 0; j != columns; ++j) {
            const auto c = i * columns + j;
            for (unsigned short k = 0; k != n; ++k) {
              if (!(SparsityPattern<A>::isNull(i, k) ||
                    SparsityPattern<B>::isNull(k, j))) {
                this->indices[c][this->sizes[c]++] = k;
              }
            }
            // A compiler contracting the standard product rounds the second
            // term (k = 1) and fuses the other ones with the partial sum. If
            // one of the first two terms is null by construction, the first
            // remaining term is thus the rounded one: listing it in second
            // position leads to the same operations.
            if ((this->sizes[c] > 1) && (this->indices[c][1] != 1)) {
              const auto k = this->indices[c][0];
              this->indices[c][0] = this->indices[c][1];
              this->indices[c][1] = k;
            }
          }
        }
      }  // end of SparseProductTerms
      //! \brief number of terms of each component
      unsigned short sizes[rows * columns] = {};
      //! \brief values of k associated with the terms of each component
      unsigned short indices[rows * columns][n] = {};
    };  // end of struct SparseProductTerms

    //! \brief terms of the product of two objects
    template <typename A, typename B>
    inline constexpr auto sparse_product_terms = SparseProductTerms<A, B>{};

    /*!
     * \brief value of k associated with the given term.
     *
     * This value is a template argument because `sparse_product_terms` can't
     * be used in the code executed on a device.
     *
     * \tparam A: type of the left hand side
     * \tparam B: type of the right hand side
     * \tparam c: index of the component
     * \tparam t: index of the term
     */
    template <typename A, typename B, std::size_t c, std::size_t t>
    using SparseProductIndex =
        std::integral_constant<unsigned short,
                               sparse_product_terms<A, B>.indices[c][t]>;

    /*!
     * \return a component of the product of two objects
     * \tparam ValueType: type of the component
     * \tparam c: index of the component
     * \tparam A: type of the left hand side
     * \tparam B: type of the right hand side
     * \tparam t: indices of the terms of this component
     * \param[in] a: first term of the product
     * \param[in] b: second term of the product
     */
    template <typename ValueType,
              std::size_t c,
              typename A,
              typename B,
              std::size_t... t>
    [[nodiscard]] TFEL_HOST_DEVICE constexpr ValueType
    computeSparseProductComponent(const A& a,
                                  const B& b,
                                  const std::index_sequence<t...>&) noexcept {
      if constexpr (sizeof...(t) == 0) {
        return ValueType{};
      } else {
        constexpr unsigned short i = c / getSize<B>(1);
        constexpr unsigned short j = c % getSize<B>(1);
        return (... + (a(i, SparseProductIndex<A, B, c, t>::value) *
                       b(SparseProductIndex<A, B, c, t>::value, j)));
      }
    }  // end of computeSparseProductComponent

  }  // end of namespace internals

  /*!
   * \brief partial specialisation of the `Expr` class for the product of two
   * objects when some of their components are null by construction.
   * \tparam ResultType: type of the result of the product
   */
  template <typename ResultType>
  struct TFEL_VISIBILITY_LOCAL Expr<ResultType, SparseProductExpr>
      : public ConceptRebind<typename ComputeObjectTag<ResultType>::type,
                             Expr<ResultType, SparseProductExpr>>::type,
        public array_holder<internals::getSize<ResultType>(0) *
                                internals::getSize<ResultType>(1),
                            numeric_type<ResultType>> {
    //! \brief a simple alias
    using RunTimeProperties = EmptyRunTimeProperties;
    //! \brief a simple alias
    using value_type = numeric_type<ResultType>;
    /*!
     * \param[in] a: first term of the product
     * \param[in] b: second term of the product
     */
    template <typename A, typename B>
    TFEL_HOST_DEVICE constexpr Expr(const A& a, const B& b) noexcept
        : Expr(a, b, std::make_index_sequence<rows * columns>()) {}
    /*!
     * \brief access operator
     * \param[in] i: row index
     * \param[in] j: column index
     */
    [[nodiscard]] TFEL_HOST_DEVICE constexpr const value_type& operator()(
        const unsigned short i, const unsigned short j) const noexcept {
      return this->v[i * columns + j];
    }  // end of operator()
    //! \return the runtime properties
    [[nodiscard]] TFEL_HOST_DEVICE constexpr auto getRunTimeProperties()
        const noexcept {
      return RunTimeProperties();
    }

   private:
    //! \brief number of rows
    static constexpr auto rows = internals::getSize<ResultType>(0);
    //! \brief number of columns
    static constexpr auto columns = internals::getSize<ResultType>(1);
    /*!
     * \param[in] a: first term of the product
     * \param[in] b: second term of the product
     * \tparam c: indices of the components
     */
    template <typename A, typename B, std::size_t... c>
    TFEL_HOST_DEVICE constexpr Expr(const A& a,
                                    const B& b,
                                    const std::index_sequence<c...>&) noexcept {
      static_assert(internals::getSize<A>(0) == rows);
      static_assert(internals::getSize<A>(1) == internals::getSize<B>(0));
      static_assert(internals::getSize<B>(1) == columns);
      ((this->v[c] = internals::computeSparseProductComponent<value_type, c>(
            a, b,
            std::make_index_sequence<
                internals::sparse_product_terms<A, B>.sizes[c]>())),
       ...);
    }  // end of Expr
  };  // end of struct Expr<ResultType, SparseProductExpr>

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_EXPRESSIONTEMPLATES_SPARSEPRODUCTEXPR_HXX */
