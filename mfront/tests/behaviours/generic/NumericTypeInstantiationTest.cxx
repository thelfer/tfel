/*!
 * \file   NumericTypeInstantiationTest.cxx
 * \brief  This file instantiates generated behaviours with a class which
 * can't be converted to `double`: a computation made in `double` whatever the
 * numeric type does not compile.
 * \author Tristan Chenaille
 * \date   30/12/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence
 * or the CECILL-A licence. A copy of thoses licences are delivered
 * with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "WitnessNumericType.hxx"
#include "TFEL/Material/NumericTypeBehaviourTest_Brick.hxx"
#include "TFEL/Material/NumericTypeBehaviourTest_Plasticity.hxx"
#include "TFEL/Material/NumericTypeBehaviourTest_RungeKutta.hxx"

namespace tfel::material {

  template struct NumericTypeBehaviourTest_Brick<
      ModellingHypothesis::TRIDIMENSIONAL,
      tfel::tests::Witness,
      true>;
  template struct NumericTypeBehaviourTest_Plasticity<
      ModellingHypothesis::TRIDIMENSIONAL,
      tfel::tests::Witness,
      true>;
  template struct NumericTypeBehaviourTest_RungeKutta<
      ModellingHypothesis::TRIDIMENSIONAL,
      tfel::tests::Witness,
      true>;

}  // end of namespace tfel::material
