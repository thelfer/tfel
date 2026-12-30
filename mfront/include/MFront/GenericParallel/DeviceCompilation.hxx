/*!
 * \file   mfront/include/MFront/GenericParallel/DeviceCompilation.hxx
 * \brief  This file defines the `MFRONT_GENERICPARALLEL_DEVICE_COMPILATION`
 * macro if the kernels may be compiled for a device.
 * \author Tristan Chenaille
 * \date   30/12/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_MFRONT_GENERICPARALLEL_DEVICECOMPILATION_HXX
#define LIB_MFRONT_GENERICPARALLEL_DEVICECOMPILATION_HXX

// This file must be included after the headers of the programming model, which
// may define the macros tested. In this case, a kernel can't call the functions
// compiled for the host.
#if defined(__CUDACC__) || defined(__CUDA__) || defined(__HIPCC__) || \
    defined(__HIP__) || defined(__HIPSTDPAR__) ||                     \
    defined(__NVCOMPILER_STDPAR_GPU) || defined(__ACPP__) ||          \
    defined(SYCL_LANGUAGE_VERSION)
#define MFRONT_GENERICPARALLEL_DEVICE_COMPILATION
#endif

#endif /* LIB_MFRONT_GENERICPARALLEL_DEVICECOMPILATION_HXX */
