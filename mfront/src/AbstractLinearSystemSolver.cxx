/*!
 * \file  mfront/src/AbstractLinearSystemSolver.cxx
 * \brief
 * \author Thomas Helfer
 * \date 05/07/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "TFEL/Raise.hxx"
#include "MFront/AbstractLinearSystemSolver.hxx"

namespace mfront {

  bool AbstractLinearSystemSolver::allowsSharedDecomposition() const {
    return false;
  }  // end of allowsSharedDecomposition

  void AbstractLinearSystemSolver::writeSharedLinearSystemResolution(
      std::ostream&,
      const std::string&,
      const std::string&,
      const std::string&,
      const std::string&) const {
    tfel::raise(
        "AbstractLinearSystemSolver::writeSharedLinearSystemResolution: "
        "unimplemented method");
  }  // end of writeSharedLinearSystemResolution

  AbstractLinearSystemSolver::~AbstractLinearSystemSolver() = default;

}  // end of namespace mfront
