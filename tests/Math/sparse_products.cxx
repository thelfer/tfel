/*!
 * \file  tests/Math/sparse_products.cxx
 * \brief This file checks that the products of fourth order tensors which
 * do not compute the terms that are null by construction (derivatives of the
 * product of two tensors and of the Cauchy-Green tensors) give the results
 * of the standard products
 * \author Tristan Chenaille
 * \date 22/11/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <limits>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <algorithm>
#include <iostream>
#include <type_traits>

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"

#include "TFEL/Math/qt.hxx"
#include "TFEL/Math/General/Abs.hxx"
#include "TFEL/Math/tensor.hxx"
#include "TFEL/Math/st2tost2.hxx"
#include "TFEL/Math/t2tost2.hxx"
#include "TFEL/Math/st2tot2.hxx"
#include "TFEL/Math/t2tot2.hxx"

/*!
 * \return an object whose components are neither null nor equal. Their
 * products are rounded, so that the sum of those products depends on the
 * order of its terms.
 * \tparam T: type of the object
 * \param[in] s: seed
 */
template <typename T>
constexpr T generate(const int s) {
  using value_type = tfel::math::numeric_type<T>;
  using real = tfel::math::base_type<value_type>;
  auto r = T{};
  auto d = s + 3;
  for (auto& v : r) {
    v = value_type{real{1} / static_cast<real>(d)};
    d = d > 0 ? -d - 2 : -d + 1;
  }
  return r;
}  // end of generate

/*!
 * \return true if two fourth order tensors have the same type and the same
 * values. The equality is strict at compile-time. At runtime, a few rounding
 * errors are accepted: a compiler may contract differently the two products.
 * \param[in] a: first tensor
 * \param[in] b: second tensor
 */
template <typename FourthOrderTensorType>
constexpr bool same(const FourthOrderTensorType& a,
                    const FourthOrderTensorType& b) {
  using real =
      tfel::math::base_type<tfel::math::numeric_type<FourthOrderTensorType>>;
  auto d = real{};
  auto m = real{};
  for (unsigned short i = 0; i != a.size(0); ++i) {
    for (unsigned short j = 0; j != a.size(1); ++j) {
      const auto va = tfel::math::base_type_cast(a(i, j));
      const auto vb = tfel::math::base_type_cast(b(i, j));
      const auto e = tfel::math::abs(va - vb);
      if (!(e >= real{})) {
        // at least one of the values is not a number
        return false;
      }
      d = std::max(d, e);
      m = std::max(m, tfel::math::abs(vb));
    }
  }
  if (!(m > real{})) {
    return false;
  }
  if (std::is_constant_evaluated()) {
    return !(d > real{});
  }
  return d <= 100 * std::numeric_limits<real>::epsilon() * m;
}  // end of same

/*!
 * \return true if:
 * - the components of an expression which are declared null by construction
 *   are the null components of its evaluation.
 * - no row and no column of this expression is null by construction: a non
 *   finite value of an operand of a product thus always leads to a non
 *   finite result.
 * \param[in] e: expression, built from tensors without null components
 */
template <typename ExprType>
constexpr bool checkSparsityPattern(const ExprType& e) {
  using namespace tfel::math;
  using real = base_type<numeric_type<ExprType>>;
  using Pattern = SparsityPattern<ExprType>;
  const auto r = eval(e);
  auto sparse = false;
  for (unsigned short i = 0; i != r.size(0); ++i) {
    auto null_row = true;
    for (unsigned short j = 0; j != r.size(1); ++j) {
      const auto null = !(tfel::math::abs(base_type_cast(r(i, j))) > real{});
      if (Pattern::isNull(i, j) != null) {
        return false;
      }
      sparse = sparse || null;
      null_row = null_row && null;
    }
    if (null_row) {
      return false;
    }
  }
  for (unsigned short j = 0; j != r.size(1); ++j) {
    auto null_column = true;
    for (unsigned short i = 0; i != r.size(0); ++i) {
      null_column = null_column && Pattern::isNull(i, j);
    }
    if (null_column) {
      return false;
    }
  }
  return Pattern::isSparse == sparse;
}  // end of checkSparsityPattern

/*!
 * \return true if the sparsity patterns of the derivatives of the product of
 * two tensors and of the Cauchy-Green tensors are the expected ones
 * \tparam N: space dimension
 * \tparam real: numeric type
 */
