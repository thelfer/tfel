/*!
 * \file   VariableBoundsDescription.cxx
 * \brief
 * \author Thomas Helfer
 * \date 12/04/2017
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "MFront/VariableDescription.hxx"

void declareVariableBoundsDescription(pybind11::module_&);

void declareVariableBoundsDescription(pybind11::module_& m) {
  using namespace mfront;
  pybind11::enum_<VariableBoundsDescription::BoundsType>(m,
                                                         "VariableBoundsTypes")
      .value("LOWER", VariableBoundsDescription::LOWER)
      .value("UPPER", VariableBoundsDescription::UPPER)
      .value("LOWERANDUPPER", VariableBoundsDescription::LOWERANDUPPER);

  pybind11::class_<VariableBoundsDescription>(
      m, "VariableBoundsDescription",
      "A structure in charge of describing bounds on a variable.\n"
      "Two kinds of bounds are considered:\n"
      "- physical bounds: give the bounds out of which this variable is\n"
      "  not physically defined. For example, a temperature must be\n"
      "  positive.\n"
      "- (standard) bounds: give the bounds out of which the correlation\n"
      "  has not been identified.")
      .def(pybind11::init<>())
      .def_readwrite("boundsType", &VariableBoundsDescription::boundsType)
      .def_readwrite("lineNumber", &VariableBoundsDescription::lineNumber)
      .def_readwrite("component", &VariableBoundsDescription::component)
      .def_readwrite("lowerBound", &VariableBoundsDescription::lowerBound)
      .def_readwrite("upperBound", &VariableBoundsDescription::upperBound);
}
