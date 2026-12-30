/*!
 * \file   include/TFEL/Math/NonLinearSolvers/TinyNonLinearSolverBase.ixx
 * \brief
 * \author Thomas Helfer
 * \date   02/07/2021
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_NONLINEARSOLVERS_TINYNONLINEARSOLVERBASE_IXX
#define LIB_TFEL_MATH_NONLINEARSOLVERS_TINYNONLINEARSOLVERBASE_IXX

#include "TFEL/Math/General/IEEE754.hxx"
#include "TFEL/Math/TinyMatrixSolve.hxx"

namespace tfel::math {

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  template <typename... ExternalWorkSpaceArguments>
  TFEL_HOST_DEVICE
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      TinyNonLinearSolverBase(ExternalWorkSpaceArguments&&... args) noexcept
      : ExternalWorkSpace<N, NumericType>(
            std::forward<ExternalWorkSpaceArguments>(args)...) {
  }  // end of TinyNonLinearSolverBase

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  TFEL_HOST_DEVICE bool
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      solveNonLinearSystem2() {
    auto& child = static_cast<Child&>(*this);
    auto converged = false;
    child.executeInitialisationTaskBeforeBeginningOfCoreAlgorithm();
    while (true) {
      if (!child.computeResidual()) {
        child.reportInvalidResidualEvaluation();
        return false;
      }
      const auto error = child.computeResidualNorm();
      const auto finite_error = ieee754::isfinite(error);
      if (!finite_error) {
        child.reportInvalidResidualEvaluation();
        return false;
      }
      child.reportStandardIteration(error);
      // `checkConvergence` resets this flag to state that the next correction
      // shall not be halved
      const auto is_previous_correction_defined = this->is_delta_zeros_defined;
      this->is_delta_zeros_defined = true;
      converged = child.checkConvergence(error);
      if (converged) {
        return true;
      }
      if (this->iter == this->iterMax) {
        break;
      }
      if (!child.computeNewCorrection()) {
        this->is_delta_zeros_defined =
            this->is_delta_zeros_defined && is_previous_correction_defined;
        child.reportNewCorrectionComputationFailure();
        break;
      }
      this->applyCurrentCorrection();
      ++(this->iter);
    }
    return false;
  }  // end of solveNonLinearSystem2

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  TFEL_HOST_DEVICE void
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      applyCurrentCorrection() {
    auto& child = static_cast<Child&>(*this);
    child.processNewCorrection();
    this->zeros += this->delta_zeros;
    // `processNewEstimate` may modify the new estimate, for instance to
    // apply bounds: the correction is updated so that it remains the step
    // actually taken, which is used by the quasi-Newton updates of the
    // jacobian, the rejection of a step and the halving of the last step.
    const EvaluationResult<decltype(this->zeros)> new_estimate = this->zeros;
    child.processNewEstimate();
    this->delta_zeros += this->zeros - new_estimate;
  }  // end of applyCurrentCorrection

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  TFEL_HOST_DEVICE bool
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      solveNonLinearSystem() {
    constexpr auto one_half = NumericType(1) / 2;
    auto& child = static_cast<Child&>(*this);
    child.reportBeginningOfResolution();
    this->iter = typename TinyNonLinearSolverBase<
        N, NumericType, Child, ExternalWorkSpace>::iteration_number_type{};
    this->is_delta_zeros_defined = false;
    child.executeInitialisationTaskBeforeResolution();
    child.processNewEstimate();
    while (this->iter != this->iterMax) {
      if (child.solveNonLinearSystem2()) {
        child.reportSuccess();
        return true;
      }
      if (this->iter == this->iterMax) {
        break;
      }
      if (this->is_delta_zeros_defined) {
        child.rejectCurrentCorrection();
        this->zeros -= this->delta_zeros;
        child.processPreviousEstimate();
        this->delta_zeros *= one_half;
        this->applyCurrentCorrection();
      } else {
        this->zeros *= one_half;
        child.processNewEstimate();
        // this change is not a correction: it can't be used to update an
        // approximation of the jacobian
        for (auto& dz : this->delta_zeros) {
          dz = NumericType{};
        }
      }
      ++(this->iter);
    }
    child.reportFailure();
    return false;
  }  // end of solve

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  TFEL_HOST_DEVICE bool
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      callUpdateOrCheckJacobian() {
    auto& child = static_cast<Child&>(*this);
    if constexpr (std::is_same_v<decltype(child.updateOrCheckJacobian()),
                                 bool>) {
      return child.updateOrCheckJacobian();
    } else {
      child.updateOrCheckJacobian();
      return true;
    }
  }  // end of callUpdateOrCheckJacobian

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename>
            typename ExternalWorkSpace>
  template <MatrixConcept FixedSizeMatrixType,
            VectorConcept FixedSizeVectorType>
  TFEL_HOST_DEVICE bool
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      solveLinearSystem(FixedSizeMatrixType& m,
                        FixedSizeVectorType& v) const noexcept {
    return TinyMatrixSolve<N, NumericType, false>::exe(m, v);
  }  // end of solveLinearSystem

}  // end of namespace tfel::math

#endif /* LIB_TFEL_MATH_NONLINEARSOLVERS_TINYNONLINEARSOLVERBASE_IXX */
