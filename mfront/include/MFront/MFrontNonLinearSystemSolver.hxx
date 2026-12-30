/*! 
 * \file  mfront/include/MFront/MFrontNonLinearSystemSolver.hxx
 * \brief
 * \author Helfer Thomas
 * \brief 22 août 2014
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights 
 * reserved. 
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef _LIB_MFRONT_MFRONTNONLINEARSYSTEMSOLVER_H_
#define _LIB_MFRONT_MFRONTNONLINEARSYSTEMSOLVER_H_ 

#include<iosfwd>
#include<vector>
#include<string>

#include"TFEL/Utilities/CxxTokenizer.hxx"
#include"TFEL/Material/ModellingHypothesis.hxx"

namespace mfront
{

  // forward declaration
  struct MechanicalBehaviourDescription;

  /*!
   * base class for non linear system solver used in by implicit
   * parser
   */
  struct MFrontNonLinearSystemSolver
  {
    /*!
     * \return the reserved names
     */
    virtual std::vector<std::string>
    getReservedNames(void) const = 0;
    /*!
     * \return true if the solver uses the jacobian of the system
     * (Newton-Raphson solvers) or an approximation of it (Broyden
     * method).
     */
    virtual bool
    usesJacobian(void) const = 0;
    /*!
     * \return true if the solver uses the invert jacobian of the system
     * or an approximation of it (second Broyden method).
     */
    virtual bool
    usesJacobianInvert(void) const = 0;
    /*!
     * \return true if the solver requires a numerical jacobian
     */
    virtual bool
    requiresNumericalJacobian(void) const = 0;
    /*!
     * \return true if the solver allows the user to initialize the
     * jacobian.
     * \note If the solver does not provide such initialisation, the
     * jacobian could for example be initialised to identity in the
     * behaviour constructor.
     */
    virtual bool
    allowsJacobianInitialisation(void) const = 0;
    /*!
     * \return true if the solver allows the user to initialize the
     * invert of the jacobian.
     * \note If the solver does not provide such initialisation, the
     * invert of the jacobian could for example be initialised to
     * identity in the behaviour constructor.
     */
    virtual bool
    allowsJacobianInvertInitialisation(void) const = 0;
    /*!
     * \return true if the solver requires the jacobian to be
     * initialized to the identity matrix at the beginning of the
     * computeFdF method.
     */
    virtual bool
    requiresJacobianToBeReinitialisedToIdentityAtEachIterations(void) const = 0;
    /*!
     * \brief write the algorithm specific members
     * \param[in,out] md  : mechanical description
     * \param[in] key     : keyword
     * \param[in] p       : current position in file (after keyword)
     * \param[in] pe      : end of file
     */
    virtual std::pair<bool,tfel::utilities::CxxTokenizer::TokensContainer::const_iterator>
    treatSpecificKeywords(MechanicalBehaviourDescription&,
			  const std::string&,
			  const tfel::utilities::CxxTokenizer::TokensContainer::const_iterator,
			  const tfel::utilities::CxxTokenizer::TokensContainer::const_iterator) const = 0;
    /*!
     * \brief method called at the end of the input file processing.
     * Solver can use it to declared additional parameters
     * \param[in,out] md  : mechanical description
     */
    virtual void
    endsInputFileProcessing(MechanicalBehaviourDescription&) const = 0;
    /*!
     * \brief write algorithm specific initialisations
     * This method may be used to initialise the jacobian to identity
     * at the beginning of the computations (if the user did no
     * provide an initialisation of the jacobian).
     * \param[in] out : output file
     * \param[in] md  : mechanical description
     * \param[in] h   : modelling hypotheis
     */
    virtual void
    writeSpecificInitializeMethodPart(std::ostream&,
				      const MechanicalBehaviourDescription&,
				      const tfel::material::ModellingHypothesis::Hypothesis) const = 0;
    /*!
     * \brief write the algorithm specific members
     * \param[in] out : output file
     * \param[in] md  : mechanical description
     * \param[in] h   : modelling hypotheis
     */
    virtual void
    writeSpecificMembers(std::ostream&,
			 const MechanicalBehaviourDescription&,
			 const tfel::material::ModellingHypothesis::Hypothesis) const = 0;
    /*!
     * \brief write the resolution algorithm
     * \param[in] out : output file
     * \param[in] md  : mechanical description
     * \param[in] h   : modelling hypotheis
     */
    virtual void
    writeResolutionAlgorithm(std::ostream&,
			     const MechanicalBehaviourDescription&,
			     const tfel::material::ModellingHypothesis::Hypothesis) const = 0;
    /*!
     * destructor
     */
    virtual ~MFrontNonLinearSystemSolver();

  }; // end of struct MFrontNonLinearSystemSolver

} // end of namespace mfront

#endif /* _LIB_MFRONT_MFRONTNONLINEARSYSTEMSOLVER_H */

