/*!
 * \file   mfront/include/MFront/GenericParallel/KokkosBackend.hxx
 * \brief  This file declares the `kokkos` backend of the
 * `generic-parallel` interfaces
 * \date   05/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_GENERICPARALLEL_KOKKOSBACKEND_HXX
#define LIB_MFRONT_GENERICPARALLEL_KOKKOSBACKEND_HXX

#include "TFEL/Utilities/Data.hxx"
#include "MFront/MFrontConfig.hxx"
#include "MFront/GenericParallel/AbstractBackend.hxx"

namespace mfront::generic_parallel {

  /*!
   * \brief backend based on Kokkos.
   *
   * The generated source is a C++ source (`.cxx` file), which must be
   * compiled with the compiler used to build Kokkos (for instance
   * `nvcc_wrapper` if Kokkos is built with CUDA, see the `cxx` compilation
   * options of the `kokkos` configuration) and the library linked with a
   * shared build of Kokkos, which is shared with the calling code.
   *
   * The execution space is selected when the library is generated. The
   * execution policy of the backend
   * (`KokkosBackendExecutionPolicy<ExecutionSpace>`) holds an instance of
   * this execution space. The default policy uses its default instance.
   *
   * Options:
   *
   * - `execution_space`: execution space (`Kokkos::DefaultExecutionSpace` by
   *   default), for instance `Kokkos::DefaultHostExecutionSpace`.
   */
  struct MFRONT_VISIBILITY_EXPORT KokkosBackend final : AbstractBackend {
    /*!
     * \brief constructor
     * \param[in] opts: options
     */
    KokkosBackend(const tfel::utilities::DataMap&);
    //
    [[nodiscard]] std::string getName() const override;
    [[nodiscard]] std::string getSourceFileExtension() const override;
    void writeSpecificIncludes(std::ostream&) const override;
    [[nodiscard]] std::string getApply() const override;
    [[nodiscard]] std::string getMemorySpace() const override;
    [[nodiscard]] std::string getExecutionPolicyType() const override;
    //! \brief destructor
    ~KokkosBackend() noexcept override;

   private:
    //! \brief execution space
    std::string execution_space = "Kokkos::DefaultExecutionSpace";
  };  // end of KokkosBackend

}  // end of namespace mfront::generic_parallel

#endif /* LIB_MFRONT_GENERICPARALLEL_KOKKOSBACKEND_HXX */
