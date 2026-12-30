/*!
 * \file   include/TFEL/PhysicalConstants-6.0.0.hxx
 * \brief This file corresponds to the value of the constants used since
 * version 6.0.0
 *
 * \author Thomas Helfer
 * \date 18/08/2017
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_PHYSICALCONSTANTS_6_0_0_HXX
#define LIB_TFEL_PHYSICALCONSTANTS_6_0_0_HXX

#include "TFEL/Config/TFELConfig.hxx"
#include "TFEL/Math/qt.hxx"

namespace tfel::v6_0_0 {

  template <typename NumericType = double, bool use_quantities = false>
  struct PhysicalConstants;

  /*!
   * \brief partial specialisation when quantities are used */
  template <typename NumericType>
  struct PhysicalConstants<NumericType, true> {
    //! a simple alias
    template <int N1, int N2, int N3, int N4, int N5, int N6, int N7>
    using quantity = tfel::math::qt<
        typename tfel::math::unit::UnitRebind<
            tfel::math::unit::makeUnitExponents<N1, N2, N3, N4, N5, N6, N7>()>::
            type,
        NumericType>;
    //! Atomic mass constant (kg)
    static constexpr auto AtomicMassConstant =
        quantity<1, 0, 0, 0, 0, 0, 0>(1.66053906892e-27);
    //! Atomic mass constant (kg)
    static constexpr auto mu = quantity<1, 0, 0, 0, 0, 0, 0>(1.66053906892e-27);
    //! Avogadro constant (mol-1)
    static constexpr auto AvogadroConstant =
        quantity<0, 0, 0, 0, 0, 0, -1>(6.02214076e+23);
    //! Avogadro constant (mol-1)
    static constexpr auto Na = quantity<0, 0, 0, 0, 0, 0, -1>(6.02214076e+23);
    //! Boltzmann constant (J.K-1)
    static constexpr auto BoltzmannConstant =
        quantity<1, 2, -2, 0, -1, 0, 0>(1.380649e-23);
    //! Boltzmann constant (J.K-1)
    static constexpr auto kb = quantity<1, 2, -2, 0, -1, 0, 0>(1.380649e-23);
    //! Conductance quantum (S)
    static constexpr auto ConductanceQuantum =
        quantity<-1, -2, 3, 2, 0, 0, 0>(7.7480917298636506e-05);
    //! Conductance quantum (S)
    static constexpr auto G0 =
        quantity<-1, -2, 3, 2, 0, 0, 0>(7.7480917298636506e-05);
    //! Electric constant (F.m-1)
    static constexpr auto ElectricConstant =
        quantity<-1, -3, 4, 2, 0, 0, 0>(8.8541878188e-12);
    //! Electric constant (F.m-1)
    static constexpr auto e0 =
        quantity<-1, -3, 4, 2, 0, 0, 0>(8.8541878188e-12);
    //! Electron mass (kg)
    static constexpr auto ElectronMass =
        quantity<1, 0, 0, 0, 0, 0, 0>(9.1093837139e-31);
    //! Electron mass (kg)
    static constexpr auto me = quantity<1, 0, 0, 0, 0, 0, 0>(9.1093837139e-31);
    //! Electron volt (J)
    static constexpr auto ElectronVolt =
        quantity<1, 2, -2, 0, 0, 0, 0>(1.602176634e-19);
    //! Electron volt (J)
    static constexpr auto eV = quantity<1, 2, -2, 0, 0, 0, 0>(1.602176634e-19);
    //! Elementary charge (C)
    static constexpr auto ElementaryCharge =
        quantity<0, 0, 1, 1, 0, 0, 0>(1.602176634e-19);
    //! Elementary charge (C)
    static constexpr auto e = quantity<0, 0, 1, 1, 0, 0, 0>(1.602176634e-19);
    //! Faraday constant (C.mol-1)
    static constexpr auto FaradayConstant =
        quantity<0, 0, 1, 1, 0, 0, -1>(96485.33212331002);
    //! Faraday constant (C.mol-1)
    static constexpr auto F = quantity<0, 0, 1, 1, 0, 0, -1>(96485.33212331002);
    //! Fine-structure constant
    static constexpr auto FineStructureConstant = NumericType(0.0072973525643);
    //! Fine-structure constant
    static constexpr auto a = NumericType(0.0072973525643);
    //! Molar gas constant (J.mol-1.K-1)
    static constexpr auto MolarGasConstant =
        quantity<1, 2, -2, 0, -1, 0, -1>(8.31446261815324);
    //! Molar gas constant (J.mol-1.K-1)
    static constexpr auto R =
        quantity<1, 2, -2, 0, -1, 0, -1>(8.31446261815324);
    //! Stefan-Boltzmann constant (W.m-2.K-4)
    static constexpr auto StefanBoltzmannConstant =
        quantity<1, 0, -3, 0, -4, 0, 0>(5.6703744191844295e-08);
    //! Stefan-Boltzmann constant (W.m-2.K-4)
    static constexpr auto s =
        quantity<1, 0, -3, 0, -4, 0, 0>(5.6703744191844295e-08);
  };  // end of PhysicalConstants
  /*!
   * \brief partial specialisation when quantities are not used */
  template <typename NumericType>
  struct PhysicalConstants<NumericType, false> {
    //! Atomic mass constant (kg)
    static constexpr auto AtomicMassConstant = NumericType(1.66053906892e-27);
    //! Atomic mass constant (kg)
    static constexpr auto mu = NumericType(1.66053906892e-27);
    //! Avogadro constant (mol-1)
    static constexpr auto AvogadroConstant = NumericType(6.02214076e+23);
    //! Avogadro constant (mol-1)
    static constexpr auto Na = NumericType(6.02214076e+23);
    //! Boltzmann constant (J.K-1)
    static constexpr auto BoltzmannConstant = NumericType(1.380649e-23);
    //! Boltzmann constant (J.K-1)
    static constexpr auto kb = NumericType(1.380649e-23);
    //! Conductance quantum (S)
    static constexpr auto ConductanceQuantum =
        NumericType(7.7480917298636506e-05);
    //! Conductance quantum (S)
    static constexpr auto G0 = NumericType(7.7480917298636506e-05);
    //! Electric constant (F.m-1)
    static constexpr auto ElectricConstant = NumericType(8.8541878188e-12);
    //! Electric constant (F.m-1)
    static constexpr auto e0 = NumericType(8.8541878188e-12);
    //! Electron mass (kg)
    static constexpr auto ElectronMass = NumericType(9.1093837139e-31);
    //! Electron mass (kg)
    static constexpr auto me = NumericType(9.1093837139e-31);
    //! Electron volt (J)
    static constexpr auto ElectronVolt = NumericType(1.602176634e-19);
    //! Electron volt (J)
    static constexpr auto eV = NumericType(1.602176634e-19);
    //! Elementary charge (C)
    static constexpr auto ElementaryCharge = NumericType(1.602176634e-19);
    //! Elementary charge (C)
    static constexpr auto e = NumericType(1.602176634e-19);
    //! Faraday constant (C.mol-1)
    static constexpr auto FaradayConstant = NumericType(96485.33212331002);
    //! Faraday constant (C.mol-1)
    static constexpr auto F = NumericType(96485.33212331002);
    //! Fine-structure constant
    static constexpr auto FineStructureConstant = NumericType(0.0072973525643);
    //! Fine-structure constant
    static constexpr auto a = NumericType(0.0072973525643);
    //! Molar gas constant (J.mol-1.K-1)
    static constexpr auto MolarGasConstant = NumericType(8.31446261815324);
    //! Molar gas constant (J.mol-1.K-1)
    static constexpr auto R = NumericType(8.31446261815324);
    //! Stefan-Boltzmann constant (W.m-2.K-4)
    static constexpr auto StefanBoltzmannConstant =
        NumericType(5.6703744191844295e-08);
    //! Stefan-Boltzmann constant (W.m-2.K-4)
    static constexpr auto s = NumericType(5.6703744191844295e-08);
  };  // end of PhysicalConstants

}  // end of namespace tfel::v6_0_0

