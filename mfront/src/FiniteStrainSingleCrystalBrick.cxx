/*!
 * \file   FiniteStrainSingleCrystalBrick.cxx
 * \brief
 * \author Thomas Helfer
 * \date 04/10/2016
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <fstream>
#include <sstream>
#include <stdexcept>
#include "TFEL/Raise.hxx"
#include "TFEL/Utilities/Data.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/Glossary/Glossary.hxx"
#include "TFEL/Glossary/GlossaryEntry.hxx"
#include "TFEL/System/System.hxx"
#include "MFront/MFrontHeader.hxx"
#include "MFront/MFrontLogStream.hxx"
#include "MFront/AbstractBehaviourDSL.hxx"
#include "MFront/LocalDataStructure.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/ImplicitDSLBase.hxx"
#include "MFront/AbstractNonLinearSystemSolver.hxx"
#include "MFront/BehaviourBrick/BrickUtilities.hxx"
#include "MFront/BehaviourBrick/OptionDescription.hxx"
#include "MFront/BehaviourBrick/HookeStressPotentialBase.hxx"
#include "MFront/FiniteStrainSingleCrystalBrick.hxx"

namespace mfront {

  const char* const
      FiniteStrainSingleCrystalBrick::shiftedDeformationGradientOption =
          "shifted_elastic_deformation_gradient";

  const char* const
      FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute =
          "FiniteStrainSingleCrystalBrick::shifted_elastic_deformation_"
          "gradient";

  const char* const
      FiniteStrainSingleCrystalBrick::normalisationCorrectionsOption =
          "plastic_deformation_gradient_normalisation_corrections";

  const char* const
      FiniteStrainSingleCrystalBrick::normalisationCorrectionsAttribute =
          "FiniteStrainSingleCrystalBrick::plastic_deformation_gradient_"
          "normalisation_corrections";

  FiniteStrainSingleCrystalBrick::FiniteStrainSingleCrystalBrick(
      AbstractBehaviourDSL& dsl_, BehaviourDescription& mb_)
      : BehaviourBrickBase(dsl_, mb_) {
  }  // end of FiniteStrainSingleCrystalBrick::FiniteStrainSingleCrystalBrick

  std::string FiniteStrainSingleCrystalBrick::getName() const {
    return "FiniteStrainSingleCrystal";
  }

  BehaviourBrickDescription FiniteStrainSingleCrystalBrick::getDescription()
      const {
    auto d = BehaviourBrickDescription{};
    d.behaviourType =
        tfel::material::MechanicalBehaviourBase::STANDARDFINITESTRAINBEHAVIOUR;
    d.integrationScheme = IntegrationScheme::IMPLICITSCHEME;
    d.supportedModellingHypotheses = {ModellingHypothesis::TRIDIMENSIONAL};
    d.supportedBehaviourSymmetries = {mfront::ORTHOTROPIC};
    d.requireCrystalStructureDefinition = true;
    d.requireStiffnessTensorDefinition = true;
    d.managedIntegrationVariables.push_back("eel");
    d.managedCodeBlocks = {BehaviourData::ComputePredictionOperator,
                           BehaviourData::ComputeThermodynamicForces,
                           BehaviourData::ComputeTangentOperator};
    return d;
  }  // end of FiniteStrainSingleCrystalBrick::getDescription

  std::vector<bbrick::OptionDescription>
  FiniteStrainSingleCrystalBrick::getOptions(const bool) const {
    auto opts = mfront::bbrick::HookeStressPotentialBase::
        getOrthotropicBehaviourElasticMaterialPropertiesOptions();
    opts.emplace_back(
        FiniteStrainSingleCrystalBrick::shiftedDeformationGradientOption, "",
        bbrick::OptionDescription::BOOLEAN);
    opts.emplace_back(
        FiniteStrainSingleCrystalBrick::normalisationCorrectionsOption,
        "if true (default value), the jacobian and the consistent tangent "
        "operator take into account the normalisation of the inverse of the "
        "plastic deformation gradient increment. Otherwise, the derivatives "
        "of this normalisation are neglected.",
        bbrick::OptionDescription::BOOLEAN);
    return opts;
  }  // end of FiniteStrainSingleCrystalBrick::getOptions

  void FiniteStrainSingleCrystalBrick::initialize(const Parameters& p,
                                                  const DataMap& d) {
    auto throw_if = [](const bool b, const std::string& m) {
      tfel::raise_if(
          b,
          "FiniteStrainSingleCrystalBrick::FiniteStrainSingleCrystalBrick: " +
              m);
    };
    const auto uh = ModellingHypothesis::UNDEFINEDHYPOTHESIS;
    const auto h = ModellingHypothesis::TRIDIMENSIONAL;
    // basic checks
    if (this->bd.areModellingHypothesesDefined()) {
      const auto bmh = this->bd.getModellingHypotheses();
      throw_if(bmh.size() != 1u,
               "the only supported hypothesis is 'Tridimensional'");
      throw_if(*(bmh.begin()) != ModellingHypothesis::TRIDIMENSIONAL,
               "the only supported hypothesis is 'Tridimensional'");
    } else {
      this->bd.setModellingHypotheses({ModellingHypothesis::TRIDIMENSIONAL});
    }
    throw_if(this->bd.getBehaviourType() !=
                 BehaviourDescription::STANDARDFINITESTRAINBEHAVIOUR,
             "this BehaviourBrick is only usable for finite strain behaviours");
    throw_if(
        this->bd.getIntegrationScheme() != BehaviourDescription::IMPLICITSCHEME,
        "this BehaviourBrick is only usable in implicit schemes");
    throw_if(!p.empty(), "no parameters allowed");
    // material symmetry
    if (this->bd.isSymmetryTypeDefined()) {
      throw_if(this->bd.getSymmetryType() != mfront::ORTHOTROPIC,
               "material must be declared orthotropic");
    } else {
      this->bd.setSymmetryType(mfront::ORTHOTROPIC);
    }
    throw_if(this->bd.getElasticSymmetryType() != mfront::ORTHOTROPIC,
             "elastic symmetry type must be orthortropic");
    // declaring the elastic strain as the first integration variable
    throw_if(!this->bd.getBehaviourData(h).getIntegrationVariables().empty(),
             "no integration variable shall be declared before declaring the "
             "'FiniteStrainSingleCrystal' brick");
    // options
    this->checkOptionsNames(d);
    // elastic properties
    auto get_mp = [this, &d](const char* const n) {
      if (d.count(n) == 0) {
        tfel::raise(
            "FiniteStrainSingleCrystalBrick::FiniteStrainSingleCrystalBrick: "
            "option '" +
            std::string(n) + "' is not defined");
      }
      return mfront::getBehaviourDescriptionMaterialProperty(this->dsl, n,
                                                             d.at(n));
    };
    if ((d.count("young_modulus1") != 0) || (d.count("young_modulus2") != 0) ||
        (d.count("young_modulus3") != 0) || (d.count("poisson_ratio12") != 0) ||
        (d.count("poisson_ratio23") != 0) ||
        (d.count("poisson_ratio13") != 0) ||
        (d.count("shear_modulus12") != 0) ||
        (d.count("shear_modulus23") != 0) ||
        (d.count("shear_modulus13") != 0)) {
      std::vector<BehaviourDescription::MaterialProperty> emps = {
          get_mp("young_modulus1"),  get_mp("young_modulus2"),
          get_mp("young_modulus3"),  get_mp("poisson_ratio12"),
          get_mp("poisson_ratio23"), get_mp("poisson_ratio13"),
          get_mp("shear_modulus12"), get_mp("shear_modulus23"),
          get_mp("shear_modulus13")};
      bd.setElasticMaterialProperties(emps);
      bd.setAttribute(BehaviourDescription::computesStiffnessTensor, true,
                      false);
      bd.setAttribute(BehaviourDescription::requiresUnAlteredStiffnessTensor,
                      true, false);
    }
    // shifted deformation gradient
    if (d.count(
            FiniteStrainSingleCrystalBrick::shiftedDeformationGradientOption)) {
      const auto on = std::string(
          FiniteStrainSingleCrystalBrick::shiftedDeformationGradientOption);
      const auto an = std::string(
          FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute);
      const auto& b = d.at(on);
      throw_if(!b.is<bool>(), "invalid type for option '" + on + "'");
      throw_if(this->bd.hasAttribute(an),
               "attribute '" + an + "' already used");
      this->bd.setAttribute(an, b.get<bool>(), false);
    }
    // corrections related to the normalisation of the inverse of the plastic
    // deformation gradient increment
    if (d.count(
            FiniteStrainSingleCrystalBrick::normalisationCorrectionsOption)) {
      const auto on = std::string(
          FiniteStrainSingleCrystalBrick::normalisationCorrectionsOption);
      const auto an = std::string(
          FiniteStrainSingleCrystalBrick::normalisationCorrectionsAttribute);
      const auto& b = d.at(on);
      throw_if(!b.is<bool>(), "invalid type for option '" + on + "'");
      throw_if(this->bd.hasAttribute(an),
               "attribute '" + an + "' already used");
      this->bd.setAttribute(an, b.get<bool>(), false);
    }
    // elastic strain
    VariableDescription eel("StrainStensor", "εᵉˡ", "eel", 1u, 0u);
    eel.description = "elastic strain";
    this->bd.addIntegrationVariable(uh, eel, BehaviourData::UNREGISTRED);
    this->bd.setGlossaryName(h, "eel", tfel::glossary::Glossary::ElasticStrain);
    // declaring the plastic slip
    auto add_plastic_slips = [this, throw_if] {
      throw_if(
          this->bd.getBehaviourData(h).getIntegrationVariables().size() != 1u,
          "no integration variable shall be declared before declaring the "
          "'FiniteStrainSingleCrystal' brick");
      const auto& ss = this->bd.getSlipSystems();
      VariableDescription g("strain", "g", ss.getNumberOfSlipSystems(), 0u);
      g.description = "plastic slip";
      this->bd.addStateVariable(uh, g, BehaviourData::UNREGISTRED);
      this->bd.setEntryName(h, "g", "PlasticSlip");
    };
    if ((!this->bd.hasCrystalStructure()) ||
        (!this->bd.areSlipSystemsDefined())) {
      // no slip systems defined, yet
      auto& idsl = dynamic_cast<ImplicitDSLBase&>(this->dsl);
      idsl.addHook("@SlipSystem", add_plastic_slips);
      idsl.addHook("@GlidingSystem", add_plastic_slips);
      idsl.addHook("@SlidingSystem", add_plastic_slips);
      idsl.addHook("@SlipSystems", add_plastic_slips);
      idsl.addHook("@GlidingSystems", add_plastic_slips);
      idsl.addHook("@SlidingSystems", add_plastic_slips);
    } else {
      add_plastic_slips();
    }
    // declaring the elastic part of the deformation gradient
    VariableDescription Fe("DeformationGradientTensor", "Fe", 1u, 0u);
    if (this->bd.getAttribute<bool>(
            FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute,
            false)) {
      Fe.description = "shifted elastic part of the deformation gradient";
    } else {
      Fe.description = "elastic part of the deformation gradient";
    }
    this->bd.addAuxiliaryStateVariable(h, Fe, BehaviourData::UNREGISTRED);
    if (this->bd.getAttribute<bool>(
            FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute,
            false)) {
      this->bd.setEntryName(h, "Fe",
                            "ShiftedElasticPartOfTheDeformationGradient");
    } else {
      this->bd.setEntryName(h, "Fe", "ElasticPartOfTheDeformationGradient");
    }
    // additional includes
    this->bd.appendToIncludes("#include\"TFEL/Math/General/CubicRoots.hxx\"");
    // set that the tangent operator is computed
    this->bd.setAttribute(h, BehaviourData::hasConsistentTangentOperator, true);
    // reserve some specific variables
    this->bd.reserveName(h, "ss");
    this->bd.reserveName(h, "fsscb_data");
    this->bd.reserveName(h, "fsscb_tprd");
    this->bd.reserveName(h, "fsscb_dfeel_dinv_dFp");
    this->bd.reserveName(h, "fsscb_c");
    this->bd.reserveName(h, "fsscb_iinv_dFp_t");
    this->bd.reserveName(h, "fsscb_mu");
    this->bd.reserveName(h, "fsscb_dC_dFe");
    this->bd.reserveName(h, "fsscb_dS_dFe");
    this->bd.reserveName(h, "fsscb_dtau_dFe");
    this->bd.reserveName(h, "fsscb_dFe_dDF_tot");
    this->bd.reserveName(h, "fsscb_dfeel_dDF");
    this->bd.reserveName(h, "fsscb_Je");
    this->bd.reserveName(h, "fsscb_Jg");
    this->bd.reserveName(h, "fsscb_dinv_Fp_dDF");
    this->bd.reserveName(h, "fsscb_dFe_dDF");
  }  // end of FiniteStrainSingleCrystalBrick::initialize

  void FiniteStrainSingleCrystalBrick::completeVariableDeclaration() const {
    using tfel::glossary::Glossary;
    const auto h = ModellingHypothesis::TRIDIMENSIONAL;
    auto throw_if = [](const bool b, const std::string& m) {
      tfel::raise_if(b,
                     "FiniteStrainSingleCrystalBrick:"
                     ":completeVariableDeclaration: " +
                         m);
    };
    if (getVerboseMode() >= VERBOSE_DEBUG) {
      getLogStream() << "FiniteStrainSingleCrystalBrick::"
                        "completeVariableDeclaration: begin\n";
    }
    // various checks
    throw_if(!this->bd.hasCrystalStructure(), "no crystal structure defined");
    throw_if(!this->bd.areSlipSystemsDefined(), "no slip systems defined");
    // defining the stiffness tensor, if necessary
    if ((!this->bd.getAttribute(BehaviourDescription::requiresStiffnessTensor,
                                false)) &&
        (!this->bd.getAttribute(BehaviourDescription::computesStiffnessTensor,
                                false))) {
      this->bd.setAttribute(BehaviourDescription::requiresStiffnessTensor, true,
                            false);
    }
    LocalDataStructure d;
    d.name = "fsscb_data";
    // local data
    d.addVariable(h, {"DeformationGradientTensor", "dF"});
    d.addVariable(h, {"DeformationGradientTensor", "Fe_tr"});
    d.addVariable(h, {"DeformationGradientTensor", "Fe0"});
    d.addVariable(h, {"StressStensor", "S"});
    d.addVariable(h, {"Tensor", "inv_dFp"});
    d.addVariable(h, {"real", "J_inv_dFp"});
    d.addVariable(h, {"StrainStensor", "tmp"});
    this->bd.addLocalDataStructure(d, BehaviourData::ALREADYREGISTRED);
    if (getVerboseMode() >= VERBOSE_DEBUG) {
      getLogStream() << "FiniteStrainSingleCrystalBrick::"
                        "completeVariableDeclaration: end\n";
    }
  }

  void FiniteStrainSingleCrystalBrick::endTreatment() const {
    const auto h = ModellingHypothesis::TRIDIMENSIONAL;
    const auto cn = this->bd.getClassName() + "SlipSystems<real>";
    const auto normalisation_corrections = this->bd.getAttribute<bool>(
        FiniteStrainSingleCrystalBrick::normalisationCorrectionsAttribute,
        true);
    bbrick::checkNoNormalisationFactor(this->bd, "eel");
    bbrick::checkNoNormalisationFactor(this->bd, "g");
    // the jacobian blocks dfeel_ddg are computed below
    bbrick::checkNoImplicitEquationNormalisationFactor(this->bd, this->dsl,
                                                       "eel");
    // local data values initialisation
    CodeBlock init;
    if (this->bd.getAttribute<bool>(
            FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute,
            false)) {
      init.code = "this->Fe += DeformationGradientTensor::Id();\n";
    }
    init.code +=
        "this->fsscb_data.dF    = (this->F1)*invert(this->F0);\n"
        "this->fsscb_data.Fe0   = this->Fe;\n"
        "this->fsscb_data.Fe_tr = "
        "(this->fsscb_data.dF)*(this->fsscb_data.Fe0);\n"
        "this->eel = computeGreenLagrangeTensor(this->Fe);\n";
    init.members = {"F0", "F1", "Fe", "eel"};
    this->bd.setCode(h, BehaviourData::BeforeInitializeLocalVariables, init,
                     BehaviourData::CREATEORAPPEND, BehaviourData::AT_END);
    const auto update_Fe =
        std::string{
            "this->fsscb_data.inv_dFp = Tensor::Id();\n"
            "for(unsigned short i=0;i!="} +
        cn +
        "::Nss;++i){\n"
        "  this->fsscb_data.inv_dFp -= (this->dg[i])*ss.mu[i];\n"
        "}\n"
        "this->fsscb_data.J_inv_dFp = det(this->fsscb_data.inv_dFp);\n"
        "this->fsscb_data.inv_dFp /= "
        "CubicRoots::cbrt(this->fsscb_data.J_inv_dFp);\n"
        "this->Fe = (this->fsscb_data.Fe_tr)*(this->fsscb_data.inv_dFp);\n";
    if (this->bd.isFinalStateUsableAsInitialEstimate()) {
      // the elastic strain is deduced from the slips
      CodeBlock estimate;
      estimate.code =
          "const auto& ss = " + cn + "::getSlidingSystems();\n" + update_Fe +
          "this->deel = computeGreenLagrangeTensor(this->Fe) - this->eel;\n";
      this->bd.setCode(h, BehaviourData::CompleteInitialEstimate, estimate,
                       BehaviourData::CREATEORAPPEND,
                       BehaviourData::AT_BEGINNING);
    }
    CodeBlock integrator;
    integrator.code =
        "const auto& ss = " + cn +
        "::getSlidingSystems();\n"
        "this->fsscb_data.S = (this->D)*(this->eel+this->deel);\n"
        "this->fsscb_data.tmp = StrainStensor::Id() + "
        "2*(this->eel+this->deel);\n"
        "// Mandel stress tensor\n"
        "const auto M = eval(this->fsscb_data.tmp*(this->fsscb_data.S));\n";
    const auto& idsl = dynamic_cast<const ImplicitDSLBase&>(this->dsl);
    if ((idsl.getSolver().usesJacobian()) &&
        (!idsl.getSolver().requiresNumericalJacobian())) {
      integrator.code +=
          "// Mandel stress tensor derivative\n"
          "const auto dM_ddeel = "
          "eval(2*st2tot2<N,real>::tpld(this->fsscb_data.S)+\n"
          "			    "
          "st2tot2<N,real>::tprd(this->fsscb_data.tmp,this->D));\n";
    }
    integrator.code +=
        update_Fe +
        "feel = this->eel+this->deel-computeGreenLagrangeTensor(this->Fe);\n";
    if ((idsl.getSolver().usesJacobian()) &&
        (!idsl.getSolver().requiresNumericalJacobian())) {
      integrator.code +=
          "const auto fsscb_tprd = "
          "t2tot2<N,real>::tprd(this->fsscb_data.Fe_tr);\n"
          "const auto fsscb_dfeel_dinv_dFp = "
          "t2tost2<N,real>::dCdF(this->Fe)*fsscb_tprd;\n";
      if (normalisation_corrections) {
        integrator.code +=
            "// derivatives of the normalised inverse of the plastic\n"
            "// deformation gradient increment with respect to dg\n"
            "const auto fsscb_c = "
            "CubicRoots::cbrt(this->fsscb_data.J_inv_dFp);\n"
            "const auto fsscb_iinv_dFp_t = "
            "transpose(invert(this->fsscb_data.inv_dFp));\n"
            "for(unsigned short i=0;i!=" +
            cn +
            "::Nss;++i){\n"
            "  const auto fsscb_mu = "
            "eval((ss.mu[i] - ((fsscb_iinv_dFp_t | ss.mu[i]) / 3) * "
            "(this->fsscb_data.inv_dFp)) / fsscb_c);\n"
            "  dfeel_ddg(i) = (fsscb_dfeel_dinv_dFp)*fsscb_mu/2;\n"
            "}\n";
      } else {
        integrator.code +=
            "// the derivatives of the normalisation of the inverse of the\n"
            "// plastic deformation gradient increment are neglected\n"
            "for(unsigned short i=0;i!=" +
            cn +
            "::Nss;++i){\n"
            "  dfeel_ddg(i) = (fsscb_dfeel_dinv_dFp)*ss.mu[i]/2;\n"
            "}\n";
      }
    }
    integrator.members = {"eel", "Fe", "D"};
    this->bd.setCode(h, BehaviourData::Integrator, integrator,
                     BehaviourData::CREATEORAPPEND,
                     BehaviourData::AT_BEGINNING);
    CodeBlock fs;
    fs.code =
        "const auto& ss = " + cn +
        "::getSlidingSystems();\n"
        "this->fsscb_data.inv_dFp = Tensor::Id();\n"
        "for(unsigned short i=0;i!=" +
        cn +
        "::Nss;++i){\n"
        "  this->fsscb_data.inv_dFp -= dg[i]*ss.mu[i];\n"
        "}\n"
        "this->fsscb_data.J_inv_dFp = det(this->fsscb_data.inv_dFp);\n"
        "this->fsscb_data.inv_dFp /= "
        "CubicRoots::cbrt(this->fsscb_data.J_inv_dFp);\n"
        "this->Fe = (this->fsscb_data.Fe_tr)*(this->fsscb_data.inv_dFp);\n"
        "this->fsscb_data.S = (this->D)*(this->eel);\n"
        "this->sig = "
        "convertSecondPiolaKirchhoffStressToCauchyStress(this->fsscb_data.S,"
        "this->Fe);\n";
    if (this->bd.getAttribute<bool>(
            FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute,
            false)) {
      fs.code += "this->Fe -= DeformationGradientTensor::Id();\n";
    }
    fs.members = {"sig", "Fe", "D"};
    this->bd.setCode(h, BehaviourData::ComputeFinalThermodynamicForces, fs,
                     BehaviourData::CREATE, BehaviourData::AT_BEGINNING);
    // tangent operator
    CodeBlock to;
    to.members.insert("Dt");
    if (idsl.getSolver().usesJacobian()) {
      to.attributes["requires_jacobian_decomposition"] = true;
      to.attributes["uses_get_partial_jacobian_invert"] = true;
    }
    to.code =
        "static_cast<void>(smt);\n"
        "const auto& ss = " +
        cn + "::getSlidingSystems();\n";
    if (this->bd.getAttribute<bool>(
            FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute,
            false)) {
      to.code +=
          "const auto fsscb_dC_dFe = "
          "t2tost2<N,real>::dCdF(this->Fe+DeformationGradientTensor::Id());\n";
    } else {
      to.code += "const auto fsscb_dC_dFe = t2tost2<N,real>::dCdF(this->Fe);\n";
    }
    to.code += "const auto fsscb_dS_dFe = eval((this->D)*fsscb_dC_dFe/2);\n";
    if (this->bd.getAttribute<bool>(
            FiniteStrainSingleCrystalBrick::shiftedDeformationGradientAttribute,
            false)) {
      to.code +=
          "const auto fsscb_dtau_dFe = "
          "computePushForwardDerivative(fsscb_dS_dFe,this->fsscb_data.S,this->"
          "Fe+DeformationGradientTensor::Id());\n";
    } else {
      to.code +=
          "const auto fsscb_dtau_dFe = "
          "computePushForwardDerivative(fsscb_dS_dFe,this->fsscb_data.S,this->"
          "Fe);\n";
    }
    to.code +=
        "const auto fsscb_dFe_dDF_tot = "
        "t2tot2<N,real>::tpld(this->fsscb_data.inv_dFp,"
        "                     t2tot2<N,real>::tpld(this->fsscb_data.Fe0));\n"
        "const auto fsscb_dfeel_dDF = "
        "eval(-(fsscb_dC_dFe)*(fsscb_dFe_dDF_tot)/2);\n"
        "st2tost2<N,real> fsscb_Je;\n"
        "tvector<" +
        cn +
        "::Nss,Stensor> fsscb_Jg;\n"
        "getPartialJacobianInvert(fsscb_Je,fsscb_Jg);\n";
    if (normalisation_corrections) {
      to.code +=
          "// derivatives of the normalised inverse of the plastic\n"
          "// deformation gradient increment with respect to dg\n"
          "const auto fsscb_c = "
          "CubicRoots::cbrt(this->fsscb_data.J_inv_dFp);\n"
          "const auto fsscb_iinv_dFp_t = "
          "transpose(invert(this->fsscb_data.inv_dFp));\n"
          "t2tot2<N,real> fsscb_dinv_Fp_dDF(real(0));\n"
          "for(unsigned short i=0;i!=" +
          cn +
          "::Nss;++i){\n"
          "  const auto fsscb_mu = "
          "eval((ss.mu[i] - ((fsscb_iinv_dFp_t | ss.mu[i]) / 3) * "
          "(this->fsscb_data.inv_dFp)) / fsscb_c);\n"
          "  fsscb_dinv_Fp_dDF += (fsscb_mu)^(fsscb_Jg[i]|fsscb_dfeel_dDF);\n"
          "}\n";
    } else {
      to.code +=
          "// the derivatives of the normalisation of the inverse of the\n"
          "// plastic deformation gradient increment are neglected\n"
          "t2tot2<N,real> fsscb_dinv_Fp_dDF(real(0));\n"
          "for(unsigned short i=0;i!=" +
          cn +
          "::Nss;++i){\n"
          "  fsscb_dinv_Fp_dDF += (ss.mu[i])^(fsscb_Jg[i]|fsscb_dfeel_dDF);\n"
          "}\n";
    }
    to.code +=
        "const auto fsscb_dFe_dDF=\n"
        "  "
        "fsscb_dFe_dDF_tot+t2tot2<N,real>::tprd(this->fsscb_data.Fe_tr,fsscb_"
        "dinv_Fp_dDF);\n"
        "Dt = fsscb_dtau_dFe*fsscb_dFe_dDF;\n";
    to.members = {"Fe", "D"};
    const auto ton =
        std::string(BehaviourData::ComputeTangentOperator) + "-DTAU_DDF";
    this->bd.setCode(h, ton, to, BehaviourData::CREATE,
                     BehaviourData::AT_BEGINNING);
  }  // end of FiniteStrainSingleCrystalBrick::endTreatment

  std::vector<tfel::material::ModellingHypothesis::Hypothesis>
  FiniteStrainSingleCrystalBrick::getSupportedModellingHypotheses() const {
    return {ModellingHypothesis::TRIDIMENSIONAL};
  }  // end of FiniteStrainSingleCrystalBrick::getSupportedModellingHypothesis

  FiniteStrainSingleCrystalBrick::~FiniteStrainSingleCrystalBrick() = default;

}  // end of namespace mfront
