/*!
 * \file  bindings/python/tfel/TestResult.cxx
 * \brief
 * \author Thomas Helfer
 * \brief 20 sept. 2013
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "TFEL/Tests/TestResult.hxx"

void declareTestResult(pybind11::module_&);

void declareTestResult(pybind11::module_& m) {
  using namespace tfel::tests;
  pybind11::class_<TestResult>(
      m, "TestResult",
      "Structure describing the result of a test or a test suite")
      .def(pybind11::init<>(), "Default constructor")
      .def("success", &TestResult::success, "Report success")
      .def("duration", &TestResult::duration, "Return the test duration");

}  // end of declareTestResult
