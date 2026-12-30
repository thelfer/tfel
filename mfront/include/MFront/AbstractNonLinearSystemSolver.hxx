/*!
 * \file  mfront/include/MFront/AbstractNonLinearSystemSolver.hxx
 * \brief
 * \author Thomas Helfer
 * \brief 22 août 2014
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_ABSTRACTNONLINEARSYSTEMSOLVER_HXX
#define LIB_MFRONT_ABSTRACTNONLINEARSYSTEMSOLVER_HXX

#include <iosfwd>
#include <vector>
#include <string>
#include "TFEL/Utilities/CxxTokenizer.hxx"
#include "TFEL/Material/ModellingHypothesis.hxx"
#include "MFront/MFrontConfig.hxx"

namespace mfront {

  // forward declaration
  struct BehaviourDescription;

  /*!
   * \brief Base class for non linear system solver used in by implicit
   * parser.
   */
  struct MFRONT_VISIBILITY_EXPORT AbstractNonLinearSystemSolver {
    //! a simple alias
    using Hypothesis = tfel::material::ModellingHypothesis::Hypothesis;
    //! a simple alias
    using CxxTokenizer = tfel::utilities::CxxTokenizer;
    //! a simple alias
    using tokens_iterator = CxxTokenizer::TokensContainer::const_iterator;
    /*!
     * \return the name of the class implementing the external algorithm
     * \param[in] bd: behaviour description
     * \param[in] h: modelling hypothesis
     */
    [[nodiscard]] virtual std::string getExternalAlgorithmClassName(
        const BehaviourDescription&, const Hypothesis) const = 0;
    /*!
     * \brief initialize numerical parameters for the behaviour parameters
     * \param[in] os: output stream
     * \param[in] bd: behaviour description
     * \param[in] h: modelling hypothesis
     */
    virtual void initializeNumericalParameters(std::ostream&,
                                               const BehaviourDescription&,
                                               const Hypothesis) const = 0;
    //! \return the header to be included
    [[nodiscard]] virtual std::vector<std::string> getSpecificHeaders()
        const = 0;
    //! \return the reserved names
    [[nodiscard]] virtual std::vector<std::string> getReservedNames() const = 0;
    /*!
     * \return list of member names that are defined by the non
     * linear system solver.
     */
    [[nodiscard]] virtual std::vector<std::string> getMemberNames() const = 0;
    /*!
     * \return true if the solver uses the jacobian of the system
     * (Newton-Raphson solvers) or an approximation of it (Broyden
     * method).d'
     */
    [[nodiscard]] virtual bool usesJacobian() const = 0;
    /*!
     * \return true if the solver uses the invert jacobian of the system
     * or an approximation of it (second Broyden method).
     */
    [[nodiscard]] virtual bool usesJacobianInvert() const = 0;
    /*!
     * \return true if the solver requires a numerical jacobian
     */
    [[nodiscard]] virtual bool requiresNumericalJacobian() const = 0;
    /*!
     * \return true if the solver allows the user to initialize the
     * jacobian.
     * \note If the solver does not provide such initialisation, the
     * jacobian could for example be initialised to identity in the
     * behaviour constructor.
     */
    [[nodiscard]] virtual bool allowsJacobianInitialisation() const = 0;
    /*!
     * \return true if the solver allows the user to initialize the
     * invert of the jacobian.
     * \note If the solver does not provide such initialisation, the
     * invert of the jacobian could for example be initialised to
     * identity in the behaviour constructor.
     */
    [[nodiscard]] virtual bool allowsJacobianInvertInitialisation() const = 0;
    /*!
     * \return true if the solver requires the jacobian to be
     * initialized to the identity matrix at the beginning of the
     * computeFdF method.
     */
    [[nodiscard]] virtual bool
    requiresJacobianToBeReinitialisedToIdentityAtEachIterations() const = 0;
    /*!
     * \return true if the objects internal to the solver which are computed
     * before being used can be left uninitialized, i.e. if the class
     * implementing the external algorithm can be built from the
     * `tfel::math::uninitialized` tag.
     */
    [[nodiscard]] virtual bool allowsUninitializedInternalObjects() const = 0;
    /*!
     * \brief write the algorithm specific members
     * \param[in,out] md  : mechanical description
     * \param[in] key     : keyword
     * \param[in] p       : current position in file (after keyword)
     * \param[in] pe      : end of file
     */
    [[nodiscard]] virtual std::pair<bool, tokens_iterator>
    treatSpecificKeywords(BehaviourDescription&,
                          const std::string&,
                          const tokens_iterator,
                          const tokens_iterator) = 0;
    /*!
     * \brief method called when all the user defined variables have been set.
     * \param[in,out] md  : mechanical description
     */
    virtual void completeVariableDeclaration(BehaviourDescription&) const = 0;
    /*!
     * \brief write algorithm specific initialisations
     * This method may be used to initialise the jacobian to identity
     * at the beginning of the computations (if the user did no
     * provide an initialisation of the jacobian).
     * \param[in] out : output file
     * \param[in] md  : mechanical description
     * \param[in] h   : modelling hypotheis
     */
    virtual void writeSpecificInitializeMethodPart(std::ostream&,
                                                   const BehaviourDescription&,
                                                   const Hypothesis) const = 0;
    /*!
     * \brief write the algorithm specific members
     * \param[in] out : output file
     * \param[in] md  : mechanical description
     * \param[in] h   : modelling hypotheis
     */
    virtual void writeSpecificMembers(std::ostream&,
                                      const BehaviourDescription&,
                                      const Hypothesis) const = 0;
    //! \brief destructor
    virtual ~AbstractNonLinearSystemSolver();

  };  // end of struct AbstractNonLinearSystemSolver

  /*!
   * \brief a simple alias for backward compatibility
   * \deprecated use `AbstractNonLinearSystemSolver`
   */
  using NonLinearSystemSolver = AbstractNonLinearSystemSolver;

}  // end of namespace mfront

#endif /* LIB_MFRONT_ABSTRACTNONLINEARSYSTEMSOLVER_HXX */
