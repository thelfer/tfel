/*!
 * \file   BrickUtilities.cxx
 * \brief
 * \author Thomas Helfer
 * \date 20/03/2018
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <limits>
#include <utility>
#include <sstream>
#include "TFEL/Raise.hxx"
#include "TFEL/Glossary/Glossary.hxx"
#include "TFEL/Glossary/GlossaryEntry.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/Material/ModellingHypothesis.hxx"
#include "MFront/BehaviourDSLUtilities.hxx"
#include "MFront/ImplicitDSLBase.hxx"
#include "MFront/AbstractNonLinearSystemSolver.hxx"
#include "MFront/BehaviourBrick/IsotropicHardeningRule.hxx"
#include "MFront/BehaviourBrick/BrickUtilities.hxx"

namespace mfront::bbrick {

  std::function<std::string(const BehaviourDescription::MaterialPropertyInput&)>
  getMiddleOfTimeStepModifier(const BehaviourDescription& bd) {
    using MaterialPropertyInput = BehaviourDescription::MaterialPropertyInput;
    return [&bd](const MaterialPropertyInput& i) -> std::string {
      if ((i.category == MaterialPropertyInput::TEMPERATURE) ||
          (i.category ==
           MaterialPropertyInput::AUXILIARYSTATEVARIABLEFROMEXTERNALMODEL) ||
          (i.category == MaterialPropertyInput::EXTERNALSTATEVARIABLE)) {
        return "this->" + i.name + "+(this->theta)*(this->d" + i.name + ')';
      } else if ((i.category == MaterialPropertyInput::MATERIALPROPERTY) ||
                 (i.category == MaterialPropertyInput::PARAMETER)) {
        return "this->" + i.name;
      } else if (i.category == MaterialPropertyInput::STATICVARIABLE) {
        return bd.getClassName() + "::" + i.name;
      } else {
        tfel::raise("unsupported input type for variable '" + i.name + "'");
      }
    };
  }  // end of getMiddleOfTimeStepModifier

  std::string generateMaterialPropertyInitializationCode(
      const AbstractBehaviourDSL& dsl,
      const BehaviourDescription& bd,
      const std::string& n,
      const BehaviourDescription::MaterialProperty& mp) {
    auto c = std::string{};
    if (!mp.is<BehaviourDescription::ConstantMaterialProperty>()) {
      auto mts = getMiddleOfTimeStepModifier(bd);
      std::ostringstream mps;
      if (bd.useQt()) {
        // the material property is evaluated as a plain number
        mps << "this->" + n + " = std::remove_cvref_t<decltype(this->" + n +
                   ")>(";
        dsl.writeMaterialPropertyEvaluation(mps, mp, mts);
        mps << ");\n";
      } else {
        mps << "this->" + n + " = ";
        dsl.writeMaterialPropertyEvaluation(mps, mp, mts);
        mps << ";\n";
      }
      c = mps.str();
    }
    return c;
  }  // end of generateMaterialPropertyInitializationCode

  void declareParameterOrLocalVariable(
      BehaviourDescription& bd,
      BehaviourDescription::MaterialProperty& mp,
      const std::string& t,
      const std::string& n) {
    constexpr auto h = tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    if (mp.is<BehaviourDescription::ConstantMaterialProperty>()) {
      auto& cmp = mp.get<BehaviourDescription::ConstantMaterialProperty>();
      cmp.name = n;
      // declare associated parameter
      VariableDescription m(t, n, 1u, 0u);
      bd.addParameter(h, m);
      bd.setParameterDefaultValue(h, n, cmp.value);
    } else {
      VariableDescription m(t, n, 1u, 0u);
      bd.addLocalVariable(h, m);
    }
  }  // end of declareParameterOrLocalVariable

  void declareParameterOrLocalVariable(
      BehaviourDescription& bd,
      BehaviourDescription::MaterialProperty& mp,
      const std::string& t,
      const std::string& n,
      const std::string& en) {
    constexpr auto h = tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    declareParameterOrLocalVariable(bd, mp, t, n);
    if (mp.is<BehaviourDescription::ConstantMaterialProperty>()) {
      bd.setEntryName(h, n, en);
    }
  }  // end of declareParameterOrLocalVariable

  void declareParameterOrLocalVariable(
      BehaviourDescription& bd,
      BehaviourDescription::MaterialProperty& mp,
      const std::string& t,
      const std::string& n,
      const tfel::glossary::GlossaryEntry& g) {
    constexpr auto h = tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    declareParameterOrLocalVariable(bd, mp, t, n);
    if (mp.is<BehaviourDescription::ConstantMaterialProperty>()) {
      bd.setGlossaryName(h, n, g);
    }
  }  // end of declareParameterOrLocalVariable

  void checkOptionsNames(const std::map<std::string, tfel::utilities::Data>& d,
                         const std::vector<std::string>& k,
                         const std::string& n) {
    for (const auto& de : d) {
      tfel::raise_if(std::find(k.begin(), k.end(), de.first) == k.end(),
                     "checkOptionsNames: '" + n + "' does not expect option '" +
                         de.first + "'");
    }
  }  // end of checkOptionsNames

  void addMaterialPropertyIfNotDefined(BehaviourDescription& bd,
                                       const std::string& t,
                                       const std::string& n,
                                       const tfel::glossary::GlossaryEntry& g,
                                       const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    auto throw_if = [](const bool b, const std::string& m) {
      tfel::raise_if(b, "addMaterialPropertyIfNotDefined: " + m);
    };
    // treating material properties
    // `second` is true if the variable is declared for at least one
    // specialisation of the behaviour, `first` if it is declared for all of
    // them
    const auto b = bd.checkVariableExistence(n);
    if (b.second) {
      throw_if(!b.first, "variable '" + n +
                             "' is not declared for all specialisations "
                             "of the behaviour");
      auto r = bd.checkVariableExistence(n, "Parameter", false);
      if (r.second) {
        throw_if(!r.first, "parameter '" + n +
                               "' is not declared for all specialisations "
                               "of the behaviour");
      } else {
        r = bd.checkVariableExistence(n, "MaterialProperty", false);
        throw_if(!r.second, "variable '" + n +
                                "' is neither declared as a parameter nor "
                                "a material property");
        throw_if(!r.first, "material property '" + n +
                               "' is not declared "
                               "for all specialisations of the behaviour");
      }
      bd.checkVariableGlossaryName(n, g);
    } else {
      const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
      bd.addMaterialProperty(h, {t, n, s, 0u});
      bd.setGlossaryName(h, n, g);
    }
  }  // end of addMaterialPropertyIfNotDefined

  void addMaterialPropertyIfNotDefined(BehaviourDescription& bd,
                                       const std::string& t,
                                       const std::string& n,
                                       const std::string& e,
                                       const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    auto throw_if = [](const bool b, const std::string& m) {
      tfel::raise_if(b, "addMaterialPropertyIfNotDefined: " + m);
    };
    // treating material properties
    // `second` is true if the variable is declared for at least one
    // specialisation of the behaviour, `first` if it is declared for all of
    // them
    const auto b = bd.checkVariableExistence(n);
    if (b.second) {
      throw_if(!b.first, "variable '" + n +
                             "' is not declared for all specialisations "
                             "of the behaviour");
      auto r = bd.checkVariableExistence(n, "Parameter", false);
      if (r.second) {
        throw_if(!r.first, "parameter '" + n +
                               "' is not declared for all specialisations "
                               "of the behaviour");
      } else {
        r = bd.checkVariableExistence(n, "MaterialProperty", false);
        throw_if(!r.second, "variable '" + n +
                                "' is neither declared as a parameter nor "
                                "a material property");
        throw_if(!r.first, "material property '" + n +
                               "' is not declared "
                               "for all specialisations of the behaviour");
      }
      bd.checkVariableEntryName(n, e);
    } else {
      const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
      bd.addMaterialProperty(h, {t, n, s, 0u});
      bd.setEntryName(h, n, e);
    }
  }  // end of addMaterialPropertyIfNotDefined

  void addStateVariable(BehaviourDescription& bd,
                        const std::string& t,
                        const std::string& n,
                        const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addStateVariable(h, v);
  }  // end of addStateVariable

  void addStateVariable(BehaviourDescription& bd,
                        const std::string& t,
                        const std::string& n,
                        const tfel::glossary::GlossaryEntry& g,
                        const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addStateVariable(h, v);
    bd.setGlossaryName(h, n, g);
  }  // end of addStateVariable

  void addStateVariable(BehaviourDescription& bd,
                        const std::string& t,
                        const std::string& n,
                        const std::string& e,
                        const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addStateVariable(h, v);
    bd.setEntryName(h, n, e);
  }  // end of addStateVariable

  void checkNoNormalisationFactor(const BehaviourDescription& bd,
                                  const std::string& n) {
    for (const auto h : bd.getDistinctModellingHypotheses()) {
      tfel::raise_if(bd.hasAttribute(h, n + "_normalisation_factor"),
                     "checkNoNormalisationFactor: a normalisation factor "
                     "can't be given to variable '" +
                         n +
                         "', which is handled by a brick "
                         "(the code generated by the brick does not "
                         "take it into account)");
    }
  }  // end of checkNoNormalisationFactor

  void checkNoImplicitEquationNormalisationFactor(
      const BehaviourDescription& bd,
      const AbstractBehaviourDSL& dsl,
      const BehaviourDescription::Hypothesis h,
      const std::string& n) {
    const auto& solver = dynamic_cast<const ImplicitDSLBase&>(dsl).getSolver();
    if ((!solver.usesJacobian()) || (solver.requiresNumericalJacobian())) {
      // the bricks do not compute any jacobian block
      return;
    }
    tfel::raise_if(bd.hasAttribute(h, 'f' + n + "_normalisation_factor"),
                   "checkNoImplicitEquationNormalisationFactor: a "
                   "normalisation factor can't be given to the implicit "
                   "equation 'f" +
                       n +
                       "', some jacobian blocks of which are computed by a "
                       "brick (the generated code does not scale these "
                       "blocks)");
  }  // end of checkNoImplicitEquationNormalisationFactor

  void checkNoImplicitEquationNormalisationFactor(
      const BehaviourDescription& bd,
      const AbstractBehaviourDSL& dsl,
      const std::string& n) {
    for (const auto h : bd.getDistinctModellingHypotheses()) {
      checkNoImplicitEquationNormalisationFactor(bd, dsl, h, n);
    }
  }  // end of checkNoImplicitEquationNormalisationFactor

  void addStateVariableIfNotDefined(BehaviourDescription& bd,
                                    const std::string& t,
                                    const std::string& n,
                                    const tfel::glossary::GlossaryEntry& g,
                                    const unsigned short s,
                                    const bool bo) {
    constexpr auto uh =
        tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto b = [bd, &n, &g, &bo] {
      for (const auto& v : bd.getBehaviourData(uh).getStateVariables()) {
        if (v.getExternalName() == g) {
          if ((!bo) && (v.name != n)) {
            tfel::raise(
                "addStateVariableIfNotDefined: a state variable with the "
                "given glossary name already has already been registred");
          }
          return true;
        }
      }
      return false;
    }();
    if (!b) {
      auto v = mfront::VariableDescription(t, n, s, 0u);
      v.setGlossaryName(g);
      bd.addStateVariable(uh, v, mfront::BehaviourData::UNREGISTRED);
    }
  }  // end of addStateVariableIfNotDefined

  void addStateVariableIfNotDefined(BehaviourDescription& bd,
                                    const std::string& t,
                                    const std::string& n,
                                    const std::string& e,
                                    const unsigned short s,
                                    const bool bo) {
    constexpr auto uh =
        tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto b = [bd, &n, &e, &bo] {
      for (const auto& v : bd.getBehaviourData(uh).getStateVariables()) {
        if (v.getExternalName() == e) {
          if ((!bo) && (v.name != n)) {
            tfel::raise(
                "addStateVariableIfNotDefined: a state variable with the "
                "given entry name already has already been registred");
          }
          return true;
        }
      }
      return false;
    }();
    if (!b) {
      auto v = mfront::VariableDescription(t, n, s, 0u);
      v.setEntryName(e);
      bd.addStateVariable(uh, v, mfront::BehaviourData::UNREGISTRED);
    }
  }

  void addAuxiliaryStateVariableIfNotDefined(
      BehaviourDescription& bd,
      const std::string& t,
      const std::string& n,
      const tfel::glossary::GlossaryEntry& g,
      const unsigned short s,
      const bool bo) {
    constexpr auto uh =
        tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto b = [bd, &n, &g, &bo] {
      for (const auto& v :
           bd.getBehaviourData(uh).getAuxiliaryStateVariables()) {
        if (v.getExternalName() == g) {
          if ((!bo) && (v.name != n)) {
            tfel::raise(
                "addAuxiliaryStateVariableIfNotDefined: an auxiliary state "
                "variable with the given glossary name already has already "
                "been registred");
          }
          return true;
        }
      }
      return false;
    }();
    if (!b) {
      auto v = mfront::VariableDescription(t, n, s, 0u);
      v.setGlossaryName(g);
      bd.addAuxiliaryStateVariable(uh, v, mfront::BehaviourData::UNREGISTRED);
    }
  }  // end of addAuxiliaryStateVariableIfNotDefined

  void addAuxiliaryStateVariableIfNotDefined(BehaviourDescription& bd,
                                             const std::string& t,
                                             const std::string& n,
                                             const std::string& e,
                                             const unsigned short s,
                                             const bool bo) {
    constexpr auto uh =
        tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto b = [bd, &n, &e, &bo] {
      for (const auto& v :
           bd.getBehaviourData(uh).getAuxiliaryStateVariables()) {
        if (v.getExternalName() == e) {
          if ((!bo) && (v.name != n)) {
            tfel::raise(
                "addAuxiliaryStateVariableIfNotDefined: an auxiliary state "
                "variable with the given entry name already has already been "
                "registred");
          }
          return true;
        }
      }
      return false;
    }();
    if (!b) {
      auto v = mfront::VariableDescription(t, n, s, 0u);
      v.setEntryName(e);
      bd.addAuxiliaryStateVariable(uh, v, mfront::BehaviourData::UNREGISTRED);
    }
  }

  void addExternalStateVariable(BehaviourDescription& bd,
                                const std::string& t,
                                const std::string& n,
                                const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addExternalStateVariable(h, v);
  }  // end of addExternalStateVariable

  void addExternalStateVariable(BehaviourDescription& bd,
                                const std::string& t,
                                const std::string& n,
                                const tfel::glossary::GlossaryEntry& g,
                                const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addExternalStateVariable(h, v);
    bd.setGlossaryName(h, n, g);
  }  // end of addExternalStateVariable

  void addExternalStateVariable(BehaviourDescription& bd,
                                const std::string& t,
                                const std::string& n,
                                const std::string& e,
                                const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addExternalStateVariable(h, v);
    bd.setEntryName(h, n, e);
  }  // end of addExternalStateVariable

  void addLocalVariable(BehaviourDescription& bd,
                        const std::string& t,
                        const std::string& n,
                        const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addLocalVariable(h, v);
  }  // end of addLocalVariable

  void addInternalLocalVariable(BehaviourDescription& bd,
                                const std::string& t,
                                const std::string& n,
                                const unsigned short s) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v(t, n, s, 0u);
    bd.addInternalLocalVariable(h, v);
  }  // end of addInternalLocalVariable

  void addParameter(BehaviourDescription& bd,
                    const std::string& n,
                    const tfel::glossary::GlossaryEntry& g,
                    const double p) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v("real", n, 1u, 0u);
    bd.addParameter(h, v);
    bd.setGlossaryName(h, n, g);
    bd.setParameterDefaultValue(h, n, p);
  }  // end of addParameter

  void addParameter(BehaviourDescription& bd,
                    const std::string& n,
                    const tfel::glossary::GlossaryEntry& g,
                    const unsigned short s,
                    const double p) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v("real", n, s, 0u);
    bd.addParameter(h, v);
    bd.setGlossaryName(h, n, g);
    for (unsigned short i = 0; i != s; ++i) {
      bd.setParameterDefaultValue(h, n, i, p);
    }
  }  // end of addParameter

  void addParameter(BehaviourDescription& bd,
                    const std::string& n,
                    const tfel::glossary::GlossaryEntry& g,
                    const unsigned short s,
                    const std::vector<double>& p) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    tfel::raise_if(p.size() != s,
                   "addParameter: "
                   "invalid number of default parameters values");
    VariableDescription v("real", n, s, 0u);
    bd.addParameter(h, v);
    bd.setGlossaryName(h, n, g);
    for (unsigned short i = 0; i != s; ++i) {
      bd.setParameterDefaultValue(h, n, i, p[i]);
    }
  }  // end of addParameter

  void addParameter(BehaviourDescription& bd,
                    const std::string& n,
                    const std::string& e,
                    const double p) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v("real", n, 1u, 0u);
    bd.addParameter(h, v);
    bd.setEntryName(h, n, e);
    bd.setParameterDefaultValue(h, n, p);
  }  // end of addParameter

  void addParameter(BehaviourDescription& bd,
                    const std::string& n,
                    const std::string& e,
                    const unsigned short s,
                    const double p) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    VariableDescription v("real", n, s, 0u);
    bd.addParameter(h, v);
    bd.setEntryName(h, n, e);
    for (unsigned short i = 0; i != s; ++i) {
      bd.setParameterDefaultValue(h, n, i, p);
    }
  }  // end of addParameter

  void addParameter(BehaviourDescription& bd,
                    const std::string& n,
                    const std::string& e,
                    const unsigned short s,
                    const std::vector<double>& p) {
    using tfel::material::ModellingHypothesis;
    const auto h = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    tfel::raise_if(p.size() != s,
                   "addParameter: "
                   "invalid number of default parameters values");
    VariableDescription v("real", n, s, 0u);
    bd.addParameter(h, v);
    bd.setEntryName(h, n, e);
    for (unsigned short i = 0; i != s; ++i) {
      bd.setParameterDefaultValue(h, n, i, p[i]);
    }
  }  // end of addParameter

  std::string computeElasticLimitInitialValue(
      const BehaviourDescription& bd,
      const std::vector<std::shared_ptr<IsotropicHardeningRule>>& ihrs,
      const std::string& fid) {
    tfel::raise_if(ihrs.empty(),
                   "computeElasticLimitInitialValue: "
                   "empty list of isotropic hardenings");
    if (ihrs.size() == 1) {
      return ihrs[0]->computeElasticPrediction(bd, fid, "");
    }
    auto c = std::string{};
    auto R = std::string{};
    for (decltype(ihrs.size()) i = 0; i != ihrs.size();) {
      const auto id = std::to_string(i);
      c += ihrs[i]->computeElasticPrediction(bd, fid, id);
      R += "Rel" + fid + "_" + id;
      if (++i != ihrs.size()) {
        R += " + ";
      }
    }
    c += "const auto Rel" + fid + " = " + R + ";\n";
    return c;
  }  // end of computeElasticLimitInitialValue

  std::string computeElasticLimit(
      const BehaviourDescription& bd,
      const std::vector<std::shared_ptr<IsotropicHardeningRule>>& ihrs,
      const std::string& fid,
      const std::string& theta) {
    tfel::raise_if(ihrs.empty(),
                   "computeElastic: "
                   "empty list of isotropic hardenings");
    if (ihrs.size() == 1) {
      return ihrs[0]->computeElasticLimit(bd, fid, "", theta);
    }
    auto c = std::string{};
    auto R = std::string{};
    for (decltype(ihrs.size()) i = 0; i != ihrs.size();) {
      const auto id = std::to_string(i);
      c += ihrs[i]->computeElasticLimit(bd, fid, id, theta);
      R += "R" + fid + "_" + id;
      if (++i != ihrs.size()) {
        R += " + ";
      }
    }
    c += "const auto R" + fid + " = " + R + ";\n";
    return c;
  }  // end of computeElasticLimit

  std::string computeElasticLimitAndDerivative(
      const BehaviourDescription& bd,
      const std::vector<std::shared_ptr<IsotropicHardeningRule>>& ihrs,
      const std::string& fid,
      const std::string& theta) {
    tfel::raise_if(ihrs.empty(),
                   "computeElasticAndDerivative: "
                   "empty list of isotropic hardenings");
    if (ihrs.size() == 1) {
      return ihrs[0]->computeElasticLimitAndDerivative(bd, fid, "", theta);
    }
    auto c = std::string{};
    auto R = std::string{};
    auto dR = std::string{};
    for (decltype(ihrs.size()) i = 0; i != ihrs.size();) {
      const auto id = std::to_string(i);
      c += ihrs[i]->computeElasticLimitAndDerivative(bd, fid, id, theta);
      const auto Ri = "R" + fid + "_" + id;
      const auto dRi = "d" + Ri + "_dp" + fid;
      R += Ri;
      dR += dRi;
      if (++i != ihrs.size()) {
        R += " + ";
        dR += " + ";
      }
    }
    c += "const auto R" + fid + " = " + R + ";\n";
    c += "const auto dR" + fid + "_dp" + fid + " = " + dR + ";\n";
    return c;
  }  // end of computeElasticLimitAndDerivative

  std::string handleEigenSolverOption(const std::string& e) {
    if ((e == "TFEL") || (e == "default")) {
      return "tfel::math::stensor_common::TFELEIGENSOLVER";
    }
    if (e != "Jacobi") {
      tfel::raise(
          "mfront::bbrick::handleEigenSolverOption: "
          "unsupported eigen solver option '" +
          e + "'");
    }
    return "tfel::math::stensor_common::FSESJACOBIEIGENSOLVER";
  }  // end of handleEigenSolverOption

  std::string getBrokenTest(const BehaviourDescription& bd, const bool b) {
    constexpr auto uh =
        tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto& d = bd.getBehaviourData(uh);
    const auto& asvs = d.getAuxiliaryStateVariables();
    const auto& esvs = d.getExternalStateVariables();
    const auto pav = findByExternalName(asvs, tfel::glossary::Glossary::Broken);
    const auto pev = findByExternalName(esvs, tfel::glossary::Glossary::Broken);
    if (pav != asvs.end()) {
      return "2 * (this->" + pav->name + ") > 1";
    }
    if (pev != esvs.end()) {
      const auto& name = pev->name;
      if (b) {
        return "2 * (this->" + name + " + (this->d" + name + ")) > 1";
      } else {
        return "2 * (this->" + name + " + (" + bd.getClassName() +
               "::theta) * (this->d" + name + ")) > 1";
      }
    }
    return "";
  }  // end of getBrokenTest

  void addBrokenStateSupportToComputeStress(std::string& c,
                                            const BehaviourDescription& bd,
                                            const bool b) {
    using BehaviourType = tfel::material::MechanicalBehaviourBase;
    tfel::raise_if(
        bd.getBehaviourType() != BehaviourType::STANDARDSTRAINBASEDBEHAVIOUR,
        "invalid behaviour description (must describe a standard "
        "strain based behaviour)");
    const auto broken_test = getBrokenTest(bd, b);
    if (broken_test.empty()) {
      return;
    }
    auto r = "if(" + broken_test + "){\n";
    r += "this->sig = StressStensor(stress(0));\n";
    r += "} else {\n";
    r += c;
    r += "}\n";
    std::swap(r, c);
  }  // end of addBrokenStateSupportToComputeStress

  std::vector<BehaviourDescription::MaterialProperty>
  getArrayOfBehaviourDescriptionMaterialProperties(
      AbstractBehaviourDSL& dsl,
      const std::string_view n,
      const tfel::utilities::Data& d) {
    std::vector<BehaviourDescription::MaterialProperty> mps;
    if (!d.is<std::vector<tfel::utilities::Data>>()) {
      mps.push_back(getBehaviourDescriptionMaterialProperty(dsl, n, d));
      return mps;
    }
    for (const auto& e : d.get<std::vector<tfel::utilities::Data>>()) {
      mps.push_back(getBehaviourDescriptionMaterialProperty(dsl, n, e));
    }
    return mps;
  }  // end of getArrayOfBehaviourDescriptionMaterialProperties

  bool areAllConstantMaterialProperties(
      const std::vector<BehaviourDescription::MaterialProperty>& mps) {
    for (const auto& mp : mps) {
      if (!mp.template is<BehaviourDescription::ConstantMaterialProperty>()) {
        return false;
      }
    }
    return true;
  }  // end of areAllConstantMaterialProperties

  void declareParameterOrLocalVariable(
      BehaviourDescription& bd,
      std::vector<BehaviourDescription::MaterialProperty>& mps,
      const std::string& t,
      const std::string& n) {
    constexpr auto h = tfel::material::ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    if (mps.empty()) {
      tfel::raise(
          "mfront::declareParameterOrLocalVariable: "
          "empty array of material properties '" +
          n + "' of type '" + t + "'");
    }
    if (areAllConstantMaterialProperties(mps)) {
      for (auto& mp : mps) {
        auto& cmp =
            mp.template get<BehaviourDescription::ConstantMaterialProperty>();
        cmp.name = n;
      }
      // declare associated parameter
      VariableDescription m(t, n, mps.size(), 0u);
      bd.addParameter(h, m);
      if (mps.size() == 1u) {
        const auto& cmp =
            mps[0]
                .template get<BehaviourDescription::ConstantMaterialProperty>();
        bd.setParameterDefaultValue(h, n, cmp.value);
      } else {
        for (decltype(mps.size()) i = 0; i != mps.size(); ++i) {
          const auto& cmp =
              mps[i]
                  .template get<
                      BehaviourDescription::ConstantMaterialProperty>();
          bd.setParameterDefaultValue(h, n, i, cmp.value);
        }
      }
    } else {
      VariableDescription m(t, n, mps.size(), 0u);
      bd.addInternalLocalVariable(h, m);
    }
  }  // end of declareParameterOrLocalVariable

  std::string generateMaterialPropertiesInitializationCode(
      const AbstractBehaviourDSL& dsl,
      const BehaviourDescription& bd,
      const std::string& n,
      const std::vector<BehaviourDescription::MaterialProperty>& mps) {
    auto c = std::string{};
    if (!areAllConstantMaterialProperties(mps)) {
      for (decltype(mps.size()) i = 0; i != mps.size(); ++i) {
        const auto& mp = mps[i];
        const auto vn = n + "[" + std::to_string(i) + "]";
        if (!mp.template is<BehaviourDescription::ConstantMaterialProperty>()) {
          c += generateMaterialPropertyInitializationCode(dsl, bd, vn, mp);
        } else {
          const auto& cmp =
              mp.template get<BehaviourDescription::ConstantMaterialProperty>();
          std::ostringstream os;
          os.precision(std::numeric_limits<double>::max_digits10);
          if (bd.useQt()) {
            os << "this->" << vn << " = std::remove_cvref_t<decltype(this->"
               << vn << ")>(" << cmp.value << ");\n";
          } else {
            os << "this->" << vn << " = " << cmp.value << ";\n";
          }
          c += os.str();
        }
      }
    }
    return c;
  }  // end of generateMaterialPropertiesInitializationCode

  std::array<BehaviourDescription::MaterialProperty, 9u>
  extractLinearTransformation(AbstractBehaviourDSL& dsl,
                              BehaviourDescription& bd,
                              const tfel::utilities::DataMap& d,
                              const std::string_view n,
                              const std::string_view vn,
                              const std::string_view en) {
    using ConstantMaterialProperty =
        BehaviourDescription::ConstantMaterialProperty;
    const auto p = d.find(n);
    if (p == d.end()) {
      tfel::raise("extractLinearTransformation::initialize: entry '" +
                  std::string(n) + "' is not defined");
    }
    const auto l =
        getArrayOfBehaviourDescriptionMaterialProperties<9u>(dsl, n, p->second);
    if (l[0].is<ConstantMaterialProperty>()) {
      std::vector<double> values(9u);
      for (unsigned short i = 0; i != 9; ++i) {
        tfel::raise_if(!l[i].is<ConstantMaterialProperty>(),
                       "extractLinearTransformation: "
                       "if one component of '" +
                           std::string(n) +
                           "' is a constant value, all components must be "
                           "constant values");
        values[i] = l[i].get<ConstantMaterialProperty>().value;
      }
      addParameter(bd, std::string(vn), std::string(en), 9, values);
    } else {
      addInternalLocalVariable(bd, "real", std::string(vn), 9);
    }
    return l;
  }  // end of extractLinearTransformation

  std::array<BehaviourDescription::MaterialProperty, 6u>
  extractHillTensorCoefficients(AbstractBehaviourDSL& dsl,
                                BehaviourDescription& bd,
                                const tfel::utilities::DataMap& d,
                                const std::string_view n,
                                const std::string_view vn,
                                const std::string_view en) {
    using ConstantMaterialProperty =
        BehaviourDescription::ConstantMaterialProperty;
    const auto p = d.find(n);
    if (p == d.end()) {
      tfel::raise("extractHillTensorCoefficients::initialize: entry '" +
                  std::string(n) + "' is not defined");
    }
    const auto l =
        getArrayOfBehaviourDescriptionMaterialProperties<6u>(dsl, n, p->second);
    if (l[0].is<ConstantMaterialProperty>()) {
      std::vector<double> values(6u);
      for (unsigned short i = 0; i != 6; ++i) {
        tfel::raise_if(!l[i].is<ConstantMaterialProperty>(),
                       "extractHillTensorCoefficients: "
                       "if one component of '" +
                           std::string(n) +
                           "' is a constant value, all components must be "
                           "constant values");
        values[i] = l[i].get<ConstantMaterialProperty>().value;
      }
      addParameter(bd, std::string(vn), std::string(en), 6, values);
    } else {
      addInternalLocalVariable(bd, "real", std::string(vn), 6);
    }
    return l;
  }  // end of extractHillTensorCoefficients

}  // end of namespace mfront::bbrick
