/*!
 * \file   KinematicHardeningRuleBase.hxx
 * \brief
 * \author Thomas Helfer
 * \date 04/04/2018
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_BEHAVIOURBRICK_KINEMATICHARDENINGRULEBASE_HXX
#define LIB_MFRONT_BEHAVIOURBRICK_KINEMATICHARDENINGRULEBASE_HXX

#include "MFront/MFrontConfig.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/BehaviourBrick/KinematicHardeningRule.hxx"

namespace mfront::bbrick {

  /*!
   * \brief class describing the Prager kinematic hardening rule
   */
  struct MFRONT_VISIBILITY_EXPORT KinematicHardeningRuleBase
      : KinematicHardeningRule {
    void initialize(BehaviourDescription&,
                    AbstractBehaviourDSL&,
                    const std::string&,
                    const std::string&,
                    const DataMap&) override;
    void endTreatment(BehaviourDescription&,
                      const AbstractBehaviourDSL&,
                      const std::string&,
                      const std::string&) const override;
    [[nodiscard]] std::vector<OptionDescription> getOptions() const override;
    [[nodiscard]] std::vector<std::string> getKinematicHardeningsVariables(
        const std::string&, const std::string&) const override;
    [[nodiscard]] std::string computeKinematicHardeningsInitialValues(
        const std::string&, const std::string&) const override;
    [[nodiscard]] std::string computeKinematicHardenings(
        const std::string&, const std::string&) const override;
    [[nodiscard]] std::string getBackStrainVariable(
        const std::string&, const std::string&) const override;
    [[nodiscard]] std::string getBackStressDerivative(
        const std::string&, const std::string&) const override;
    [[nodiscard]] std::string generateImplicitEquationDerivatives(
        const std::string&,
        const std::string&,
        const std::string&,
        const std::string&) const override;
    //! destructor
    ~KinematicHardeningRuleBase() override;

   protected:
    //! \brief kinematic hardening moduli
    BehaviourDescription::MaterialProperty C;

  };  // end of struct KinematicHardeningRule

}  // end of namespace mfront::bbrick

#endif /* LIB_MFRONT_BEHAVIOURBRICK_KINEMATICHARDENINGRULEBASE_HXX */
