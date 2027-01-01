/*!
 * \file   mfront/src/NortonInelasticFlow.cxx
 * \brief
 * \author Thomas Helfer
 * \date 28/03/2018
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "TFEL/Glossary/Glossary.hxx"
#include "TFEL/Glossary/GlossaryEntry.hxx"
#include "MFront/ImplicitDSLBase.hxx"
#include "MFront/BehaviourBrick/BrickUtilities.hxx"
#include "MFront/BehaviourBrick/StressCriterion.hxx"
#include "MFront/BehaviourBrick/StressPotential.hxx"
#include "MFront/BehaviourBrick/IsotropicHardeningRule.hxx"
#include "MFront/BehaviourBrick/KinematicHardeningRule.hxx"
#include "MFront/BehaviourBrick/OptionDescription.hxx"
#include "MFront/BehaviourBrick/ViscoplasticFlowBase.hxx"

namespace mfront::bbrick {

  void ViscoplasticFlowBase::initialize(BehaviourDescription& bd,
                                        AbstractBehaviourDSL& dsl,
                                        const std::string& id,
                                        const DataMap& d) {
    using namespace tfel::glossary;
    constexpr auto uh = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    InelasticFlowBase::initialize(bd, dsl, id, d);
    if (!this->equivalent_strain_external_name.empty()) {
      addStateVariable(bd, "strain", "p" + id,
                       this->equivalent_strain_external_name);
    } else {
      if (id.empty()) {
        addStateVariable(bd, "strain", "p",
                         Glossary::EquivalentViscoplasticStrain);
      } else {
        addStateVariable(bd, "strain", "p" + id,
                         static_cast<const std::string&>(
                             Glossary::EquivalentViscoplasticStrain) +
                             id);
      }
    }
    for (const auto& vn : {"vp", "dvp_dseqe", "dvp_dp"}) {
      bd.reserveName(uh, vn + id);
    }
  }  // end of initialize

  bool ViscoplasticFlowBase::isPredictorCorrectionEfficient() const {
    return this->isPredictorCorrectionAllowed();
  }  // end of isPredictorCorrectionEfficient

  std::string ViscoplasticFlowBase::computeEquivalentStrainCorrection(
      const BehaviourDescription& bd,
      const StressPotential& sp,
      const std::string& id) const {
    // The effective stress `f` is the solution of:
    //
    // log(f + H * dt * vp(f)) = log(f + H * dp)
    //
    // where the right hand side does not depend on the correction. The left
    // hand side is a convex function of log(f), whose slope varies between 1
    // and the exponent of the flow. A few iterations of the Halley method are
    // thus sufficient, even far from the solution. The second derivative is the
    // one of a power law.
    const auto f = "mfront_f" + id;
    const auto g = "mfront_g" + id;
    const auto dg = "mfront_dg" + id;
    const auto r = "mfront_r" + id;
    const auto d = "mfront_d" + id;
    const auto H = "mfront_H" + id;
    const auto vp = "vp" + id;
    const auto dp = "this->dp" + id;
    const auto R = this->ihrs.empty() ? "" : " - R" + id;
    auto c = this->computeFlowRateAndDerivative(bd, sp, id);
    c += "const auto " + f + " = stress(seq" + id + R + ");\n";
    c += "const auto " + g + " = stress(" + f + " + " + H + " * (this->dt) * " +
         vp + ");\n";
    // the normal is null if the stress is hydrostatic
    c += "auto ddp" + id + " = strain(0);\n";
    c += "if((" + f + " < stress(0)) && (" + H + " > stress(0))){\n";
    c += "ddp" + id + " = " + f + " / " + H + ";\n";
    c += "}\n";
    c += "if(" + g + " > " + f + "){\n";
    c += "const auto " + dg + " = real((1 + (this->dt) * (" + H + " * d" + vp +
         "_dseqe" + id;
    if (this->describesStrainHardeningExplicitly()) {
      c += " - (this->theta) * d" + vp + "_dp" + id;
    }
    c += ")) * " + f + " / " + g + ");\n";
    c += "const auto " + r + " = real(log(" + g + " / (" + f + " + " + H +
         " * (" + dp + "))) / " + dg + ");\n";
    c += "const auto " + d + " = real(1 - " + r + " * power<2>(" + dg +
         " - 1) * " + f + " / (2 * " + dg + " * (" + g + " - " + f + ")));\n";
    // the flow rate increases too fast with the equivalent strain
    c += "if((!(" + dg + " > 0)) || (!(" + d + " > 0))){\nreturn false;\n}\n";
    c += "ddp" + id + " = " + f + " * (1 - exp(-" + r + " / " + d + ")) / " +
         H + ";\n";
    c += "}\n";
    return c;
  }  // end of computeEquivalentStrainCorrection

  std::string ViscoplasticFlowBase::buildFlowImplicitEquations(
      const BehaviourDescription& bd,
      const StressPotential& sp,
      const std::string& id,
      const bool b) const {
    constexpr auto uh = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    // check on the effective stress
    const auto check = [this, &id]() -> std::string {
      if (this->Ksf.empty()) {
        return "";
      }
      const auto R = this->ihrs.empty() ? "" : " - R" + id;
      return "if((seq" + id + R + ") > (this->Ksf" + id + ") * (this->K" + id +
             ")){\nreturn false;\n}\n";
    }();
    auto c = std::string{};
    if (b) {
      if (!this->ihrs.empty()) {
        c += computeElasticLimitAndDerivative(bd, this->ihrs, id);
      }
      c += check;
      c += this->computeFlowRateAndDerivative(bd, sp, id);
      c += "fp" + id + " -= (this->dt) * vp" + id + ";\n";
      c += sp.generateImplicitEquationDerivatives(
          bd, "strain", "p" + id,
          "-(this->dt) * dvp" + id + "_dseqe" + id + " * dseq" + id + "_ds" +
              id,
          this->sc->isNormalDeviatoric());
      if (!this->ihrs.empty()) {
        c += "dfp" + id + "_ddp" + id + " += ";
        c += "(this->dt) * dvp" + id + "_dseqe" + id + " * (this->theta) * dR" +
             id + "_dp" + id + ";\n";
      }
      if (this->describesStrainHardeningExplicitly()) {
        c += "dfp" + id + "_ddp" + id + " -= ";
        c += "(this->dt) * (this->theta) * dvp" + id + "_dp" + id + ";\n";
      }
      auto kid = decltype(khrs.size()){};
      for (const auto& khr : khrs) {
        c += khr->generateImplicitEquationDerivatives(
            "p" + id,
            "(this->dt) * dvp" + id + "_dseqe" + id + " * dseq" + id + "_ds" +
                id,
            id, std::to_string(kid));
        ++kid;
      }
      if (this->isCoupledWithPorosityEvolution()) {
        const auto& f =
            bd.getBehaviourData(uh).getStateVariableDescriptionByExternalName(
                tfel::glossary::Glossary::Porosity);
        c += "dfp" + id + "_dd" + f.name + " = ";
        c += "- theta * (this->dt) * dvp" + id + "_dseqe" + id + " * ";
        c += "dseq" + id + "_d" + f.name + ";\n";
      }
    } else {
      if (!this->ihrs.empty()) {
        c += computeElasticLimit(bd, this->ihrs, id);
      }
      c += check;
      c += this->computeFlowRate(bd, sp, id);
      c += "fp" + id + " -= (this->dt) * vp" + id + ";\n";
    }
    return c;
  }  // end of buildFlowImplicitEquations

  ViscoplasticFlowBase::~ViscoplasticFlowBase() = default;

}  // end of namespace mfront::bbrick
