/*!
 * \file   mfront/includes/MFront/StandardElastoViscoPlasticityBrick.hxx
 * \brief
 * \author Thomas Helfer
 * \date   15/03/2018
 * \copyright Copyright (C) 2006-present CEA, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_STANDARDELASTOVISCOPLASTICITYBRICK_HXX
#define LIB_MFRONT_STANDARDELASTOVISCOPLASTICITYBRICK_HXX

#include <memory>
#include "MFront/BehaviourBrickBase.hxx"

namespace mfront {

  namespace bbrick {
    // forward declaration
    struct StressPotential;
    // forward declaration
    struct InelasticFlow;
  }  // end of namespace bbrick

  /*!
   * \brief The `StandardElastoViscoPlasticityBrick` is meant to describe a
   * behaviour based on:
   * - a stress potential describing how the stress is computed. The most
   *   used one will probably be the `Hooke` stress potential.
   * - a list of inelastic flows which describe how inelastic strains evolve.
   */
  struct StandardElastoViscoPlasticityBrick : public BehaviourBrickBase {
    /*!
     * \brief constructor
     * \param[in] dsl_ : calling domain specific language
     * \param[in] bd_  : behaviour description
     */
    StandardElastoViscoPlasticityBrick(AbstractBehaviourDSL&,
                                       BehaviourDescription&);
    std::string getName() const override;
    BehaviourBrickDescription getDescription() const override;
    std::vector<bbrick::OptionDescription> getOptions(
        const bool) const override;
    void initialize(const Parameters&, const DataMap&) override;
    std::vector<Hypothesis> getSupportedModellingHypotheses() const override;
    void completeVariableDeclaration() const override;
    void endTreatment() const override;
    //! destructor
    ~StandardElastoViscoPlasticityBrick() override;

   private:
    //! stress potential
    std::shared_ptr<bbrick::StressPotential> stress_potential;
    //! inelastic flows
    std::vector<std::shared_ptr<bbrick::InelasticFlow>> flows;

  };  // end of StandardElastoViscoPlasticityBrick

}  // end of namespace mfront

#endif /* LIB_MFRONT_STANDARDELASTOVISCOPLASTICITYBRICK_HXX */
