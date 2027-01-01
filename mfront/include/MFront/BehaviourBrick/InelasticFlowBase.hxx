/*!
 * \file   include/MFront/BehaviourBrick/InelasticFlowBase.hxx
 * \brief
 * \author Thomas Helfer
 * \date 15/03/2018
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_BEHAVIOURBRICK_INELASTICFLOWBASE_HXX
#define LIB_MFRONT_BEHAVIOURBRICK_INELASTICFLOWBASE_HXX

#include <vector>
#include "MFront/MFrontConfig.hxx"
#include "MFront/BehaviourBrick/PorosityEvolutionAlgorithm.hxx"
#include "MFront/BehaviourBrick/InelasticFlow.hxx"

namespace mfront::bbrick {

  /*!
   * \brief an helper class which provide common method for all inelastic
   * potentials.
   */
  struct MFRONT_VISIBILITY_EXPORT InelasticFlowBase : InelasticFlow {
    void initialize(BehaviourDescription&,
                    AbstractBehaviourDSL&,
                    const std::string&,
                    const DataMap&) override;
    void setPorosityEvolutionHandled(const bool) override;
    [[nodiscard]] bool isCoupledWithPorosityEvolution() const override;
    void endTreatment(BehaviourDescription&,
                      const AbstractBehaviourDSL&,
                      const StressPotential&,
                      const std::string&) const override;
    void completeVariableDeclaration(BehaviourDescription&,
                                     const AbstractBehaviourDSL&,
                                     const std::string&) const override;
    [[nodiscard]] std::vector<OptionDescription> getOptions() const override;
    [[nodiscard]] bool requiresActivationState() const override;
    void computeInitialActivationState(BehaviourDescription&,
                                       const StressPotential&,
                                       const std::string&) const override;
    [[nodiscard]] std::string computePredictorCorrection(
        const BehaviourDescription&,
        const StressPotential&,
        const std::string&) const override;
    [[nodiscard]] std::string updateNextEstimateOfThePorosityIncrement(
        const BehaviourDescription&, const std::string&) const override;
    [[nodiscard]] std::string updatePorosityUpperBound(
        const BehaviourDescription&, const std::string&) const override;
    //! \brief destructor
    ~InelasticFlowBase() override;

   protected:
    //! \brief policy on how the porosity affects the flow rule
    enum PorosityEffectOnFlowRule {
      /*!
       * \brief default choice. The effect of the porosity depends
       * on the stress criterion (see the
       * `StressCriterion::getPorosityEffectOnEquivalentPlasticStrain`
       * method).
       */
      UNDEFINED_POROSITY_EFFECT_ON_EQUIVALENT_PLASTIC_STRAIN,
      /*!
       * \brief This value indicate that the flow rule is not affected by the
       * porosity evolution.
       */
      NO_POROSITY_EFFECT_ON_EQUIVALENT_PLASTIC_STRAIN,
      /*!
       * \brief This value indicate that the flow rule must be corrected by
       * the standard \f$(1-f)\f$ factor where \f$f\f$ is the porosity.
       */
      STANDARD_POROSITY_CORRECTION_ON_EQUIVALENT_PLASTIC_STRAIN
    };
    /*!
     * \brief check the validity of the options passed
     * \param[in] d: options
     */
    virtual void checkOptions(const DataMap&) const;
    //! \return the effect of the porosity on the flow rule.
    [[nodiscard]] virtual PorosityEffectOnFlowRule
    getPorosityEffectOnEquivalentPlasticStrain() const;
    //! \return if this flow contributes to porosity growth
    [[nodiscard]] virtual bool contributesToPorosityGrowth() const;
    /*!
     * \brief add the contribution of this inelastic flow to the implicit
     * equation associated with the porosity evolution.
     * \param[in] ib: integrator code block
     * \param[in] dsl: abstract behaviour dsl
     * \param[in] bd: behaviour description
     * \param[in] sp: stress potential
     * \param[in] id: flow id
     */
    virtual void
    addFlowContributionToTheImplicitEquationAssociatedWithPorosityEvolution(
        CodeBlock&,
        const BehaviourDescription&,
        const AbstractBehaviourDSL&,
        const StressPotential&,
        const std::string&) const;
    /*!
     * \brief compute the effective stress at \f$t+\theta\,dt\f$.
     * \param[in] id: flow id
     */
    [[nodiscard]] virtual std::string computeEffectiveStress(
        const std::string& id) const;
    /*!
     * \brief compute the porosity at \f$t+\theta\,dt\f$.
     * \param[in] bd: behaviour description
     */
    [[nodiscard]] virtual std::string computePorosity(
        const BehaviourDescription&) const;
    //! \return true if the stress criterion, the flow criterion and the
    //! kinematic hardening rules allow the correction of the elastic prediction
    [[nodiscard]] bool isPredictorCorrectionAllowed() const;
    /*!
     * \return the code defining `ddp`+id, the correction of the increment of
     * the equivalent strain used by the `computePredictorCorrection` method.
     *
     * This code can use the variables defined by the stress criterion and by
     * the isotropic hardening rules and the variable `mfront_H`+id, which is
     * the opposite of the derivative of `seq`+id - `R`+id with respect to the
     * increment of the equivalent strain.
     *
     * By default, this method throws an exception. It must be implemented if
     * the `isPredictorCorrectionEfficient` method returns true.
     *
     * \param[in] bd: behaviour description
     * \param[in] sp: stress potential
     * \param[in] id: flow id
     */
    [[nodiscard]] virtual std::string computeEquivalentStrainCorrection(
        const BehaviourDescription&,
        const StressPotential&,
        const std::string&) const;
    /*!
     * \param[in] bd: behaviour description
     * \param[in] sp: stress potential
     * \param[in] id: flow id
     * \param[in] b: tells if an analytical jacobian is required
     */
    [[nodiscard]] virtual std::string buildFlowImplicitEquations(
        const BehaviourDescription&,
        const StressPotential&,
        const std::string&,
        const bool) const = 0;
    //! \brief stress criterion
    std::shared_ptr<StressCriterion> sc;
    //! \brief flow criterion
    std::shared_ptr<StressCriterion> fc;
    //! \brief isotropic hardening rules
    std::vector<std::shared_ptr<IsotropicHardeningRule>> ihrs;
    //! \brief kinematic hardening rules
    std::vector<std::shared_ptr<KinematicHardeningRule>> khrs;
    //! \brief Effect of the porosity on the flow rule.
    PorosityEffectOnFlowRule porosity_effect_on_equivalent_plastic_strain =
        UNDEFINED_POROSITY_EFFECT_ON_EQUIVALENT_PLASTIC_STRAIN;
    //! \brief algorithm used to handle the porosity evolution
    PorosityEvolutionAlgorithm porosity_evolution_algorithm =
        PorosityEvolutionAlgorithm::STAGGERED_SCHEME;
    /*!
     * \brief minimum value of the cosine of the angle between two successive
     * estimates of the flow direction. If the computed angle is lower than
     * this threshold, the Newton step is rejected.
     *
     * \note the value of this parameter must be in the range [-1:1]. If this
     * parameter is not in that range (which is the default), the code
     * checking the value of the cosine is not generated.
     */
    double cosine_threshold = 2;
    /*!
     * \brief a factor \f$alpha\f$ which gives the threshold below which the
     * check on the cosine of the angle between two successive
     * estimates of the flow direction is performed, i.e. the test is
     * performed if the iteration counter is greater than \f$alpha \cdot
     * i_{\max{}}\f$ where \f$i_{\max{}}\f$ is the maximum number of
     * iterations.
     */
    double cosine_check_minimum_iteration_factor = 0;
    /*!
     * \brief a factor \f$alpha\f$ which gives the threshold upper which the
     * check on the cosine of the angle between two successive
     * estimates of the flow direction is performed, i.e. the test is
     * performed if the iteration counter is below \f$alpha \cdot
     * i_{\max{}}\f$ where \f$i_{\max{}}\f$ is the maximum number of
     * iterations.
     */
    double cosine_check_maximum_iteration_factor = 1;
    /*!
     * \brief flag stating that the porosity evolution is handled by the brick
     */
    bool porosity_evolution_explicitely_handled = false;
    /*!
     * \brief flag stating if the contribution to the porosity growth
     * associated with this flow, if any, must be saved in a dedicated
     * auxiliary state variable.
     */
    bool save_porosity_increase = false;
    /*!
     * \brief external name of equivalent strain.
     *
     * \note The default external name depends on the inelastic flow.
     * For instance, this defaults to `EquivalentPlasticStrain` + id,
     * where id is the identifier of the inelastic flow for plastic
     * flows.
     */
    std::string equivalent_strain_external_name;
    /*!
     * \brief flag stating if the equivalent stress at the middle of the time
     * step must be saved in a dedicated auxiliary state variable.
     */
    bool save_stress_criterion = false;
    /*!
     * \brief external name of the auxiliary state variable in which the stress
     * criterion shall be saved if `save_stress_criterion` is `true`.
     *
     * This defaults to `EquivalentStress` + id, where id is the identifier of
     * the inelastic flow
     */
    std::string stress_criterion_external_name;
    /*!
     * \brief flag stating if the yield surface radius at the middle of the time
     * step must be saved in a dedicated auxiliary state variable.
     */
    bool save_yield_surface_radius = false;
    /*!
     * \brief external name of the auxiliary state variable in which the yield
     * surface radius shall be saved if `save_yield_surface_radius` is `true`.
     *
     * This defaults to `YieldSurfaceRadius` + id, where id is the identifier of
     * the inelastic flow
     */
    std::string yield_surface_radius_external_name;
  };  // end of struct InelasticFlowBase

}  // end of namespace mfront::bbrick

#endif /* LIB_MFRONT_BEHAVIOURBRICK_INELASTICFLOWBASE_HXX */
