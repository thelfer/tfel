/*!
 * \file  include/TFEL/Math/Kriging/KrigingPieceWiseLinearModel1D.hxx
 * \brief
 * \author Thomas Helfer
 * \brief 10 avr 2009
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_KRIGINGPIECEWISELINEARMODEL1D_HXX
#define LIB_TFEL_MATH_KRIGINGPIECEWISELINEARMODEL1D_HXX

#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/Math/Kriging/KrigingVariable.hxx"
#include "TFEL/Math/Kriging/KrigingDefaultNuggetModel.hxx"

namespace tfel::math {

  template <typename T>
  struct KrigingPieceWiseLinearModel1D
      : public KrigingDefaultNuggetModel<1u, T> {
    static TFEL_MATH_INLINE T
    one(const typename KrigingVariable<1u, T>::type&) {
      return T(1);
    }

    [[nodiscard]] TFEL_MATH_INLINE T
    covariance(const typename KrigingVariable<1u, T>::type& v) const {
      using std::abs;
      return abs(v);
    }  // end of covariance

    typedef T (*Drifts)(const typename KrigingVariable<1u, T>::type&);

    static const unsigned short nb = 1u; /* number of drifts */
    static const Drifts drifts[1u];
  };

  template <typename T>
  const typename KrigingPieceWiseLinearModel1D<T>::Drifts
      KrigingPieceWiseLinearModel1D<T>::drifts[1u] = {
          KrigingPieceWiseLinearModel1D<T>::one};

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_KRIGINGPIECEWISELINEARMODEL1D_HXX */