template <unsigned short N, typename real>
constexpr bool checkSparsityPatterns() {
  using namespace tfel::math;
  const auto A = generate<tensor<N, real>>(0);
  return checkSparsityPattern(t2tot2<N, real>::tpld(A)) &&
         checkSparsityPattern(t2tot2<N, real>::tprd(A)) &&
         checkSparsityPattern(t2tost2<N, real>::dCdF(A)) &&
         checkSparsityPattern(t2tost2<N, real>::dBdF(A));
}  // end of checkSparsityPatterns

/*!
 * \return true if each component of a product:
 * - is the sum of the given number of terms.
 * - has for second term the one which is rounded by a compiler contracting
 *   the standard product: the term associated with k = 1 or, if this term is
 *   null by construction, the first of the other ones.
 * \tparam A: type of the left hand side
 * \tparam B: type of the right hand side
 * \param[in] n: expected number of terms
 */
template <typename A, typename B>
constexpr bool checkTerms(const A&, const B&, const unsigned short n) {
  const auto& terms = tfel::math::internals::sparse_product_terms<A, B>;
  for (std::size_t c = 0; c != std::size(terms.sizes); ++c) {
    const auto& k = terms.indices[c];
    if (terms.sizes[c] != n) {
      return false;
    }
    if ((n > 1) && (k[1] != 1) && (k[1] != *std::min_element(k, k + n))) {
      return false;
    }
  }
  return true;
}  // end of checkTerms

/*!
 * \return true if the terms which are null by construction are not computed:
 * in 3D, the components of the standard products are the sums of 6 or 9
 * terms.
 */
constexpr bool checkNumberOfTerms() {
  using namespace tfel::math;
  using T2toT2 = t2tot2<3u, double>;
  using T2toST2 = t2tost2<3u, double>;
  const auto A = tensor<3u, double>{};
  const auto X = T2toT2{};
  return checkTerms(X, T2toT2::tpld(A), 3) &&
         checkTerms(T2toT2::tprd(A), X, 3) &&
         checkTerms(T2toT2::tpld(A), T2toT2::tprd(A), 1) &&
         checkTerms(st2tost2<3u, double>{}, T2toST2::dCdF(A), 3);
}  // end of checkNumberOfTerms

/*!
 * \return true if the products of the derivatives of the product of two
 * tensors give the results of the standard products, which are the ones used
 * with the evaluations of those derivatives
 * \tparam N: space dimension
 * \tparam real: numeric type
 * \param[in] s: seed used to generate the operands
 */
template <unsigned short N, typename real>
constexpr bool checkTensorProductDerivatives(const int s) {
  using namespace tfel::math;
  using T2toT2 = t2tot2<N, real>;
  const auto A = generate<tensor<N, real>>(s);
  const auto X = generate<T2toT2>(s + 1);
  const auto Y = generate<t2tost2<N, real>>(s + 2);
  const auto Z = generate<st2tot2<N, real>>(s + 3);
  const T2toT2 ld = T2toT2::tpld(A);
  const T2toT2 rd = T2toT2::tprd(A);
  return same(eval(X * T2toT2::tpld(A)), eval(X * ld)) &&
         same(eval(T2toT2::tprd(A) * X), eval(rd * X)) &&
         same(eval(Y * T2toT2::tprd(A)), eval(Y * rd)) &&
         same(eval(T2toT2::tpld(A) * Z), eval(ld * Z)) &&
         same(eval(T2toT2::tpld(A) * T2toT2::tprd(A)), eval(ld * rd));
}  // end of checkTensorProductDerivatives

/*!
 * \return true if the products of the derivatives of the Cauchy-Green
 * tensors give the results of the standard products
 * \tparam N: space dimension
 * \tparam real: numeric type
 * \param[in] s: seed used to generate the operands
 */
template <unsigned short N, typename real>
constexpr bool checkCauchyGreenTensorsDerivatives(const int s) {
  using namespace tfel::math;
  using T2toT2 = t2tot2<N, real>;
  using T2toST2 = t2tost2<N, real>;
  const auto A = generate<tensor<N, real>>(s);
  const auto X = generate<T2toT2>(s + 1);
  const auto Z = generate<st2tot2<N, real>>(s + 2);
  const auto S = generate<st2tost2<N, real>>(s + 3);
  const T2toST2 dC = T2toST2::dCdF(A);
  const T2toST2 dB = T2toST2::dBdF(A);
  const T2toT2 rd = T2toT2::tprd(A);
  return same(eval(T2toST2::dCdF(A) * X), eval(dC * X)) &&
         same(eval(S * T2toST2::dBdF(A)), eval(S * dB)) &&
         same(eval(T2toST2::dBdF(A) * Z), eval(dB * Z)) &&
         same(eval(Z * T2toST2::dCdF(A)), eval(Z * dC)) &&
         same(eval(T2toST2::dCdF(A) * T2toT2::tprd(A)), eval(dC * rd));
}  // end of checkCauchyGreenTensorsDerivatives

