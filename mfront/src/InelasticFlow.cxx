/*!
 * \file   mfront/src/InelasticFlow.cxx
 * \brief
 * \author Thomas Helfer
 * \date 15/03/2018
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "TFEL/Raise.hxx"
#include "MFront/BehaviourBrick/InelasticFlow.hxx"

namespace mfront::bbrick {

  bool InelasticFlow::isPredictorCorrectionEfficient() const {
    return false;
  }  // end of isPredictorCorrectionEfficient

  std::string InelasticFlow::computePredictorCorrection(
      const BehaviourDescription&,
      const StressPotential&,
      const std::string&) const {
    tfel::raise(
        "InelasticFlow::computePredictorCorrection: "
        "unimplemented method");
  }  // end of computePredictorCorrection

  InelasticFlow::~InelasticFlow() = default;

}  // end of namespace mfront::bbrick
