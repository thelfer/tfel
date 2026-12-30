/*!
 * \file  mfront/src/NonLinearSystemSolverBase.cxx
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

#include <cmath>
#include <sstream>
#include <functional>
#include "TFEL/Raise.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/NonLinearSystemSolverBase.hxx"

namespace mfront {

  std::vector<std::string> NonLinearSystemSolverBase::getReservedNames() const {
    return {};
  }  // end of getMemberNames

  std::vector<std::string> NonLinearSystemSolverBase::getMemberNames() const {
    // iter, epsilon, iterMax, is_delta_zeros_defined, zeros, fzeros,
    // delta_zeros, jacobian are declared by ImplicitDSLBase
    return {};
  }  // end of getMemberNames

  void NonLinearSystemSolverBase::initializeNumericalParameters(
      std::ostream& os,
      const BehaviourDescription& bd,
      const Hypothesis h) const {
    const auto sn = this->getExternalAlgorithmClassName(bd, h);
    os << sn << "::epsilon = this->epsilon;\n"
       << sn << "::iterMax = this->iterMax;\n";
  }  // end of initializeNumericalParameters

  std::string NonLinearSystemSolverBase::buildExternalAlgorithmClassName(
      const BehaviourDescription& bd,
      const Hypothesis h,
      const std::string& n) {
    const auto hn = [&h]() -> std::string {
      if (h == tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS) {
        return "hypothesis";
      }
      return "ModellingHypothesis::" +
             tfel::material::ModellingHypothesis::toUpperCaseString(h);
    }();
    const auto hs =
        mfront::getTypeSize(bd.getBehaviourData(h).getIntegrationVariables())
            .asString({"ModellingHypothesisToSpaceDimension<" + hn + ">::value",
                       "ModellingHypothesisToStensorSize<" + hn + ">::value",
                       "ModellingHypothesisToTensorSize<" + hn + ">::value"});
    const auto cn =
        bd.useQt() ? bd.getClassName() + "<" + hn + ", NumericType, true>"
                   : bd.getClassName() + "<" + hn + ", NumericType, false>";
    return "tfel::math::" + n + "<" + hs + ", NumericType, " + cn + ">";
  }  // end of buildExternalAlgorithmClassName

  std::string NonLinearSystemSolverBase::getJacobianPart(
      const VariableDescription& v1,
      const VariableDescription& v2,
      const SupportedTypes::TypeSize& n,
      const SupportedTypes::TypeSize& n2,
      const std::string& j,
      const std::string& p) {
    std::ostringstream d;
    d << "auto&& " << p << "df" << v1.name << "_dd" << v2.name << " = "
      << "tfel::math::map_derivative<" << n << ", " << n2 << ", " << v1.type
      << ", " << v2.type << ">(" << j << ");\n";
    return d.str();
  }  // end of NonLinearSystemSolverBase::getJacobianPart

  std::pair<std::string, std::string>
  NonLinearSystemSolverBase::getJacobianBlockVariables(const BehaviourData& d,
                                                       const std::string& b) {
    auto symbol = [](const VariableDescription& v) {
      return v.symbolic_form.empty() ? v.name : v.symbolic_form;
    };
    // the names of the integration variables may contain underscores, so the
    // name of the block can't be split without knowing them
    for (const auto& v1 : d.getIntegrationVariables()) {
      for (const auto& v2 : d.getIntegrationVariables()) {
        if ((b == "df" + v1.name + "_dd" + v2.name) ||
            (b == "\u2202f" + symbol(v1) + "\u2215\u2202\u0394" + symbol(v2))) {
          return {v1.name, v2.name};
        }
      }
    }
    tfel::raise(
        "NonLinearSystemSolverBase::getJacobianBlockVariables: "
        "invalid jacobian block '" +
        b +
        "'. The derivative of an implicit equation with respect to the "
        "increment of an integration variable was expected ('dfX_ddY')");
  }  // end of getJacobianBlockVariables

  void NonLinearSystemSolverBase::writeRestoreVariablesOfTheCurrentEstimate(
      std::ostream& out, const BehaviourDescription& mb, const Hypothesis h) {
    // the `@ProcessNewCorrection` code block may use the variables computed by
    // the `@Integrator` code block
    const auto m = mb.hasCode(h, BehaviourData::ProcessNewCorrection)
                       ? "evaluateImplicitSystem"
                       : "updateVariablesDependantOnCurrentEstimate";
    out << "// restore the variables modified by the perturbed estimates\n"
        << "static_cast<void>(this->" << m << "(true));\n";
  }  // end of writeRestoreVariablesOfTheCurrentEstimate

  void NonLinearSystemSolverBase::writeEvaluateNumericallyComputedBlocks(
      std::ostream& out, const BehaviourDescription& mb, const Hypothesis h) {
    const auto& d = mb.getBehaviourData(h);
    if (!d.hasAttribute(BehaviourData::numericallyComputedJacobianBlocks)) {
      return;
    }
    // First sort blocks by column
    const auto blocs = [&d] {
      auto r = std::map<std::string, std::vector<std::string>>{};
      for (const auto& jb : d.getAttribute<std::vector<std::string>>(
               BehaviourData::numericallyComputedJacobianBlocks)) {
        const auto [v1, v2] = getJacobianBlockVariables(d, jb);
        r[v2].push_back(v1);
      }
      return r;
    }();
    const auto& ivs = d.getIntegrationVariables();
    const auto n = ivs.getTypeSize();
    out << "tfel::math::tmatrix<" << n << "," << n
        << ",real> tjacobian(this->jacobian);\n"
        << "tfel::math::tvector<" << n << ",real> tfzeros(this->fzeros);\n"
        << "tfel::math::tvector<" << n << ",real> zeros_safe(this->zeros);\n"
        << "auto mfront_success = true;\n";
    bool first = true;
    for (const auto& bloc : blocs) {
      auto getPositionAndSize = [&ivs](const std::string& v)
          -> std::pair<SupportedTypes::TypeSize, SupportedTypes::TypeSize> {
        auto ns = SupportedTypes::TypeSize{};
        for (const auto& iv : ivs) {
          const auto s = SupportedTypes::getTypeSize(iv.type, iv.arraySize);
          if (iv.name == v) {
            return {ns, s};
          }
          ns += s;
        }
        tfel::raise("no integration variable named '" + v + "'");
      };
      const auto pd = getPositionAndSize(bloc.first);
      auto update_jacobian = [&out, &bloc,
                              getPositionAndSize](const std::string& j) {
        // fzeros contain the new jacobian value
        for (const auto& v : bloc.second) {
          const auto pn = getPositionAndSize(v);
          if (pn.second.isOne()) {
            out << "tjacobian(" << pn.first << "," << j << ") = "
                << "this->fzeros[" << pn.first << "];\n";
          } else {
            const auto i = [&pn]() -> std::string {
              if (!pn.first.isNull()) {
                return to_string(pn.first) + "+idx2";
              }
              return "idx2";
            }();
            out << "for(unsigned short idx2 = 0; idx2!= " << pn.second
                << ";++idx2){\n"
                << "tjacobian(" << i << "," << j << ") = "
                << "this->fzeros[" << i << "];\n"
                << "}\n";
          }
        }
      };
      // if the evaluation of the residual fails for one of the two
      // perturbed estimates, a one-sided difference based on the other one
      // and on the residual at the current estimate is used
      auto compute_perturbation = [&out, &update_jacobian,
                                   &n](const std::string& j) {
        out << "if(mfront_success){\n"
            << "this->zeros(" << j
            << ") -= this->numerical_jacobian_epsilon;\n";
        out << "const auto mfront_backward_evaluation = "
               "this->evaluateImplicitSystem(true);\n"
            << "this->zeros = zeros_safe;\n"
            << "tfel::math::tvector<" << n << ",real> tfzeros2(this->fzeros);\n"
            << "this->zeros(" << j
            << ") += this->numerical_jacobian_epsilon;\n";
        out << "const auto mfront_forward_evaluation = "
               "this->evaluateImplicitSystem(true);\n"
            << "this->zeros  = zeros_safe;\n"
            << "if((mfront_backward_evaluation) && "
               "(mfront_forward_evaluation)){\n"
            << "this->fzeros = "
               "(this->fzeros-tfzeros2)/"
               "(2*(this->numerical_jacobian_epsilon));\n"
            << "} else if(mfront_forward_evaluation){\n"
            << "this->fzeros = "
               "(this->fzeros-tfzeros)/(this->numerical_jacobian_epsilon);\n"
            << "} else if(mfront_backward_evaluation){\n"
            << "this->fzeros = "
               "(tfzeros-tfzeros2)/(this->numerical_jacobian_epsilon);\n"
            << "} else {\n"
            << "mfront_success = false;\n"
            << "}\n"
            << "if(mfront_success){\n"
            << "// update jacobian\n";
        update_jacobian(j);
        out << "}\n"
            << "}\n";
      };
      if (!first) {
        out << "// restore residual values\n"
            << "this->fzeros = tfzeros;\n";
      }
      if (pd.second.isOne()) {
        out << "{\n";
        compute_perturbation(to_string(pd.first));
        out << "}\n";
      } else {
        out << "for(unsigned short idx = 0; idx!= " << pd.second
            << ";++idx){\n";
        if (!pd.first.isNull()) {
          compute_perturbation(to_string(pd.first) + "+idx");
        } else {
          compute_perturbation("idx");
        }
        out << "}\n";
      }
      first = false;
    }
    // the restoration may evaluate the residual, and thus modify the jacobian
    writeRestoreVariablesOfTheCurrentEstimate(out, mb, h);
    out << "// update jacobian\n"
        << "this->jacobian = tjacobian;\n"
        << "// restore residual values\n"
        << "this->fzeros = tfzeros;\n"
        << "if(!mfront_success){\n"
        << "return false;\n"
        << "}\n";
  }  // end of
     // NonLinearSystemSolverBase::writeEvaluateNumericallyComputedBlocks

  void NonLinearSystemSolverBase::writeComparisonToNumericalJacobian(
      std::ostream& out,
      const BehaviourDescription& mb,
      const Hypothesis h,
      const std::string& nj) {
    if (!mb.getAttribute(h, BehaviourData::compareToNumericalJacobian, false)) {
      return;
    }
    const auto& d = mb.getBehaviourData(h);
    out << "if(this->computeNumericalJacobian(" << nj << ")){\n"
        << "auto jacobian_error = real{};\n";
    auto n = SupportedTypes::TypeSize();
    for (const auto& v : d.getIntegrationVariables()) {
      if (v.arraySize == 1) {
        auto n2 = SupportedTypes::TypeSize();
        for (const auto& v2 : d.getIntegrationVariables()) {
          if ((v.arraySize == 1) && (v2.arraySize == 1)) {
            out << "// derivative of variable f" << v.name
                << " with respect to variable " << v2.name << "\n"
                << getJacobianPart(v, v2, n, n2)
                << "// numerical derivative of variable f" << v.name
                << " with respect to variable " << v2.name << "\n"
                << getJacobianPart(v, v2, n, n2, nj, "n");
          }
          n2 += mb.getTypeSize(v2.type, v2.arraySize);
        }
      }
      n += mb.getTypeSize(v.type, v.arraySize);
    }
    for (const auto& v1 : d.getIntegrationVariables()) {
      for (const auto& v2 : d.getIntegrationVariables()) {
        const auto nv1 = mb.getTypeSize(v1.type, 1u);
        const auto nv2 = mb.getTypeSize(v2.type, 1u);
        out << "jacobian_error=" << nv1 << "*" << nv2 << "*"
            << "(this->jacobianComparisonCriterion)"
            << ";\n";
        if ((v1.arraySize == 1u) && (v2.arraySize == 1u)) {
          out << "if(!(tfel::math::base_type_cast(tfel::math::abs("
              << "df" << v1.name << "_dd" << v2.name << "-"
              << "ndf" << v1.name << "_dd" << v2.name
              << ")) <= jacobian_error))\n"
              << "{\n"
              << "std::cout << tfel::math::abs("
              << "df" << v1.name << "_dd" << v2.name << "-"
              << "ndf" << v1.name << "_dd" << v2.name
              << ") << \" \" << jacobian_error << '\\n';\n"
              << "std::cout << \"df" << v1.name << "_dd" << v2.name
              << " :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << " << '\\n';\n"
              << "std::cout << \"ndf" << v1.name << "_dd" << v2.name
              << " :\\n\" << "
              << "ndf" << v1.name << "_dd" << v2.name << " << '\\n';\n"
              << "std::cout << \"df" << v1.name << "_dd" << v2.name << " - ndf"
              << v1.name << "_dd" << v2.name << " :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << "-"
              << "ndf" << v1.name << "_dd" << v2.name << " << '\\n';\n"
              << "std::cout << '\\n';\n"
              << "}\n";
        } else if (((v1.arraySize != 1u) && (v2.arraySize == 1u)) ||
                   ((v2.arraySize != 1u) && (v1.arraySize == 1u))) {
          const auto asize = (v1.arraySize != 1u) ? v1.arraySize : v2.arraySize;
          out << "for(unsigned short idx=0;idx!=" << asize << ";++idx){\n"
              << "if(!(tfel::math::base_type_cast(tfel::math::abs("
              << "df" << v1.name << "_dd" << v2.name << "(idx)-"
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx))) <= jacobian_error))\n"
              << "{\n"
              << "std::cout << tfel::math::abs("
              << "df" << v1.name << "_dd" << v2.name << "(idx)-"
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx)) << \" \" << jacobian_error << '\\n';\n"
              << "std::cout << \"df" << v1.name << "_dd" << v2.name
              << "(\" << idx << \") :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << "(idx) << '\\n';\n"
              << "std::cout << \"ndf" << v1.name << "_dd" << v2.name
              << "(\" << idx << \") :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx) << '\\n';\n"
              << "std::cout << \"df" << v1.name << "_dd" << v2.name << " - ndf"
              << v1.name << "_dd" << v2.name << "(\" << idx << \") :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << "(idx) -"
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx) << '\\n';\n"
              << "std::cout << '\\n';\n"
              << "}\n"
              << "}\n";
        } else {
          out << "for(unsigned short idx=0;idx!=" << v1.arraySize
              << ";++idx){\n"
              << "for(unsigned short idx2=0;idx2!=" << v2.arraySize
              << ";++idx2){\n"
              << "if(!(tfel::math::base_type_cast(tfel::math::abs("
              << "df" << v1.name << "_dd" << v2.name << "(idx,idx2)-"
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx,idx2))) <= jacobian_error))\n"
              << "{\n"
              << "std::cout << tfel::math::abs("
              << "df" << v1.name << "_dd" << v2.name << "(idx,idx2)-"
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx,idx2)) << \" \" << jacobian_error << '\\n';\n"
              << "std::cout << \"df" << v1.name << "_dd" << v2.name
              << "(\" << idx << \",\" << idx2 << \") :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << "(idx,idx2) << '\\n';\n"
              << "std::cout << \"ndf" << v1.name << "_dd" << v2.name
              << "(\" << idx << \",\" << idx2 << \") :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx,idx2) << '\\n';\n"
              << "std::cout << \"df" << v1.name << "_dd" << v2.name << " - ndf"
              << v1.name << "_dd" << v2.name
              << "(\" << idx << \",\" << idx2 << \") :\\n\" << "
              << "df" << v1.name << "_dd" << v2.name << "(idx,idx2) -"
              << "df" << v1.name << "_dd" << v2.name << "(" << nj
              << ",idx,idx2) << '\\n';\n"
              << "std::cout << '\\n';\n"
              << "}\n"
              << "}\n"
              << "}\n";
        }
      }
    }
    out << "} else {\n"
        << "std::cout << \"the jacobian can't be compared to its numerical \"\n"
        << "\"approximation, whose computation failed\\n\";\n"
        << "}\n";
  }  // end of writeComparisonToNumericalJacobian

  void NonLinearSystemSolverBase::writeLimitsOnIncrementValues(
      std::ostream& out,
      const BehaviourDescription& mb,
      const Hypothesis h,
      const std::string& v) {
    const auto& d = mb.getBehaviourData(h);
    SupportedTypes::TypeSize n;
    for (const auto& iv : d.getIntegrationVariables()) {
      const auto nv = mb.getTypeSize(iv.type, iv.arraySize);
      const auto global_limit =
          std::string{"maximum_increment_value_per_iteration"};
      const auto specific_limit = iv.name + "_" + global_limit;
      if ((mb.hasParameter(h, specific_limit)) ||
          (mb.hasParameter(h, global_limit))) {
        auto limit =
            "this->" + (mb.hasParameter(h, specific_limit) ? specific_limit
                                                           : global_limit);
        if (mb.hasAttribute(h, iv.name + "_normalisation_factor")) {
          limit = "(" + limit + ")/(" +
                  mb.getAttribute<std::string>(
                      h, iv.name + "_normalisation_factor") +
                  ")";
        }
        const auto vi = v + "[" + to_string(n) + "+idx]";
        out << "for(unsigned short idx = 0; idx!=" << nv << ";++idx){\n"
            << "if(std::abs(" << vi << ")>" << limit << "){\n"
            << "if(" << vi << "<0){\n"
            << vi << " = -" << limit << ";\n"
            << "} else {\n"
            << vi << " = " << limit << ";\n"
            << "}\n"
            << "}\n"
            << "}\n";
      }
      n += nv;
    }
  }  // end of NonLinearSystemSolverBase::writeLimitsOnIncrementValues

  //! \brief physical bound on a component of a state variable
  struct PhysicalBound {
    const VariableDescription& variable;
    //! \brief value of the component, without unit
    std::string value;
    //! \brief increment of the component, without unit
    std::string increment;
    //! \brief index of the associated unknown
    std::string index;
    long double bound;
    //! \brief '<' for a lower bound, '>' for an upper bound
    char op;
  };

  // call `f`, which writes the treatment of a physical bound of a state
  // variable, inside the loops on the arrays and on the components
  static void writePhysicalBoundsTreatment(
      std::ostream& out,
      const BehaviourDescription& mb,
      const NonLinearSystemSolverBase::Hypothesis h,
      const std::function<void(const PhysicalBound&)>& f) {
    const auto& d = mb.getBehaviourData(h);
    // treat a state variable or one element of an array of state variables,
    // whose index is given by `i`
    auto write_bounds = [&out, &mb, &f](const VariableDescription& v,
                                        const VariableBoundsDescription& b,
                                        const SupportedTypes::TypeSize& n,
                                        const std::string& i) {
      const auto vs = mb.getTypeSize(v.type, 1u);
      const auto element = v.name + (i.empty() ? "" : "[" + i + "]");
      const auto pos =
          to_string(n) + (i.empty() ? "" : "+" + to_string(vs) + "*" + i);
      auto write = [&b, &v, &f](const std::string& c, const std::string& zi) {
        const auto vi = "tfel::math::base_type_cast(this->" + c + ")";
        const auto dvi = "tfel::math::base_type_cast(this->d" + c + ")";
        if ((b.boundsType == VariableBoundsDescription::LOWER) ||
            (b.boundsType == VariableBoundsDescription::LOWERANDUPPER)) {
          f({v, vi, dvi, zi, b.lowerBound, '<'});
        }
        if ((b.boundsType == VariableBoundsDescription::UPPER) ||
            (b.boundsType == VariableBoundsDescription::LOWERANDUPPER)) {
          f({v, vi, dvi, zi, b.upperBound, '>'});
        }
      };
      if (mb.getTypeFlag(v.type) == SupportedTypes::SCALAR) {
        write(element, pos);
      } else if (b.component == -1) {
        out << "for(unsigned short idx2=0;idx2!=" << vs << ";++idx2){\n";
        write(element + "[idx2]", pos + "+idx2");
        out << "}\n";
      } else {
        // this component may not exist for all the modelling hypotheses
        const auto c = std::to_string(b.component);
        out << "if constexpr(" << c << "<" << vs << "){\n";
        write(element + "[" + c + "]", pos + "+" + c);
        out << "}\n";
      }
    };
    auto n = SupportedTypes::TypeSize{};
    for (const auto& v : d.getIntegrationVariables()) {
      if (d.isStateVariableName(v.name)) {
        if (v.hasPhysicalBounds()) {
          const auto& b = v.getPhysicalBounds();
          if (v.arraySize == 1u) {
            write_bounds(v, b, n, "");
          } else {
            out << "for(unsigned short idx=0;idx!=" << v.arraySize
                << ";++idx){\n";
            write_bounds(v, b, n, "idx");
            out << "}\n";
          }
        } else if (v.arraySize != 1u) {
          // physical bounds set on some elements of an array
          for (unsigned short i = 0; i != v.arraySize; ++i) {
            if (v.hasPhysicalBounds(i)) {
              write_bounds(v, v.getPhysicalBounds(i), n, std::to_string(i));
            }
          }
        }
      }
      n += mb.getTypeSize(v.type, v.arraySize);
    }
  }  // end of writePhysicalBoundsTreatment

  void NonLinearSystemSolverBase::
      writeLimitsOnIncrementValuesBasedOnStateVariablesPhysicalBounds(
          std::ostream& out,
          const BehaviourDescription& mb,
          const Hypothesis h,
          const bool bc) {
    writePhysicalBoundsTreatment(out, mb, h, [&out, &mb, h, bc](const auto& b) {
      const auto a = b.variable.name + "_normalisation_factor";
      const auto nf = mb.hasAttribute(h, a)
                          ? "(" + mb.getAttribute<std::string>(h, a) + ")"
                          : std::string{};
      auto increment = [&nf](const std::string& z) {
        return nf.empty() ? z : nf + "*(" + z + ")";
      };
      const auto unknown = "this->zeros[" + b.index + "]";
      const auto modified = bc ? "this->delta_zeros[" + b.index + "]" : unknown;
      const auto previous = bc ? b.value + "+" + increment(unknown) : b.value;
      const auto test = "if(" + previous + "+" + increment(modified) + b.op;
      const auto divide = nf.empty() ? "" : "/" + nf;
      out << test << b.bound << "){\n"
          << modified << " = (" << b.bound << "-(" << previous << "))" << divide
          << ";\n"
          << "// the bound may still be exceeded because of rounding errors\n"
          << test << b.bound << "){\n"
          << modified << (b.op == '>' ? " -= " : " += ")
          << "std::numeric_limits<NumericType>::epsilon() * "
          << "(tfel::math::abs(NumericType(" << b.bound << "))+"
          << "tfel::math::abs(" << b.value << "))" << divide << ";\n"
          << "}\n"
          << "}\n";
    });
  }  // end of
     // NonLinearSystemSolverBase::writeLimitsOnIncrementValuesBasedOnStateVariablesPhysicalBounds

  void NonLinearSystemSolverBase::writeStateVariablesPhysicalBoundsCorrection(
      std::ostream& out, const BehaviourDescription& mb, const Hypothesis h) {
    writePhysicalBoundsTreatment(out, mb, h, [&out](const auto& b) {
      out << "{\n"
          << "auto& mfront_value = " << b.value << ";\n"
          << "constexpr auto mfront_bound = NumericType(" << b.bound << ");\n"
          << "const auto mfront_rounding_error = "
          << "10 * std::numeric_limits<NumericType>::epsilon() * "
          << "(tfel::math::abs(mfront_bound) + "
          << "tfel::math::abs(" << b.increment << "));\n"
          << "if(tfel::math::abs(mfront_value - mfront_bound) < "
          << "mfront_rounding_error){\n"
          << "mfront_value = mfront_bound;\n"
          << "}\n"
          << "}\n";
    });
  }  // end of
     // NonLinearSystemSolverBase::writeStateVariablesPhysicalBoundsCorrection

  void NonLinearSystemSolverBase::
      writeLimitsOnIncrementValuesBasedOnIntegrationVariablesIncrementsPhysicalBounds(
          std::ostream&, const BehaviourDescription&, const Hypothesis) {
  }  // end of
     // NonLinearSystemSolverBase::writeLimitsOnIncrementValuesBasedOnIntegrationVariablesIncrementsPhysicalBounds

  NonLinearSystemSolverBase::~NonLinearSystemSolverBase() = default;

}  // end of namespace mfront