/*!
 * \return true if the products of expressions and the expressions using
 * products give the results obtained with the standard products
 * \tparam N: space dimension
 * \tparam real: numeric type
 * \param[in] s: seed used to generate the operands
 */
template <unsigned short N, typename real>
constexpr bool checkExpressions(const int s) {
  using namespace tfel::math;
  using T2toT2 = t2tot2<N, real>;
  using T2toST2 = t2tost2<N, real>;
  const auto A = generate<tensor<N, real>>(s);
  const auto X = generate<T2toT2>(s + 1);
  const auto Y = generate<T2toST2>(s + 2);
  const T2toT2 ld = T2toT2::tpld(A);
  const T2toT2 rd = T2toT2::tprd(A);
  const T2toST2 dC = T2toST2::dCdF(A);
  // the opposite of a derivative and its product or its division by a scalar
  // have the same null components
  return same(eval(-T2toST2::dCdF(A) * X / 2), eval(-dC * X / 2)) &&
         same(eval(Y * (2 * T2toT2::tprd(A)) + Y), eval(Y * (2 * rd) + Y)) &&
         same(eval((T2toT2::tpld(A) / 2) * (X + X)),
              eval((ld / 2) * (X + X))) &&
         // compositions of the derivatives of the product of two tensors
         same(eval(T2toT2::tpld(A, T2toT2::tprd(A))),
              eval(T2toT2::tpld(A, rd))) &&
         same(eval(T2toT2::tprd(A, T2toT2::tpld(A))),
              eval(T2toT2::tprd(A, ld)));
}  // end of checkExpressions

/*!
 * \return true if a product with a derivative of the product of two tensors
 * has the expected unit
 * \tparam N: space dimension
 */
template <unsigned short N>
constexpr bool checkQuantities() {
  using namespace tfel::math;
  using stress = qt<unit::Stress, double>;
  const auto F = generate<tensor<N, double>>(0);
  const auto K = generate<t2tost2<N, stress>>(1);
  const t2tot2<N, double> ld = t2tot2<N, double>::tpld(F);
  const auto r = K * t2tot2<N, double>::tpld(F);
  static_assert(std::is_same_v<decltype(r), const Expr<t2tost2<N, stress>,  //
                                                       SparseProductExpr>>);
  return same(eval(r), eval(K * ld));
}  // end of checkQuantities

/*!
 * \brief check the types of the products: the standard products are
 * unchanged when no component of their operands is null by construction
 * \tparam N: space dimension
 * \tparam real: numeric type
 */
