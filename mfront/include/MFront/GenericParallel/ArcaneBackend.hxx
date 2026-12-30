/*!
 * \file   mfront/include/MFront/GenericParallel/ArcaneBackend.hxx
 * \brief  This file declares the `arcane` backend of the
 * `generic-parallel` interfaces
 * \date   23/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_GENERICPARALLEL_ARCANEBACKEND_HXX
#define LIB_MFRONT_GENERICPARALLEL_ARCANEBACKEND_HXX

#include "TFEL/Utilities/Data.hxx"
#include "MFront/MFrontConfig.hxx"
#include "MFront/GenericParallel/AbstractBackend.hxx"

namespace mfront::generic_parallel {

  /*!
   * \brief backend based on the accelerator API of Arccore, the core
   * component of the Arcane framework.
   *
   * The generated source is a C++ source (`.cxx` file), which must be
   * compiled with the compiler of the accelerator mode of Arccore (the
   * CUDA compiler that built Arccore if it is built with CUDA, `clang`
   * with `-x cuda` or `nvcc` with `-x cu`, `hipcc` if it is built
   * with HIP, with `-x hip` on the AMD platform and `-x cu` on the NVIDIA
   * platform, the SYCL compiler of Arccore if it is built with SYCL, see
   * the `cxx` compilation options of the `arcane` configuration) and the
   * library linked with the libraries of Arccore.
   *
   * The execution policy of the backend (`ArcaneBackendExecutionPolicy`)
   * holds a queue of Arccore, which is required. The execution policy of
   * the queue (`CUDA`, `HIP`, `SYCL`, `Thread` or `Sequential`) is selected
   * at runtime: a library compiled for CUDA computes on the GPU or on the
   * cores of the host, depending on the queue.
   *
   * This backend has no option.
   */
  struct MFRONT_VISIBILITY_EXPORT ArcaneBackend final : AbstractBackend {
    /*!
     * \brief constructor
     * \param[in] opts: options
     */
    ArcaneBackend(const tfel::utilities::DataMap&);
    //
    [[nodiscard]] std::string getName() const override;
    [[nodiscard]] std::string getSourceFileExtension() const override;
    void writeSpecificIncludes(std::ostream&) const override;
    [[nodiscard]] std::string getApply() const override;
    [[nodiscard]] std::string getMemorySpace() const override;
    [[nodiscard]] std::string getExecutionPolicyType() const override;
    //! \brief destructor
    ~ArcaneBackend() noexcept override;
  };  // end of ArcaneBackend

}  // end of namespace mfront::generic_parallel

#endif /* LIB_MFRONT_GENERICPARALLEL_ARCANEBACKEND_HXX */
