/*!
 * \file   bindings/python/mfront/DSLFactory.cxx
 * \brief
 * \author Thomas Helfer
 * \date 03/05/2016
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "MFront/DSLFactory.hxx"

pybind11::object castDSL(std::shared_ptr<mfront::AbstractDSL>);

static auto createNewDSL(mfront::DSLFactory& f, const std::string& n) {
  return castDSL(f.createNewDSL(n, {}));
}

static auto createNewDSL2(mfront::DSLFactory& f,
                          const std::string& n,
                          const mfront::AbstractDSL::DSLOptions& opts) {
  return castDSL(f.createNewDSL(n, opts));
}

void declareDSLFactory(pybind11::module_&);

void declareDSLFactory(pybind11::module_& m) {
  using namespace mfront;
  pybind11::class_<DSLFactory>(
      m, "DSLFactory",
      "An abstract factory for the domain specific languages supported by\n"
      "MFront implemented using the singleton pattern")
      .def_static("getDSLFactory", DSLFactory::getDSLFactory,
                  pybind11::return_value_policy::reference,
                  "Return the unique instance of the DSLFactory class")
      .def("createNewParser", &createNewDSL, pybind11::arg("n"),
           "Return an instance of the DSL with the given name\n"
           "n: name of the DSL to be generated")
      .def("createNewDSL", &createNewDSL, pybind11::arg("n"),
           "Return an instance of the DSL with the given name\n"
           "n: name of the DSL to be generated")
      .def("createNewParser", &createNewDSL2, pybind11::arg("n"),
           pybind11::arg("opts"),
           "Return an instance of the DSL with the given name\n"
           "n: name of the DSL to be generated")
      .def("createNewDSL", &createNewDSL2, pybind11::arg("n"),
           pybind11::arg("opts"),
           "Return an instance of the DSL with the given name\n"
           "n: name of the DSL to be generated");
}
