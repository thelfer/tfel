/*!
 * \file  CodeBlock.cxx
 * \brief
 * \author Thomas Helfer
 * \date 21/01/2015
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "TFEL/Raise.hxx"
#include "MFront/CodeBlock.hxx"
#include "MFront/MFrontWarningMode.hxx"

namespace mfront {

  const char* const CodeBlock::safe = "safe";
  const char* const CodeBlock::requires_jacobian_decomposition =
      "requires_jacobian_decomposition";
  const char* const CodeBlock::uses_get_partial_jacobian_invert =
      "uses_get_partial_jacobian_invert";
  const char* const CodeBlock::used_get_integration_variables_derivatives =
      "used_get_integration_variables_derivatives";
  const char* const CodeBlock::
      used_implicit_equations_derivatives_with_respect_to_gradients_or_external_state_variables =
          "used_implicit_equations_derivatives_with_respect_to_gradients_or_"
          "external_state_variables";
  const char* const CodeBlock::used_jacobian_invert_blocks =
      "used_jacobian_invert_blocks";
  const char* const CodeBlock::used_initialize_function_variables =
      "used_initialize_function_variables";
  const char* const CodeBlock::used_postprocessing_variables =
      "used_postprocessing_variables";
  const char* const CodeBlock::is_elastic_prediction = "is_elastic_prediction";
  const char* const CodeBlock::is_revocable_estimate = "is_revocable_estimate";
  const char* const CodeBlock::uses_intermediate_solutions =
      "uses_intermediate_solutions";

  void CodeBlock::throwUnmatchedAttributeType(const std::string& n) {
    tfel::raise(
        "CodeBlock::throwUnmatchedAttributeType: "
        "unexpected type for attribute '" +
        n + "'");
  }  // end of CodeBlock::throwUnmatchedAttributeType

  void CodeBlock::throwUndeclaredAttribute(const std::string& n) {
    tfel::raise(
        "CodeBlock::throwUndeclaredAttribute: "
        "no attribute '" +
        n + "' declared");
  }  // end of CodeBlock::throwUndeclaredAttribute

  CodeBlock::CodeBlock() = default;
  CodeBlock::CodeBlock(CodeBlock&&) noexcept = default;
  CodeBlock::CodeBlock(const CodeBlock&) = default;
  CodeBlock& CodeBlock::operator=(CodeBlock&&) noexcept = default;
  CodeBlock& CodeBlock::operator=(const CodeBlock&) = default;
  CodeBlock::~CodeBlock() = default;

  bool isSafe(const CodeBlock& cb) noexcept {
    if (ignoreSafeOptionForWarnings()) {
      return false;
    }
    return getAttribute<bool>(cb, CodeBlock::safe, false);
  }  // end of isSafe

}  // end of namespace mfront
