/*!
 * \file   mfront/src/TDLSLinearSystemSolver.cxx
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

#include <ostream>
#include "TFEL/Math/IntegerEvaluator.hxx"
#include "MFront/BehaviourData.hxx"
#include "MFront/SupportedTypes.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/AbstractNonLinearSystemSolver.hxx"
#include "MFront/TDLSLinearSystemSolver.hxx"

namespace mfront {

  TDLSLinearSystemSolver::TDLSLinearSystemSolver(
      const tfel::utilities::DataMap& opts) {
    auto validator =
        tfel::utilities::DataMapValidator{}  //
            .addDataTypeValidator<int, std::string>("tile_size")
            .addDataTypeValidator<std::string>("schedule")
            .addDataTypeValidator<std::string>("row_interchange")
            .addDataTypeValidator<std::string>("pivot_search")
            .addDataTypeValidator<std::string>("out_of_tile_search_strategy")
            .addDataTypeValidator<std::string>("unroll_inner_loop")
            .addDataTypeValidator<std::string>("inline_functions")
            .addDataTypeValidator<std::string>("runtime_indices")
            .addDataTypeValidator<int, double>("out_of_tile_search_threshold")
            .addDataTypeValidator<int, double>("relative_pivot_threshold")
            .addDataTypeValidator<int, double>("singular_pivot_threshold")
            .addDataTypeValidator<int>("pass_width")
            .addDataTypeValidator<bool>("out_of_tile_search_diagnostics")
            .addDataTypeValidator<bool>("simultaneous_substitutions");
    validator.validate(opts);
    this->simultaneous_substitutions =
        get_if<bool>(opts, "simultaneous_substitutions", true);
    if (opts.contains("tile_size")) {
      if (is<int>(opts, "tile_size")) {
        const auto ts = get<int>(opts, "tile_size");
        if (ts < 1) {
          tfel::raise(
              "TDLSLinearSystemSolver: invalid tile size (must be greater or "
              "equal than one)");
        }
        this->tile_size = ts;
      } else {
        this->tile_size = get<std::string>(opts, "tile_size");
      }
    }
    const auto get_codegen_policy =
        [&opts](const std::string& n) -> std::optional<CodegenPolicy> {
      if (!opts.contains(n)) {
        return {};
      }
      const auto& p = get<std::string>(opts, n);
      if ((p == "forced") ||  //
          (p == "Forced")) {
        return CodegenPolicy::FORCED;
      } else if ((p == "compiler_choice") ||  //
                 (p == "compiler-choice") ||  //
                 (p == "CompilerChoice")) {
        return CodegenPolicy::COMPILER_CHOICE;
      } else if ((p == "forbidden") ||  //
                 (p == "Forbidden")) {
        return CodegenPolicy::FORBIDDEN;
      } else {
        tfel::raise(
            "TDLSLinearSystemSolver: "  //
            "invalid value for the '" +
            n +
            "' option (expected "
            "'forced', 'compiler_choice' or 'forbidden', got '" +
            p + "')");
      }
    };
    this->unroll_inner = get_codegen_policy("unroll_inner_loop");
    this->inline_functions = get_codegen_policy("inline_functions");
    if (opts.contains("runtime_indices")) {
      const auto& p = get<std::string>(opts, "runtime_indices");
      if ((p == "indexed") ||  //
          (p == "Indexed")) {
        this->runtime_indices = RuntimeIndicesPolicy::INDEXED;
      } else if ((p == "tested") ||  //
                 (p == "Tested")) {
        this->runtime_indices = RuntimeIndicesPolicy::TESTED;
      } else {
        tfel::raise(
            "TDLSLinearSystemSolver: "  //
            "invalid value for the 'runtime_indices' option (expected "
            "'indexed' or 'tested', got '" +
            p + "')");
      }
    }
    if (opts.contains("out_of_tile_search_diagnostics")) {
      this->out_of_tile_search_diagnostics =
          get<bool>(opts, "out_of_tile_search_diagnostics");
    }
    if (opts.contains("schedule")) {
      const auto& s = get<std::string>(opts, "schedule");
      if ((s == "left") ||          //
          (s == "left-looking") ||  //
          (s == "left_looking") ||  //
          (s == "LeftLooking")) {
        this->schedule = SchedulePolicy::LEFT_LOOKING;
      } else if ((s == "right") ||          //
                 (s == "right-looking") ||  //
                 (s == "right_looking") ||  //
                 (s == "RightLooking")) {
        this->schedule = SchedulePolicy::RIGHT_LOOKING;
      } else {
        tfel::raise(
            "TDLSLinearSystemSolver: "  //
            "invalid schedule policy (expected 'left_looking' "
            "or 'right_looking', got '" +
            s + "')");
      }
    }
    if (opts.contains("row_interchange")) {
      const auto& r = get<std::string>(opts, "row_interchange");
      if ((r == "logical") ||  //
          (r == "Logical")) {
        this->row_interchange = RowInterchangePolicy::LOGICAL;
      } else if ((r == "physical") ||  //
                 (r == "Physical")) {
        this->row_interchange = RowInterchangePolicy::PHYSICAL;
      } else {
        tfel::raise(
            "TDLSLinearSystemSolver: "  //
            "invalid value for the 'row_interchange' option (expected "
            "'logical' or 'physical', got '" +
            r + "')");
      }
    }
    if (opts.contains("pivot_search")) {
      const auto& p = get<std::string>(opts, "pivot_search");
      if ((p == "in_tile") ||  //
          (p == "in-tile") ||  //
          (p == "InTile")) {
        this->pivot_search = PivotSearchPolicy::IN_TILE;
      } else if ((p == "in_column_deferred") ||  //
                 (p == "in-column-deferred") ||  //
                 (p == "InColumnDeferred")) {
        this->pivot_search = PivotSearchPolicy::IN_COLUMN_DEFERRED;
      } else if ((p == "in_column_immediate") ||  //
                 (p == "in-column-immediate") ||  //
                 (p == "InColumnImmediate")) {
        this->pivot_search = PivotSearchPolicy::IN_COLUMN_IMMEDIATE;
      } else {
        tfel::raise(
            "TDLSLinearSystemSolver: "  //
            "invalid value for the 'pivot_search' option (expected "
            "'in_tile', 'in_column_deferred' or 'in_column_immediate', got '" +
            p + "')");
      }
    }
    if (opts.contains("out_of_tile_search_strategy")) {
      const auto& s = get<std::string>(opts, "out_of_tile_search_strategy");
      if ((s == "first_acceptable") ||  //
          (s == "first-acceptable") ||  //
          (s == "FirstAcceptable")) {
        this->out_of_tile_search_strategy =
            OutOfTileSearchStrategy::FIRST_ACCEPTABLE;
      } else if ((s == "full_scan") ||  //
                 (s == "full-scan") ||  //
                 (s == "FullScan")) {
        this->out_of_tile_search_strategy = OutOfTileSearchStrategy::FULL_SCAN;
      } else {
        tfel::raise(
            "TDLSLinearSystemSolver: "  //
            "invalid out of tile search strategy (expected 'first_acceptable' "
            "or 'full_scan', got '" +
            s + "')");
      }
    }
    if (opts.contains("out_of_tile_search_threshold")) {
      const auto v = is<int>(opts, "out_of_tile_search_threshold")
                         ? static_cast<double>(
                               get<int>(opts, "out_of_tile_search_threshold"))
                         : get<double>(opts, "out_of_tile_search_threshold");
      if ((v < 0) || (std::fpclassify(v) == FP_ZERO)) {
        tfel::raise(
            "TDLSLinearSystemSolver: invalid value for the "
            "'out_of_tile_search_threshold' option, expecting a strictly "
            "positive value");
      }
      this->out_of_tile_search_threshold = v;
    }
    if (opts.contains("relative_pivot_threshold")) {
      const auto v =
          is<int>(opts, "relative_pivot_threshold")
              ? static_cast<double>(get<int>(opts, "relative_pivot_threshold"))
              : get<double>(opts, "relative_pivot_threshold");
      if (!((v > 0) && (v <= 1))) {
        tfel::raise(
            "TDLSLinearSystemSolver: invalid value for the "
            "'relative_pivot_threshold' option, expecting a value in ]0, 1]");
      }
      this->relative_pivot_threshold = v;
    }
    if (opts.contains("singular_pivot_threshold")) {
      const auto v =
          is<int>(opts, "singular_pivot_threshold")
              ? static_cast<double>(get<int>(opts, "singular_pivot_threshold"))
              : get<double>(opts, "singular_pivot_threshold");
      if ((v < 0) || (std::fpclassify(v) == FP_ZERO)) {
        tfel::raise(
            "TDLSLinearSystemSolver: invalid value for the "
            "'singular_pivot_threshold' option, expecting a strictly "
            "positive value");
      }
      this->singular_pivot_threshold = v;
    }
    if (opts.contains("pass_width")) {
      const auto w = get<int>(opts, "pass_width");
      if (w < 0) {
        tfel::raise(
            "TDLSLinearSystemSolver: invalid value for the 'pass_width' "
            "option, expecting a positive value or zero");
      }
      this->pass_width = w;
    }
    if (this->singular_pivot_threshold.has_value()) {
      if (!this->out_of_tile_search_threshold.has_value()) {
        tfel::raise(
            "TDLSLinearSystemSolver: the 'singular_pivot_threshold' option "
            "requires the 'out_of_tile_search_threshold' option: the TDLS "
            "library requires the former not to exceed the latter, whose "
            "default value depends on the numeric type");
      }
      if (*(this->singular_pivot_threshold) >
          *(this->out_of_tile_search_threshold)) {
        tfel::raise(
            "TDLSLinearSystemSolver: the 'singular_pivot_threshold' option "
            "must not exceed the 'out_of_tile_search_threshold' option");
      }
    }
  }

  std::vector<std::string> TDLSLinearSystemSolver::getSpecificHeaders() const {
    auto headers = LinearSystemSolverBase::getSpecificHeaders();
    headers.push_back("tdls/tdls.hpp");
    return headers;
  }

  std::vector<std::string> TDLSLinearSystemSolver::getReservedNames() const {
    auto names = LinearSystemSolverBase::getReservedNames();
    names.push_back("MFrontTDLSLinearSystemConfiguration");
    names.push_back("mfront_tdls_oot_count");
    return names;
  }  // end of getReservedNames

  void TDLSLinearSystemSolver::writeSpecificMembers(
      std::ostream& os,
      const BehaviourDescription& bd,
      const Hypothesis h) const {
    LinearSystemSolverBase::writeSpecificMembers(os, bd, h);
    // initializers follow the member order of tdls::TiledLUppConfig
    os << "static constexpr auto MFrontTDLSLinearSystemConfiguration =\n"
       << "tdls::TiledLUppConfig<NumericType>{";
    if (this->tile_size.has_value()) {
      os << "\n.tile_size = ";
      if (std::holds_alternative<int>(*(tile_size))) {
        os << std::get<int>(*(tile_size)) << ",";
      } else {
        const auto f = std::get<std::string>(*(tile_size));
        for (const auto& hs : bd.getModellingHypotheses()) {
          tfel::math::IntegerEvaluator ev(f);
          const auto& vars = ev.getVariablesNames();
          for (const auto& v : vars) {
            if (SupportedTypes::isSupportedConstexprIntegerVariables(v)) {
              if (v == "N") {
                ev.setVariableValue(v, getSpaceDimension(hs));
              } else if (v == "TVectorSize") {
                const auto s = getSpaceDimension(hs);
                ev.setVariableValue(v, s);
              } else if (v == "StensorSize") {
                const auto s = getStensorSize(hs);
                ev.setVariableValue(v, s);
              } else if (v == "TensorSize") {
                const auto s = getTensorSize(hs);
                ev.setVariableValue(v, s);
              } else {
                tfel::raise(
                    "TDLSLinearSystemSolver::writeSpecificMembers: internal "
                    "error (unsupported variable '" +
                    v + "')");
              }
            } else {
              ev.setVariableValue(v, bd.getIntegerConstant(hs, v));
            }
          }
          const auto ts = ev.getValue();
          if (ts < 1) {
            tfel::raise(
                "TDLSLinearSystemSolver::writeSpecificMembers: invalid "
                "result for the formula giving the tile size for hypothesis '" +
                tfel::material::ModellingHypothesis::toString(hs) +
                "' (value calculated is '" + std::to_string(ts) + "')");
          }
        }
        os << f << ",";
      }
    }
    if (this->schedule.has_value()) {
      os << "\n.schedule = ";
      if (*(this->schedule) == SchedulePolicy::LEFT_LOOKING) {
        os << "tdls::Schedule::LeftLooking,";
      } else {
        os << "tdls::Schedule::RightLooking,";
      }
    }
    if (this->row_interchange.has_value()) {
      os << "\n.row_interchange = ";
      if (*(this->row_interchange) == RowInterchangePolicy::LOGICAL) {
        os << "tdls::RowInterchange::Logical,";
      } else {
        os << "tdls::RowInterchange::Physical,";
      }
    }
    if (this->pivot_search.has_value()) {
      os << "\n.pivot_search = ";
      if (*(this->pivot_search) == PivotSearchPolicy::IN_TILE) {
        os << "tdls::PivotSearchPolicy::InTile,";
      } else if (*(this->pivot_search) ==
                 PivotSearchPolicy::IN_COLUMN_DEFERRED) {
        os << "tdls::PivotSearchPolicy::InColumnDeferred,";
      } else {
        os << "tdls::PivotSearchPolicy::InColumnImmediate,";
      }
    }
    if (this->out_of_tile_search_threshold.has_value()) {
      os << "\n.oot_pivot_threshold = NumericType{"
         << *out_of_tile_search_threshold << "},";
    }
    if (this->out_of_tile_search_strategy.has_value()) {
      os << "\n.oot_first_acceptable = ";
      if (*(this->out_of_tile_search_strategy) ==
          OutOfTileSearchStrategy::FIRST_ACCEPTABLE) {
        os << "true,";
      } else {
        os << "false,";
      }
    }
    if (this->relative_pivot_threshold.has_value()) {
      os << "\n.relative_pivot_threshold = NumericType{"
         << *(this->relative_pivot_threshold) << "},";
    }
    if (this->singular_pivot_threshold.has_value()) {
      os << "\n.singular_floor = NumericType{"
         << *(this->singular_pivot_threshold) << "},";
    }
    if (this->pass_width.has_value()) {
      os << "\n.pass_width = " << *(this->pass_width) << ",";
    }
    const auto write_codegen_policy = [&os](const char* n, const auto& p) {
      if (!p.has_value()) {
        return;
      }
      os << "\n." << n << " = ";
      if (*p == CodegenPolicy::FORCED) {
        os << "tdls::CodegenPolicy::Forced,";
      } else if (*p == CodegenPolicy::COMPILER_CHOICE) {
        os << "tdls::CodegenPolicy::CompilerChoice,";
      } else {
        os << "tdls::CodegenPolicy::Forbidden,";
      }
    };
    write_codegen_policy("unroll_loops", this->unroll_inner);
    write_codegen_policy("inline_functions", this->inline_functions);
    if (this->runtime_indices.has_value()) {
      os << "\n.runtime_indices = ";
      if (*(this->runtime_indices) == RuntimeIndicesPolicy::INDEXED) {
        os << "tdls::CodegenPolicy::Indexed,";
      } else {
        os << "tdls::CodegenPolicy::Tested,";
      }
    }
    os << "};\n\n";
    if (this->out_of_tile_search_diagnostics) {
      os << "mutable int mfront_tdls_oot_count = 0;\n\n";
    }
  }  // end of writeSpecificMembers

  void TDLSLinearSystemSolver::writeLinearSystemResolution(
      std::ostream& os,
      const BehaviourDescription& bd,
      const AbstractNonLinearSystemSolver&,
      const Hypothesis h,
      const LinearSystemVariables& s) const {
    const auto& d = bd.getBehaviourData(h);
    const auto& ivs = d.getIntegrationVariables();
    const auto n = ivs.getTypeSize();
    // the pivots are initialized by the factorization
    os << "tfel::math::fsarray<" << n << ", int> "
       << "mfront_tdls_pivot(tfel::math::uninitialized);\n";
    if (s.returned_value.has_value()) {
      os << *(s.returned_value) << " = ";
    }
    os << "::tdls::solve_inplace<MFrontTDLSLinearSystemConfiguration>("
       << s.matrix << ", mfront_tdls_pivot, " << s.rhs;
    if (this->out_of_tile_search_diagnostics) {
      os << ", this->mfront_tdls_oot_count";
    }
    os << ");\n";
  }  // end of writeLinearSystemResolution

  bool TDLSLinearSystemSolver::allowsSharedDecomposition() const {
    return true;
  }  // end of allowsSharedDecomposition

  void TDLSLinearSystemSolver::writeSharedLinearSystemResolution(
      std::ostream& os,
      const std::string&,
      const std::string& m,
      const std::string& rhs,
      const std::string& p) const {
    os << "if(!::tdls::factorize_forward_inplace<"
       << "MFrontTDLSLinearSystemConfiguration>(" << m << ", " << p << ", "
       << rhs
       << (this->out_of_tile_search_diagnostics
               ? ", this->mfront_tdls_oot_count"
               : "")
       << ")){\n"
       << "return false;\n"
       << "}\n"
       << "if(!this->is_converged){\n"
       << "::tdls::backward_inplace_multirhs<"
       << "MFrontTDLSLinearSystemConfiguration>(" << m << ", " << p << ", "
       << rhs << ");\n"
       << "}\n"
       << "return true;\n";
  }  // end of writeSharedLinearSystemResolution

  AbstractLinearSystemSolver::MatrixDecompositionResult
  TDLSLinearSystemSolver::getMatrixDecompositionResults(
      const BehaviourDescription& bd,
      const AbstractNonLinearSystemSolver&,
      const Hypothesis h,
      const std::string& n) const {
    const auto& d = bd.getBehaviourData(h);
    const auto& isvs = d.getIntegrationVariables();
    const auto nivs = mfront::getTypeSize(isvs);
    auto perturbation_type =
        "::tfel::math::fsarray<" + nivs.asString() + ", int>";
    return {.matrix = n,
            .matrix_size = nivs.asString(),
            .variables = {{.type = perturbation_type,
                           .name = "mfront_jacobian_permutation"}}};
  }  // end of getMatrixDecompositionResults

  AbstractLinearSystemSolver::MatrixDecompositionResult
  TDLSLinearSystemSolver::writeMatrixDecomposition(
      std::ostream& os,
      const BehaviourDescription& bd,
      const AbstractNonLinearSystemSolver& solver,
      const Hypothesis h,
      const MatrixDecompositionVariables& s) const {
    const auto results =
        this->getMatrixDecompositionResults(bd, solver, h, s.matrix);
    if (results.variables.size() != 1) {
      tfel::raise(
          "TDLSLinearSystemSolver::writeMatrixDecomposition: "
          "invalid number of variables resulting from the decomposition");
    }
    // the pivots are initialized by the factorization
    for (const auto& v : results.variables) {
      os << v.type << " " << v.name << "(tfel::math::uninitialized);\n";
    }
    if (s.condition.has_value()) {
      os << "if (" << *(s.condition) << ") ";
    }
    if (s.returned_value.has_value()) {
      os << *(s.returned_value) << " = ";
    }
    os << "::tdls::factorize<MFrontTDLSLinearSystemConfiguration>(" << s.matrix
       << ", " << results.variables.begin()->name << ");\n";
    return results;
  }  // end of writeMatrixDecomposition

  void TDLSLinearSystemSolver::writeLinearSystemSubstitution(
      std::ostream& os,
      const MatrixDecompositionResult& r,
      const LinearSystemSubstitutionVariables& s) const {
    if (r.variables.size() != 1) {
      tfel::raise(
          "invalide number of variables resulting from the matrix "
          "decomposition");
    }
    os << "::tdls::substitute_inplace<MFrontTDLSLinearSystemConfiguration>("
       << r.matrix << ", " << r.variables.begin()->name << ", " << s.rhs
       << ");\n";
  }  // end of writeLinearSystemSubstitution

  void TDLSLinearSystemSolver::writeIdentityColumnsSubstitution(
      std::ostream& os,
      const MatrixDecompositionResult& r,
      const LinearSystemSubstitutionVariables& s) const {
    if (r.variables.size() != 1) {
      tfel::raise(
          "TDLSLinearSystemSolver::writeIdentityColumnsSubstitution: "
          "invalid number of variables resulting from the matrix "
          "decomposition");
    }
    // the right-hand sides are generated by the solver
    os << "::tdls::substitute_canonical<MFrontTDLSLinearSystemConfiguration>("
       << r.matrix << ", " << r.variables.begin()->name << ", 0, " << s.rhs
       << ");\n";
  }  // end of writeIdentityColumnsSubstitution

  TDLSLinearSystemSolver::~TDLSLinearSystemSolver() = default;

}  // end of namespace mfront
