/*!
 * \file   TinyBroyden2Solver.hxx
 * \brief
 * \author Thomas Helfer
 * \date 05/07/2021
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_TINYBROYDEN2SOLVER_HXX
#define LIB_TFEL_MATH_TINYBROYDEN2SOLVER_HXX

#include "TFEL/Math/tvector.hxx"
#include "TFEL/Math/tmatrix.hxx"
#include "TFEL/Math/NonLinearSolvers/TinyNonLinearSolverBase.hxx"

namespace tfel::math {

  /*!
   * \brief class allocating on the stack a workspace usable by the
   * `TinyBroydenSolver2` class.
   * \tparam N: size of the system of non linear equations.
   * \tparam NumericType: numeric type.
   */
  template <unsigned short N, typename NumericType>
  struct StackAllocatedTinyBroyden2SolverWorkspace
      : public StackAllocatedTinyNonLinearSolverWorkspace<N, NumericType> {
    /*!
     * \brief inherit the constructor leaving the residual uninitialized
     *
     * The other data members are set to zero: they are initialized by the user
     * or may be read before being computed.
     */
    using StackAllocatedTinyNonLinearSolverWorkspace<N, NumericType>::
        StackAllocatedTinyNonLinearSolverWorkspace;
    //! \brief residual of the previous iterations
    tvector<N, NumericType> fzeros_1;
    //! \brief approximation of the invert of the jacobian matrix
    tmatrix<N, N, NumericType> inv_jacobian;
  };

  /*!
   * \brief A class based on the curiously recurring template pattern (CRTP)
   * to solve system of non linear equations using the second Broyden algorithm.
   * \tparam N: size of the system of non linear equations.
   * \tparam NumericType: numeric type.
   * \tparam Child: base class.
   * \tparam ExternalWorkSpace: class containing data members used by the
   * solver.
   *
   * By default, the `Child` class must:
   *
   * 1. Set the values of `epsilon` and `iterMax` data members and the initial
   * guess of the unknowns, i.e. by setting the value of the `zeros` data
   * member.
   * 2. Initialize the invert of the jacobian matrix, i.e. the jacobian data
   * member
   * 3. Provide a method called `computeResidual` which must computes
   * the residual, i.e. the data member `fzeros` using the current estimate of
   * the solution, i.e. the data member `zeros`.
   */
  template <unsigned short N,
            typename NumericType,
            typename Child,
            template <unsigned short, typename> typename ExternalWorkSpace =
                StackAllocatedTinyBroyden2SolverWorkspace>
  struct TinyBroyden2Solver
      : TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace> {
    //
    static_assert(N != 0, "invalid size");
    static_assert(std::is_floating_point_v<NumericType>,
                  "invalid numeric type");
    //! \brief default constructor
    TinyBroyden2Solver() = default;
    /*!
     * \brief constructor leaving uninitialized the data members of the
     * workspace which are computed before being used
     * \see `tfel::math::uninitialized`
     */
    TFEL_HOST_DEVICE explicit TinyBroyden2Solver(
        const UninitializedTag t) noexcept
        : TinyNonLinearSolverBase<N, NumericType, Child, ExternalWorkSpace>(t) {
    }
    //! \brief default constructor
    TinyBroyden2Solver(TinyBroyden2Solver&) noexcept = default;
    //! \brief default constructor
    TinyBroyden2Solver(TinyBroyden2Solver&&) noexcept = default;
    //! \brief default constructor
    TinyBroyden2Solver& operator=(TinyBroyden2Solver&&) noexcept = default;
    //! \brief default constructor
    TinyBroyden2Solver& operator=(const TinyBroyden2Solver&) noexcept = default;
    /*!
     * \brief update the inverse of the jacobian matrix
     *
     * This method is called by `computeNewCorrection` before the
     * `updateOrCheckJacobian` method of the derived class.
     */
    TFEL_HOST_DEVICE void updateJacobianInvert();
    //! \brief compute a new correction to the unknowns
    TFEL_HOST_DEVICE bool computeNewCorrection();
    //! \brief destructor
    ~TinyBroyden2Solver() noexcept = default;
  };

}  // end of namespace tfel::math

#include "TFEL/Math/NonLinearSolvers/TinyBroyden2Solver.ixx"

#endif /* LIB_TFEL_MATH_TINYBROYDEN2SOLVER_HXX */
