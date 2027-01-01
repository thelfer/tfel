/*!
 * \file   MFront/TDLSLinearSystemSolver.hxx
 * \brief
 * \author Thomas Helfer
 * \date 05/07/2026
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_TDLSLINEARSYSTEMSOLVER_HXX
#define LIB_MFRONT_TDLSLINEARSYSTEMSOLVER_HXX

#include <variant>
#include <optional>
#include "TFEL/Utilities/Data.hxx"
#include "MFront/LinearSystemSolverBase.hxx"

namespace mfront {

  struct TDLSLinearSystemSolver : LinearSystemSolverBase {
    /*!
     * \brief constructor
     * \param[in] opts: options passed to the linear solver
     */
    TDLSLinearSystemSolver(const tfel::utilities::DataMap &);
    //
    std::vector<std::string> getSpecificHeaders() const override;
    std::vector<std::string> getReservedNames() const override;
    void writeSpecificMembers(std::ostream &,
                              const BehaviourDescription &,
                              const Hypothesis) const override;
    void writeLinearSystemResolution(
        std::ostream &,
        const BehaviourDescription &,
        const AbstractNonLinearSystemSolver &,
        const Hypothesis,
        const LinearSystemVariables &) const override;
    [[nodiscard]] bool allowsSharedDecomposition() const override;
    void writeSharedLinearSystemResolution(std::ostream&,
                                           const std::string&,
                                           const std::string&,
                                           const std::string&,
                                           const std::string&) const override;
    MatrixDecompositionResult getMatrixDecompositionResults(
        const BehaviourDescription &,
        const AbstractNonLinearSystemSolver &,
        const Hypothesis,
        const std::string &) const override;
    MatrixDecompositionResult writeMatrixDecomposition(
        std::ostream &,
        const BehaviourDescription &,
        const AbstractNonLinearSystemSolver &,
        const Hypothesis,
        const MatrixDecompositionVariables &) const override;
    void writeLinearSystemSubstitution(
        std::ostream &,
        const MatrixDecompositionResult &,
        const LinearSystemSubstitutionVariables &) const override;
    void writeIdentityColumnsSubstitution(
        std::ostream &,
        const MatrixDecompositionResult &,
        const LinearSystemSubstitutionVariables &) const override;
    //! \brief destructor
    ~TDLSLinearSystemSolver() override;

   protected:
    //
    enum struct SchedulePolicy { LEFT_LOOKING, RIGHT_LOOKING };
    enum struct RowInterchangePolicy { LOGICAL, PHYSICAL };
    enum struct PivotSearchPolicy {
      IN_TILE,
      IN_COLUMN_DEFERRED,
      IN_COLUMN_IMMEDIATE
    };
    enum struct OutOfTileSearchStrategy { FIRST_ACCEPTABLE, FULL_SCAN };
    //! \brief values of the code generation options of the `TDLS` library
    enum struct CodegenPolicy { FORCED, COMPILER_CHOICE, FORBIDDEN };
    enum struct RuntimeIndicesPolicy { INDEXED, TESTED };
    //
    std::optional<std::variant<int, std::string>> tile_size;
    std::optional<CodegenPolicy> unroll_inner;
    std::optional<CodegenPolicy> inline_functions;
    std::optional<RuntimeIndicesPolicy> runtime_indices;
    std::optional<SchedulePolicy> schedule;
    std::optional<RowInterchangePolicy> row_interchange;
    std::optional<PivotSearchPolicy> pivot_search;
    std::optional<OutOfTileSearchStrategy> out_of_tile_search_strategy;
    std::optional<double> out_of_tile_search_threshold;
    std::optional<double> relative_pivot_threshold;
    std::optional<double> singular_pivot_threshold;
    std::optional<int> pass_width;
    bool out_of_tile_search_diagnostics = false;
  };  // end of struct TDLSLinearSystemSolver

}  // end of namespace mfront

#endif /* LIB_MFRONT_TDLSLINEARSYSTEMSOLVER_HXX */
