/*!
 * \file   mfront/src/PorosityNucleationModel.cxx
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

#include "MFront/BehaviourBrick/PorosityNucleationModel.hxx"

namespace mfront {

  namespace bbrick {

    std::string PorosityNucleationModel::getVariableId(const std::string& n,
                                                       const std::string& id) {
      return "pnm_" + n + id;
    }  // end of PorosityNucleationModel::getVariableId

    PorosityNucleationModel::~PorosityNucleationModel() = default;

  }  // end of namespace bbrick

}  // end of namespace mfront
