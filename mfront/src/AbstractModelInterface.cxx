/*!
 * \file   mfront/src/AbstractModelInterface.cxx
 *
 * \brief
 * \author Thomas Helfer
 * \date 17/01/2007
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "MFront/AbstractModelInterface.hxx"

namespace mfront {

  std::vector<std::string> AbstractModelInterface::getSupportedNumericTypes()
      const {
    return {"double"};
  }  // end of getSupportedNumericTypes

  AbstractModelInterface::~AbstractModelInterface() = default;

}  // end of namespace mfront
