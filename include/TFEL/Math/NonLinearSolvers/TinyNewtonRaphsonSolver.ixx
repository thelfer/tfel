/*!
 * \file   include/TFEL/Math/NonLinearSolvers/TinyNewtonRaphsonSolver.ixx
 * \brief  This file implements the TinyNewtonMatrix
 * \author Thomas Helfer
 * \date   09 Aug 2006
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_TINYNEWTONRAPHSONSOLVER_IXX
#define LIB_TFEL_MATH_TINYNEWTONRAPHSONSOLVER_IXX

namespace tfel::math {

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  template <typename... ExternalWorkSpaceArguments>
  TFEL_HOST_DEVICE
  TinyNewtonRaphsonSolver<N, NumericType, Child, ExternalWorkSpace>::
      TinyNewtonRaphsonSolver(ExternalWorkSpaceArguments&&... args)
      : TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>(
            std::forward<ExternalWorkSpaceArguments>(args)...) {
  }  // end of TinyNewtonRaphsonSolver

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  TFEL_HOST_DEVICE bool
  TinyNewtonRaphsonSolver<N, NumericType, Child, ExternalWorkSpace>::
      computeNewCorrection() {
    auto& child = static_cast<Child&>(*this);
    if (!this->callUpdateOrCheckJacobian()) {
      return false;
    }
    if (!child.solveLinearSystem(this->jacobian, this->fzeros)) {
      return false;
    }
    // An estimate is given up if its first correction is not small. The
    // unknowns which are not estimated are only taken into account if the
    // estimate must be corrected.
    if ((this->iter == 0) && (child.isInitialEstimateRevocable())) {
      auto estimate = NumericType{};
      auto correction = NumericType{};
      for (unsigned short i = 0; i != N; ++i) {
        if ((child.isInitialEstimateCorrectionRequired()) ||
            (ieee754::fpclassify(this->zeros(i)) != FP_ZERO)) {
          estimate += this->zeros(i) * this->zeros(i);
          correction += this->fzeros(i) * this->fzeros(i);
        }
      }
      if (!(4 * correction <= estimate)) {
        return false;
      }
    }
    if (!this->is_converged) {
      this->delta_zeros = -(this->fzeros);
    }
    return true;
  }  // end of computeNewCorrection

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_TINYNEWTONRAPHSONSOLVER_IXX */
