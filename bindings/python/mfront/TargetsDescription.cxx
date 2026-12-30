/*!
 * \file   bindings/python/mfront/TargetsDescription.cxx
 * \brief
 * \author Thomas Helfer
 * \date 04/05/2016
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <sstream>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "MFront/LibraryDescription.hxx"
#include "MFront/SpecificTargetDescription.hxx"
#include "MFront/TargetsDescription.hxx"

static std::vector<std::string> TargetsDescription_getHeaders(
    const mfront::TargetsDescription& t) {
  return t.headers;
}

static void TargetsDescription_setHeaders(mfront::TargetsDescription& t,
                                          const std::vector<std::string>& h) {
  t.headers = h;
}

static const std::vector<mfront::LibraryDescription>&
TargetsDescription_getLibraries(mfront::TargetsDescription& t) {
  return t.libraries;
}  // end of TargetsDescription_getLibraries

void declareTargetsDescription(pybind11::module_&);

void declareTargetsDescription(pybind11::module_& m) {
  using namespace mfront;
  using LibraryAccess =
      LibraryDescription& (TargetsDescription::*)(const std::string&);
  pybind11::class_<SpecificTargetDescription>(
      m, "SpecificTargetDescription",
      "Structure describing a specific target defined by an MFront\n"
      "interface: its sources, its dependencies to other targets, its\n"
      "dependencies to MFront generated libraries and its commands")
      .def(pybind11::init<>())
      .def_readwrite("sources", &SpecificTargetDescription::sources)
      .def_readwrite("deps", &SpecificTargetDescription::deps)
      .def_readwrite("libraries", &SpecificTargetDescription::libraries)
      .def_readwrite("cmds", &SpecificTargetDescription::cmds);
  pybind11::class_<mfront::TargetsDescription>(
      m, "TargetsDescription",
      "Structure containing the results of the analysis of a\n"
      "MFront file. This structure is used to build the compilation\n"
      "rules for the libraries and specific targets defined by MFront\n"
      "interfaces")
      .def(pybind11::init<>())
      .def("getLibrary",
           static_cast<LibraryAccess>(&TargetsDescription::getLibrary),
           pybind11::arg("n"))
      .def_property("headers", TargetsDescription_getHeaders,
                    TargetsDescription_setHeaders)
      .def("getLibraries", TargetsDescription_getLibraries)
      .def_property_readonly("libraries", &TargetsDescription_getLibraries)
      .def_readwrite("specific_targets", &TargetsDescription::specific_targets)
      .def("__repr__", [](const TargetsDescription& l) {
        auto os = std::ostringstream{};
        os << l;
        return os.str();
      });
  m.def("describes", mfront::describes, pybind11::arg("t"), pybind11::arg("n"));
  m.def("mergeTargetsDescription", mfront::mergeTargetsDescription,
        pybind11::arg("d"), pybind11::arg("s"), pybind11::arg("b"));
}
