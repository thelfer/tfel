/*!
 * \file   include/MFront/GenericBehaviour/BehaviourData.hxx
 * \brief
 * \author Thomas Helfer
 * \date 02/07/2018
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_GENERICBEHAVIOUR_BEHAVIOURDATA_HXX
#define LIB_MFRONT_GENERICBEHAVIOUR_BEHAVIOURDATA_HXX

#include <utility>
#include <concepts>
#include <type_traits>
#include "TFEL/Material/ModellingHypothesis.hxx"
#include "MFront/GenericBehaviour/Types.hxx"
#include "MFront/GenericBehaviour/BehaviourData.h"

namespace mfront::gb {

  //! \brief a simple alias
  using BehaviourData = ::mfront_gb_BehaviourData;

  /*!
   * \brief numeric type of the data of a behaviour
   * \tparam BehaviourDataType: `mfront_gb_BehaviourData` structure or its
   * counterpart for another numeric type
   */
  template <typename BehaviourDataType>
  using numeric_type =
      std::remove_cvref_t<decltype(std::declval<BehaviourDataType&>().dt)>;

  /*!
   * \brief concept satisfied by the structures describing the state of a
   * material with the given numeric type, i.e. `mfront_gb_State`,
   * `mfront_gb_InitialState` or their counterparts for another numeric type
   * \tparam StateType: tested type
   * \tparam NumericType: numeric type
   */
  template <typename StateType, typename NumericType>
  concept StateConcept = requires(const StateType& s) {
    { *(s.gradients) } -> std::same_as<const NumericType&>;
    s.thermodynamic_forces;
    s.internal_state_variables;
  };

  /*!
   * \brief concept satisfied by the structures describing the data of a
   * behaviour with the given numeric type, i.e. `mfront_gb_BehaviourData` or
   * its counterparts for another numeric type.
   *
   * The behaviours are templates on the numeric type: they can be built from
   * any structure satisfying this concept, including the ones defined for a
   * class used as numeric type.
   * \tparam BehaviourDataType: tested type
   * \tparam NumericType: numeric type
   */
  template <typename BehaviourDataType, typename NumericType>
  concept BehaviourDataConcept = requires(const BehaviourDataType& d) {
    { *(d.K) } -> std::same_as<NumericType&>;
    { d.s0 } -> StateConcept<NumericType>;
    { d.s1 } -> StateConcept<NumericType>;
  };

  /*!
   * \brief structure returning the number of elastic properties
   * required to build the stiffness tensor
   * \tparam H: modelling hypothesis
   * \tparam b: true for isotropic elastic behaviours, false for
   * orthotropic elasticbehaviours
   */
  template <tfel::material::ModellingHypothesis::Hypothesis, const bool>
  struct ElasticMaterialPropertiesNumber;

  /*!
   * \brief structure returning the number of material properties
   * required to build the thermal expansion coefficient tensor
   * \tparam b: true for isotropic elastic behaviours, false for
   * orthotropic elasticbehaviours
   */
  template <const bool>
  struct ThermalExpansionCoefficientPropertiesNumber;

  template <>
  struct ThermalExpansionCoefficientPropertiesNumber<true> {
    static constexpr unsigned short value = 1u;
  };  // end of struct ThermalExpansionCoefficientPropertiesNumber<true>

  template <>
  struct ThermalExpansionCoefficientPropertiesNumber<false> {
    static constexpr unsigned short value = 3u;
  };  // end of struct ThermalExpansionCoefficientPropertiesNumber<false>

  template <unsigned short N>
  struct OrthotropicElasticMaterialPropertiesNumber;

  template <>
  struct OrthotropicElasticMaterialPropertiesNumber<1u> {
    static constexpr unsigned short value = 6u;
  };  // end of OrthotropicElasticMaterialPropertiesNumber<1u>

  template <>
  struct OrthotropicElasticMaterialPropertiesNumber<2u> {
    static constexpr unsigned short value = 7u;
  };  // end of struct OrthotropicElasticMaterialPropertiesNumber<2u>

  template <>
  struct OrthotropicElasticMaterialPropertiesNumber<3u> {
    static constexpr unsigned short value = 9u;
  };  // end of OrthotropicElasticMaterialPropertiesNumber<3u>

  //! \brief partial specialisation for elastic isotropic behaviour
  template <tfel::material::ModellingHypothesis::Hypothesis H>
  struct ElasticMaterialPropertiesNumber<H, true> {
    static constexpr unsigned short value = 2u;
  };  // end of ElasticMaterialPropertiesNumber<H,true>

  //! \brief partial specialisation for elastic isotropic behaviour
  template <tfel::material::ModellingHypothesis::Hypothesis H>
  struct ElasticMaterialPropertiesNumber<H, false>
      : OrthotropicElasticMaterialPropertiesNumber<
            tfel::material::ModellingHypothesisToSpaceDimension<H>::value> {
  };  // end of ElasticMaterialPropertiesNumber<H,false>

  template <tfel::material::ModellingHypothesis::Hypothesis H,
            const bool,
            const bool,
            const bool,
            const bool>
  struct ThermoElasticMaterialPropertiesNumber;

  template <tfel::material::ModellingHypothesis::Hypothesis H,
            const bool es,
            const bool bs>
  struct ThermoElasticMaterialPropertiesNumber<H, false, es, false, bs> {
    static constexpr unsigned short value = 0u;
  };

  template <tfel::material::ModellingHypothesis::Hypothesis H,
            const bool es,
            const bool bs>
  struct ThermoElasticMaterialPropertiesNumber<H, true, es, false, bs> {
    static constexpr unsigned short value =
        ElasticMaterialPropertiesNumber<H, es>::value;
  };

  template <tfel::material::ModellingHypothesis::Hypothesis H,
            const bool es,
            const bool bs>
  struct ThermoElasticMaterialPropertiesNumber<H, false, es, true, bs> {
    static constexpr unsigned short value =
        ThermalExpansionCoefficientPropertiesNumber<bs>::value;
  };

  template <tfel::material::ModellingHypothesis::Hypothesis H,
            const bool es,
            const bool bs>
  struct ThermoElasticMaterialPropertiesNumber<H, true, es, true, bs> {
    static constexpr unsigned short value =
        ElasticMaterialPropertiesNumber<H, es>::value +
        ThermalExpansionCoefficientPropertiesNumber<bs>::value;
  };

}  // end of namespace mfront::gb

#endif /* LIB_MFRONT_GENERICBEHAVIOUR_BEHAVIOURDATA_HXX */
