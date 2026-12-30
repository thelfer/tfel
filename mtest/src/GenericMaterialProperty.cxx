/*!
 * \file   mtest/src/GenericMaterialProperty.cxx
 * \brief
 * \author Thomas Helfer
 * \date 10/08/2021
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <cstring>
#include <iterator>
#include <algorithm>
#include "TFEL/Raise.hxx"
#include "MTest/GenericMaterialProperty.hxx"

namespace mtest {

  /*!
   * \brief load the function associated with a material property, after having
   * checked the interface used to generate it
   * \param[in] i: name of the interface
   * \param[in] l: name of the library
   * \param[in] f: name of the material property
   */
  static GenericMaterialPropertyFunction loadFunction(const std::string& i,
                                                      const std::string& l,
                                                      const std::string& f) {
    if (i != "Generic") {
      tfel::raise(
          "GenericMaterialProperty::GenericMaterialProperty: "
          "function '" +
          f + "' in library '" + l +
          "' has not been generated using the `Generic` interface");
    }
    return GenericMaterialPropertyFunction{l, f};
  }  // end of loadFunction

  GenericMaterialProperty::GenericMaterialProperty(const std::string& l,
                                                   const std::string& f)
      : MaterialPropertyBase(l, f),
        fct(loadFunction(this->mfront_interface, l, f)) {
  }  // end of GenericMaterialProperty

  real GenericMaterialProperty::getValue() const {
    auto s = ::mfront_gmp_OutputStatus{};
    const auto v = this->fct(s, this->arguments_values);
    if (s.status != 0) {
      auto e = std::string{s.msg, ::strnlen(s.msg, 512)};
      tfel::raise("GenericMaterialProperty::getValue: evaluation failed (" + e +
                  ")");
    }
    return v;
  }  // end of getValue

  GenericMaterialProperty::~GenericMaterialProperty() = default;

}  // end of namespace mtest
