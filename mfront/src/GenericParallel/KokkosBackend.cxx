/*!
 * \file   mfront/src/GenericParallel/KokkosBackend.cxx
 * \brief  This file implements the `kokkos` backend of the
 * `generic-parallel` interfaces
 * \date   05/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <ostream>
#include "MFront/GenericParallel/BackendOptions.hxx"
#include "MFront/GenericParallel/KokkosBackend.hxx"

namespace mfront::generic_parallel {

  KokkosBackend::KokkosBackend(const tfel::utilities::DataMap& opts) {
    auto validator = tfel::utilities::DataMapValidator{};
    declareKokkosExecutionSpaceOption(validator);
    validator.validate(opts);
    this->execution_space = getKokkosExecutionSpace(opts);
  }  // end of KokkosBackend

  std::string KokkosBackend::getName() const { return "kokkos"; }

  std::string KokkosBackend::getSourceFileExtension() const {
    // C++ source, written with Kokkos: the compiler used to build Kokkos and
    // its flags are given by the `cxx` compilation options (see the `kokkos`
    // configuration)
    return "cxx";
  }  // end of getSourceFileExtension

  void KokkosBackend::writeSpecificIncludes(std::ostream& os) const {
    os << "#include \"MFront/GenericParallel/Kokkos.hxx\"\n";
  }  // end of writeSpecificIncludes

  std::string KokkosBackend::getApply() const {
    return "mfront::generic_parallel::kokkos::makeApply<" +
           this->execution_space + ">()";
  }  // end of getApply

  std::string KokkosBackend::getMemorySpace() const {
    // the execution space may access the memory of the host or not
    return "(Kokkos::SpaceAccessibility<" + this->execution_space +
           ", Kokkos::HostSpace>::accessible ? "
           "mfront::generic_parallel::host_memory_space : "
           "mfront::generic_parallel::device_memory_space)";
  }  // end of getMemorySpace

  std::string KokkosBackend::getExecutionPolicyType() const {
    return "::mfront::generic_parallel::KokkosBackendExecutionPolicy<" +
           this->execution_space + ">";
  }  // end of getExecutionPolicyType

  KokkosBackend::~KokkosBackend() noexcept = default;

}  // end of namespace mfront::generic_parallel
