/*!
 * \file   MicrostructureHomogenization.cxx
 * \brief
 * \author Antoine MARTIN
 * \date 23/06/2025
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "TFEL/Material/MicrostructureDescription.hxx"
#include "TFEL/Material/MicrostructureLinearHomogenization.hxx"

template <unsigned short int N, tfel::math::ScalarConcept StressType>
requires(
    tfel::math::checkUnitCompatibility<
        tfel::math::unit::Stress,
        StressType>()) static void declareHomogenizationScheme(pybind11::
                                                                   module_& m,
                                                               const char* const
                                                                   n) {
  using HS = tfel::material::homogenization::elasticity::HomogenizationScheme<
      N, StressType>;

  pybind11::class_<HS>(
      m, n, pybind11::buffer_protocol(),
      "The struct HomogenizationScheme is a struct whose attributes are\n"
      "various objects that are useful in homogenization theory, as\n"
      "homogenized stiffness, mean strain localisation tensors, "
      "effective_polarisation...")
      .def(pybind11::init<const HS&>())
      .def_readonly("homogenized_stiffness", &HS::homogenized_stiffness)
      .def_readonly("effective_polarisation", &HS::effective_polarisation)
      .def_readonly("mean_strain_localisation_tensors",
                    &HS::mean_strain_localisation_tensors)
      .def_readonly("derivative_of_homogenized_stiffness_wrt_kr",
                    &HS::derivative_of_homogenized_stiffness_wrt_kr)
      .def_readonly("derivative_of_homogenized_stiffness_wrt_mur",
                    &HS::derivative_of_homogenized_stiffness_wrt_mur);
}

template <unsigned short int N, tfel::math::ScalarConcept StressType>
requires(
    tfel::math::checkUnitCompatibility<tfel::math::unit::Stress, StressType>())
    tfel::material::homogenization::elasticity::
        HomogenizationScheme<N, StressType> computeDiluteScheme(
            tfel::material::homogenization::elasticity::
                ParticulateMicrostructure<N, StressType>& micro,
            int max_iter_anisotropic_integration,
            const std::vector<tfel::math::stensor<N, StressType>>&
                polarisations,
            bool with_Chom_derivatives) {
  return tfel::material::homogenization::elasticity::computeDilute<N,
                                                                   StressType>(
      micro, max_iter_anisotropic_integration, polarisations,
      with_Chom_derivatives);
}

template <unsigned short int N, tfel::math::ScalarConcept StressType>
requires(
    tfel::math::checkUnitCompatibility<tfel::math::unit::Stress, StressType>())
    tfel::material::homogenization::elasticity::
        HomogenizationScheme<N, StressType> computeMoriTanakaScheme(
            tfel::material::homogenization::elasticity::
                ParticulateMicrostructure<N, StressType>& micro,
            int max_iter_anisotropic_integration,
            const std::vector<tfel::math::stensor<N, StressType>>&
                polarisations,
            bool with_Chom_derivatives) {
  return tfel::material::homogenization::elasticity::computeMoriTanaka<
      N, StressType>(micro, max_iter_anisotropic_integration, polarisations,
                     with_Chom_derivatives);
}

template <unsigned short int N, tfel::math::ScalarConcept StressType>
requires(tfel::math::checkUnitCompatibility<
         tfel::math::unit::Stress,
         StressType>()) tfel::material::homogenization::elasticity::
    HomogenizationScheme<N, StressType> computeAsymmetricSelfConsistentScheme(
        tfel::material::homogenization::elasticity::
            ParticulateMicrostructure<N, StressType>& micro,
        const tfel::types::real<StressType>& tolerance,
        bool isotropic,
        int max_iter_anisotropic_integration,
        const std::vector<tfel::math::stensor<N, StressType>>& polarisations,
        bool with_Chom_derivatives) {
  return tfel::material::homogenization::elasticity::
      computeAsymmetricSelfConsistent<N, StressType>(
          micro, tolerance, isotropic, max_iter_anisotropic_integration,
          polarisations, with_Chom_derivatives);
}

template <unsigned short int N, tfel::math::ScalarConcept StressType>
requires(
    tfel::math::checkUnitCompatibility<tfel::math::unit::Stress, StressType>())
    tfel::material::homogenization::elasticity::
        HomogenizationScheme<N, StressType> computeSelfConsistentScheme(
            tfel::material::homogenization::elasticity::Polycrystal<StressType>&
                poly,
            const tfel::types::real<StressType>& tolerance,
            const tfel::math::st2tost2<N, StressType>& Cini,
            bool isotropic,
            int max_iter_anisotropic_integration,
            const std::vector<tfel::math::stensor<N, StressType>>&
                polarisations,
            bool with_Chom_derivatives) {
  return tfel::material::homogenization::elasticity::computeSelfConsistent<
      N, StressType>(poly, tolerance, Cini, isotropic,
                     max_iter_anisotropic_integration, polarisations,
                     with_Chom_derivatives);
}

void declareMicrostructureLinearHomogenization(pybind11::module_&);

static const char compute_dilute_scheme_doc[] =
    "Here is the Dilute scheme which returns an object of\n"
    "type HomogenizationScheme from a ParticulateMicrostructure.\n"
    "Return an object of type HomogenizationScheme\n"
    "micro: ParticulateMicrostructure";

static const char compute_mori_tanaka_scheme_doc[] =
    "Here is the MoriTanaka scheme which returns an object of\n"
    "type HomogenizationScheme from a ParticulateMicrostructure.\n"
    "Return an object of type HomogenizationScheme";

static const char compute_asymmetric_self_consistent_scheme_doc[] =
    "Here is the Asymmetric Self-consistent scheme which returns an object\n"
    "of type HomogenizationScheme from a ParticulateMicrostructure.\n"
    "Return an object of type HomogenizationScheme";

static const char compute_self_consistent_scheme_doc[] =
    "Here is the Self-consistent scheme which returns an object of\n"
    "type HomogenizationScheme from a Polycrystal.\n"
    "Return an object of type HomogenizationScheme";

void declareMicrostructureLinearHomogenization(pybind11::module_& m) {
  using namespace tfel::material::homogenization::elasticity;
  const auto pola = std::vector<tfel::math::stensor<3u, double>>{};
  declareHomogenizationScheme<3u, double>(m, "HomogenizationScheme");
  m.def("computeMoriTanakaScheme", &computeMoriTanaka<3, double>,
        pybind11::arg("micro"),
        pybind11::arg("max_iter_anisotropic_integration") = 12,
        pybind11::arg("polarisations") = pola,
        pybind11::arg("with_Chom_derivatives") = false,
        compute_mori_tanaka_scheme_doc);
  m.def("computeDiluteScheme", &computeDilute<3, double>,
        pybind11::arg("micro"),
        pybind11::arg("max_iter_anisotropic_integration") = 12,
        pybind11::arg("polarisations") = pola,
        pybind11::arg("with_Chom_derivatives") = false,
        compute_dilute_scheme_doc);
  m.def("computeAsymmetricSelfConsistentScheme",
        &computeAsymmetricSelfConsistent<3, double>, pybind11::arg("micro"),
        pybind11::arg("tolerance"), pybind11::arg("isotropic"),
        pybind11::arg("max_iter_anisotropic_integration") = 8,
        pybind11::arg("polarisations") = pola,
        pybind11::arg("with_Chom_derivatives") = false,
        compute_asymmetric_self_consistent_scheme_doc);
  m.def("computeSelfConsistentScheme", &computeSelfConsistent<3, double>,
        pybind11::arg("poly"), pybind11::arg("tolerance"),
        pybind11::arg("Cini"), pybind11::arg("isotropic"),
        pybind11::arg("max_iter_anisotropic_integration") = 8,
        pybind11::arg("polarisations") = pola,
        pybind11::arg("with_Chom_derivatives") = false,
        compute_self_consistent_scheme_doc);
}
