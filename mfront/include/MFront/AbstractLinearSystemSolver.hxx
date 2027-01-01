/*!
 * \file   MFront/AbstractLinearSystemSolver.hxx
 * \brief
 * \author Thomas Helfer
 * \date 05/07/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_ABSTRACTLINEARSYSTEMSOLVER_HXX
#define LIB_MFRONT_ABSTRACTLINEARSYSTEMSOLVER_HXX

#include <set>
#include <iosfwd>
#include <optional>
#include <string_view>
#include "TFEL/Material/ModellingHypothesis.hxx"
#include "MFront/MFrontConfig.hxx"

namespace mfront {

  // forward declaration
  struct AbstractNonLinearSystemSolver;
  struct BehaviourDescription;

  /*!
   * \brief Base class for linear system solver used by implicit
   * domain specific languages.
   */
  struct MFRONT_VISIBILITY_EXPORT AbstractLinearSystemSolver {
    //
    struct MatrixDecompositionVariables {
      std::optional<std::string> returned_value;
      std::string matrix;
      //! \brief if defined, condition required to decompose the matrix
      std::optional<std::string> condition = {};
    };
    //! \brief structure containing the results of the matrix decomposition
    struct [[nodiscard]] MatrixDecompositionResult {
      struct VariableDescription {
        //
        std::string type;
        std::string name;
        auto operator<=>(const VariableDescription &) const = default;
      };
      //! \brief name of the decomposed matrix
      std::string matrix;
      //! \brief size (number of rows or columns) of the decomposed matrix
      std::string matrix_size;
      /*!
       * \brief list of variables that are generated during the decomposition
       * and that will be used later by the substitution operations
       */
      std::set<VariableDescription> variables;
    };
    //
    struct LinearSystemVariables {
      /*!
       * \brief name of the variable containing a boolean stating the success
       * or the failure of the resolution
       */
      std::optional<std::string> returned_value;
      //! \brief name of the matrix
      std::string matrix;
      //! \brief name of the variable holding the right hand side
      std::string rhs;
    };
    //
    struct LinearSystemSubstitutionVariables {
      /*!
       * \brief name of the variable containing a boolean stating the success
       * or the failure of the resolution
       */
      std::optional<std::string> returned_value;
      //! \brief name of the variable holding the right hand side
      std::string rhs;
      //! \brief number of columns of the rhs
      std::string rhs_column_size;
    };
    //! a simple alias
    using Hypothesis = tfel::material::ModellingHypothesis::Hypothesis;
    //! \return the header to be included
    virtual std::vector<std::string> getSpecificHeaders() const = 0;
    //! \return the reserved names
    virtual std::vector<std::string> getReservedNames() const = 0;
    /*!
     * \brief write the resolution of a linear system
     * \param[in] os: output stream
     * \param[in] bd: behaviour description
     * \param[in] solver: nonlinear solver
     * \param[in] h: modelling hypothesis
     * \param[in] s: description of the linear system
     */
    virtual void writeLinearSystemResolution(
        std::ostream &,
        const BehaviourDescription &,
        const AbstractNonLinearSystemSolver &,
        const Hypothesis,
        const LinearSystemVariables &) const = 0;
    /*!
     * \return true if the `writeSharedLinearSystemResolution` method is
     * implemented. By default, this method returns false.
     */
    [[nodiscard]] virtual bool allowsSharedDecomposition() const;
    /*!
     * \brief write the body of the method solving the linear system of the
     * Newton algorithm when the jacobian of the converged point is decomposed
     * by the same method (see `isJacobianDecompositionRequired`). By default,
     * this method throws an exception.
     *
     * If the member `is_converged` is true, the matrix is decomposed and the
     * permutation of its rows is kept, the right hand side being meaningless.
     *
     * \param[in] os: output stream
     * \param[in] n: size of the system
     * \param[in] m: name of the matrix
     * \param[in] rhs: name of the right hand side
     * \param[in] p: name of the member holding the permutation
     */
    virtual void writeSharedLinearSystemResolution(std::ostream&,
                                                   const std::string&,
                                                   const std::string&,
                                                   const std::string&,
                                                   const std::string&) const;
    /*!
     * \brief return the description of the results of the matrix
     * decomposition (see `writeMatrixDecomposition`)
     * \param[in] bd: behaviour description
     * \param[in] solver: nonlinear solver
     * \param[in] h: modelling hypothesis
     * \param[in] n: name of the decomposed matrix
     */
    virtual MatrixDecompositionResult getMatrixDecompositionResults(
        const BehaviourDescription &,
        const AbstractNonLinearSystemSolver &,
        const Hypothesis,
        const std::string &) const = 0;
    /*!
     * \brief write the decomposition of a matrix prior to a resolution
     * of one or several linear systems (see
     * `writeLinearSystemSubstitution`)
     * \param[in] os: output stream
     * \param[in] bd: behaviour description
     * \param[in] solver: nonlinear solver
     * \param[in] h: modelling hypothesis
     * \param[in] s: variables of the matrix decomposition
     */
    virtual MatrixDecompositionResult writeMatrixDecomposition(
        std::ostream &,
        const BehaviourDescription &,
        const AbstractNonLinearSystemSolver &,
        const Hypothesis,
        const MatrixDecompositionVariables &) const = 0;
    /*!
     * \brief write the resolution of a linear system after the matrix
     * decomposition
     *
     * \param[in] os: output stream
     * \param[in] r: result of the matrix decomposition
     * \param[in] s: description of the substitution variables
     */
    virtual void writeLinearSystemSubstitution(
        std::ostream &,
        const MatrixDecompositionResult &,
        const LinearSystemSubstitutionVariables &) const = 0;
    /*!
     * \return true if the linear systems whose right-hand sides are the first
     * columns of the identity matrix must be solved by a single substitution
     * (see `writeIdentityColumnsSubstitution`), false if each of them must be
     * solved by its own substitution (see `writeLinearSystemSubstitution`)
     */
    [[nodiscard]] virtual bool usesSimultaneousSubstitutions() const = 0;
    /*!
     * \brief write the resolution, after the matrix decomposition, of the
     * linear systems whose right-hand sides are the first columns of the
     * identity matrix. The solutions are the first columns of the inverse of
     * the matrix.
     *
     * \param[in] os: output stream
     * \param[in] r: result of the matrix decomposition
     * \param[in] s: description of the substitution variables. The right hand
     * side is a matrix which has as many columns as linear systems. Its
     * values, meaningless on input, are the solutions on output.
     */
    virtual void writeIdentityColumnsSubstitution(
        std::ostream &,
        const MatrixDecompositionResult &,
        const LinearSystemSubstitutionVariables &) const = 0;
    /*!
     * \brief write the solver specific members
     * \param[in] out : output file
     * \param[in] md  : mechanical description
     * \param[in] h   : modelling hypothesis
     */
    virtual void writeSpecificMembers(std::ostream &,
                                      const BehaviourDescription &,
                                      const Hypothesis) const = 0;
    //! \brief destructor
    virtual ~AbstractLinearSystemSolver();
  };  // end of struct AbstractLinearSystemSolver

}  // end of namespace mfront

#endif /* LIB_MFRONT_ABSTRACTLINEARSYSTEMSOLVER_HXX */
