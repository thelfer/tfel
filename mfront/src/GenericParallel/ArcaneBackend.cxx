/*!
 * \file   mfront/src/GenericParallel/ArcaneBackend.cxx
 * \brief  This file implements the `arcane` backend of the
 * `generic-parallel` interfaces
 * \date   23/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <ostream>
#include "MFront/GenericParallel/ArcaneBackend.hxx"

namespace mfront::generic_parallel {

  ArcaneBackend::ArcaneBackend(const tfel::utilities::DataMap& opts) {
    // no option
    auto validator = tfel::utilities::DataMapValidator{};
    validator.validate(opts);
  }  // end of ArcaneBackend

  std::string ArcaneBackend::getName() const { return "arcane"; }

  std::string ArcaneBackend::getSourceFileExtension() const {
    // C++ source, written with the accelerator API of Arccore: the compiler
    // of the accelerator mode of Arccore (CUDA, HIP or SYCL) and its flags
    // are given by the `cxx` compilation options (see the `arcane`
    // configuration)
    return "cxx";
  }  // end of getSourceFileExtension

  void ArcaneBackend::writeSpecificIncludes(std::ostream& os) const {
    os << "#include \"MFront/GenericParallel/Arcane.hxx\"\n";
  }  // end of writeSpecificIncludes

  std::string ArcaneBackend::getApply() const {
    return "mfront::generic_parallel::arcane::makeApply()";
  }  // end of getApply

  std::string ArcaneBackend::getMemorySpace() const {
    // the device of the queue is only known at runtime
    return "mfront::generic_parallel::device_memory_space";
  }  // end of getMemorySpace

  std::string ArcaneBackend::getExecutionPolicyType() const {
    return "::mfront::generic_parallel::ArcaneBackendExecutionPolicy";
  }  // end of getExecutionPolicyType

  ArcaneBackend::~ArcaneBackend() noexcept = default;

}  // end of namespace mfront::generic_parallel
