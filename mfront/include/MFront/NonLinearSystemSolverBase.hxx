/*!
 * \file  mfront/include/MFront/NonLinearSystemSolverBase.hxx
 * \brief
 * \author Thomas Helfer
 * \brief 22 août 2014
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_MFRONTNONLINEARSYSTEMSOLVERBASE_HXX
#define LIB_MFRONT_MFRONTNONLINEARSYSTEMSOLVERBASE_HXX

#include <iosfwd>
#include <string>
#include <utility>
#include "TFEL/Material/ModellingHypothesis.hxx"
#include "MFront/SupportedTypes.hxx"
#include "MFront/AbstractNonLinearSystemSolver.hxx"

namespace mfront {

  // forward declaration
  struct BehaviourData;

  // forward declaraction
  struct BehaviourDescription;

  // forward declaraction
  struct VariableDescription;

  /*!
   * base class for non linear system solver providing some helpfull
   * common methods
   */
  struct NonLinearSystemSolverBase : public AbstractNonLinearSystemSolver {
    /*!
     * \brief brief build a suitable specialisation of the class implementing
     * the algorithm.
     * \param[in] bd: behaviour description
     * \param[in] h: hypothesis
     * \param[in] n: class name
     */
    [[nodiscard]] static std::string buildExternalAlgorithmClassName(
        const BehaviourDescription&, const Hypothesis, const std::string&);
    /*!
     * \return the part of the jacobian where the partial derivative
     * of the first variable with respect to the second variable is
     * stored
     * \param[in] v1  : first  variable description
     * \param[in] v2  : second variable description
     */
    [[nodiscard]] static std::string getJacobianPart(
        const VariableDescription&,
        const VariableDescription&,
        const SupportedTypes::TypeSize&,
        const SupportedTypes::TypeSize&,
        const std::string& = "this->jacobian",
        const std::string& = "");
    /*!
     * \brief write the code restoring the variables associated with the current
     * estimate after the evaluation of the residual for perturbed estimates.
     * \param[in] out : output file
     * \param[in] mb  : mechanical behaviour description
     * \param[in] h   : modelling hypothesis
     */
    static void writeRestoreVariablesOfTheCurrentEstimate(
        std::ostream&, const BehaviourDescription&, const Hypothesis);
    /*!
     * \brief write the code computing some blocks of the jacobian numerically
     * \param[in] out : output file
     * \param[in] mb  : mechanical behaviour description
     * \param[in] h   : modelling hypothesis
     */
    static void writeEvaluateNumericallyComputedBlocks(
        std::ostream&, const BehaviourDescription&, const Hypothesis);
    /*!
     * \return write the code comparing the jacobian to a numerical one
     * \param[in] out : output file
     * \param[in] mb  : mechanical behaviour description
     * \param[in] h   : modelling hypothesis
     * \param[in] nj  : name of the variable holding the numerical jacobian
     */
    static void writeComparisonToNumericalJacobian(std::ostream&,
                                                   const BehaviourDescription&,
                                                   const Hypothesis,
                                                   const std::string&);
    /*!
     * \return the names of the integration variables associated with the
     * implicit equation and the increment defining the given jacobian block.
     * An exception is thrown if the block is invalid.
     * \param[in] d: behaviour data
     * \param[in] b: name of the block (`dfX_ddY`, or `∂fX∕∂ΔY`)
     */
    [[nodiscard]] static std::pair<std::string, std::string>
    getJacobianBlockVariables(const BehaviourData&, const std::string&);
    /*!
     * \return write the code limiting the value of the increment of
     * an integration variable based on information given by the user
     * \param[in] out : output file
     * \param[in] mb  : mechanical behaviour description
     * \param[in] h   : modelling hypothesis
     * \param[in] v   : name of the variable holding the integration variable
     * increment
     */
    static void writeLimitsOnIncrementValues(std::ostream&,
                                             const BehaviourDescription&,
                                             const Hypothesis,
                                             const std::string&);
    /*!
     * \return write the code limiting the value of the increment of
     * a state variable based on physical bounds
     * \param[in] out : output file
     * \param[in] mb  : mechanical behaviour description
     * \param[in] h   : modelling hypothesis
     * \param[in] bc  : if true, the current correction (`delta_zeros`) is
     * limited so that the next estimate satisfies the bounds. If false, the
     * current estimate (`zeros`) is modified.
     */
    static void writeLimitsOnIncrementValuesBasedOnStateVariablesPhysicalBounds(
        std::ostream&,
        const BehaviourDescription&,
        const Hypothesis,
        const bool);
    /*!
     * \brief write the code which removes the rounding errors by which the
     * final values of the state variables may exceed their physical bounds.
     * \param[in] out : output file
     * \param[in] mb  : mechanical behaviour description
     * \param[in] h   : modelling hypothesis
     */
    static void writeStateVariablesPhysicalBoundsCorrection(
        std::ostream&, const BehaviourDescription&, const Hypothesis);
    /*!
     * \return write the code limiting the value of the increment of
     * a state variable based on physical bounds
     * \param[in] out : output file
     * \param[in] mb  : mechanical behaviour description
     * \param[in] h   : modelling hypothesis
     */
    static void
    writeLimitsOnIncrementValuesBasedOnIntegrationVariablesIncrementsPhysicalBounds(
        std::ostream&, const BehaviourDescription&, const Hypothesis);
    [[nodiscard]] std::vector<std::string> getReservedNames() const override;
    [[nodiscard]] std::vector<std::string> getMemberNames() const override;
    void initializeNumericalParameters(std::ostream&,
                                       const BehaviourDescription&,
                                       const Hypothesis) const override;

   protected:
    //! \brief destructor
    ~NonLinearSystemSolverBase() override;
  };  // end of struct NonLinearSystemSolverBase

}  // end of namespace mfront

#endif /* LIB_MFRONT_MFRONTNONLINEARSYSTEMSOLVERBASE_HXX */
