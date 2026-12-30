/*!
 * \file
 * mfront/include/MFront/BehaviourBrick/ScalarDamageHookeStressPotentialBase.hxx
 * \brief
 * \author Thomas Helfer
 * \date 30/04/2018
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 * <!-- Local IspellDict: english -->
 */

#ifndef LIB_MFRONT_BEHAVIOURBRICK_SCALARDAMAGEHOOKESTRESSPOTENTIALBASE_HXX
#define LIB_MFRONT_BEHAVIOURBRICK_SCALARDAMAGEHOOKESTRESSPOTENTIALBASE_HXX

#include "MFront/MFrontConfig.hxx"
#include "MFront/BehaviourBrick/HookeStressPotentialBase.hxx"

namespace mfront {

  // forward declaration
  struct MaterialPropertyDescription;

}  // end of namespace mfront

namespace mfront::bbrick {

  /*!
   * \brief base class for stress potential describing the computation of the
   * stress through the Hooke law coupled with an isotropic damage.
   */
  struct MFRONT_VISIBILITY_EXPORT ScalarDamageHookeStressPotentialBase
      : HookeStressPotentialBase {
    //! \brief constructor
    ScalarDamageHookeStressPotentialBase();
    //
    void initialize(BehaviourDescription&,
                    AbstractBehaviourDSL&,
                    const DataMap&) override;
    void endTreatment(BehaviourDescription&,
                      const AbstractBehaviourDSL&) const override;
    [[nodiscard]] std::vector<OptionDescription> getOptions(
        const BehaviourDescription&, const bool) const override;
    [[nodiscard]] std::vector<
        std::tuple<std::string, std::string, mfront::SupportedTypes::TypeFlag>>
    getStressDerivatives(const BehaviourDescription&) const override;
    [[nodiscard]] std::string generateImplicitEquationDerivatives(
        const BehaviourDescription&,
        const std::string&,
        const std::string&,
        const std::string&,
        const bool) const override;
    //! \brief destructor
    ~ScalarDamageHookeStressPotentialBase() override;

   protected:
    void declareComputeElasticPredictionMethod(
        BehaviourDescription&) const override;
    void declareComputeStressWhenStiffnessTensorIsDefined(
        BehaviourDescription&) const override;
    void declareComputeStressForIsotropicBehaviour(
        BehaviourDescription&, LocalDataStructure&) const override;
    void addAxisymmetricalGeneralisedPlaneStressSupport(
        BehaviourDescription&, const AbstractBehaviourDSL&) const override;
    void addGenericTangentOperatorSupport(
        BehaviourDescription&, const AbstractBehaviourDSL&) const override;
    void addGenericPredictionOperatorSupport(
        BehaviourDescription&) const override;
  };  // end of struct ScalarDamageHookeStressPotentialBase

}  // end of namespace mfront::bbrick

#endif /* LIB_MFRONT_BEHAVIOURBRICK_SCALARDAMAGEHOOKESTRESSPOTENTIALBASE_HXX \
        */
