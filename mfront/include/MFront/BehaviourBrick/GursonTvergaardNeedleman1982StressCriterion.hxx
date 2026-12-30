/*!
 * \file
 * mfront/include/MFront/BehaviourBrick/GursonTvergaardNeedleman1982StressCriterion.hxx
 * \brief
 * \author Thomas Helfer, Jérémy Hure, Mohamed Shokeir
 * \date 20/07/2020
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_BEHAVIOURBRICK_GURSON_TVERGAARD_NEEDLEMAN_1982_STRESSCRITERION_HXX
#define LIB_MFRONT_BEHAVIOURBRICK_GURSON_TVERGAARD_NEEDLEMAN_1982_STRESSCRITERION_HXX

#include "MFront/BehaviourBrick/StandardPorousStressCriterionBase.hxx"

namespace mfront::bbrick {

  /*!
   * \brief implementation of the MichelAndSuquet1992HollowSphere stress
   * criterion
   */
  struct GursonTvergaardNeedleman1982StressCriterion
      : StandardPorousStressCriterionBase {
    //! \brief constructor
    GursonTvergaardNeedleman1982StressCriterion();
    /*!
     * \brief constructor
     * \param[in] n: name of the stress criterion
     */
    explicit GursonTvergaardNeedleman1982StressCriterion(const std::string&);
    //
    [[nodiscard]] std::vector<BehaviourSymmetry>
    getSupportedBehaviourSymmetries() const override;
    [[nodiscard]] std::vector<OptionDescription> getOptions() const override;
    [[nodiscard]] PorosityEffectOnFlowRule
    getPorosityEffectOnEquivalentPlasticStrain() const override;
    [[nodiscard]] std::string updatePorosityUpperBound(
        const BehaviourDescription&,
        const std::string&,
        const Role) const override;
    //! \brief destructor
    ~GursonTvergaardNeedleman1982StressCriterion() override;

   protected:
    void initializeMissingMaterialProperty(const std::string&) override;
    [[nodiscard]] std::string generateMissingMaterialPropertyInitializationCode(
        BehaviourDescription&,
        const AbstractBehaviourDSL&,
        const std::string&,
        const Role,
        const std::string&) override;

  };  // end of struct GursonTvergaardNeedleman1982StressCriterion

}  // end of namespace mfront::bbrick

#endif /* LIB__MFRONT_BEHAVIOURBRICK_GURSON_TVERGAARD_NEEDLEMAN_1982_STRESSCRITERION_HXX \
        */
