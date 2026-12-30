/*!
 * \file  mfront/src/CyranoGetModellingHypothesis.cxx
 * \brief
 * \author Thomas Helfer
 * \date 21/02/2014
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <sstream>
#include "TFEL/Raise.hxx"
#include "MFront/Cyrano/CyranoException.hxx"
#include "MFront/Cyrano/CyranoGetModellingHypothesis.hxx"

namespace cyrano {

  tfel::material::ModellingHypothesis::Hypothesis getModellingHypothesis(
      const CyranoInt ndi) {
    using namespace tfel::material;
    switch (ndi) {
      case 1:
        return ModellingHypothesis::AXISYMMETRICALGENERALISEDPLANESTRAIN;
      case 2:
        return ModellingHypothesis::AXISYMMETRICALGENERALISEDPLANESTRESS;
      default:;
    }
    std::ostringstream msg;
    msg << "cyrano::getModellingHypothesis : "
        << "invalid argument ('" << ndi << "')";
    tfel::raise<CyranoException>(msg.str());
  }

  CyranoInt getModellingHypothesisIdentifier(
      const tfel::material::ModellingHypothesis::Hypothesis& h) {
    using namespace tfel::material;
    switch (h) {
      case ModellingHypothesis::AXISYMMETRICALGENERALISEDPLANESTRAIN:
        return 1;
      case ModellingHypothesis::AXISYMMETRICALGENERALISEDPLANESTRESS:
        return 2;
      default:;
    }
    tfel::raise<CyranoException>(
        "cyrano::getModellingHypothesisIdentifier : "
        "unsupported modelling hypothesis");
  }

}  // end of namespace cyrano