namespace tfel::constants::v6_0_0 {

  //! Atomic mass constant (kg)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto AtomicMassConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::AtomicMassConstant;
  //! Atomic mass constant (kg)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto mu =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::mu;
  //! Avogadro constant (mol-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto AvogadroConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::AvogadroConstant;
  //! Avogadro constant (mol-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto Na =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::Na;
  //! Boltzmann constant (J.K-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto BoltzmannConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::BoltzmannConstant;
  //! Boltzmann constant (J.K-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto kb =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::kb;
  //! Conductance quantum (S)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto ConductanceQuantum =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::ConductanceQuantum;
  //! Conductance quantum (S)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto G0 =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::G0;
  //! Electric constant (F.m-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto ElectricConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::ElectricConstant;
  //! Electric constant (F.m-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto e0 =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::e0;
  //! Electron mass (kg)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto ElectronMass =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::ElectronMass;
  //! Electron mass (kg)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto me =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::me;
  //! Electron volt (J)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto ElectronVolt =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::ElectronVolt;
  //! Electron volt (J)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto eV =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::eV;
  //! Elementary charge (C)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto ElementaryCharge =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::ElementaryCharge;
  //! Elementary charge (C)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto e =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::e;
  //! Faraday constant (C.mol-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto FaradayConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::FaradayConstant;
  //! Faraday constant (C.mol-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto F =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::F;
  //! Fine-structure constant
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto FineStructureConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::FineStructureConstant;
  //! Fine-structure constant
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto a =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::a;
  //! Molar gas constant (J.mol-1.K-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto MolarGasConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::MolarGasConstant;
  //! Molar gas constant (J.mol-1.K-1)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto R =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::R;
  //! Stefan-Boltzmann constant (W.m-2.K-4)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto StefanBoltzmannConstant =
      tfel::v6_0_0::PhysicalConstants<NumericType,
                                      use_quantities>::StefanBoltzmannConstant;
  //! Stefan-Boltzmann constant (W.m-2.K-4)
  template <typename NumericType = double, bool use_quantities = false>
  inline constexpr auto s =
      tfel::v6_0_0::PhysicalConstants<NumericType, use_quantities>::s;

}  // end of namespace tfel::constants::v6_0_0

#endif /* LIB_TFEL_PHYSICALCONSTANTS_6_0_0_HXX */
