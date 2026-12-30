/*!
 * \file  include/TFEL/Math/Matrix/TinyMatrixInvert.ixx
 * \brief
 * \author Thomas Helfer
 * \brief 08 mars 2013
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_TINYMATRIXINVERTIXX
#define LIB_TFEL_MATH_TINYMATRIXINVERTIXX

namespace tfel::math {

  template <unsigned short N, typename T>
  void TinyMatrixInvert<N, T>::exe(tfel::math::tmatrix<N, N, T>& m,
                                   const T eps) {
    constexpr auto zero = T(0);
    constexpr auto one = T(1);
    tmatrix<N, N, T> t(m);
    TinyPermutation<N> p;
    if (!TinyMatrixSolve<N, T, true>::decomp(t, p, eps)) {
      tfel::raise<LUNullPivot>();
    }
    typename tmatrix<N, N, T>::size_type i;
    typename tmatrix<N, N, T>::size_type j;
    for (i = 0; i != N; ++i) {
      tvector<N, T> e(zero);
      e(i) = one;
      TinyMatrixSolve<N, T, true>::back_substitute(t, p, e, eps);
      for (j = 0; j != N; ++j) {
        m(j, i) = e(j);
      }
    }
  }  // end of TinyMatrixInvert::exe

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_TINYMATRIXINVERTIXX */