template <unsigned short N, typename real>
constexpr bool checkTypes() {
  using namespace tfel::math;
  using T2toT2 = t2tot2<N, real>;
  using T2toST2 = t2tost2<N, real>;
  using ST2toT2 = st2tot2<N, real>;
  using ST2toST2 = st2tost2<N, real>;
  const auto A = tensor<N, real>{};
  const auto X = T2toT2{};
  const auto Y = T2toST2{};
  const auto Z = ST2toT2{};
  const auto S = ST2toST2{};
  // standard products
  static_assert(std::is_same_v<decltype(X * X),
                               Expr<T2toT2, T2toT2T2toT2ProductExpr<N>>>);
  static_assert(std::is_same_v<decltype(Y * X),
                               Expr<T2toST2, T2toST2T2toT2ProductExpr<N>>>);
  static_assert(std::is_same_v<decltype(S * Y),
                               Expr<T2toST2, ST2toST2T2toST2ProductExpr<N>>>);
  static_assert(std::is_same_v<decltype(Y * Z),
                               Expr<ST2toST2, T2toST2ST2toT2ProductExpr<N>>>);
  static_assert(std::is_same_v<decltype(X * Z),
                               Expr<ST2toT2, T2toT2ST2toT2ProductExpr<N>>>);
  static_assert(std::is_same_v<decltype(Z * Y),
                               Expr<T2toT2, ST2toT2T2toST2ProductExpr<N>>>);
  // standard products of expressions, including the compositions of the
  // derivatives of the product of two tensors with a fourth order tensor
  static_assert(!SparsityPattern<T2toT2>::isSparse);
  static_assert(!SparsityPattern<decltype(T2toT2::tpld(A, X))>::isSparse);
  static_assert(!SparsityPattern<decltype(T2toT2::tprd(A, X))>::isSparse);
  static_assert(std::is_same_v<decltype((2 * Y) * (X + X)),
                               Expr<T2toST2, T2toST2T2toT2ProductExpr<N>>>);
  static_assert(std::is_same_v<decltype(Y * T2toT2::tpld(A, X)),
                               Expr<T2toST2, T2toST2T2toT2ProductExpr<N>>>);
  static_assert(std::is_same_v<decltype(Y * T2toT2::tprd(A, X)),
                               Expr<T2toST2, T2toST2T2toT2ProductExpr<N>>>);
  // products which do not compute the terms that are null by construction
  static_assert(std::is_same_v<decltype(X * T2toT2::tpld(A)),
                               Expr<T2toT2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(T2toT2::tprd(A) * X),
                               Expr<T2toT2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(Y * T2toT2::tprd(A)),
                               Expr<T2toST2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(T2toST2::dCdF(A) * X),
                               Expr<T2toST2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(S * T2toST2::dBdF(A)),
                               Expr<T2toST2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(T2toST2::dCdF(A) * Z),
                               Expr<ST2toST2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(T2toT2::tprd(A) * Z),
                               Expr<ST2toT2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(Z * T2toST2::dCdF(A)),
                               Expr<T2toT2, SparseProductExpr>>);
  // the opposite of a derivative and its product or its division by a
  // scalar have the same null components
  static_assert(std::is_same_v<decltype(-T2toST2::dCdF(A) * X),
                               Expr<T2toST2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(Y * (2 * T2toT2::tprd(A))),
                               Expr<T2toST2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype((T2toT2::tpld(A) * 2) * Z),
                               Expr<ST2toT2, SparseProductExpr>>);
  static_assert(std::is_same_v<decltype(S * (T2toST2::dBdF(A) / 2)),
                               Expr<T2toST2, SparseProductExpr>>);
  static_assert(!SparsityPattern<decltype(-X)>::isSparse);
  static_assert(!SparsityPattern<decltype(2 * X)>::isSparse);
  static_assert(!SparsityPattern<decltype(X / 2)>::isSparse);
  // the null components of a sum are not described
  static_assert(
      !SparsityPattern<decltype(T2toT2::tpld(A) - T2toT2::tprd(A))>::isSparse);
  // the derivatives and the products still match the concepts of their
  // results
  static_assert(T2toT2Concept<decltype(T2toT2::tpld(A))>);
  static_assert(T2toT2Concept<decltype(T2toT2::tprd(A))>);
  static_assert(T2toT2Concept<decltype(X * T2toT2::tprd(A))>);
  static_assert(T2toST2Concept<decltype(Y * T2toT2::tprd(A))>);
  static_assert(ST2toST2Concept<decltype(T2toST2::dCdF(A) * Z)>);
  static_assert(ST2toT2Concept<decltype(T2toT2::tprd(A) * Z)>);
  return true;
}  // end of checkTypes

struct SparseProductsTest final : public tfel::tests::TestCase {
  SparseProductsTest()
      : tfel::tests::TestCase("TFEL/Math", "SparseProductsTest") {
  }  // end of SparseProductsTest

  tfel::tests::TestResult execute() override {
    static_assert(checkNumberOfTerms());
    this->check<1u, double>();
    this->check<2u, double>();
    this->check<3u, double>();
    this->check<3u, float>();
    return this->result;
  }  // end of execute

 private:
  /*!
   * \brief checks at compile-time, then with the code generated by the
   * compiler
   * \tparam N: space dimension
   * \tparam real: numeric type
   */
  template <unsigned short N, typename real>
  void check() {
    static_assert(checkTypes<N, real>());
    static_assert(checkQuantities<N>());
    static_assert(checkSparsityPatterns<N, real>());
    static_assert(checkTensorProductDerivatives<N, real>(0));
    static_assert(checkCauchyGreenTensorsDerivatives<N, real>(0));
    static_assert(checkExpressions<N, real>(0));
    // the seed is volatile, otherwise an optimising compiler may evaluate the
    // following tests at compile-time
    const volatile int seed = 0;
    const int s = seed;
    TFEL_TESTS_ASSERT((checkTensorProductDerivatives<N, real>(s)));
    TFEL_TESTS_ASSERT((checkCauchyGreenTensorsDerivatives<N, real>(s)));
    TFEL_TESTS_ASSERT((checkExpressions<N, real>(s)));
  }  // end of check
};

TFEL_TESTS_GENERATE_PROXY(SparseProductsTest, "SparseProductsTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("sparse_products.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}  // end of main
