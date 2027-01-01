/*!
 * \file   mfront/src/ImplicitCodeGeneratorBase.cxx
 * \brief
 * \author Thomas Heler
 * \date 04/08/2022
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <regex>
#include <cctype>
#include <cstddef>
#include <iterator>
#include <ostream>
#include <sstream>
#include <algorithm>
#include <functional>
#include "TFEL/Glossary/Glossary.hxx"
#include "TFEL/Glossary/GlossaryEntry.hxx"
#include "TFEL/Utilities/CxxTokenizer.hxx"
#include "MFront/CompatibilityMode.hxx"
#include "MFront/CodeGeneratorUtilities.hxx"
#include "MFront/FileDescription.hxx"
#include "MFront/PedanticMode.hxx"
#include "MFront/MFrontDebugMode.hxx"
#include "MFront/MFrontLogStream.hxx"
#include "MFront/PerformanceProfiling.hxx"
#include "MFront/SupportedTypes.hxx"
#include "MFront/AbstractLinearSystemSolver.hxx"
#include "MFront/AbstractNonLinearSystemSolver.hxx"
#include "MFront/NonLinearSystemSolverBase.hxx"
#include "MFront/ImplicitCodeGeneratorBase.hxx"

namespace mfront {

  //! \return true if the given code contains the given identifier
  static bool containsIdentifier(const std::string& c, const std::string& n) {
    auto is_word = [&c](const std::string::size_type i) {
      return (i < c.size()) &&
             ((std::isalnum(static_cast<unsigned char>(c[i]))) ||
              (c[i] == '_'));
    };
    for (auto p = c.find(n); p != std::string::npos; p = c.find(n, p + 1)) {
      if (((p == 0) || (!is_word(p - 1))) && (!is_word(p + n.size()))) {
        return true;
      }
    }
    return false;
  }  // end of containsIdentifier

  //! \brief operators which use the jacobian, each value includes the previous
  enum struct JacobianUse { NEVER, CONSISTENT, ALLBUTELASTIC, ALWAYS };

  /*!
   * \return the operators for which a tangent operator block uses the jacobian.
   * Two forms are recognized, `if (smt == CONSISTENTTANGENTOPERATOR) {...}` and
   * `if (smt == ELASTIC) {...} else {...}`. Any other use is unconditional.
   * \param[in] c: code block
   */
  static JacobianUse getJacobianUse(const CodeBlock& c) {
    // the blocks of the invert are computed before the user code
    if (c.attributes.contains(CodeBlock::used_jacobian_invert_blocks)) {
      return JacobianUse::ALWAYS;
    }
    auto tokenizer = tfel::utilities::CxxTokenizer{};
    tokenizer.parseString(c.code);
    auto words = std::vector<std::string>{};
    // line of the last preprocessor directive (`#line`), which is ignored
    auto directive = tfel::utilities::Token::size_type{};
    for (const auto& t : tokenizer) {
      if (t.flag == tfel::utilities::Token::Preprocessor) {
        directive = t.line;
      }
      if ((t.line != directive) && (!tfel::utilities::isComment(t))) {
        words.push_back(t.value);
      }
    }
    auto p = words.cbegin();
    const auto read = [&p, &words](const std::vector<std::string>& expected) {
      const auto found = (words.cend() - p >= std::ssize(expected)) &&
                         (std::equal(expected.begin(), expected.end(), p));
      p += found ? std::ssize(expected) : 0;
      return found;
    };
    const auto isJacobianUsed = [](const std::string& w) {
      return (w == "getPartialJacobianInvert") ||
             (w.starts_with("getIntegrationVariablesDerivatives_"));
    };
    // reads a branch up to its closing brace
    const auto isJacobianUsedInBranch = [&p, &words, &isJacobianUsed] {
      const auto b = p;
      for (auto depth = 1; (depth != 0) && (p != words.cend()); ++p) {
        depth += (*p == "{") - (*p == "}");
      }
      return std::any_of(b, p, isJacobianUsed);
    };
    auto use = JacobianUse::CONSISTENT;
    while (p != words.cend()) {
      if (read({"if", "(", "smt", "==", "CONSISTENTTANGENTOPERATOR", ")",
                "{"})) {
        isJacobianUsedInBranch();
      } else if (read({"if", "(", "smt", "==", "ELASTIC", ")", "{"})) {
        if (isJacobianUsedInBranch()) {
          return JacobianUse::ALWAYS;
        }
        if ((read({"else", "{"})) && (isJacobianUsedInBranch())) {
          use = JacobianUse::ALLBUTELASTIC;
        }
      } else if (isJacobianUsed(*(p++))) {
        return JacobianUse::ALWAYS;
      }
    }
    return use;
  }  // end of getJacobianUse

  static void writeVariablesOffsets(
      std::ostream& os, const VariableDescriptionContainer& variables) {
    auto n = SupportedTypes::TypeSize();
    for (const auto& v : variables) {
      os << "constexpr auto " << v.name << "_offset = " << n << ";\n";
      n += SupportedTypes::getTypeSize(v.type, v.arraySize);
    }
  }  // end of writeVariablesOffsets

  static void writeIgnoreVariablesOffsets(
      std::ostream& os, const VariableDescriptionContainer& variables) {
    for (const auto& v : variables) {
      os << "static_cast<void>(" << v.name << "_offset);\n";
    }
  }  // end of writeIgnoreVariablesOffsets

  static void declareViewsFromArrayOfVariables(
      std::ostream& os,
      const VariableDescriptionContainer& variables,
      const std::function<std::string(const std::string&)>&
          variable_name_generator,
      const std::string& array_name,
      const bool use_qt) {
    auto n = SupportedTypes::TypeSize();
    for (const auto& v : variables) {
      const auto& vname = variable_name_generator(v.name);
      if (v.arraySize == 1u) {
        if (SupportedTypes::getTypeFlag(v.type) == SupportedTypes::SCALAR) {
          if (use_qt) {
            os << "tfel::math::scalar_view<" << v.type << "> " << vname << "("
               << array_name << "(" << n << "));\n";
          } else {
            os << "real& " << vname << "(" << array_name << "(" << n << "));\n";
          }
        } else {
          os << "auto " << vname << " = tfel::math::map<" << v.type << ", " << n
             << ">(" << array_name << ");\n";
        }
      } else {
        os << "auto " << vname << " = tfel::math::map<" << v.arraySize << ", "
           << v.type << ", " << n << ">(" << array_name << ");\n";
      }
      n += SupportedTypes::getTypeSize(v.type, v.arraySize);
    }
  }  // end of declareViewsFromArrayOfVariables

  ImplicitCodeGeneratorBase::ImplicitCodeGeneratorBase(
      const FileDescription& f,
      const BehaviourDescription& d,
      const BehaviourInterfaceMap& bim,
      const AbstractLinearSystemSolver& ls,
      const AbstractNonLinearSystemSolver& s)
      : BehaviourCodeGeneratorBase(f, d, bim),
        linear_solver(ls),
        solver(s) {}  // end of ImplicitCodeGeneratorBase

  void ImplicitCodeGeneratorBase::
      writeBehaviourParserSpecificInheritanceRelationship(
          std::ostream& os, const Hypothesis h) const {
    os << ",\npublic "
       << this->solver.getExternalAlgorithmClassName(this->bd, h);
  }  // end of writeBehaviourParserSpecificInheritanceRelationship

  void ImplicitCodeGeneratorBase::writeBehaviourFriends(
      std::ostream& os, const Hypothesis h) const {
    BehaviourCodeGeneratorBase::writeBehaviourFriends(os, h);
    const auto hn = [&h]() -> std::string {
      if (h == tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS) {
        return "hypothesis";
      }
      return "ModellingHypothesis::" +
             tfel::material::ModellingHypothesis::toUpperCaseString(h);
    }();
    const auto n =
        mfront::getTypeSize(
            this->bd.getBehaviourData(h).getIntegrationVariables())
            .asString({"ModellingHypothesisToSpaceDimension<" + hn + ">::value",
                       "ModellingHypothesisToStensorSize<" + hn + ">::value",
                       "ModellingHypothesisToTensorSize<" + hn + ">::value"});
    os << "friend struct tfel::math::TinyNonLinearSolverBase<" << n
       << ", NumericType, " << this->bd.getClassName() << ">;\n";
  }  // end of writeBehaviourFriends

  std::string ImplicitCodeGeneratorBase::getBehaviourConstructorsInitializers(
      const Hypothesis h) const {
    const auto init =
        BehaviourCodeGeneratorBase::getBehaviourConstructorsInitializers(h);
    if ((!this->solver.allowsUninitializedInternalObjects()) ||
        (!this->bd.areInternalSolverObjectsLeftUninitialized())) {
      return init;
    }
    // the solver is a base class, initialized before the data members
    const auto solver_init =
        this->solver.getExternalAlgorithmClassName(this->bd, h) +
        "(tfel::math::uninitialized)";
    return init.empty() ? solver_init : solver_init + ",\n" + init;
  }  // end of getBehaviourConstructorsInitializers

  std::optional<std::string> ImplicitCodeGeneratorBase::getJacobianUseCondition(
      const Hypothesis h) const {
    const auto& d = this->bd.getBehaviourData(h);
    auto use = JacobianUse::NEVER;
    if ((containsIdentifier(d.getPrivateCode(), "jacobian")) ||
        (containsIdentifier(d.getMembers(), "jacobian"))) {
      use = JacobianUse::ALWAYS;
    }
    for (const auto& n : d.getCodeBlockNames()) {
      const auto& c = d.getCodeBlock(n);
      if (n == BehaviourData::Integrator) {
        continue;
      }
      if (containsIdentifier(c.code, "jacobian")) {
        use = JacobianUse::ALWAYS;
      } else if ((n.starts_with(BehaviourData::ComputeTangentOperator)) &&
                 (getAttribute(c, CodeBlock::requires_jacobian_decomposition,
                               false))) {
        use = std::max(use, getJacobianUse(c));
      }
    }
    if (use == JacobianUse::NEVER) {
      return {};
    }
    if (use == JacobianUse::CONSISTENT) {
      return "this->stiffness_matrix_type == CONSISTENTTANGENTOPERATOR";
    }
    if (use == JacobianUse::ALLBUTELASTIC) {
      return "(this->stiffness_matrix_type != ELASTIC) && "
             "(this->stiffness_matrix_type != NOSTIFFNESSREQUESTED)";
    }
    return "this->stiffness_matrix_type != NOSTIFFNESSREQUESTED";
  }  // end of getJacobianUseCondition

  bool ImplicitCodeGeneratorBase::areUncoupledColumnsDetected(
      const Hypothesis h) const {
    const auto& d = this->bd.getBehaviourData(h);
    // a numerical jacobian is not known when the convergence is reached
    if ((!this->isJacobianDecompositionShared(h)) ||
        (this->solver.requiresNumericalJacobian()) ||
        (d.hasAttribute(BehaviourData::numericallyComputedJacobianBlocks)) ||
        (this->bd.getAttribute(h, BehaviourData::compareToNumericalJacobian,
                               false))) {
      return false;
    }
    return std::ranges::none_of(
        d.getCodeBlockNames(), [&d](const std::string& n) {
          const auto& a = d.getCodeBlock(n).attributes;
          return (a.contains(CodeBlock::used_jacobian_invert_blocks)) ||
                 (a.contains(
                     CodeBlock::used_get_integration_variables_derivatives));
        });
  }  // end of areUncoupledColumnsDetected

  bool ImplicitCodeGeneratorBase::isJacobianDecompositionShared(
      const Hypothesis h) const {
    if ((this->bd.getAttribute(BehaviourData::profiling, false)) ||
        (!this->solver.getExternalAlgorithmClassName(this->bd, h)
              .starts_with("tfel::math::TinyNewtonRaphsonSolver<"))) {
      return false;
    }
    const auto& d = this->bd.getBehaviourData(h);
    // the jacobian is replaced by its decomposition once the convergence is
    // reached and the residual is modified: they can't be read any more
    auto reads_system = [](const std::string& c) {
      return (containsIdentifier(c, "jacobian")) ||
             (containsIdentifier(c, "fzeros"));
    };
    if ((!this->linear_solver.allowsSharedDecomposition()) ||
        (reads_system(d.getPrivateCode())) || (reads_system(d.getMembers()))) {
      return false;
    }
    auto shared = false;
    for (const auto& n : d.getCodeBlockNames()) {
      const auto& c = d.getCodeBlock(n);
      if ((n.starts_with(BehaviourData::ComputeTangentOperator)) &&
          (getAttribute(c, CodeBlock::requires_jacobian_decomposition,
                        false))) {
        shared = true;
      } else if ((n != BehaviourData::Integrator) && (reads_system(c.code))) {
        return false;
      }
    }
    return shared;
  }  // end of isJacobianDecompositionShared

  /*!
   * \return true if the given type is made of booleans or integers, like
   * `bool`, `unsigned int` or `std::array<bool, 2u>`
   * \param[in] t: type
   */
  static bool isMadeOfIntegers(const std::string& t) {
    static const auto re = std::regex(
        R"(\b(bool|char|short|int|long|signed|unsigned|ushort|size_t|size_type|u?int(_fast|_least)?(8|16|32|64)_t)\b)");
    return std::regex_search(t, re);
  }  // end of isMadeOfIntegers

  /*!
   * \return the variables describing a status of the material, which the
   * resolution may modify: the boolean and integer local variables, and the
   * auxiliary state variable stating if the material is broken.
   * \param[in] d: behaviour data
   */
  static std::vector<VariableDescription> getStatuses(const BehaviourData& d) {
    using tfel::glossary::Glossary;
    auto r = std::vector<VariableDescription>{};
    for (const auto& v : d.getLocalVariables()) {
      if (isMadeOfIntegers(v.type)) {
        r.push_back(v);
      }
    }
    for (const auto& v : d.getAuxiliaryStateVariables()) {
      if ((v.hasGlossaryName()) && (v.getExternalName() == Glossary::Broken)) {
        r.push_back(v);
      }
    }
    return r;
  }  // end of getStatuses

  bool ImplicitCodeGeneratorBase::canInitialEstimateBeRevoked(
      const Hypothesis h) const {
    return (this->solver.getExternalAlgorithmClassName(this->bd, h)
                .starts_with("tfel::math::TinyNewtonRaphsonSolver<")) &&
           (!this->bd.hasCode(h, BehaviourData::ProcessNewCorrection));
  }  // end of canInitialEstimateBeRevoked

  bool ImplicitCodeGeneratorBase::isPredictorRevocable(
      const Hypothesis h) const {
    return (this->bd.hasCode(h, BehaviourData::ComputePredictor)) &&
           (getAttribute(this->bd.getBehaviourData(h).getCodeBlock(
                             BehaviourData::ComputePredictor),
                         CodeBlock::is_revocable_estimate, false));
  }  // end of isPredictorRevocable

  bool ImplicitCodeGeneratorBase::isFinalStateUsedAsInitialEstimate(
      const Hypothesis h) const {
    if ((!this->bd.isFinalStateUsableAsInitialEstimate()) ||
        (!this->canInitialEstimateBeRevoked(h))) {
      return false;
    }
    if (!this->bd.hasCode(h, BehaviourData::ComputePredictor)) {
      return true;
    }
    // the estimate computed by the behaviour is generally better
    const auto& p = this->bd.getBehaviourData(h).getCodeBlock(
        BehaviourData::ComputePredictor);
    return (p.code.empty()) ||
           (getAttribute(p, CodeBlock::is_elastic_prediction, false));
  }  // end of isFinalStateUsedAsInitialEstimate

  void ImplicitCodeGeneratorBase::writeInitialEstimateFromFinalState(
      std::ostream& os, const Hypothesis h) const {
    using tfel::glossary::Glossary;
    const auto& d = this->bd.getBehaviourData(h);
    os << "const auto mfront_is_estimate_null = [this]{\n"
       << "for(const auto& mfront_value : this->zeros){\n"
       << "if(tfel::math::ieee754::fpclassify(mfront_value) != FP_ZERO){\n"
       << "return false;\n"
       << "}\n"
       << "}\n"
       << "return true;\n"
       << "};\n";
    // an estimate already computed by the behaviour is kept
    os << "if((mfront_final_state != nullptr) && "
       << "(mfront_is_estimate_null())){\n";
    auto inadmissible = std::string{};
    auto o = SupportedTypes::TypeSize{};
    for (const auto& v : d.getPersistentVariables()) {
      const auto s = SupportedTypes::getTypeSize(v.type, 1u);
      const auto is_cumulated_strain =
          (v.isScalar()) && (v.hasGlossaryName()) &&
          ((v.getExternalName() == Glossary::EquivalentPlasticStrain) ||
           (v.getExternalName() == Glossary::EquivalentViscoplasticStrain));
      for (unsigned short i = 0; i != v.arraySize; ++i) {
        if (d.isIntegrationVariableName(v.name)) {
          const auto n = v.arraySize == 1u
                             ? v.name
                             : v.name + "[" + std::to_string(i) + "]";
          const auto get = [&v, &o](const char* const values) {
            return v.isScalar()
                       ? v.type + "(" + values + "[" + o.asString() + "])"
                       : "tfel::math::map<" + v.type + ">(" + values + " + " +
                             o.asString() + ")";
          };
          os << "this->d" << n << " = " << get("mfront_final_state") << " - "
             << get("mfront_initial_state") << ";\n";
          if (is_cumulated_strain) {
            inadmissible += inadmissible.empty() ? "" : " || ";
            inadmissible += "this->d" + n + " < " + v.type + "(0)";
          }
        }
        o += s;
      }
      const auto nf = v.name + "_normalisation_factor";
      if ((d.isIntegrationVariableName(v.name)) &&
          (this->bd.hasAttribute(h, nf))) {
        os << "this->d" << v.name
           << " /= " << this->bd.getAttribute<std::string>(h, nf) << ";\n";
      }
    }
    // an estimate in which a cumulated strain decreases may lead to a solution
    // which is not admissible
    if (!inadmissible.empty()) {
      os << "if(" << inadmissible << "){\n"
         << "std::fill(this->zeros.begin(), this->zeros.end(), "
         << "NumericType(0));\n"
         << "}\n";
    }
    // the increments are null at the first iteration of the calling solver
    os << "this->mfront_is_initial_estimate_revocable = "
       << "!mfront_is_estimate_null();\n";
    auto complete = std::string{};
    for (const auto& s : getStatuses(d)) {
      complete +=
          "this->mfront_initial_" + s.name + " = this->" + s.name + ";\n";
    }
    if (this->bd.hasCode(h, BehaviourData::CompleteInitialEstimate)) {
      complete += this->bd.getCode(h, BehaviourData::CompleteInitialEstimate);
    }
    if (!complete.empty()) {
      os << "if(this->mfront_is_initial_estimate_revocable){\n"
         << complete << "}\n";
    }
    os << "}\n";
  }  // end of writeInitialEstimateFromFinalState

  void ImplicitCodeGeneratorBase::writeBehaviourLocalVariables(
      std::ostream& os, const Hypothesis h) const {
    BehaviourCodeGeneratorBase::writeBehaviourLocalVariables(os, h);
    // The names of the tensors at the end of the time step are replaced in the
    // code blocks if those tensors are constant during the time step (see
    // `ImplicitDSLBase::getSymbols`). An alias is only required by the code in
    // which this replacement is not made, such as the methods declared in
    // `@Private`: it prevents the compilers from keeping the behaviour in the
    // registers of a GPU.
    const auto& d = this->bd.getBehaviourData(h);
    auto code = d.getPrivateCode() + '\n' + d.getMembers();
    for (const auto& n : d.getCodeBlockNames()) {
      code += '\n' + d.getCodeBlock(n).code;
    }
    for (const auto& p : d.getInitializeFunctions()) {
      code += '\n' + p.second.code;
    }
    for (const auto& p : d.getPostProcessings()) {
      code += '\n' + p.second.code;
    }
    auto write_alias = [&os, &code](const std::string& t,
                                    const std::string& n) {
      if (containsIdentifier(code, n + "_tdt")) {
        os << "//! \\brief alias to `" << n
           << "`, which is constant during the time step\n"
           << t << "& " << n << "_tdt = this->" << n << ";\n";
      }
    };
    if ((this->bd.getAttribute(BehaviourDescription::computesStiffnessTensor,
                               false)) &&
        (this->bd.areElasticMaterialPropertiesConstantDuringTheTimeStep())) {
      write_alias("StiffnessTensor", "D");
    }
    for (const auto& ht : this->bd.getHillTensors()) {
      if (this->bd.areMaterialPropertiesConstantDuringTheTimeStep(ht.c)) {
        write_alias("tfel::math::st2tost2<N, real>", ht.name);
      }
    }
  }  // end of writeBehaviourLocalVariables

  void ImplicitCodeGeneratorBase::writeDerivativeView(
      std::ostream& os, const DerivativeViewDescription& d) const {
    const auto v1 = d.first_variable;
    const auto v2 = d.second_variable;
    const auto dr = d.derivative_row_position;
    const auto dc = d.derivative_column_position;
    if ((v1.arraySize == 1u) && (v2.arraySize == 1u)) {
      os << "auto&& " << d.derivative_name << " = tfel::math::map_derivative<"
         << dr << ", " << dc << ", " << v1.type << ", " << v2.type << ">("
         << d.matrix_name << ");\n";
    } else if ((v1.arraySize != 1u) && (v2.arraySize == 1u)) {
      os << "auto " << d.derivative_name << " = [&" << d.matrix_name
         << "](const ushort mfront_idx){\n"
         << "return tfel::math::map_derivative<" << v1.type << ", " << v2.type
         << ">(" << d.matrix_name << ", " << dr << " + mfront_idx * "
         << SupportedTypes::getTypeSize(v1.type, 1u) << ", " << dc << ");\n"
         << "};\n";
    } else if ((v1.arraySize == 1u) && (v2.arraySize != 1u)) {
      os << "auto " << d.derivative_name << " = [&" << d.matrix_name
         << "](const ushort mfront_idx){\n"
         << "return tfel::math::map_derivative<" << v1.type << ", " << v2.type
         << ">(" << d.matrix_name << ", " << dr << ", " << dc
         << " + mfront_idx * " << SupportedTypes::getTypeSize(v2.type, 1u)
         << ");\n"
         << "};\n";
    } else {
      os << "auto " << d.derivative_name << " = [&" << d.matrix_name
         << "](const ushort mfront_idx, const ushort "
            "mfront_idx2){\n"
         << "return tfel::math::map_derivative<" << v1.type << ", " << v2.type
         << ">(" << d.matrix_name << ", " << dr << " + mfront_idx * "
         << SupportedTypes::getTypeSize(v1.type, 1u) << ", " << dc
         << " + mfront_idx2 * " << SupportedTypes::getTypeSize(v2.type, 1u)
         << ");\n"
         << "};\n";
    }
  }  // end of writeDerivativeView

  void ImplicitCodeGeneratorBase::writeBehaviourLocalVariablesInitialisation(
      std::ostream& os, const Hypothesis h) const {
    using Modifier = std::function<std::string(const MaterialPropertyInput&)>;
    Modifier mts = [this](const MaterialPropertyInput& i) -> std::string {
      if ((i.category == MaterialPropertyInput::TEMPERATURE) ||
          (i.category ==
           MaterialPropertyInput::AUXILIARYSTATEVARIABLEFROMEXTERNALMODEL) ||
          (i.category == MaterialPropertyInput::EXTERNALSTATEVARIABLE)) {
        return "this->" + i.name + "+(this->theta)*(this->d" + i.name + ')';
      } else if ((i.category == MaterialPropertyInput::MATERIALPROPERTY) ||
                 (i.category == MaterialPropertyInput::STATEVARIABLE) ||
                 (i.category == MaterialPropertyInput::PARAMETER)) {
        return "this->" + i.name;
      } else if (i.category == MaterialPropertyInput::STATICVARIABLE) {
        return this->bd.getClassName() + "::" + i.name;
      } else {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "unsupported input type for variable '" + i.name + "'");
      }
    };
    Modifier ets = [this](const MaterialPropertyInput& i) -> std::string {
      if ((i.category == MaterialPropertyInput::TEMPERATURE) ||
          (i.category ==
           MaterialPropertyInput::AUXILIARYSTATEVARIABLEFROMEXTERNALMODEL) ||
          (i.category == MaterialPropertyInput::EXTERNALSTATEVARIABLE)) {
        return "this->" + i.name + "+this->d" + i.name;
      } else if ((i.category == MaterialPropertyInput::MATERIALPROPERTY) ||
                 (i.category == MaterialPropertyInput::STATEVARIABLE) ||
                 (i.category == MaterialPropertyInput::PARAMETER)) {
        return "this->" + i.name;
      } else if (i.category == MaterialPropertyInput::STATICVARIABLE) {
        return this->bd.getClassName() + "::" + i.name;
      } else {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "unsupported input type for variable '" + i.name + "'");
      }
    };
    if (this->bd.getAttribute(BehaviourDescription::computesStiffnessTensor,
                              false)) {
      os << "// updating the stiffness tensor at the middle of the time "
            "step\n";
      this->writeStiffnessTensorComputation(os, "this->D", mts);
      if (!this->bd.areElasticMaterialPropertiesConstantDuringTheTimeStep()) {
        os << "// stiffness tensor at the end of the time step\n";
        this->writeStiffnessTensorComputation(os, "this->D_tdt", ets);
      }
    }
    for (const auto& ht : this->bd.getHillTensors()) {
      if ((this->bd.getBehaviourType() !=
           BehaviourDescription::STANDARDSTRAINBASEDBEHAVIOUR) &&
          (this->bd.getBehaviourType() !=
           BehaviourDescription::STANDARDFINITESTRAINBEHAVIOUR)) {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "Hill tensors shall only be defined for finite strain "
            "or small strain behaviours");
      }
      this->writeHillTensorComputation(os, "this->" + ht.name, ht, mts);
      if (!this->bd.areMaterialPropertiesConstantDuringTheTimeStep(ht.c)) {
        this->writeHillTensorComputation(os, "this->" + ht.name + "_tdt", ht,
                                         ets);
      }
    }
    if ((!this->bd.getAttribute(BehaviourDescription::computesStiffnessTensor,
                                false)) &&
        (this->bd.getElasticSymmetryType() == ISOTROPIC) &&
        (this->bd.areElasticMaterialPropertiesDefined())) {
      const auto& emps = this->bd.getElasticMaterialProperties();
      if (emps.size() != 2u) {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "invalid number of material properties");
      }
      if (!emps[0].is<BehaviourDescription::ConstantMaterialProperty>()) {
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[0], mts);
      }
      if (!emps[1].is<BehaviourDescription::ConstantMaterialProperty>()) {
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[1], mts);
      }
      if (!emps[0].is<BehaviourDescription::ConstantMaterialProperty>()) {
        os << "this->young = stress(";
        this->writeMaterialPropertyEvaluation(os, emps[0], mts);
        os << ");\n";
      }
      if (!emps[1].is<BehaviourDescription::ConstantMaterialProperty>()) {
        os << "this->nu = ";
        this->writeMaterialPropertyEvaluation(os, emps[1], mts);
        os << ";\n";
      }
      os << "this->lambda = computeLambda(young,nu);\n";
      os << "this->mu = computeMu(young,nu);\n";
      if (!this->bd.isMaterialPropertyConstantDuringTheTimeStep(emps[0])) {
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[0], ets);
        os << "this->young_tdt = stress(";
        this->writeMaterialPropertyEvaluation(os, emps[0], ets);
        os << ");\n";
      } else {
        os << "this->young_tdt  = this->young;\n";
      }
      if (!this->bd.isMaterialPropertyConstantDuringTheTimeStep(emps[1])) {
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[1], ets);
        os << "this->nu_tdt = ";
        this->writeMaterialPropertyEvaluation(os, emps[1], ets);
        os << ";\n";
      } else {
        os << "this->nu_tdt     = this->nu;\n";
      }
      if (!this->bd.areElasticMaterialPropertiesConstantDuringTheTimeStep()) {
        os << "this->lambda_tdt = computeLambda(young_tdt,nu_tdt);\n";
        os << "this->mu_tdt     = computeMu(young_tdt,nu_tdt);\n";
      } else {
        os << "this->lambda_tdt = this->lambda;\n";
        os << "this->mu_tdt     = this->mu;\n";
      }
    }
    BehaviourCodeGeneratorBase::writeBehaviourLocalVariablesInitialisation(os,
                                                                           h);
  }  // end of writeBehaviourLocalVariablesInitialisation

  void ImplicitCodeGeneratorBase::writeBehaviourParserSpecificIncludes(
      std::ostream& os) const {
    this->checkBehaviourFile(os);
    os << "#include\"TFEL/Math/Array/ViewsArray.hxx\"\n"
       << "#include\"TFEL/Math/tvector.hxx\"\n"
       << "#include\"TFEL/Math/Vector/tvectorIO.hxx\"\n"
       << "#include\"TFEL/Math/tmatrix.hxx\"\n"
       << "#include\"TFEL/Math/Matrix/tmatrixIO.hxx\"\n"
       << "#include\"TFEL/Math/st2tost2.hxx\"\n"
       << "#include\"TFEL/Math/ST2toST2/ST2toST2ConceptIO.hxx\"\n";
    for (const auto& h : this->linear_solver.getSpecificHeaders()) {
      os << "#include\"" << h << "\"\n";
    }
    for (const auto& h : this->solver.getSpecificHeaders()) {
      os << "#include\"" << h << "\"\n";
    }
  }  // end of writeBehaviourParserSpecificIncludes()

  void ImplicitCodeGeneratorBase::writeBehaviourParserSpecificTypedefs(
      std::ostream& os) const {
    this->checkBehaviourFile(os);
    BehaviourCodeGeneratorBase::writeBehaviourParserSpecificTypedefs(os);
  }  // end of writeBehaviourParserSpecificTypedefs()

  void ImplicitCodeGeneratorBase::writeBehaviourParserSpecificMembers(
      std::ostream& os, const Hypothesis h) const {
    using Modifier = std::function<std::string(const MaterialPropertyInput&)>;
    Modifier mts = [this, h](const MaterialPropertyInput& i) -> std::string {
      if ((i.category == MaterialPropertyInput::STATEVARIABLE) &&
          (this->bd.hasAttribute(h, i.name + "_normalisation_factor"))) {
        // the increment of a normalised state variable is normalised
        // during the resolution
        const auto& nf = this->bd.getAttribute<std::string>(
            h, i.name + "_normalisation_factor");
        return "this->" + i.name + " + (this->theta) * ((" + nf +
               ") * (this->d" + i.name + "))";
      }
      if ((i.category == MaterialPropertyInput::TEMPERATURE) ||
          (i.category ==
           MaterialPropertyInput::AUXILIARYSTATEVARIABLEFROMEXTERNALMODEL) ||
          (i.category == MaterialPropertyInput::STATEVARIABLE) ||
          (i.category == MaterialPropertyInput::EXTERNALSTATEVARIABLE)) {
        return "this->" + i.name + " + (this->theta) * (this->d" + i.name + ')';
      } else if ((i.category == MaterialPropertyInput::MATERIALPROPERTY) ||
                 (i.category == MaterialPropertyInput::PARAMETER)) {
        return "this->" + i.name;
      } else if (i.category == MaterialPropertyInput::STATICVARIABLE) {
        return this->bd.getClassName() + "::" + i.name;
      } else {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "unsupported input type for variable '" + i.name + "'");
      }
    };
    Modifier ets = [this, h](const MaterialPropertyInput& i) -> std::string {
      if ((i.category == MaterialPropertyInput::STATEVARIABLE) &&
          (this->bd.hasAttribute(h, i.name + "_normalisation_factor"))) {
        const auto& nf = this->bd.getAttribute<std::string>(
            h, i.name + "_normalisation_factor");
        return "this->" + i.name + "+(" + nf + ")*(this->d" + i.name + ")";
      }
      if ((i.category == MaterialPropertyInput::TEMPERATURE) ||
          (i.category ==
           MaterialPropertyInput::AUXILIARYSTATEVARIABLEFROMEXTERNALMODEL) ||
          (i.category == MaterialPropertyInput::STATEVARIABLE) ||
          (i.category == MaterialPropertyInput::EXTERNALSTATEVARIABLE)) {
        return "this->" + i.name + "+this->d" + i.name;
      } else if ((i.category == MaterialPropertyInput::MATERIALPROPERTY) ||
                 (i.category == MaterialPropertyInput::PARAMETER)) {
        return "this->" + i.name;
      } else if (i.category == MaterialPropertyInput::STATICVARIABLE) {
        return this->bd.getClassName() + "::" + i.name;
      } else {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "unsupported input type for variable '" + i.name + "'");
      }
    };
    //
    BehaviourCodeGeneratorBase::writeBehaviourParserSpecificMembers(os, h);
    // updating material properties
    os << "/*!\n"
       << " * \\brief update the material properties depending on the state\n"
       << " * variables, if any\n"
       << " * \\return false if a variable is out of its bounds\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool "
          "updateMaterialPropertiesDependantOnStateVariables(){\n"
       << "using namespace std;\n"
       << "using namespace tfel::math;\n"
       << "using std::vector;\n";
    writeMaterialLaws(os, this->bd.getMaterialLaws());
    if (this->bd.getAttribute(BehaviourDescription::computesStiffnessTensor,
                              false)) {
      if (this->bd.areElasticMaterialPropertiesDependantOnStateVariables()) {
        os << "// updating the stiffness tensor at the middle of the time "
              "step\n";
        this->writeStiffnessTensorComputation(os, "this->D", mts, true);
        os << "// stiffness tensor at the end of the time step\n";
        this->writeStiffnessTensorComputation(os, "this->D_tdt", ets, true);
      }
    }
    for (const auto& ht : this->bd.getHillTensors()) {
      if ((this->bd.getBehaviourType() !=
           BehaviourDescription::STANDARDSTRAINBASEDBEHAVIOUR) &&
          (this->bd.getBehaviourType() !=
           BehaviourDescription::STANDARDFINITESTRAINBEHAVIOUR)) {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "Hill tensors shall only be defined for finite strain "
            "or small strain behaviours");
      }
      if (this->bd.areMaterialPropertiesDependantOnStateVariables(ht.c)) {
        this->writeHillTensorComputation(os, "this->" + ht.name, ht, mts, true);
        this->writeHillTensorComputation(os, "this->" + ht.name + "_tdt", ht,
                                         ets, true);
      }
    }
    if ((!this->bd.getAttribute(BehaviourDescription::computesStiffnessTensor,
                                false)) &&
        (this->bd.getElasticSymmetryType() == ISOTROPIC) &&
        (this->bd.areElasticMaterialPropertiesDefined())) {
      const auto& emps = this->bd.getElasticMaterialProperties();
      if (emps.size() != 2u) {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourLocalVariablesInitialisation",
            "invalid number of material properties");
      }
      if (this->bd.isMaterialPropertyDependantOnStateVariables(emps[0])) {
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[0], mts,
                                                         true);
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[0], ets,
                                                         true);
        os << "this->young = stress(";
        this->writeMaterialPropertyEvaluation(os, emps[0], mts);
        os << ");\n";
        os << "this->young_tdt = stress(";
        this->writeMaterialPropertyEvaluation(os, emps[0], ets);
        os << ");\n";
      }
      if (this->bd.isMaterialPropertyDependantOnStateVariables(emps[1])) {
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[1], mts,
                                                         true);
        this->writeMaterialPropertyCheckBoundsEvaluation(os, emps[1], ets,
                                                         true);
        os << "this->nu = ";
        this->writeMaterialPropertyEvaluation(os, emps[1], mts);
        os << ";\n";
        os << "this->nu_tdt = ";
        this->writeMaterialPropertyEvaluation(os, emps[1], ets);
        os << ";\n";
      }
      if ((this->bd.isMaterialPropertyDependantOnStateVariables(emps[0])) ||
          (this->bd.isMaterialPropertyDependantOnStateVariables(emps[1]))) {
        os << "this->lambda=computeLambda(young,nu);\n"
           << "this->mu=computeMu(young,nu);\n"
           << "this->lambda_tdt = computeLambda(young_tdt,nu_tdt);\n"
           << "this->mu_tdt     = computeMu(young_tdt,nu_tdt);\n";
      }
    }
    os << "return true;\n"
       << "}\n\n";
    //
    const auto& d = this->bd.getBehaviourData(h);
    SupportedTypes::TypeSize n;
    const auto n3 = d.getIntegrationVariables().getTypeSize();
    if ((this->solver.usesJacobian()) &&
        (!this->solver.requiresNumericalJacobian())) {
      for (const auto& v : d.getIntegrationVariables()) {
        SupportedTypes::TypeSize n2;
        for (const auto& v2 : d.getIntegrationVariables()) {
          if ((v.arraySize == 1u) && (v2.arraySize == 1u)) {
            n2 += SupportedTypes::getTypeSize(v2.type, v2.arraySize);
            continue;
          }
          os << "/*!\n"
             << " * \\return the part of the jacobian matrix "
             << "corresponding to the derivative "
             << "of variable " << v.name << " by variable " << v2.name << "\n"
             << " */\n";
          if ((v.arraySize != 1u) && (v2.arraySize == 1u)) {
            os << "tfel::math::derivative_view_from_tiny_matrix<" << n3 << ", "
               << v.type << "," << v2.type << "> "
               << "df" << v.name << "_dd" << v2.name << "(tfel::math::tmatrix<"
               << n3 << "," << n3 << ", NumericType>& tjacobian,"
               << "const ushort mfront_idx){\n"
               << "return tfel::math::map_derivative<" << v.type << ","
               << v2.type << ">(tjacobian, " << n << " + mfront_idx * ("
               << SupportedTypes::getTypeSize(v.type, 1u) << "), " << n2
               << ");\n"
               << "}\n\n";
            os << "tfel::math::derivative_view_from_tiny_matrix<" << n3 << ", "
               << v.type << "," << v2.type << "> "
               << "df" << v.name << "_dd" << v2.name
               << "(const ushort mfront_idx){\n"
               << "return tfel::math::map_derivative<" << v.type << ","
               << v2.type << ">(this->jacobian, " << n << " + mfront_idx * ("
               << SupportedTypes::getTypeSize(v.type, 1u) << "), " << n2
               << ");\n"
               << "}\n\n";
          } else if ((v.arraySize == 1u) && (v2.arraySize != 1u)) {
            os << "tfel::math::derivative_view_from_tiny_matrix<" << n3 << ", "
               << v.type << "," << v2.type << "> "
               << "df" << v.name << "_dd" << v2.name << "(tfel::math::tmatrix<"
               << n3 << "," << n3 << ", NumericType>& tjacobian,"
               << "const ushort mfront_idx){\n"
               << "return tfel::math::map_derivative<" << v.type << ","
               << v2.type << ">(tjacobian, " << n << ", " << n2
               << " + mfront_idx * ("
               << SupportedTypes::getTypeSize(v2.type, 1u) << "));\n"
               << "}\n\n";
            os << "tfel::math::derivative_view_from_tiny_matrix<" << n3 << ", "
               << v.type << "," << v2.type << "> "
               << "df" << v.name << "_dd" << v2.name
               << "(const ushort mfront_idx){\n"
               << "return tfel::math::map_derivative<" << v.type << ","
               << v2.type << ">(this->jacobian, " << n << ", " << n2
               << " + mfront_idx * ("
               << SupportedTypes::getTypeSize(v2.type, 1u) << "));\n"
               << "}\n\n";
          } else {
            os << "tfel::math::derivative_view_from_tiny_matrix<" << n3 << ", "
               << v.type << "," << v2.type << "> "
               << "df" << v.name << "_dd" << v2.name << "(tfel::math::tmatrix<"
               << n3 << "," << n3 << ", NumericType>& tjacobian,"
               << "const ushort mfront_idx, "
               << "const ushort mfront_idx2){\n"
               << "return tfel::math::map_derivative<" << v.type << ","
               << v2.type << ">(tjacobian, " << n << " + mfront_idx * ("
               << SupportedTypes::getTypeSize(v.type, 1u) << "), " << n2
               << " + mfront_idx2 * ("
               << SupportedTypes::getTypeSize(v2.type, 1u) << "));\n"
               << "}\n\n";
            os << "tfel::math::derivative_view_from_tiny_matrix<" << n3 << ", "
               << v.type << "," << v2.type << "> "
               << "df" << v.name << "_dd" << v2.name
               << "(const ushort mfront_idx, "
               << "const ushort mfront_idx2){\n"
               << "return tfel::math::map_derivative<" << v.type << ","
               << v2.type << ">(this->jacobian, " << n << " + mfront_idx * ("
               << SupportedTypes::getTypeSize(v.type, 1u) << "), " << n2
               << " + mfront_idx2 * ("
               << SupportedTypes::getTypeSize(v2.type, 1u) << "));\n"
               << "}\n\n";
          }
          n2 += SupportedTypes::getTypeSize(v2.type, v2.arraySize);
        }
        n += SupportedTypes::getTypeSize(v.type, v.arraySize);
      }
    }
    //
    os << "\n/* members declared by the linear solver */\n";
    this->linear_solver.writeSpecificMembers(os, this->bd, h);
    if (this->isJacobianDecompositionShared(h)) {
      const auto t = this->linear_solver
                         .getMatrixDecompositionResults(this->bd, this->solver,
                                                        h, "this->jacobian")
                         .variables.begin()
                         ->type;
      const auto comment =
          "//! \\brief permutation of the rows of the "
          "decomposed jacobian\n";
      os << comment << t << " mfront_permutation;\n";
    }
    if (this->areUncoupledColumnsDetected(h)) {
      os << "//! \\brief true if the first columns of the jacobian of the\n"
         << "//! converged point, and thus of its invert, are the ones of the\n"
         << "//! identity\n"
         << "bool mfront_uncoupled_columns = false;\n";
    }
    os << "\n/* members declared by the nonlinear solver */\n";
    this->solver.writeSpecificMembers(os, this->bd, h);
    os << "\n//\n";
    //
    os << "SMType stiffness_matrix_type;\n";
    // size of linear system
    n = n3;
    //
    if (this->solver.usesJacobian()) {
      // compute the numerical part of the jacobian.  This method is
      // used to compute a numerical approximation of the jacobian for
      // the solvers based on it. For solvers providing an analytical
      // jacobian, or an approximation of it, this method is used to
      // compare the jacobain to its numerical approximation
      this->writeComputeNumericalJacobian(os, h);
    }
    if (this->solver.usesJacobian()) {
      // for solver based on the jacobian matrix, the get partial
      // jacobian invert method can be used to compute the tangent
      // operator.
      this->writeComputePartialJacobianInvert(os, h);
    }
    // additional convergence checks
    if (this->bd.hasCode(h, BehaviourData::AdditionalConvergenceChecks)) {
      os << "TFEL_HOST_DEVICE void additionalConvergenceChecks(bool& "
            "converged, "
         << "const NumericType& error){\n"
         << "using namespace std;\n"
         << "using namespace tfel::math;\n"
         << "using std::vector;\n"
         << "const auto smt = this->stiffness_matrix_type;\n";
      writeMaterialLaws(os, this->bd.getMaterialLaws());
      os << this->bd.getCode(h, BehaviourData::AdditionalConvergenceChecks)
         << '\n'
         << "static_cast<void>(converged);\n"
         << "static_cast<void>(error);\n"
         << "static_cast<void>(smt);\n"
         << "} // end of additionalConvergenceChecks\n\n";
    }
    //
    if (this->bd.hasCode(h, BehaviourData::ProcessNewEstimate)) {
      os << "TFEL_HOST_DEVICE void executeProcessNewEstimateCodeBlock("
         << "const bool perturbatedSystemEvaluation){\n"
         << "using namespace std;\n"
         << "using namespace tfel::math;\n"
         << "using std::vector;\n"
         << "static_cast<void>(perturbatedSystemEvaluation);\n";
      writeMaterialLaws(os, this->bd.getMaterialLaws());
      os << this->bd.getCodeBlock(h, BehaviourData::ProcessNewEstimate).code
         << "\n} // end of executeProcessNewEstimateCodeBlock\n\n";
    }
    // compute stress
    if (this->bd.hasCode(h, BehaviourData::ComputeThermodynamicForces)) {
      os << "TFEL_HOST_DEVICE void computeThermodynamicForces(){\n"
         << "using namespace std;\n"
         << "using namespace tfel::math;\n"
         << "using std::vector;\n";
      writeMaterialLaws(os, this->bd.getMaterialLaws());
      os << this->bd.getCode(h, BehaviourData::ComputeThermodynamicForces)
         << "\n} // end of " << this->bd.getClassName()
         << "::computeThermodynamicForces\n\n";
    }
    if (this->bd.hasCode(h, BehaviourData::ComputeFinalThermodynamicForces)) {
      os << "TFEL_HOST_DEVICE void computeFinalThermodynamicForces(){\n"
         << "using namespace std;\n"
         << "using namespace tfel::math;\n"
         << "using std::vector;\n";
      writeMaterialLaws(os, this->bd.getMaterialLaws());
      os << this->bd.getCode(h, BehaviourData::ComputeFinalThermodynamicForces)
         << "\n} // end of " << this->bd.getClassName()
         << "::computeFinalThermodynamicForces\n\n";
    }
  }  // end of writeBehaviourParserSpecificMembers

  static std::string getDerivativeTypeHolder(const VariableDescription& v1,
                                             const VariableDescription& v2) {
    if (v2.arraySize != 1u) {
      tfel::raise("getDerivativeType: unsupported case");
    }
    const auto dtype =
        "tfel::math::derivative_type<" + v1.type + ", " + v2.type + ">";
    if (v1.arraySize == 1u) {
      return dtype;
    }
    return "tfel::math::tvector<" + std::to_string(v1.arraySize) + ", " +
           dtype + ">";
  }  // end of getVariableDerivativeTypeHolder

  void ImplicitCodeGeneratorBase::writeBehaviourComputeTangentOperatorBody(
      std::ostream& os, const Hypothesis h, const std::string& n) const {
    using Derivative = std::pair<VariableDescription, VariableDescription>;
    const auto& d = this->bd.getBehaviourData(h);
    const auto& isvs = d.getIntegrationVariables();
    const auto nivs = mfront::getTypeSize(isvs);
    const auto& cb = this->bd.getCodeBlock(h, n);
    auto decomposition_results =
        AbstractLinearSystemSolver::MatrixDecompositionResult{};
    // function objects made available to the code block. Each of them owns
    // a flag reporting a failure, which is gathered in `mfront_success`
    // after the code block.
    auto function_objects = std::vector<std::string>{};
    // scaling of the rows of the matrix `m`, having `nc` columns, associated
    // with the normalised integration variables (`p` is empty) or with the
    // normalised implicit equations (`p` is "f"). `b` gives access to the
    // members of the behaviour used as normalisation factors.
    auto write_rows_scaling = [this, &os, h, &isvs](
                                  const std::string& m,
                                  const SupportedTypes::TypeSize& nc,
                                  const std::string& p, const std::string& op,
                                  const std::string& b) {
      auto cr = SupportedTypes::TypeSize{};  // current row
      for (const auto& iv : isvs) {
        auto nr = cr;  // next row
        nr += mfront::getTypeSize(iv);
        if (this->bd.hasAttribute(h, p + iv.name + "_normalisation_factor")) {
          auto nf = this->bd.getAttribute<std::string>(
              h, p + iv.name + "_normalisation_factor");
          if (const auto pos = nf.find("this->"); pos != std::string::npos) {
            nf.replace(pos, 6, b);
          }
          os << "for(ushort mfront_idx = " << cr << "; mfront_idx != " << nr
             << "; ++mfront_idx){\n"
             << "for(ushort mfront_idx2 = 0; mfront_idx2 != " << nc
             << "; ++mfront_idx2){\n"
             << m << "(mfront_idx, mfront_idx2) " << op << " " << nf << ";\n"
             << "}\n"
             << "}\n";
        }
        cr = nr;
      }
    };
    if ((getAttribute(cb, CodeBlock::requires_jacobian_decomposition, false)) &&
        (this->isJacobianDecompositionShared(h))) {
      // decomposed by the last call to `solveLinearSystem`
      decomposition_results = this->linear_solver.getMatrixDecompositionResults(
          this->bd, this->solver, h, "this->jacobian");
      for (const auto& v : decomposition_results.variables) {
        os << "const auto& " << v.name << " = this->mfront_permutation;\n";
      }
    } else if (getAttribute(cb, CodeBlock::requires_jacobian_decomposition,
                            false)) {
      os << "auto mfront_jacobian_decomposition_success = true;\n";
      decomposition_results = this->linear_solver.writeMatrixDecomposition(
          os, this->bd, this->solver, h,
          {.returned_value = "mfront_jacobian_decomposition_success",
           .matrix = "this->jacobian",
           .condition = this->getJacobianUseCondition(h)});
      os << "if(!mfront_jacobian_decomposition_success){\n"
            "return false;\n"
            "}\n";
    }
    if (hasAttribute<std::vector<Derivative>>(
            cb, CodeBlock::used_jacobian_invert_blocks)) {
      const auto& invert_jacobian_blocks =
          getAttribute<std::vector<Derivative>>(
              cb, CodeBlock::used_jacobian_invert_blocks);
      os << "auto jacobian_invert = "
         << "tfel::math::tmatrix<" << nivs << ", " << nivs
         << ", NumericType>{};\n"
         << "for(typename tfel::math::tmatrix<" << nivs << ", " << nivs
         << ", NumericType>::size_type mfront_idx=0; mfront_idx != " << nivs
         << "; ++mfront_idx){\n"
         << "jacobian_invert(mfront_idx, mfront_idx) = NumericType(1);\n"
         << "}\n";
      write_rows_scaling("jacobian_invert", nivs, "f", "/=", "this->");
      os << "auto mfront_jacobian_substitution_success = true;\n";
      this->linear_solver.writeLinearSystemSubstitution(
          os, decomposition_results,
          {.returned_value = "mfront_jacobian_substitution_success",
           .rhs = "jacobian_invert",
           .rhs_column_size = nivs.asString()});
      os << "if(!mfront_jacobian_substitution_success){\n"
         << "return false;\n"
         << "}\n";
      write_rows_scaling("jacobian_invert", nivs, "", "*=", "this->");
      auto cr = SupportedTypes::TypeSize{};  // current row
      for (const auto& iv1 : isvs) {
        auto cc = SupportedTypes::TypeSize{};  // current column
        for (const auto& iv2 : isvs) {
          if (std::find_if(invert_jacobian_blocks.begin(),
                           invert_jacobian_blocks.end(),
                           [&iv1, &iv2](const Derivative& derivative) {
                             return (derivative.first.name == iv1.name) &&
                                    (derivative.second.name == iv2.name);
                           }) == invert_jacobian_blocks.end()) {
            cc += mfront::getTypeSize(iv2);
            continue;
          }
          auto derivative_view = DerivativeViewDescription{};
          derivative_view.derivative_name = "iJ_" + iv1.name + "_" + iv2.name;
          derivative_view.matrix_name = "jacobian_invert";
          derivative_view.first_variable = iv1;
          derivative_view.second_variable = iv2;
          derivative_view.matrix_number_of_rows = nivs;
          derivative_view.matrix_number_of_columns = nivs;
          derivative_view.derivative_row_position = cr;
          derivative_view.derivative_column_position = cc;
          this->writeDerivativeView(os, derivative_view);
          // update the column position
          cc += mfront::getTypeSize(iv2);
        }
        // update the row position
        cr += mfront::getTypeSize(iv1);
      }
    }
    // treating getPartialJacobianInvert
    if (getAttribute(cb, CodeBlock::uses_get_partial_jacobian_invert, false)) {
      if (!getAttribute(cb, CodeBlock::requires_jacobian_decomposition,
                        false)) {
        tfel::raise(
            "writeBehaviourComputeTangentOperatorBody: "
            "inconsistent attribute declarations for code block '" +
            n +
            "'. If the attribute `uses_get_partial_jacobian_invert` "
            "is set to true, then the attribute "
            "`requires_jacobian_decomposition` must also be set to true");
      }
      const auto v2 = VariableDescription{"StrainStensor", "\u03B5\u1D57\u1D52",
                                          "eto", 1u, 0u};
      os << "struct TFEL_VISIBILITY_LOCAL GetPartialJacobianInvert{\n"
         << "TFEL_HOST_DEVICE GetPartialJacobianInvert("
         << this->bd.getClassName() << "& mfront_behaviour_argument";
      for (const auto& v : decomposition_results.variables) {
        os << ",\nconst " << v.type << "& " << v.name << "_argument";
      }
      os << ")\n"
         << ": mfront_get_partial_jacobian_invert_behaviour("
         << "mfront_behaviour_argument)";
      for (const auto& v : decomposition_results.variables) {
        os << ",\nmfront_get_partial_jacobian_invert_" << v.name << "("
           << v.name << "_argument)";
      }
      os << "{}\n";
      for (std::size_t i = 0; i != isvs.size(); ++i) {
        os << "TFEL_HOST_DEVICE void operator()(";
        for (std::size_t i2 = 0; i2 <= i;) {
          const auto& v = isvs[i2];
          os << getDerivativeTypeHolder(v, v2) << "& ";
          os << "partial_jacobian_" << v.name;
          if (++i2 <= i) {
            os << ",\n";
          }
        }
        os << "){\n"
           << "if(!this->mfront_get_partial_jacobian_invert_behaviour."
           << "computePartialJacobianInvert(";
        for (const auto& v : decomposition_results.variables) {
          os << "mfront_get_partial_jacobian_invert_" << v.name << ", ";
        }
        for (std::size_t i2 = 0; i2 <= i;) {
          const auto& v = isvs[i2];
          os << "partial_jacobian_" << v.name;
          if (++i2 <= i) {
            os << ",\n";
          }
        }
        os << ")){\n"
           << "this->mfront_success = false;\n"
           << "}\n"
           << "}\n";
      }
      os << "//! \\brief false if one of the calls failed\n"
         << "bool mfront_success = true;\n"
         << "private:\n"
         << this->bd.getClassName() << "& "
         << "mfront_get_partial_jacobian_invert_behaviour;\n";
      for (const auto& v : decomposition_results.variables) {
        os << "const " << v.type << "& mfront_get_partial_jacobian_invert_"
           << v.name << ";\n";
      }
      os << "}; // end of struct GetPartialJacobianInvert\n"
         << "GetPartialJacobianInvert "
            "getPartialJacobianInvert(*this";
      for (const auto& v : decomposition_results.variables) {
        os << ", " << v.name;
      }
      os << ");\n";
      function_objects.push_back("getPartialJacobianInvert");
    }
    const auto attr = CodeBlock::
        used_implicit_equations_derivatives_with_respect_to_gradients_or_external_state_variables;
    if (hasAttribute<std::vector<Derivative>>(cb, attr)) {
      std::vector<
          std::pair<VariableDescription, std::vector<VariableDescription>>>
          implicit_equations_derivatives;
      for (const auto& derivative :
           getAttribute<std::vector<Derivative>>(cb, attr)) {
        const auto p = std::find_if(
            implicit_equations_derivatives.begin(),
            implicit_equations_derivatives.end(),
            [&derivative](
                const std::pair<VariableDescription,
                                std::vector<VariableDescription>>& d2) {
              return derivative.second.name == d2.first.name;
            });
        if (p == implicit_equations_derivatives.end()) {
          implicit_equations_derivatives.push_back(
              {derivative.second,
               std::vector<VariableDescription>{1u, derivative.first}});
        } else {
          p->second.push_back(derivative.first);
        }
      }  //
      for (const auto& derivatives : implicit_equations_derivatives) {
        auto nc = mfront::getTypeSize(derivatives.first);
        const auto rhs_type = [&nivs, &nc] {
          std::ostringstream rhs_os;
          rhs_os << "tfel::math::tmatrix<" << nivs << ", " << nc
                 << ", NumericType>";
          return rhs_os.str();
        }();
        const auto m = "dfzeros_dd" + derivatives.first.name;
        os << "auto " << m << " = " << rhs_type << "{};\n";
        // creating the view for the derivatives
        auto cr = SupportedTypes::TypeSize{};  // current row
        for (const auto& iv : isvs) {
          if (std::find_if(derivatives.second.begin(), derivatives.second.end(),
                           [&iv](const VariableDescription& iv2) {
                             return iv2.name == iv.name;
                           }) == derivatives.second.end()) {
            cr += mfront::getTypeSize(iv);
            continue;
          }
          auto derivative_view = DerivativeViewDescription{};
          derivative_view.derivative_name =
              "df" + iv.name + "_dd" + derivatives.first.name;
          derivative_view.matrix_name = m;
          derivative_view.first_variable = iv;
          derivative_view.second_variable = derivatives.first;
          derivative_view.matrix_number_of_rows = nivs;
          derivative_view.matrix_number_of_columns = nc;
          derivative_view.derivative_row_position = cr;
          derivative_view.derivative_column_position =
              SupportedTypes::TypeSize{};
          this->writeDerivativeView(os, derivative_view);
          // update the row position
          cr += mfront::getTypeSize(iv);
        }
      }
    }
    // treating getIntegrationDerivatives
    if (hasAttribute<std::vector<VariableDescription>>(
            cb, CodeBlock::used_get_integration_variables_derivatives)) {
      const auto& get_integration_variables_derivatives =
          getAttribute<std::vector<VariableDescription>>(
              cb, CodeBlock::used_get_integration_variables_derivatives);
      if (!hasAttribute<std::vector<Derivative>>(cb, attr)) {
        this->throwRuntimeError(
            "ImplicitCodeGeneratorBase::"
            "writeBehaviourComputeTangentOperatorBody",
            "internal error, no implicit equation derivative with respect "
            "to "
            "a gradient or and external state variable detected");
      }
      const auto& implicit_equations_derivatives =
          getAttribute<std::vector<Derivative>>(cb, attr);
      for (const auto& givd : get_integration_variables_derivatives) {
        std::vector<Derivative> derivatives;
        std::copy_if(implicit_equations_derivatives.begin(),
                     implicit_equations_derivatives.end(),
                     std::back_inserter(derivatives),
                     [&givd](const Derivative& v) {
                       return givd.name == v.second.name;
                     });
        if (derivatives.empty()) {
          this->throwRuntimeError(
              "ImplicitCodeGeneratorBase::"
              "writeBehaviourComputeTangentOperatorBody",
              "internal error, no implicit equation derivative with "
              "respect to "
              "'" +
                  displayName(givd) + "' defined");
        }
        auto nc = mfront::getTypeSize(givd);
        const auto rhs_type = [&nivs, &nc] {
          std::ostringstream rhs_os;
          rhs_os << "tfel::math::tmatrix<" << nivs << ", " << nc
                 << ", NumericType>";
          return rhs_os.str();
        }();
        const auto m = "dfzeros_dd" + givd.name;
        os << "struct TFEL_VISIBILITY_LOCAL GetIntegrationVariablesDerivatives_"
           << givd.name << "{\n"
           << "TFEL_HOST_DEVICE GetIntegrationVariablesDerivatives_"
           << givd.name << "(" << this->bd.getClassName() << "& b";
        for (const auto& v : decomposition_results.variables) {
          os << ",\n const " << v.type << "& " << v.name << "_argument";
        }
        os << ",\n"
           << rhs_type << "& mfront_rhs_argument)\n"
           << ": behaviour(b)";
        for (const auto& v : decomposition_results.variables) {
          os << ",\nmfront_get_integration_variables_derivatives_" << v.name
             << "(" << v.name << "_argument)";
        }
        os << "\n,mfront_local_rhs(mfront_rhs_argument)\n"
           << "{}\n";
        for (std::size_t i = 0; i != isvs.size(); ++i) {
          os << "TFEL_HOST_DEVICE void operator()(";
          for (std::size_t i2 = 0; i2 <= i;) {
            const auto& v = isvs[i2];
            os << getDerivativeTypeHolder(v, givd) << "& "
               << "integration_variable_derivative_d" << v.name << "_dd"
               << givd.name;
            if (++i2 <= i) {
              os << ",\n";
            }
          }
          os << "){\n"
             << rhs_type << " mfront_local_lhs(-(this->mfront_local_rhs));\n"
             << "auto mfront_substitution_success = true;\n";
          write_rows_scaling("mfront_local_lhs", nc, "f",
                             "/=", "this->behaviour.");
          auto local_decomposition_results = decomposition_results;
          local_decomposition_results.matrix = "this->behaviour.jacobian";
          local_decomposition_results.variables.clear();
          for (const auto& v : decomposition_results.variables) {
            auto nv = v;
            nv.name =
                "this->mfront_get_integration_variables_derivatives_" + v.name;
            local_decomposition_results.variables.insert(nv);
          }
          this->linear_solver.writeLinearSystemSubstitution(
              os, local_decomposition_results,
              {.returned_value = "mfront_substitution_success",
               .rhs = "mfront_local_lhs",
               .rhs_column_size = nc.asString()});
          os << "if(!mfront_substitution_success){\n"
             << "this->mfront_success = false;\n"
             << "}\n";
          write_rows_scaling("mfront_local_lhs", nc, "",
                             "*=", "this->behaviour.");
          auto cr = SupportedTypes::TypeSize{};  // current row
          for (std::size_t i2 = 0; i2 <= i; ++i2) {
            const auto& v = isvs[i2];
            auto derivative_view = DerivativeViewDescription{};
            derivative_view.derivative_name =
                "integration_variable_derivative_d" + v.name + "_dd" +
                givd.name + "_view";
            derivative_view.matrix_name = "mfront_local_lhs";
            derivative_view.first_variable = v;
            derivative_view.second_variable = givd;
            derivative_view.matrix_number_of_rows = nivs;
            derivative_view.matrix_number_of_columns = nc;
            derivative_view.derivative_row_position = cr;
            derivative_view.derivative_column_position =
                SupportedTypes::TypeSize{};
            this->writeDerivativeView(os, derivative_view);
            // update the row position
            cr += mfront::getTypeSize(v);
            // assign the view to the ouptut derivatives
            if (v.arraySize == 1u) {
              os << "integration_variable_derivative_d" << v.name << "_dd"
                 << givd.name << " = integration_variable_derivative_d"
                 << v.name << "_dd" << givd.name << "_view;\n";
            } else {
              os << "for(typename " << rhs_type
                 << "::size_type mfront_local_idx = 0; mfront_local_idx !="
                 << v.arraySize << "; ++mfront_local_idx){\n"
                 << "integration_variable_derivative_d" << v.name << "_dd"
                 << givd.name
                 << "(mfront_local_idx) = integration_variable_derivative_d"
                 << v.name << "_dd" << givd.name << "_view(mfront_local_idx);"
                 << "}\n";
            }
          }
          os << "}\n";
        }
        os << "//! \\brief false if one of the calls failed\n"
           << "bool mfront_success = true;\n"
           << "private:\n"
           << this->bd.getClassName() << "& behaviour;\n";
        for (const auto& v : decomposition_results.variables) {
          os << "const " << v.type
             << "& mfront_get_integration_variables_derivatives_" << v.name
             << ";\n";
        }
        os << rhs_type << "& mfront_local_rhs;\n"
           << "};\n"
           << "GetIntegrationVariablesDerivatives_" << givd.name << " "
           << "getIntegrationVariablesDerivatives_" << givd.name << "(*this";
        for (const auto& v : decomposition_results.variables) {
          os << ", " << v.name;
        }
        os << " ," << m << ");\n";
        function_objects.push_back("getIntegrationVariablesDerivatives_" +
                                   givd.name);
      }
    }
    //
    BehaviourCodeGeneratorBase::writeBehaviourComputeTangentOperatorBody(os, h,
                                                                         n);
    for (const auto& f : function_objects) {
      os << "mfront_success = mfront_success && " << f << ".mfront_success;\n";
    }
  }  // end of writeBehaviourComputeTangentOperatorBody

  void ImplicitCodeGeneratorBase::writeComputePartialJacobianInvert(
      std::ostream& os, const Hypothesis h) const {
    this->checkBehaviourFile(os);
    //
    auto decomposition_results =
        this->linear_solver.getMatrixDecompositionResults(
            this->bd, this->solver, h, "this->jacobian");
    //
    const auto& d = this->bd.getBehaviourData(h);
    const auto& isvs = d.getIntegrationVariables();
    const auto n = mfront::getTypeSize(isvs);
    const auto v2 = VariableDescription{"StrainStensor", "\u03B5\u1D57\u1D52",
                                        "eto", 1u, 0u};
    // The columns of the inverse of the jacobian are either computed one
    // after the other in the vector `vect_e`, or by a single substitution
    // in the matrix `mfront_partial_jacobian_invert`.
    const auto simultaneous_substitutions =
        this->linear_solver.usesSimultaneousSubstitutions();
    // value of the row `r` of the column `mfront_idx` of the inverse of the
    // jacobian
    const auto value = [simultaneous_substitutions](const std::string& r) {
      if (simultaneous_substitutions) {
        return "mfront_partial_jacobian_invert(" + r + ", mfront_idx)";
      }
      return "vect_e(" + r + ")";
    };
    const auto uncoupled_columns = this->areUncoupledColumnsDetected(h);
    for (std::size_t i = 0; i != isvs.size(); ++i) {
      os << "[[nodiscard]] TFEL_HOST_DEVICE "
            "bool\ncomputePartialJacobianInvert(";
      for (const auto& v : decomposition_results.variables) {
        os << "const " << v.type << "& " << v.name << ",\n";
      }
      for (std::size_t i2 = 0; i2 <= i;) {
        const auto& v = isvs[i2];
        os << getDerivativeTypeHolder(v, v2) << "& ";
        os << "partial_jacobian_" << v.name;
        if (++i2 <= i) {
          os << ",\n";
        }
      }
      os << ")\n"
         << "{\n"
         << "using namespace tfel::math;\n";
      if (simultaneous_substitutions) {
        os << "tmatrix<" << n << ", StensorSize, NumericType> "
           << "mfront_partial_jacobian_invert(tfel::math::uninitialized);\n"
           << "auto mfront_jacobian_substitution_success = true;\n";
        if (uncoupled_columns) {
          os << "#ifndef TFEL_DEVICE_CODE\n"
             << "if(this->mfront_uncoupled_columns){\n"
             << "for(ushort mfront_idx = 0; mfront_idx != " << n
             << "; ++mfront_idx){\n"
             << "for(ushort mfront_idx2 = 0; mfront_idx2 != StensorSize; "
             << "++mfront_idx2){\n"
             << "mfront_partial_jacobian_invert(mfront_idx, mfront_idx2) = "
             << "NumericType(mfront_idx == mfront_idx2 ? 1 : 0);\n"
             << "}\n"
             << "}\n"
             << "} else\n"
             << "#endif /* TFEL_DEVICE_CODE */\n"
             << "{\n";
        }
        this->linear_solver.writeIdentityColumnsSubstitution(
            os, decomposition_results,
            {.returned_value = "mfront_jacobian_substitution_success",
             .rhs = "mfront_partial_jacobian_invert",
             .rhs_column_size = "StensorSize"});
        if (uncoupled_columns) {
          os << "}\n";
        }
        os << "if(!mfront_jacobian_substitution_success){\n"
           << "return false;\n"
           << "}\n"
           << "for(ushort mfront_idx=0; mfront_idx !=StensorSize; "
              "++mfront_idx){\n";
      } else {
        os << "for(ushort mfront_idx=0; mfront_idx !=StensorSize; "
              "++mfront_idx){\n"
           << "tvector<" << n << ", NumericType> vect_e(NumericType(0));\n"
           << "vect_e(mfront_idx) = NumericType(1);\n";
        os << "auto mfront_jacobian_substitution_success = true;\n";
        if (uncoupled_columns) {
          os << "#ifndef TFEL_DEVICE_CODE\n"
             << "if(!this->mfront_uncoupled_columns)\n"
             << "#endif /* TFEL_DEVICE_CODE */\n"
             << "{\n";
        }
        this->linear_solver.writeLinearSystemSubstitution(
            os, decomposition_results,
            {.returned_value = "mfront_jacobian_substitution_success",
             .rhs = "vect_e",
             .rhs_column_size = n.asString()});
        if (uncoupled_columns) {
          os << "}\n";
        }
        os << "if(!mfront_jacobian_substitution_success){\n"
           << "return false;\n"
           << "}\n";
      }
      SupportedTypes::TypeSize n2;
      for (std::size_t i2 = 0; i2 <= i; ++i2) {
        const auto& v = d.getIntegrationVariables()[i2];
        const auto flag = SupportedTypes::getTypeFlag(v.type);
        if (flag == SupportedTypes::SCALAR) {
          if (v.arraySize == 1u) {
            os << "partial_jacobian_" << v.name
               << "(mfront_idx)=" << value(n2.asString()) << ";\n";
          } else {
            os << "for(ushort mfront_idx2=0; mfront_idx2!=" << v.arraySize
               << "; ++mfront_idx2){\n"
               << "partial_jacobian_" << v.name << "(mfront_idx2)(mfront_idx)="
               << value(n2.asString() + "+mfront_idx2") << ";\n"
               << "}\n";
          }
          n2 += SupportedTypes::getTypeSize(v.type, v.arraySize);
        } else if ((flag == SupportedTypes::TVECTOR) ||
                   (flag == SupportedTypes::STENSOR) ||
                   (flag == SupportedTypes::TENSOR)) {
          const auto size = SupportedTypes::getTypeSize(v.type, 1u);
          if (v.arraySize == 1u) {
            os << "for(ushort mfront_idx2=0; mfront_idx2!=" << size
               << "; ++mfront_idx2){\n"
               << "partial_jacobian_" << v.name << "(mfront_idx2,mfront_idx)="
               << value(n2.isNull() ? std::string("mfront_idx2")
                                    : n2.asString() + "+mfront_idx2")
               << ";\n"
               << "}\n";
          } else {
            os << "for(ushort mfront_idx2=0; mfront_idx2!=" << v.arraySize
               << "; ++mfront_idx2){\n"
               << "for(ushort mfront_idx3=0; mfront_idx3!= " << size
               << "; ++mfront_idx3){\n"
               << "partial_jacobian_" << v.name
               << "(mfront_idx2)(mfront_idx3,mfront_idx) = "
               << value(n2.asString() + "+ mfront_idx3 + mfront_idx2 * " +
                        size.asString())
               << ";\n"
               << "}\n"
               << "}\n";
          }
          n2 += SupportedTypes::getTypeSize(v.type, v.arraySize);
        } else {
          this->throwRuntimeError(
              "ImplicitCodeGeneratorBase::writeComputePartialJacobianInvert",
              "internal error, tag unsupported");
        }
      }
      os << "}\n";
      for (std::size_t i2 = 0; i2 <= i; ++i2) {
        const auto& v = d.getIntegrationVariables()[i2];
        if (this->bd.hasAttribute(h, v.name + "_normalisation_factor")) {
          const auto& nf = this->bd.getAttribute<std::string>(
              h, v.name + "_normalisation_factor");
          os << "partial_jacobian_" << v.name << " *= " << nf << ";\n";
        }
        if (this->bd.hasAttribute(
                h, 'f' + isvs[0].name + "_normalisation_factor")) {
          const auto& fnf = this->bd.getAttribute<std::string>(
              h, 'f' + isvs[0].name + "_normalisation_factor");
          os << "partial_jacobian_" << v.name << " /= " << fnf << ";\n";
        }
      }
      os << "return true;\n"
         << "}\n\n";
    }
  }  // end of writeComputePartialJacobianInvert

  void ImplicitCodeGeneratorBase::writeComputeNumericalJacobian(
      std::ostream& os, const Hypothesis h) const {
    const auto& d = this->bd.getBehaviourData(h);
    const auto n = d.getIntegrationVariables().getTypeSize();
    // the code blocks can't modify the jacobian if it is entirely numerical
    const auto save_jacobian = !this->solver.requiresNumericalJacobian();
    // the `@ProcessNewCorrection` code block may use the variables computed by
    // the `@Integrator` code block
    const auto process_new_correction =
        this->bd.hasCode(h, BehaviourData::ProcessNewCorrection);
    // multiplying by the inverse of the perturbation is faster, but modifies
    // the results
    const auto divide =
        getEffectiveCompatibilityMode(this->bd) <= CompatibilityMode::v5_2_0;
    this->checkBehaviourFile(os);
    os << "/*!\n"
       << " * \\brief compute a numerical approximation of the jacobian by a\n"
       << " * centered finite difference. If the evaluation of the residual\n"
       << " * fails for one of the two perturbed estimates, a one-sided\n"
       << " * difference based on the other one and on the residual at the\n"
       << " * current estimate (`fzeros`) is used.\n"
       << " *\n"
       << " * The residual is evaluated at one place only, as this code is\n"
       << " * generally inlined.\n"
       << " * \\return false if the evaluation of the residual fails for both\n"
       << " * perturbed estimates of an unknown.\n"
       << " * \\param[out] njacobian: numerical approximation of the jacobian\n"
       << " * \\param[in] mfront_evaluate: if true, the residual is finally\n"
       << " * evaluated at the current estimate, which restores all the\n"
       << " * variables computed by the code blocks. Otherwise, only the\n"
       << " * variables depending on the current estimate are restored.\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool computeNumericalJacobian("
       << "tfel::math::tmatrix<" << n << "," << n
       << ", NumericType>& njacobian,\n"
       << "[[maybe_unused]] const bool mfront_evaluate = false)\n"
       << "{\n"
       << "using namespace std;\n"
       << "using namespace tfel::math;\n"
       << "constexpr auto mfront_n = static_cast<ushort>(" << n << ");\n"
       << "const tvector<" << n << ", NumericType> tzeros(this->zeros);\n"
       << "const tvector<" << n << ", NumericType> tfzeros(this->fzeros);\n"
       << "tvector<" << n << ", NumericType> tfzeros2(tfzeros);\n";
    if (save_jacobian) {
      os << "// the evaluations of the residual modify the jacobian\n"
         << "const auto tjacobian = this->jacobian;\n";
    }
    os << "auto mfront_success = true;\n"
       << "auto mfront_backward_evaluation = false;\n"
       << "const auto mfront_evaluations = static_cast<ushort>("
       << (process_new_correction ? "2 * mfront_n + 1"
                                  : "2 * mfront_n + (mfront_evaluate ? 1 : 0)")
       << ");\n"
       << "for(ushort mfront_idx = 0; mfront_idx != mfront_evaluations; "
       << "++mfront_idx){\n"
       << "const auto mfront_column = static_cast<ushort>(mfront_idx / 2);\n"
       << "const auto mfront_is_backward = mfront_idx % 2 == 0;\n"
       << "if(mfront_column != mfront_n){\n"
       << "this->zeros(mfront_column) += mfront_is_backward ? "
       << "-(this->numerical_jacobian_epsilon) : "
       << "this->numerical_jacobian_epsilon;\n"
       << "}\n"
       << "const auto mfront_evaluation = this->evaluateImplicitSystem(true);\n"
       << "if(mfront_column == mfront_n){\n"
       << "break;\n"
       << "}\n"
       << "this->zeros = tzeros;\n"
       << "if(mfront_is_backward){\n"
       << "mfront_backward_evaluation = mfront_evaluation;\n"
       << "tfzeros2 = this->fzeros;\n"
       << "} else if((mfront_backward_evaluation) || (mfront_evaluation)){\n"
       << "const auto mfront_w = NumericType" << (divide ? "" : "(1) / ")
       << "(((mfront_backward_evaluation) && (mfront_evaluation)) ? "
       << "2 * (this->numerical_jacobian_epsilon) : "
       << "this->numerical_jacobian_epsilon);\n"
       << "for(ushort mfront_idx2 = 0; mfront_idx2 != mfront_n; "
       << "++mfront_idx2){\n"
       << "const auto mfront_f = mfront_evaluation ? "
       << "this->fzeros(mfront_idx2) : tfzeros(mfront_idx2);\n"
       << "const auto mfront_f2 = mfront_backward_evaluation ? "
       << "tfzeros2(mfront_idx2) : tfzeros(mfront_idx2);\n"
       << "njacobian(mfront_idx2,mfront_column) = "
       << "(mfront_f - mfront_f2) " << (divide ? "/" : "*") << " mfront_w;\n"
       << "}\n"
       << "} else {\n"
       << "mfront_success = false;\n"
       << (process_new_correction ? "// go to the final evaluation\n"
                                    "mfront_idx = 2 * mfront_n - 1;\n"
                                  : "break;\n")
       << "}\n"
       << "}\n";
    if (!process_new_correction) {
      os << "if((!mfront_evaluate) || (!mfront_success)){\n";
      NonLinearSystemSolverBase::writeRestoreVariablesOfTheCurrentEstimate(
          os, this->bd, h);
      os << "}\n";
    }
    os << "this->fzeros = tfzeros;\n";
    if (save_jacobian) {
      os << "if(&njacobian != &(this->jacobian)){\n"
         << "this->jacobian = tjacobian;\n"
         << "}\n";
    }
    os << "return mfront_success;\n"
       << "}\n\n";
  }  // end of writeComputeNumericalJacobian

  void ImplicitCodeGeneratorBase::writeBehaviourIntegrator(
      std::ostream& os, const Hypothesis h) const {
    const auto btype = this->bd.getBehaviourTypeFlag();
    const auto& d = this->bd.getBehaviourData(h);
    const auto n2 = mfront::getTypeSize(d.getIntegrationVariables());
    this->checkBehaviourFile(os);
    const auto uses_final_state = this->isFinalStateUsedAsInitialEstimate(h);
    if ((!uses_final_state) && (getVerboseMode() >= VERBOSE_LEVEL1) &&
        (this->bd.getAttribute<bool>(
            BehaviourDescription::useFinalStateAsInitialEstimate, false))) {
      getLogStream()
          << "ImplicitCodeGeneratorBase::writeBehaviourIntegrator: the '"
          << BehaviourDescription::useFinalStateAsInitialEstimate
          << "' option has no effect, because of the algorithm used, of the "
          << "initial estimate computed by the behaviour or of the "
          << "'@ProcessNewCorrection' code block\n";
    }
    const auto smflag = (this->bd.hasAttribute(
                            h, BehaviourData::hasConsistentTangentOperator)) ||
                                (!this->bd.getTangentOperatorBlocks().empty())
                            ? "const SMFlag smflag"
                            : "const SMFlag";
    if (uses_final_state) {
      os << "/*!\n"
         << " * \\brief Integrate behaviour law over the time step\n"
         << " */\n"
         << "[[nodiscard]] TFEL_HOST_DEVICE IntegrationResult "
         << "integrate(const SMFlag smflag,const SMType smt) final{\n"
         << "return this->integrate(smflag, smt, nullptr, nullptr);\n"
         << "} // end of integrate\n\n";
    }
    os << "/*!\n"
       << " * \\brief Integrate behaviour law over the time step\n";
    if (uses_final_state) {
      os << " * \\param[in] mfront_initial_state: state variables at the "
         << "beginning of the time step\n"
         << " * \\param[in] mfront_final_state: estimate of the state "
         << "variables at the end of the time step, or a null pointer\n";
    }
    os << " */\n"
       << "[[nodiscard]] TFEL_HOST_DEVICE IntegrationResult integrate("
       << smflag << ",const SMType smt";
    if (uses_final_state) {
      os << ",\nconst NumericType* const mfront_initial_state"
         << ",\nconst NumericType* const mfront_final_state){\n";
    } else {
      os << ") final{\n";
    }
    os << "using namespace std;\n";
    os << "using namespace tfel::math;\n";
    writeMaterialLaws(os, this->bd.getMaterialLaws());
    os << "this->stiffness_matrix_type = smt;" << '\n';
    if (!this->bd.getTangentOperatorBlocks().empty()) {
      if ((this->bd.getBehaviourType() ==
           BehaviourDescription::STANDARDSTRAINBASEDBEHAVIOUR) ||
          (this->bd.getBehaviourType() ==
           BehaviourDescription::COHESIVEZONEMODEL) ||
          (this->bd.getBehaviourType() ==
           BehaviourDescription::GENERALBEHAVIOUR)) {
        if (this->bd.useQt()) {
          os << "tfel::raise_if(smflag!=MechanicalBehaviour<" << btype
             << ",hypothesis, NumericType, use_qt>::STANDARDTANGENTOPERATOR,\n"
             << "\"invalid tangent operator flag\");\n";
        } else {
          os << "tfel::raise_if(smflag!=MechanicalBehaviour<" << btype
             << ",hypothesis, NumericType, false>::STANDARDTANGENTOPERATOR,\n"
             << "\"invalid tangent operator flag\");\n";
        }
      }
    }
    const auto is_predictor_revocable = this->isPredictorRevocable(h);
    if ((this->bd.hasCode(h, BehaviourData::ComputePredictor)) &&
        ((!is_predictor_revocable) || (this->canInitialEstimateBeRevoked(h)))) {
      if (is_predictor_revocable) {
        for (const auto& s : getStatuses(d)) {
          os << "this->mfront_initial_" << s.name << " = this->" << s.name
             << ";\n";
        }
      }
      os << this->bd.getCode(h, BehaviourData::ComputePredictor) << '\n';
      // correct prediction to take into account normalisation factors
      for (const auto& v : d.getIntegrationVariables()) {
        if (this->bd.hasAttribute(h, v.name + "_normalisation_factor")) {
          const auto& nf = this->bd.getAttribute<std::string>(
              h, v.name + "_normalisation_factor");
          os << "this->d" << v.name << " /= " << nf << ";\n";
        }
      }
    }
    if (uses_final_state) {
      this->writeInitialEstimateFromFinalState(os, h);
    }
    if (this->bd.getAttribute(BehaviourData::profiling, false)) {
      writeStandardPerformanceProfilingBegin(os, this->bd.getClassName(),
                                             BehaviourData::Integrator);
    }
    this->solver.initializeNumericalParameters(os, this->bd, h);
    os << "if(!this->solveNonLinearSystem()){\n";
    if (this->bd.useQt()) {
      os << "return MechanicalBehaviour<" << btype
         << ",hypothesis, NumericType, use_qt>::FAILURE;\n";
    } else {
      os << "return MechanicalBehaviour<" << btype
         << ",hypothesis, NumericType, false>::FAILURE;\n";
    }
    os << "}\n";
    // the numerical jacobian of the converged point is only computed if it is
    // used by the tangent operator
    if (const auto c = this->getJacobianUseCondition(h); c.has_value()) {
      os << "if (" << *c << "){\n";
      if (!this->isJacobianDecompositionShared(h)) {
        os << "if(!this->updateOrCheckJacobian()){\n";
        if (this->bd.useQt()) {
          os << "return MechanicalBehaviour<" << btype
             << ",hypothesis, NumericType, use_qt>::FAILURE;\n";
        } else {
          os << "return MechanicalBehaviour<" << btype
             << ",hypothesis, NumericType, false>::FAILURE;\n";
        }
        os << "}\n";
      }
      if ((!this->solver.requiresNumericalJacobian()) &&
          ((d.hasAttribute(BehaviourData::numericallyComputedJacobianBlocks)) ||
           (this->bd.getAttribute(h, BehaviourData::compareToNumericalJacobian,
                                  false)))) {
        os << "// restore the variables computed by the code blocks, which "
              "were\n"
           << "// evaluated for perturbed estimates\n"
           << "const auto mfront_jacobian = this->jacobian;\n"
           << "static_cast<void>(this->evaluateImplicitSystem(true));\n"
           << "this->jacobian = mfront_jacobian;\n";
      }
      os << "}\n";
    }
    if (this->bd.getAttribute(BehaviourData::profiling, false)) {
      writeStandardPerformanceProfilingEnd(os);
    }
    for (const auto& v : d.getIntegrationVariables()) {
      if (this->bd.hasAttribute(h, v.name + "_normalisation_factor")) {
        const auto& nf = this->bd.getAttribute<std::string>(
            h, v.name + "_normalisation_factor");
        os << "this->d" << v.name << " *= " << nf << ";\n";
      }
    }
    os << "this->updateIntegrationVariables();\n";
    os << "this->updateStateVariables();\n";
    NonLinearSystemSolverBase::writeStateVariablesPhysicalBoundsCorrection(
        os, this->bd, h);
    if (this->bd.hasCode(h, BehaviourData::ComputeFinalThermodynamicForces)) {
      os << "this->computeFinalThermodynamicForces();\n";
    }
    os << "if(!this->updateAuxiliaryStateVariables()){\n";
    if (this->bd.useQt()) {
      os << "return MechanicalBehaviour<" << btype
         << ",hypothesis, NumericType, use_qt>::FAILURE;\n";
    } else {
      os << "return MechanicalBehaviour<" << btype
         << ",hypothesis, NumericType, false>::FAILURE;\n";
    }
    os << "}\n";
    if (!areRuntimeChecksDisabled(this->bd)) {
      for (const auto& v : d.getPersistentVariables()) {
        this->writePhysicalBoundsChecks(os, v, false);
      }
      for (const auto& v : d.getPersistentVariables()) {
        this->writeBoundsChecks(os, v, false);
      }
    }
    if (!this->bd.getTangentOperatorBlocks().empty()) {
      os << "if(smt!=NOSTIFFNESSREQUESTED){\n";
      if (this->bd.hasAttribute(h,
                                BehaviourData::hasConsistentTangentOperator)) {
        if (this->bd.getBehaviourType() ==
            BehaviourDescription::STANDARDFINITESTRAINBEHAVIOUR) {
          os << "if(!this->computeConsistentTangentOperator(smflag,smt)){\n";
        } else {
          os << "if(!this->computeConsistentTangentOperator(smt)){\n";
        }
        if (this->bd.useQt()) {
          os << "return MechanicalBehaviour<" << btype
             << ",hypothesis, NumericType, use_qt>::FAILURE;\n";
        } else {
          os << "return MechanicalBehaviour<" << btype
             << ",hypothesis, NumericType, false>::FAILURE;\n";
        }
        os << "}\n";
      } else {
        os << "string msg(\"" << this->bd.getClassName()
           << "::integrate : \");\n";
        os << "msg +=\"unimplemented feature\";\n";
        os << "throw(runtime_error(msg));\n";
      }
      os << "}\n";
    }
    if (this->bd.useQt()) {
      os << "return MechanicalBehaviour<" << btype
         << ",hypothesis, NumericType, use_qt>::SUCCESS;\n";
    } else {
      os << "return MechanicalBehaviour<" << btype
         << ",hypothesis, NumericType, false>::SUCCESS;\n";
    }
    os << "} // end of " << this->bd.getClassName() << "::integrate\n\n";
    //
    if (uses_final_state) {
      os << "//! \\brief the resolution may start from the final state\n"
         << "static constexpr bool mfront_uses_final_state = true;\n";
    }
    if ((uses_final_state) ||
        ((is_predictor_revocable) && (this->canInitialEstimateBeRevoked(h)))) {
      os << "//! \\brief true if the initial estimate can be given up\n"
         << "bool mfront_is_initial_estimate_revocable = false;\n";
      const auto statuses = getStatuses(d);
      for (const auto& s : statuses) {
        os << "//! \\brief value of `" << s.name << "` before the resolution\n";
        this->writeVariableDeclaration(
            os, {s.type, "mfront_initial_" + s.name, s.arraySize, 0u}, "", "",
            false);
      }
      if (is_predictor_revocable) {
        os << "//! \\return true if the initial estimate must be corrected\n"
           << "TFEL_HOST_DEVICE constexpr bool "
           << "isInitialEstimateCorrectionRequired() const noexcept{\n"
           << "return false;\n"
           << "}\n";
      }
      os << "//! \\return true if the initial estimate can be given up\n"
         << "TFEL_HOST_DEVICE bool isInitialEstimateRevocable() const "
            "noexcept{\n"
         << "return this->mfront_is_initial_estimate_revocable;\n"
         << "}\n"
         << "//! \\brief start the resolution again from null increments\n"
         << "TFEL_HOST_DEVICE void revokeInitialEstimate() noexcept{\n"
         << "std::fill(this->zeros.begin(), this->zeros.end(), "
         << "NumericType(0));\n"
         << "this->mfront_is_initial_estimate_revocable = false;\n";
      for (const auto& s : statuses) {
        os << "this->" << s.name << " = this->mfront_initial_" << s.name
           << ";\n";
      }
      if (this->bd.hasCode(h, BehaviourData::RevokeInitialEstimate)) {
        os << this->bd.getCode(h, BehaviourData::RevokeInitialEstimate);
      }
      os << "}\n";
    }
    this->writeUpdateVariablesDependantOnCurrentEstimate(os, h);
    this->writeComputeResidual(os, h);
    //
    os << "//! \\return the norm of the residual\n"
       << "TFEL_HOST_DEVICE NumericType computeResidualNorm() {\n"
       << "return tfel::math::norm(this->fzeros) / (" << n2 << ");\n"
       << "}\n"
       << "/*!\n"
       << " * \\brief check the convergence of the method\n"
       << " * \\param[in] error: current error\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool checkConvergence(const NumericType error) {\n"
       << "auto converged = error < this->epsilon;\n";
    if (this->bd.hasCode(h, BehaviourData::AdditionalConvergenceChecks)) {
      os << "auto mfront_internals_converged = converged;\n"
         << "this->additionalConvergenceChecks(converged, error);\n"
         << "if((mfront_internals_converged) && (!converged)){\n"
         << "this->is_delta_zeros_defined = false;\n";
      if ((this->isFinalStateUsedAsInitialEstimate(h)) &&
          (!getAttribute(this->bd.getBehaviourData(h).getCodeBlock(
                             BehaviourData::AdditionalConvergenceChecks),
                         CodeBlock::uses_intermediate_solutions, false))) {
        os << "// a solution found from the final state is rejected: the\n"
           << "// resolution starts again\n"
           << "if(this->mfront_is_initial_estimate_revocable){\n"
           << "this->iter = this->revocable_estimate_iterMax;\n"
           << "}\n";
      }
      os << "}\n";
    }
    os << "return converged;\n"
       << "}\n"
       << "/*!\n"
       << " * \\brief update the jacobian matrix if required.\n"
       << " *\n"
       << " * This method can be used to compute the jacobian or part\n"
       << " * of the jacobian numerically. If the jacobian was computed\n"
       << " * in `computeResidual`, this method can be used to compare it\n"
       << " * to a numerical approximation.\n"
       << " *\n"
       << " * \\return false if the numerical part of the jacobian could\n"
       << " * not be computed.\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool updateOrCheckJacobian(){\n";
    if (this->solver.requiresNumericalJacobian()) {
      // Once the convergence is reached, the jacobian is computed for the
      // tangent operator. The last evaluation of the residual restores the
      // variables computed by the code blocks.
      os << "return this->computeNumericalJacobian(this->jacobian, "
         << "this->is_converged);\n";
    } else {
      NonLinearSystemSolverBase::writeEvaluateNumericallyComputedBlocks(
          os, this->bd, h);
      if (this->bd.getAttribute(h, BehaviourData::compareToNumericalJacobian,
                                false)) {
        os << "tfel::math::tmatrix<" << n2 << ", " << n2
           << ", NumericType> njacobian(tfel::math::uninitialized);\n";
        NonLinearSystemSolverBase::writeComparisonToNumericalJacobian(
            os, this->bd, h, "njacobian");
      }
      os << "return true;\n";
    }
    os << "}\n";
    auto limits = std::ostringstream{};
    NonLinearSystemSolverBase::writeLimitsOnIncrementValues(
        limits, this->bd, h, "this->delta_zeros");
    if (!limits.str().empty()) {
      // the limits are not applied when an estimate is divided by two
      os << "/*!\n"
         << " * \\brief compute a new correction and limit its amplitude\n"
         << " * \\return true on success\n"
         << " */\n"
         << "[[nodiscard]] TFEL_HOST_DEVICE bool computeNewCorrection()\n"
         << "{\n"
         << "if(!" << this->solver.getExternalAlgorithmClassName(this->bd, h)
         << "::computeNewCorrection()){\n"
         << "return false;\n"
         << "}\n"
         << limits.str() << "return true;\n"
         << "}\n";
    }
    os << "/*!\n"
       << " * \\brief method meant to set bounds on some components\n"
       << " * of the current Newton correction or to implement a line\n"
       << " * search.\n"
       << " */\n"
       << "TFEL_HOST_DEVICE void processNewCorrection()\n"
       << "{\n";
    if (this->bd.hasCode(h, BehaviourData::ProcessNewCorrection)) {
      os << "using namespace std;\n"
         << "using namespace tfel::math;\n"
         << "using std::vector;\n";
      writeMaterialLaws(os, this->bd.getMaterialLaws());
      writeVariablesOffsets(os, d.getIntegrationVariables());
      declareViewsFromArrayOfVariables(
          os, d.getIntegrationVariables(),
          [](const std::string& n) { return "delta_d" + n; },
          "this->delta_zeros", this->bd.useQt());
      // the code block shall treat the correction which is really applied
      NonLinearSystemSolverBase::
          writeLimitsOnIncrementValuesBasedOnStateVariablesPhysicalBounds(
              os, this->bd, h, true);
      os << this->bd.getCodeBlock(h, BehaviourData::ProcessNewCorrection).code
         << "\n";
      writeIgnoreVariablesOffsets(os, d.getIntegrationVariables());
      for (const auto& v : d.getIntegrationVariables()) {
        os << "static_cast<void>(delta_d" << v.name << ");\n";
      }
    }
    os << "}\n";
    if (this->bd.hasCode(h, BehaviourData::ProcessNewCorrection)) {
      os << "/*!\n"
         << " * \\brief restore the variables computed by the `@Integrator` "
            "code\n"
         << " * block, which `processNewCorrection` may use, after the failure "
            "of\n"
         << " * an evaluation\n"
         << " */\n"
         << "TFEL_HOST_DEVICE void processPreviousEstimate()\n"
         << "{\n"
         << "static_cast<void>(this->evaluateImplicitSystem(true));\n"
         << "}\n";
    }
    if (this->bd.hasCode(h, BehaviourData::RejectCurrentCorrection)) {
      os << "/*!\n"
         << " * \\brief method called when the current Newton is rejected\n"
         << " */\n"
         << "TFEL_HOST_DEVICE void rejectCurrentCorrection()\n"
         << "{\n"
         << "using namespace std;\n"
         << "using namespace tfel::math;\n"
         << "using std::vector;\n";
      writeMaterialLaws(os, this->bd.getMaterialLaws());
      writeVariablesOffsets(os, d.getIntegrationVariables());
      declareViewsFromArrayOfVariables(
          os, d.getIntegrationVariables(),
          [](const std::string& n) { return "delta_d" + n; },
          "this->delta_zeros", this->bd.useQt());
      os << this->bd.getCodeBlock(h, BehaviourData::RejectCurrentCorrection)
                .code
         << "\n";
      writeIgnoreVariablesOffsets(os, d.getIntegrationVariables());
      for (const auto& v : d.getIntegrationVariables()) {
        os << "static_cast<void>(delta_d" << v.name << ");\n";
      }
      os << "}\n";
    }
    std::ostringstream new_estimate;
    NonLinearSystemSolverBase::
        writeLimitsOnIncrementValuesBasedOnStateVariablesPhysicalBounds(
            new_estimate, this->bd, h, false);
    NonLinearSystemSolverBase::
        writeLimitsOnIncrementValuesBasedOnIntegrationVariablesIncrementsPhysicalBounds(
            new_estimate, this->bd, h);
    if (this->bd.hasCode(h, BehaviourData::ProcessNewEstimate)) {
      new_estimate
          << "// if this update fails, so does the evaluation of the residual\n"
          << "if(this->updateMaterialPropertiesDependantOnStateVariables()){\n"
          << "this->executeProcessNewEstimateCodeBlock(false);\n"
          << "}\n";
    }
    // the solver does not copy the estimate if this method is not defined
    if (!new_estimate.str().empty()) {
      os << "/*!\n"
         << " * \\brief method meant to process the new estimate.\n"
         << " *\n"
         << " * This method applies bounds on the new estimate and\n"
         << " * executes the `@ProcessNewEstimate` code block, if any.\n"
         << " */\n"
         << "TFEL_HOST_DEVICE void processNewEstimate(){\n"
         << new_estimate.str() << "}\n";
    }
    if (getDebugMode()) {
      os << "//! \\brief method called when the resolution begins\n"
         << "void reportBeginningOfResolution() const {\n"
         << "std::cout << '\\n' << \"" << this->bd.getClassName()
         << "::integrate() : beginning of resolution\\n\";\n"
         << "}\n"
         << "//! \\brief method called when the resolution succeeds\n"
         << "void reportSuccess() const {\n"
         << "std::cout << \"" << this->bd.getClassName()
         << "::integrate() : convergence after \" "
         << "<< this->iter << \" iterations\\n\\n\";\n"
         << "}\n"
         << "//! \\brief method called when the resolution fails\n"
         << "void reportFailure() const {\n"
         << "std::cout << \"" << this->bd.getClassName()
         << "::integrate() : no convergence after \" "
         << "<< this->iter << \" iterations\\n\\n\";\n"
         << "std::cout << *this << '\\n';\n"
         << "}\n"
         << "/*!\n"
         << " * \\brief method called with the evaluation of the\n"
         << " * residual failed.\n "
         << " */\n"
         << "void reportInvalidResidualEvaluation() const {"
         << "std::cout << '\\n' << \"" << this->bd.getClassName()
         << "::integrate() : computeFdF returned false or the norm of the "
         << "residual is not finite, dividing increment by "
         << "two\\n\\n\";\n"
         << "}\n"
         << "/*!\n"
         << " * \\brief method called when the computation of a new "
            "correction\n"
         << " * failed.\n"
         << " */\n"
         << "void reportNewCorrectionComputationFailure() const {\n"
         << "std::cout << '\\n' << \"" << this->bd.getClassName()
         << "::integrate(): failed to compute a new correction\";\n"
         << "}\n"
         << "/*!\n"
         << " * \\brief method called after a standard Newton step\n"
         << " * \\param[in] e: error\n"
         << " */\n"
         << "void reportStandardIteration(const NumericType error) const {\n"
         << "std::cout << \"" << this->bd.getClassName()
         << "::integrate() : iteration \" "
         << "<< this->iter << \" : \" << error << '\\n';\n"
         << "}\n";
    }
    os << "/*!\n"
       << " * \\brief solve linear system\n"
       << " * \\return true on success\n"
       << " * \\param[in] m: matrix\n"
       << " * \\param[in,out] v: right hand side on input, solution on output\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool solveLinearSystem("
       << "tfel::math::tmatrix<" << n2 << ", " << n2
       << ", NumericType>& mfront_matrix,"
       << "tfel::math::tvector<" << n2 << ", NumericType>& mfront_vector)";
    if (this->isJacobianDecompositionShared(h)) {
      os << " noexcept{\n";
      this->linear_solver.writeSharedLinearSystemResolution(
          os, mfront::getTypeSize(d.getIntegrationVariables()).asString(),
          "mfront_matrix", "mfront_vector", "this->mfront_permutation");
      os << "}\n"
         << "//! \\return true if the tangent operator uses the decomposition "
         << "of the jacobian\n"
         << "TFEL_HOST_DEVICE bool isJacobianDecompositionRequired() "
         << "noexcept{\n";
      if (this->areUncoupledColumnsDetected(h)) {
        os << "if (!(" << *(this->getJacobianUseCondition(h)) << ")){\n"
           << "return false;\n"
           << "}\n"
           << "#ifndef TFEL_DEVICE_CODE\n"
           << "this->mfront_uncoupled_columns = false;\n"
           << "for(ushort mfront_idx = 0; mfront_idx != " << n2
           << "; ++mfront_idx){\n"
           << "for(ushort mfront_idx2 = 0; mfront_idx2 != StensorSize; "
           << "++mfront_idx2){\n"
           << "const auto mfront_id = "
           << "NumericType(mfront_idx == mfront_idx2 ? 1 : 0);\n"
           << "if(tfel::math::ieee754::fpclassify("
           << "this->jacobian(mfront_idx, mfront_idx2) - mfront_id) "
           << "!= FP_ZERO){\n"
           << "return true;\n"
           << "}\n"
           << "}\n"
           << "}\n"
           << "this->mfront_uncoupled_columns = true;\n"
           << "return false;\n"
           << "#else /* TFEL_DEVICE_CODE */\n"
           << "// the points computed together wait for each other\n"
           << "return true;\n"
           << "#endif /* TFEL_DEVICE_CODE */\n";
      } else {
        os << "return " << *(this->getJacobianUseCondition(h)) << ";\n";
      }
      os << "}\n";
      this->writeComputeFdF(os, h);
      return;
    }
    os << "const noexcept{\n"
       << "auto mfront_success = true;\n";
    if (this->bd.getAttribute(BehaviourData::profiling, false)) {
      writeStandardPerformanceProfilingBegin(os, this->bd.getClassName(),
                                             "solveLinearSystem", "lu");
    }
    this->linear_solver.writeLinearSystemResolution(
        os, bd, this->solver, h,
        {.returned_value = "mfront_success",
         .matrix = "mfront_matrix",
         .rhs = "mfront_vector"});
    if (this->bd.getAttribute(BehaviourData::profiling, false)) {
      writeStandardPerformanceProfilingEnd(os);
    }
    os << "return mfront_success;\n"
       << "}\n";
    this->writeComputeFdF(os, h);
  }  // end of writeBehaviourIntegrator

  void
  ImplicitCodeGeneratorBase::writeUpdateVariablesDependantOnCurrentEstimate(
      std::ostream& os, const Hypothesis h) const {
    os << "/*!\n"
       << " * \\brief update the material properties depending on the state\n"
       << " * variables and, for a perturbed estimate, the variables computed\n"
       << " * by the `@ProcessNewEstimate` code block\n"
       << " * \\param[in] perturbatedSystemEvaluation: boolean stating if the\n"
       << " * unknowns are perturbed to compute the jacobian numerically\n"
       << " * \\return false if a variable is out of its bounds\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool updateVariablesDependantOnCurrentEstimate("
       << "[[maybe_unused]] const bool perturbatedSystemEvaluation){\n"
       << "if(!this->updateMaterialPropertiesDependantOnStateVariables()){\n"
       << "return false;\n"
       << "}\n";
    if (this->bd.hasCode(h, BehaviourData::ProcessNewEstimate)) {
      os << "if(perturbatedSystemEvaluation){\n"
         << "// the code block shall not modify the perturbed unknowns\n"
         << "const auto mfront_perturbed_zeros = this->zeros;\n"
         << "this->executeProcessNewEstimateCodeBlock(true);\n"
         << "this->zeros = mfront_perturbed_zeros;\n"
         << "}\n";
    }
    os << "return true;\n"
       << "}\n";
  }  // end of writeUpdateVariablesDependantOnCurrentEstimate

  //! \brief unknowns, or implicit equations, having a normalisation factor
  struct NormalisedRange {
    SupportedTypes::TypeSize begin;
    SupportedTypes::TypeSize end;
    std::string factor;
  };

  // `prefix` is empty for the unknowns and equal to "f" for the equations
  static std::vector<NormalisedRange> getNormalisedRanges(
      const BehaviourDescription& bd,
      const ImplicitCodeGeneratorBase::Hypothesis h,
      const std::string& prefix) {
    auto ranges = std::vector<NormalisedRange>{};
    auto begin = SupportedTypes::TypeSize{};
    for (const auto& v : bd.getBehaviourData(h).getIntegrationVariables()) {
      auto end = begin;
      end += mfront::getTypeSize(v);
      const auto a = prefix + v.name + "_normalisation_factor";
      if (bd.hasAttribute(h, a)) {
        ranges.push_back({begin, end, bd.getAttribute<std::string>(h, a)});
      }
      begin = end;
    }
    return ranges;
  }  // end of getNormalisedRanges

  void ImplicitCodeGeneratorBase::writeComputeResidual(
      std::ostream& os, const Hypothesis h) const {
    const auto n = mfront::getTypeSize(
        this->bd.getBehaviourData(h).getIntegrationVariables());
    const auto unknowns = getNormalisedRanges(this->bd, h, "");
    const auto equations = getNormalisedRanges(this->bd, h, "f");
    auto multiply = [](const std::string& f) { return " *= " + f + ";\n"; };
    auto divide = [](const std::string& f) {
      return " *= NumericType(1) / (" + f + ");\n";
    };
    auto write_vector_scaling = [&os](const std::string& v, const auto& ranges,
                                      const auto& scale) {
      for (const auto& r : ranges) {
        os << "for(ushort mfront_idx = " << r.begin
           << "; mfront_idx != " << r.end << "; ++mfront_idx){\n"
           << v << "(mfront_idx)" << scale(r.factor) << "}\n";
      }
    };
    auto write_jacobian_scaling = [&os, &n](const std::string& indexes,
                                            const auto& ranges,
                                            const auto& scale) {
      for (const auto& r : ranges) {
        os << "for(ushort mfront_idx = " << r.begin
           << "; mfront_idx != " << r.end << "; ++mfront_idx){\n"
           << "for(ushort mfront_idx2 = 0; mfront_idx2 != " << n
           << "; ++mfront_idx2){\n"
           << "this->jacobian(" << indexes << ")" << scale(r.factor) << "}\n"
           << "}\n";
      }
    };
    const auto row = std::string{"mfront_idx, mfront_idx2"};
    const auto column = std::string{"mfront_idx2, mfront_idx"};
    const auto has_analytical_jacobian =
        (this->solver.usesJacobian()) &&
        (!this->solver.requiresNumericalJacobian());
    const auto is_jacobian_reinitialised =
        this->solver
            .requiresJacobianToBeReinitialisedToIdentityAtEachIterations();
    os << "/*!\n"
       << " * \\brief compute the residual, and the jacobian if it is\n"
       << " * analytical\n"
       << " * \\param[in] perturbatedSystemEvaluation: boolean stating if the\n"
       << " * unknowns are perturbed to compute the jacobian numerically\n"
       << " * \\return false if the evaluation fails\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool evaluateImplicitSystem("
       << "const bool perturbatedSystemEvaluation){\n"
       << "if(!this->updateVariablesDependantOnCurrentEstimate("
       << "perturbatedSystemEvaluation)){\n"
       << "return false;\n"
       << "}\n";
    if (!unknowns.empty()) {
      os << "// the code blocks use the increments of the integration\n"
         << "// variables rather than the normalised unknowns\n"
         << "const auto mfront_unknowns = this->zeros;\n";
    }
    write_vector_scaling("this->zeros", unknowns, multiply);
    if ((has_analytical_jacobian) && (!is_jacobian_reinitialised)) {
      write_jacobian_scaling(row, equations, multiply);
      write_jacobian_scaling(column, unknowns, divide);
    }
    if (this->bd.hasCode(h, BehaviourData::ComputeThermodynamicForces)) {
      os << "this->computeThermodynamicForces();\n";
    }
    os << "const auto mfront_success = "
       << "this->computeFdF(perturbatedSystemEvaluation);\n";
    for (const auto& r : unknowns) {
      // an unknown is exactly restored if it was not modified
      os << "for(ushort mfront_idx = " << r.begin << "; mfront_idx != " << r.end
         << "; ++mfront_idx){\n"
         << "const auto mfront_increment = this->zeros(mfront_idx);\n"
         << "this->zeros(mfront_idx) = mfront_unknowns(mfront_idx);\n"
         << "if(tfel::math::ieee754::fpclassify(mfront_increment - "
         << "this->zeros(mfront_idx) * (" << r.factor << ")) != FP_ZERO){\n"
         << "this->zeros(mfront_idx) = mfront_increment / (" << r.factor
         << ");\n"
         << "}\n"
         << "}\n";
    }
    write_vector_scaling("this->fzeros", equations, divide);
    if (has_analytical_jacobian) {
      write_jacobian_scaling(row, equations, divide);
      write_jacobian_scaling(column, unknowns, multiply);
    }
    os << "if((mfront_success) && (perturbatedSystemEvaluation)){\n"
       << "return tfel::math::ieee754::isfinite("
       << "this->computeResidualNorm());\n"
       << "}\n"
       << "return mfront_success;\n"
       << "}\n"
       << "/*!\n"
       << " * \\brief compute the residual, and the jacobian if it is\n"
       << " * analytical, for the current estimate of the unknowns\n"
       << " * \\return false if the evaluation fails\n"
       << " */\n"
       << "TFEL_HOST_DEVICE bool computeResidual(){\n"
       << "return this->evaluateImplicitSystem(false);\n"
       << "}\n";
  }  // end of writeComputeResidual

  void ImplicitCodeGeneratorBase::writeComputeFdF(std::ostream& os,
                                                  const Hypothesis h) const {
    const auto& d = this->bd.getBehaviourData(h);
    os << "/*!\n"
       << "* \\brief compute fzeros and jacobian\n"
       << "*/\n"
       << "TFEL_HOST_DEVICE bool computeFdF(const bool "
          "perturbatedSystemEvaluation){\n"
       << "using namespace std;\n"
       << "using namespace tfel::math;\n"
       << "using std::vector;\n";
    if (this->bd.getAttribute(BehaviourData::profiling, false)) {
      writeStandardPerformanceProfiling(os, this->bd.getClassName(),
                                        "ComputeFdF");
    }
    writeMaterialLaws(os, this->bd.getMaterialLaws());
    os << "// silent compiler warning\n"
       << "static_cast<void>(perturbatedSystemEvaluation); \n";
    writeVariablesOffsets(os, d.getIntegrationVariables());
    declareViewsFromArrayOfVariables(
        os, d.getIntegrationVariables(),
        [](const std::string& n) { return "f" + n; }, "this->fzeros",
        this->bd.useQt());
    if ((this->solver.usesJacobian()) &&
        (!(this->solver.requiresNumericalJacobian()))) {
      auto n = SupportedTypes::TypeSize();
      for (const auto& v : d.getIntegrationVariables()) {
        auto n2 = SupportedTypes::TypeSize();
        for (const auto& v2 : d.getIntegrationVariables()) {
          if ((v.arraySize == 1u) && (v2.arraySize == 1u)) {
            os << "// derivative of residual f" << v.name
               << " with respect to variable " << v2.name << "\n"
               << NonLinearSystemSolverBase::getJacobianPart(v, v2, n, n2);
          }
          n2 += SupportedTypes::getTypeSize(v2.type, v2.arraySize);
        }
        n += SupportedTypes::getTypeSize(v.type, v.arraySize);
      }
    }
    if (this->solver
            .requiresJacobianToBeReinitialisedToIdentityAtEachIterations()) {
      os << "// setting jacobian to identity\n"
         << "std::fill(this->jacobian.begin(),this->jacobian.end(), "
            "NumericType(0))"
            ";\n"
         << "for(ushort mfront_idx = 0; mfront_idx != "
         << mfront::getTypeSize(d.getIntegrationVariables())
         << "; ++mfront_idx){\n"
         << "this->jacobian(mfront_idx, mfront_idx) = NumericType(1);\n"
         << "}\n";
    }
    os << "// setting f values to zeros\n"
       << "this->fzeros = this->zeros;\n"
       << this->bd.getCodeBlock(h, BehaviourData::Integrator).code << "\n";
    if ((this->solver.usesJacobian()) &&
        (!(this->solver.requiresNumericalJacobian()))) {
      for (const auto& v : d.getIntegrationVariables()) {
        for (const auto& v2 : d.getIntegrationVariables()) {
          if ((v.arraySize == 1u) && (v2.arraySize == 1u)) {
            os << "static_cast<void>(df" << v.name << "_dd" << v2.name
               << "); /* suppress potential warnings */\n";
          }
        }
      }
    }
    writeIgnoreVariablesOffsets(os, d.getIntegrationVariables());
    os << "return true;\n"
       << "}\n\n";
  }  // end of writeComputeFdF

  std::string
  ImplicitCodeGeneratorBase::getIntegrationVariablesIncrementsInitializers(
      const Hypothesis h) const {
    SupportedTypes::TypeSize n;
    std::ostringstream init;
    bool first = true;
    for (const auto& v :
         this->bd.getBehaviourData(h).getIntegrationVariables()) {
      const auto flag = SupportedTypes::getTypeFlag(v.type);
      if (!first) {
        init << ",\n";
      }
      if (v.arraySize == 1u) {
        if (flag == SupportedTypes::SCALAR) {
          init << "d" << v.name << "(this->zeros(" << n << "))";
        } else {
          init << "d" << v.name << "(tfel::math::map<" << v.type << ", " << n
               << ">(this->zeros))";
        }
      } else {
        init << "d" << v.name << "(tfel::math::map<" << v.arraySize << ", "
             << v.type << ", " << n << ">(this->zeros))";
      }
      n += SupportedTypes::getTypeSize(v.type, v.arraySize);
      first = false;
    }
    return init.str();
  }  // end of getIntegrationVariableIncrementsInitializers

  void
  ImplicitCodeGeneratorBase::writeBehaviourParserSpecificInitializeMethodPart(
      std::ostream& os, const Hypothesis h) const {
    this->solver.writeSpecificInitializeMethodPart(os, this->bd, h);
  }

  void ImplicitCodeGeneratorBase::writeBehaviourIntegrationVariablesIncrements(
      std::ostream& os, const Hypothesis h) const {
    const auto& d = this->bd.getBehaviourData(h);
    this->checkBehaviourFile(os);
    for (const auto& v : d.getIntegrationVariables()) {
      if (!getDebugMode()) {
        printLinePragma(os, v.lineNumber, this->fd.fileName);
      }
      if (v.arraySize == 1u) {
        if (SupportedTypes::getTypeFlag(v.type) == SupportedTypes::SCALAR) {
          if (this->bd.useQt()) {
            os << "tfel::math::scalar_view<" << v.type << "> "
               << "d" << v.name << ";\n";
          } else {
            os << "real& d" << v.name << ";\n";
          }
        } else {
          os << "tfel::math::View<" << v.type << "> d" << v.name << ";\n";
        }
      } else {
        os << "tfel::math::ViewsFixedSizeVector<" << v.type << ", ushort, "
           << v.arraySize << "> d" << v.name << ";\n";
      }
    }
    os << '\n';
  }

  ImplicitCodeGeneratorBase::~ImplicitCodeGeneratorBase() = default;

}  // end of namespace mfront
