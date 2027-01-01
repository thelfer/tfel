/*!
 * \file   mfront/include/MFront/BehaviourBrick/HookeStressPotentialBase.hxx
 * \brief
 * \author Thomas Helfer
 * \date 20/03/2018
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_BEHAVIOURBRICK_HOOKESTRESSPOTENTIALBASE_HXX
#define LIB_MFRONT_BEHAVIOURBRICK_HOOKESTRESSPOTENTIALBASE_HXX

#include "MFront/MFrontConfig.hxx"
#include "MFront/BehaviourBrick/StressPotential.hxx"

namespace mfront {

  // forward declaration
  struct LocalDataStructure;

}  // end of namespace mfront

namespace mfront::bbrick {

  /*!
   * \brief class describing the computation of the stress through the
   * standard Hooke law.
   */
  struct MFRONT_VISIBILITY_EXPORT HookeStressPotentialBase : StressPotential {
    //! \brief name of the parameter holding the factor used to determine the
    //! residual stiffness
    static const char* const residualStiffnessFactor;
    /*!
     * \return the options associated with material properties which are valid
     * for either an isotropic or an orthotropic behaviour.
     * The following options are defined:
     * - `young_modulus`
     * - `poisson_ratio`
     * - `thermal_expansion`
     */
    [[nodiscard]] static std::vector<OptionDescription>
    getIsotropicBehaviourOptions();
    /*!
     * \return the options associated with material properties which are only
     * valid for an orthotropic behaviour.
     * The following options are defined:
     * - `young_modulus1`
     * - `young_modulus2`
     * - `young_modulus3`
     * - `poisson_ratio12`
     * - `poisson_ratio23`
     * - `poisson_ratio13`
     */
    [[nodiscard]] static std::vector<OptionDescription>
    getOrthotropicBehaviourElasticMaterialPropertiesOptions();
    /*!
     * \return the options associated with material properties which are only
     * valid for an orthotropic behaviour.
     * The following options are defined:
     * - `young_modulus1`
     * - `young_modulus2`
     * - `young_modulus3`
     * - `poisson_ratio12`
     * - `poisson_ratio23`
     * - `poisson_ratio13`
     * - `thermal_expansion1`
     * - `thermal_expansion2`
     * - `thermal_expansion3`
     */
    [[nodiscard]] static std::vector<OptionDescription>
    getOrthotropicBehaviourOptions();
    //! \brief get options only valid for all behaviours
    [[nodiscard]] static std::vector<OptionDescription> getGeneralOptions();
    //! \brief constructor
    HookeStressPotentialBase();
    //
    void initialize(BehaviourDescription&,
                    AbstractBehaviourDSL&,
                    const DataMap&) override;
    void completeVariableDeclaration(
        BehaviourDescription&, const AbstractBehaviourDSL&) const override;
    void endTreatment(BehaviourDescription&,
                      const AbstractBehaviourDSL&) const override;
    void computeElasticPrediction(BehaviourDescription&) const override;
    [[nodiscard]] std::string getName() const override;
    [[nodiscard]] std::vector<OptionDescription> getOptions(
        const BehaviourDescription&, const bool) const override;
    [[nodiscard]] std::vector<Hypothesis> getSupportedModellingHypotheses(
        const BehaviourDescription&,
        const AbstractBehaviourDSL&) const override;
    [[nodiscard]] std::string getStressNormalisationFactor(
        const BehaviourDescription&) const override;
    [[nodiscard]] std::string getEquivalentStressLowerBound(
        const BehaviourDescription&) const override;
    //! \brief destructor
    ~HookeStressPotentialBase() override;

   protected:
    /*!
     * \return the name of the member holding the stiffness tensor at the end of
     * the time step, i.e. `D_tdt`, or `D` if the stiffness tensor is constant
     * during the time step.
     * \param[in] bd: behaviour description
     */
    [[nodiscard]] static std::string getFinalStiffnessTensor(
        const BehaviourDescription&);
    /*!
     * \brief declared the `BehaviourData::ComputeStress` and
     * `BehaviourData::ComputeFinalStress` code blocks when either the
     * `BehaviourDescription::requiresStiffnessTensor` attribute or the
     * `BehaviourDescription::computesStiffnessTensor` attribute
     * has been set.
     * \param[in] bd: behaviour description
     */
    virtual void declareComputeStressWhenStiffnessTensorIsDefined(
        BehaviourDescription&) const = 0;
    /*!
     * \brief complete the variable description in the case of isotropic
     * behaviours when the stiffness tensor is not defined.
     * This method is meant to define the `BehaviourData::ComputeStress`
     * and `BehaviourData::ComputeFinalStress` code blocks.
     * \param[in] bd: behaviour description
     * \param[in] d: local data structure
     */
    virtual void declareComputeStressForIsotropicBehaviour(
        BehaviourDescription&, LocalDataStructure&) const = 0;
    /*!
     * \brief treat the case of orthotropic behaviours when the stiffness
     * tensor is not defined.
     * This case is generally not supported and lead to an error.
     * \param[in] bd: behaviour description
     */
    virtual void declareComputeStressForOrthotropicBehaviour(
        BehaviourDescription&) const;
    /*!
     * \brief add support for the AXISYMMETRICALGENERALISEDPLANESTRESS
     * modelling hypothesis
     * \param[in] bd: behaviour description
     * \param[in] dsl: behaviour domain language
     */
    virtual void addAxisymmetricalGeneralisedPlaneStressSupport(
        BehaviourDescription&, const AbstractBehaviourDSL&) const;
    /*!
     * \brief add support for the PLANESTRESS modelling hypothesis
     * \param[in] bd: behaviour description
     * \param[in] dsl: behaviour domain language
     */
    virtual void addPlaneStressSupport(BehaviourDescription&,
                                       const AbstractBehaviourDSL&) const;
    /*!
     * \brief when a variable with the glossary name `broken` is declared,
     * this method adds the computation of a residual stiffness matrix at
     * the beginning of the given code block.
     * \param[in] bd: behaviour description
     * \param[in] c: code block name.
     */
    virtual void addBrokenOperatorSupport(BehaviourDescription&,
                                          const std::string&) const;
    /*!
     * \brief when a variable with the glossary name `broken` is declared,
     * this method adds the computation of a residual stiffness matrix.
     * \param[in] bd: behaviour description
     */
    virtual void addBrokenPredictionOperatorSupport(
        BehaviourDescription&) const;
    /*!
     * \brief add the generic prediction operator computation.
     * \param[in] bd: behaviour description
     * \note this method is called after `addBrokenPredictionOperatorSupport`
     */
    virtual void addGenericPredictionOperatorSupport(
        BehaviourDescription&) const = 0;
    /*!
     * \brief when a variable with the glossary name `broken` is declared,
     * this method adds the computation of a residual stiffness matrix.
     * \param[in] bd: behaviour description
     * \param[in] dsl: behaviour domain language
     */
    virtual void addBrokenTangentOperatorSupport(BehaviourDescription&) const;
    /*!
     * \brief add the generic tangent operator computation
     * \param[in] bd: behaviour description
     * \param[in] dsl: behaviour domain language
     * \note this method is called after `addBrokenTangentOperatorSupport`
     */
    virtual void addGenericTangentOperatorSupport(
        BehaviourDescription&, const AbstractBehaviourDSL&) const = 0;
    /*!
     * \brief declare the compute elastic prediction method
     * \param[in] bd: behaviour description
     */
    virtual void declareComputeElasticPredictionMethod(
        BehaviourDescription&) const = 0;
    //! \brief plane stress support;
    bool pss = true;
    //! \brief generic tangent operator support
    bool gto = true;
    //! \brief generic prediction operator support
    bool gpo = true;
  };  // end of struct HookeStressPotentialBase

}  // end of namespace mfront::bbrick

#endif /* LIB_MFRONT_BEHAVIOURBRICK_HOOKESTRESSPOTENTIALBASE_HXX */
