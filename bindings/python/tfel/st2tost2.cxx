/*!
 * \file  bindings/python/tfel/st2tost2.cxx
 * \brief
 * \author Thomas Helfer
 * \date 30/08/2010
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <sstream>
#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>
#include <pybind11/operators.h>
#include "TFEL/Math/st2tost2.hxx"
#include "TFEL/Math/ST2toST2/ST2toST2ConceptIO.hxx"

template <unsigned short N>
static void declarest2tost2(pybind11::module_& m, const char* const n) {
  using st2tost2 = tfel::math::st2tost2<N, double>;
  const auto S = tfel::math::StensorDimeToSize<N>::value;
  pybind11::class_<st2tost2>(m, n, pybind11::buffer_protocol())
      .def_static("zero", &st2tost2::zero,
                  "Return a new instance of the Child class filled with null "
                  "values")
      .def_buffer([](st2tost2& s) -> pybind11::buffer_info {
        return pybind11::buffer_info(
            s.data(),       /* Pointer to buffer */
            sizeof(double), /* Size of one scalar */
            pybind11::format_descriptor<double>::format(), /* Python
                                                       struct-style format
                                                       descriptor */
            2,                      /* Number of dimensions */
            {s.size(0), s.size(1)}, /* Buffer dimensions */
            {s.size(1) * sizeof(double), sizeof(double)});
      })
      .def(pybind11::init<>(), "Default constructor")
      .def(pybind11::init<>(
               [S](pybind11::array_t<double, pybind11::array::c_style |
                                                 pybind11::array::forcecast>&
                       u) {
                 if ((u.shape(0) != S) || (u.shape(1) != S)) {
                   tfel::raise<std::range_error>("invalid shape of ST2toST2");
                 }
                 st2tost2 t;
                 for (std::size_t i = 0; i < S; i++)
                   for (std::size_t j = 0; j < S; j++) {
                     t(i, j) = u.unchecked<2>()(i, j);
                   }
                 return t;
               }),
           pybind11::arg("u"))
      .def("__repr__",
           [](const st2tost2& s) {
             std::ostringstream os;
             os << s;
             return os.str();
           })
      .def("__getitem__",
           [](const st2tost2& s,
              const std::pair<unsigned short, unsigned short>& ind) {
             const auto r = std::get<0>(ind);
             const auto c = std::get<1>(ind);
             if ((r >= s.size(0)) || (c >= s.size(1))) {
               tfel::raise<std::range_error>(
                   "invalid index '(" + std::to_string(static_cast<int>(r)) +
                   ", " + std::to_string(static_cast<int>(c)) + "')");
             }
             return s(r, c);
           })
      .def("__setitem__",
           [](st2tost2& s, const std::pair<unsigned short, unsigned short>& ind,
              const double v) {
             const auto r = std::get<0>(ind);
             const auto c = std::get<1>(ind);
             if ((r >= s.size(0)) || (c >= s.size(1))) {
               tfel::raise<std::range_error>(
                   "invalid index '(" + std::to_string(static_cast<int>(r)) +
                   ", " + std::to_string(static_cast<int>(c)) + "')");
             }
             s(r, c) = v;
           })
      .def(
          "__iter__",
          [](const st2tost2& s) {
            return pybind11::make_iterator(s.begin(), s.end());
          },
          pybind11::keep_alive<0,
                               1>())  // keep object alive while iterator exists
      .def("__add__",
           [](const st2tost2& a, const st2tost2& b) -> st2tost2 {
             return a + b;
           })
      .def("__sub__",
           [](const st2tost2& a, const st2tost2& b) -> st2tost2 {
             return a - b;
           })
      .def("__mul__",
           [](const st2tost2& a, const double b) -> st2tost2 { return a * b; })
      .def("__rmul__",
           [](const st2tost2& b, const double a) -> st2tost2 { return a * b; })
      .def("__truediv__",
           [](const st2tost2& a, const double b) -> st2tost2 { return a / b; })
      .def(pybind11::self += pybind11::self)
      .def(pybind11::self -= pybind11::self)
      .def(pybind11::self *= double())
      .def(pybind11::self /= double())
      .def("__neg__", [](const st2tost2& s) -> st2tost2 { return -s; });
}

void declarest2tost2(pybind11::module_&);
void declarest2tost2(pybind11::module_& m) {
  using namespace tfel::math;
  declarest2tost2<1u>(m, "ST2toST21D");
  declarest2tost2<2u>(m, "ST2toST22D");
  declarest2tost2<3u>(m, "ST2toST23D");
}  // end of declarest2tost2
