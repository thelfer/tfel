/*!
 * \file   mfront/include/MFront/ImplicitCodeGeneratorBase.hxx
 * \brief
 * \author Thomas Helfer
 * \date 03/08/2022
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_IMPLICITCODEGENERATORBASE_HXX
#define LIB_MFRONT_IMPLICITCODEGENERATORBASE_HXX

#include <string>
#include <optional>
#include "MFront/BehaviourCodeGeneratorBase.hxx"

namespace mfront {

  // forward declarations
  struct AbstractLinearSystemSolver;
  struct AbstractNonLinearSystemSolver;
  /*!
   * \brief a simple alias for backward compatibility
   * \deprecated use `AbstractNonLinearSystemSolver`
   */
  using NonLinearSystemSolver = AbstractNonLinearSystemSolver;

  struct ImplicitCodeGeneratorBase : BehaviourCodeGeneratorBase {
    /*!
     * \brief constructor
     * \param[in] f: file description
     * \param[in] d: behaviour description
     * \param[in] bim: behaviour interfaces
     * \param[in] ls: linear system solver
     * \param[in] s: non linear system solver
     */
    ImplicitCodeGeneratorBase(const FileDescription&,
                              const BehaviourDescription&,
                              const BehaviourInterfaceMap&,
                              const AbstractLinearSystemSolver&,
                              const AbstractNonLinearSystemSolver&);
    //! \brief destructor
    ~ImplicitCodeGeneratorBase() override;

   protected:
    //! \brief a structure describing a view of a derivative in a tiny matrix.
    struct DerivativeViewDescription {
      //! \brief name of the view to be created
      std::string derivative_name;
      //! \brief name of the matrix frow which the view is created
      std::string matrix_name;
      //! \brief variable which is derivatived
      VariableDescription first_variable;
      //! \brief variable with respect to which the derivation is made
      VariableDescription second_variable;
      //! \brief number of rows of the matrix
      SupportedTypes::TypeSize matrix_number_of_rows;
      //! \brief number of columns of the matrix
      SupportedTypes::TypeSize matrix_number_of_columns;
      //! \brief row at which the view starts
      SupportedTypes::TypeSize derivative_row_position;
      //! \brief column at which the view starts
      SupportedTypes::TypeSize derivative_column_position;
    };  // end of struct DerivativeViewDescription
    //
    /*!
     * \return true if the jacobian of the converged point, used by the
     * consistent tangent operator, is decomposed by the Newton algorithm
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] bool isJacobianDecompositionShared(const Hypothesis) const;
    /*!
     * \return the condition under which the jacobian of the converged point is
     * used once the implicit system is solved, or an empty optional if it is
     * never used
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] std::optional<std::string> getJacobianUseCondition(
        const Hypothesis) const;
    /*!
     * \return true if the jacobian of the converged point is not decomposed
     * when its first columns are the ones of the identity, as for a point
     * which remains elastic. The invert has then the same first columns.
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] bool areUncoupledColumnsDetected(const Hypothesis) const;
    /*!
     * \return true if the resolution may start from the state at the end of the
     * time step given by the calling solver, see
     * `BehaviourDescription::useFinalStateAsInitialEstimate`
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] bool isFinalStateUsedAsInitialEstimate(
        const Hypothesis) const;
    /*!
     * \return true if the algorithm can give up an initial estimate which
     * proves to be bad and start again from null increments
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] bool canInitialEstimateBeRevoked(const Hypothesis) const;
    /*!
     * \return true if the predictor of the behaviour is an estimate which is
     * given up if it proves to be bad, see `CodeBlock::is_revocable_estimate`
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] bool isPredictorRevocable(const Hypothesis) const;
    /*!
     * \brief write the computation of the initial estimate from the state at
     * the end of the time step, if the behaviour does not compute it by itself
     * \param[in] os: output stream
     * \param[in] h: modelling hypothesis
     */
    void writeInitialEstimateFromFinalState(std::ostream&,
                                            const Hypothesis) const;
    [[nodiscard]] std::string getIntegrationVariablesIncrementsInitializers(
        const Hypothesis) const override;
    void writeBehaviourFriends(std::ostream&, const Hypothesis) const override;
    void writeBehaviourLocalVariables(std::ostream&,
                                      const Hypothesis) const override;
    [[nodiscard]] std::string getBehaviourConstructorsInitializers(
        const Hypothesis) const override;
    void writeBehaviourLocalVariablesInitialisation(
        std::ostream&, const Hypothesis) const override;
    void writeBehaviourIntegrator(std::ostream&,
                                  const Hypothesis) const override;
    void writeBehaviourParserSpecificInitializeMethodPart(
        std::ostream&, const Hypothesis) const override;
    void writeBehaviourParserSpecificInheritanceRelationship(
        std::ostream&, const Hypothesis) const override;
    void writeBehaviourParserSpecificIncludes(std::ostream&) const override;
    void writeBehaviourParserSpecificTypedefs(std::ostream&) const override;
    void writeBehaviourParserSpecificMembers(std::ostream&,
                                             const Hypothesis) const override;
    void writeBehaviourIntegrationVariablesIncrements(
        std::ostream&, const Hypothesis) const override;
    void writeBehaviourComputeTangentOperatorBody(
        std::ostream&, const Hypothesis, const std::string&) const override;
    /*!
     * \brief write the declaration and initialisation of the view of a
     * derivative in a matrix
     * \param[in,out] os: output stream
     * \param[in] d: description of the derivative' view
     */
    virtual void writeDerivativeView(std::ostream&,
                                     const DerivativeViewDescription&) const;
    /*!
     * \brief write the `updateVariablesDependantOnCurrentEstimate` method
     * \param[in] os: output stream
     * \param[in] h: modelling hypothesis
     */
    virtual void writeUpdateVariablesDependantOnCurrentEstimate(
        std::ostream&, const Hypothesis) const;
    /*!
     * \brief write the `evaluateImplicitSystem` and `computeResidual` methods
     *
     * All the evaluations of the implicit system, including the ones used to
     * compute a jacobian numerically, are made by the first method, which is
     * the only one treating the normalisation factors. The second method calls
     * it for the current estimate.
     * \param[in] os: output stream
     * \param[in] h: modelling hypothesis
     */
    virtual void writeComputeResidual(std::ostream&, const Hypothesis) const;
    virtual void writeComputeFdF(std::ostream&, const Hypothesis) const;
    virtual void writeComputeNumericalJacobian(std::ostream&,
                                               const Hypothesis) const;
    /*!
     * \brief write the `computePartialJacobianInvert` methods. Those methods
     * may be
     * used to compute the consistent tangent operator.
     * \param[in] os: output stream
     * \param[in] h: modelling hypothesis
     */
    virtual void writeComputePartialJacobianInvert(std::ostream&,
                                                   const Hypothesis) const;
    //! \brief linear solver
    const AbstractLinearSystemSolver& linear_solver;
    //! \brief non linear solver
    const AbstractNonLinearSystemSolver& solver;
  };  // end of ImplicitCodeGeneratorBase

}  // end of namespace mfront

#endif /* LIB_MFRONT_IMPLICITCODEGENERATORBASE_HXX */
