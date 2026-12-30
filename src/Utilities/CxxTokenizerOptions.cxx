/*!
 * \file   CxxTokenizerOptions.cxx
 * \brief
 * \author Thomas Helfer
 * \date 06/02/2018
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "TFEL/Utilities/CxxTokenizerOptions.hxx"

namespace tfel::utilities {

  CxxTokenizerOptions::CxxTokenizerOptions() = default;
  CxxTokenizerOptions::CxxTokenizerOptions(const CxxTokenizerOptions&) =
      default;
  CxxTokenizerOptions::CxxTokenizerOptions(CxxTokenizerOptions&&) noexcept =
      default;
  CxxTokenizerOptions& CxxTokenizerOptions::operator=(
      const CxxTokenizerOptions&) = default;
  CxxTokenizerOptions& CxxTokenizerOptions::operator=(
      CxxTokenizerOptions&&) noexcept = default;
  CxxTokenizerOptions::~CxxTokenizerOptions() = default;

}  // end of namespace tfel::utilities
