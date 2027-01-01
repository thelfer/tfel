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
            template <unsigned short, typename> typename ExternalWorkSpace>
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
            template <unsigned short, typename> typename ExternalWorkSpace>
  TFEL_HOST_DEVICE void
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      applyCurrentCorrection() {
    auto& child = static_cast<Child&>(*this);
    child.processNewCorrection();
    this->zeros += this->delta_zeros;
    if constexpr (!std::is_same_v<
                      decltype(&Child::processNewEstimate),
                      decltype(&TinyNonLinearSolverBase::processNewEstimate)>) {
      // `processNewEstimate` may modify the new estimate, for instance to
      // apply bounds: the correction is updated so that it remains the step
      // actually taken, which is used by the quasi-Newton updates of the
      // jacobian, the rejection of a step and the halving of the last step.
      const EvaluationResult<decltype(this->zeros)> new_estimate = this->zeros;
      child.processNewEstimate();
      this->delta_zeros += this->zeros - new_estimate;
    }
  }  // end of applyCurrentCorrection

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename> typename ExternalWorkSpace>
  TFEL_HOST_DEVICE bool
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      computeCorrection() {
    auto& child = static_cast<Child&>(*this);
    if (!child.computeResidual()) {
      child.reportInvalidResidualEvaluation();
      return false;
    }
    const auto error = child.computeResidualNorm();
    if (!ieee754::isfinite(error)) {
      child.reportInvalidResidualEvaluation();
      return false;
    }
    child.reportStandardIteration(error);
    // `checkConvergence` resets this flag to state that the next correction
    // shall not be halved
    const auto is_previous_correction_defined = this->is_delta_zeros_defined;
    this->is_delta_zeros_defined = true;
    // an initial estimate which can be revoked is generally corrected at least
    // once
    this->is_converged =
        ((this->iter != 0) || (!child.isInitialEstimateRevocable()) ||
         (!child.isInitialEstimateCorrectionRequired())) &&
        (child.checkConvergence(error));
    if ((this->is_converged) && (!child.isJacobianDecompositionRequired())) {
      return false;
    }
    // the iteration counter may have been set to its maximum value to
    // abort the resolution
    if ((!this->is_converged) && (this->iter >= this->iterMax)) {
      return false;
    }
    // Once the convergence is reached, the jacobian is only decomposed, for the
    // tangent operator. This is made here so that the decomposition appears
    // once in the code. On GPUs, the converged points then decompose their
    // jacobian along with the points of their warp which still iterate.
    if (!child.computeNewCorrection()) {
      this->is_delta_zeros_defined =
          this->is_delta_zeros_defined && is_previous_correction_defined;
      child.reportNewCorrectionComputationFailure();
      if (this->is_converged) {
        // the tangent operator can't be computed: the resolution is aborted
        this->is_converged = false;
        this->iter = this->iterMax;
      }
      return false;
    }
    return !this->is_converged;
  }  // end of computeCorrection

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename> typename ExternalWorkSpace>
  TFEL_HOST_DEVICE bool
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      solveNonLinearSystem() {
#ifndef TFEL_DEVICE_CODE
    if constexpr (!std::is_same_v<decltype(&Child::isInitialEstimateRevocable),
                                  decltype(&TinyNonLinearSolverBase::
                                               isInitialEstimateRevocable)>) {
      auto& child = static_cast<Child&>(*this);
      // the second resolution, if any, can't be revoked
      while (true) {
        try {
          return this->executeResolution();
        } catch (...) {
          if (!child.isInitialEstimateRevocable()) {
            throw;
          }
          child.revokeInitialEstimate();
        }
      }
    } else {
      return this->executeResolution();
    }
#else  /* TFEL_DEVICE_CODE */
    return this->executeResolution();
#endif /* TFEL_DEVICE_CODE */
  }  // end of solveNonLinearSystem

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename> typename ExternalWorkSpace>
  TFEL_HOST_DEVICE bool
  TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>::
      executeResolution() {
    constexpr auto one_half = NumericType(1) / 2;
    auto& child = static_cast<Child&>(*this);
    const auto process_initial_estimate = [this, &child] {
      this->iter = iteration_number_type{};
      this->is_delta_zeros_defined = false;
      child.processNewEstimate();
    };
    child.reportBeginningOfResolution();
    this->is_converged = false;
    child.executeInitialisationTaskBeforeResolution();
    process_initial_estimate();
    // The rejection of a correction is treated by the same loop as the other
    // iterations: on GPUs, the points which reject a correction then join the
    // other points of their warp at the next evaluation of the residual,
    // rather than waiting for the end of a nested loop.
    auto restart = true;
    while ((!restart) || (this->iter < this->iterMax)) {
      if (restart) {
        child.executeInitialisationTaskBeforeBeginningOfCoreAlgorithm();
      }
      restart = !this->computeCorrection();
      if ((!this->is_converged) && (child.isInitialEstimateRevocable()) &&
          (((restart) &&
            ((this->iter == 0) || (this->iter + 1 >= this->iterMax))) ||
           (this->iter >= revocable_estimate_iterMax))) {
        child.revokeInitialEstimate();
        process_initial_estimate();
        restart = true;
        continue;
      }
      if ((this->is_converged) ||
          ((restart) && (this->iter >= this->iterMax))) {
        break;
      }
      if ((!restart) || (this->is_delta_zeros_defined)) {
        if (restart) {
          child.rejectCurrentCorrection();
          this->zeros -= this->delta_zeros;
          child.processPreviousEstimate();
          this->delta_zeros *= one_half;
        }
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
    if (this->is_converged) {
      child.reportSuccess();
    } else {
      child.reportFailure();
    }
    return this->is_converged;
  }  // end of executeResolution

  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename> typename ExternalWorkSpace>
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
            template <unsigned short, typename> typename ExternalWorkSpace>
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
