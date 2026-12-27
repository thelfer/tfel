---
title: Overview of the TFEL/Config library
author: Thomas Helfer
date: 12/06/2026
lang: en-EN
numbersections: true
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
lstPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
header-includes:
bibliography: bibliography.bib
csl: iso690-numeric-en.csl
---

The `TFEL/Config` library is mostly used internally by `TFEL` and
provides some information related to the project.

# `getTFELDefaultSubstitutions`: TFEL's default substitutions

The `getTFELDefaultSubstitutions` function returns some default
substitutions used by `MFront` when reading configuration files and
`tfel-check` when analysing `.check` files. The keys listed below are
delimited by the `@` character in those files and in the map returned
by this function, e.g. `@TFEL_CXX_STANDARD@`.

Only `TFEL_CXX_STANDARD` is always defined. The other keys are only
defined if `TFEL` is configured with a configuration of the
`generic-parallel` interface which uses them, i.e. listed in the
`generic-parallel-configurations` variable of `cmake`:

- `TFEL_GXX_COMPILER`: `stlpar-parunseq-gcc`,
- `TFEL_CLANGXX_COMPILER`: `cuda-clang`, `hip-clang` or
  `stlpar-parunseq-clang`,
- `TFEL_ICPX_COMPILER`: `stlpar-parunseq-icpx`,
  `stlpar-parunseq-icpx-sycl` or `sycl-default-icpx`,
- `TFEL_ONEDPL_CXX_FLAGS`: `stlpar-parunseq-icpx-sycl`,
- `TFEL_ACPP_COMPILER`: `stlpar-parunseq-acpp-generic`,
  `sycl-default-acpp` or `sycl-gpu-acpp`,
- `TFEL_NVHPC_COMPILER` and `TFEL_NVHPC_FLAGS`:
  `stlpar-parunseq-nvhpc-gpu`,
- `TFEL_HIPSTDPAR_COMPILER`, `TFEL_HIPSTDPAR_CXX_FLAGS` and
  `TFEL_HIPSTDPAR_LINKER_FLAGS`: `stlpar-parunseq-hipstdpar`,
- `TFEL_HIPCC_COMPILER`, `TFEL_HIPCC_FLAGS`, `TFEL_HIPCC_NVCC_FLAGS`,
  `TFEL_HIPCC_LINKER_FLAGS` and `TFEL_HIP_INCLUDE_DIR`: `hip-hipcc` or
  `hip-clang`,
- `TFEL_NVCC_COMPILER`, `TFEL_NVCC_FLAGS`, `TFEL_CUDA_PATH`,
  `TFEL_CUDA_LIBRARY_DIR`, `TFEL_CLANG_CUDA_PATH`,
  `TFEL_CLANG_CUDA_LIBRARY_DIR` and `TFEL_CLANG_CUDA_FLAGS`: `cuda-nvcc`,
  `cuda-clang`, `hip-hipcc` and `hip-clang` on the NVIDIA platform
  (`HIP_PLATFORM` set to `nvidia`), or `arcane` with an Arccore built
  with `CUDA`, or with `HIP` on the NVIDIA platform,
- `TFEL_ARCANE_CXX_COMPILER`, `TFEL_ARCANE_CXX_FLAGS` and
  `TFEL_ARCANE_LINKER_FLAGS`: `arcane`,
- `TFEL_KOKKOS_CXX_COMPILER`, `TFEL_KOKKOS_CXX_FLAGS` and
  `TFEL_KOKKOS_LINKER_FLAGS`: `kokkos`,
- `TFEL_TBB_GXX_CXX_FLAGS` and `TFEL_TBB_GXX_LINKER_FLAGS`:
  `stlpar-parunseq-gcc`,
- `TFEL_TBB_CLANGXX_CXX_FLAGS` and `TFEL_TBB_CLANGXX_LINKER_FLAGS`:
  `stlpar-parunseq-clang`,
- `TFEL_TBB_ICPX_CXX_FLAGS` and `TFEL_TBB_ICPX_LINKER_FLAGS`:
  `stlpar-parunseq-icpx` or `stlpar-parunseq-icpx-sycl`,
- `TFEL_TBB_HIPSTDPAR_CXX_FLAGS` and `TFEL_TBB_HIPSTDPAR_LINKER_FLAGS`:
  `stlpar-parunseq-hipstdpar`,
- `TFEL_TBB_ACPP_CXX_FLAGS` and `TFEL_TBB_ACPP_LINKER_FLAGS`:
  `stlpar-parunseq-acpp-generic`.

Without such a configuration, these keys are not substituted, and the
variables `TFEL_xxx_COMPILER` passed to `cmake` are not used.

In the descriptions below, the `C++` compiler of `TFEL`, or its main
compiler, is the compiler which builds `TFEL`. Its recorded path is
given by the `TFEL_CXX_COMPILER` variable of `cmake` (by default,
`CMAKE_CXX_COMPILER`): this path must point to that compiler.

### General substitutions

- `TFEL_CXX_STANDARD`: the `C++` standard used by the project.

### Supported compilers

- `TFEL_GXX_COMPILER`: path the `g++` compiler. The value associated
  with this key is determined as follows, by order of priority:

  1. by passing the variable `TFEL_GXX_COMPILER` during the invocation of
  `cmake`.
  2. by using `g++` as the main compiler to compile `TFEL`
  3. by searching `g++` using `cmake`'s `find_program` function.
- `TFEL_CLANGXX_COMPILER`: path to `LLVM` `clang++` compiler. The value
  associated with this key is determined as follows, by order of
  priority:

  1. by passing the variable `TFEL_CLANGXX_COMPILER` during the invocation of
  `cmake`,
  2. by using `clang++` as the main compiler to compile `TFEL`,
  3. by searching `clang++` using `cmake`'s `find_program` function.
- `TFEL_ICPX_COMPILER`: path to INTEL's `icpx` compiler. The value
  associated with this key is determined as follows, by order of
  priority:

  1. by passing the variable `TFEL_ICPX_COMPILER` during the invocation of
  `cmake`,
  2. by using `icpx` as the main compiler to compile `TFEL`,
  3. by searching `icpx` using `cmake`'s `find_program` function.
- `TFEL_ACPP_COMPILER`: path to AdaptativeCpp `acpp` compiler. The value
  associated with this key is determined as follows, by order of
  priority:

  1. by passing the variable `TFEL_ACPP_COMPILER` during the invocation of
  `cmake`,
  2. by searching `acpp` using `cmake`'s `find_program` function.
- `TFEL_NVHPC_COMPILER`: path to NVIDIA's `nvhpc` compiler. The value
  associated with this key is determined as follows, by order of
  priority:

  1. by passing the variable `TFEL_NVHPC_COMPILER` during the invocation of
  `cmake`,
  2. by using `nvhpc` as the main compiler to compile `TFEL`,
  3. by searching `nvc++` using `cmake`'s `find_program` function.
- `TFEL_NVHPC_FLAGS`: flag of `nvc++` for the GPU architectures of the
  `stlpar-parunseq-nvhpc-gpu` configuration (for instance
  `-gpu=cc90,cc120`), given by the `CMAKE_CUDA_ARCHITECTURES` variable of
  `cmake` or, by default, by the `CUDAARCHS` environment variable. Empty
  without architectures (`nvc++` then uses its default ones).
- `TFEL_NVCC_COMPILER`: path to NVIDIA's `nvcc` as found by
  `FindCUDAToolkit`.
- `TFEL_HIPCC_COMPILER`: path to AMD's `hipcc` compiler. The value
  associated with this key is determined as follows, by order of
  priority:

  1. by passing the variable `TFEL_HIPCC_COMPILER` during the invocation
    of `cmake`,
  2. by searching `hipcc` using `cmake`'s `find_program` function.
- `TFEL_HIPSTDPAR_COMPILER`: path to the `clang++` compiler of ROCm. The
  value associated with this key is determined as follows, by order of
  priority:

  1. by passing the variable `TFEL_HIPSTDPAR_COMPILER` during the
    invocation of `cmake`,
  2. by using the `clang++` compiler of the installation of ROCm which
    holds the `HIP` package found by `cmake`,
  3. by searching `amdclang++` using `cmake`'s `find_program` function.

### Substitutions related to the offloading of the parallel algorithms

- `TFEL_HIPSTDPAR_CXX_FLAGS`: compilation flags of the `clang++` compiler
  of ROCm: offloading of the parallel algorithms (`--hipstdpar`), GPU
  architectures set by the `CMAKE_HIP_ARCHITECTURES` variable of `cmake`
  (by default, the ones of the GPUs of the machine), prefix and include
  directory of the `HIP` package, and include directories of the rocThrust
  and rocPRIM packages found by `cmake`.
- `TFEL_HIPSTDPAR_LINKER_FLAGS`: linker flags of this compiler: same
  offloading and architectures, and directory of the runtime of the `HIP`
  package.
- `TFEL_ONEDPL_CXX_FLAGS`: include directory of oneDPL.

### Substitutions related to the `HIPCC` compiler

- `TFEL_HIPCC_FLAGS`: additional flags to be passed to the `hipcc`
  compiler. They also give the include directory of the `HIP` package
  found by `cmake`: to `nvcc`, which `hipcc` calls, on the NVIDIA
  platform, and as a system directory on the AMD platform. On the AMD
  platform, they also give the GPU architectures set by the
  `CMAKE_HIP_ARCHITECTURES` variable of `cmake` (`--offload-arch`):
  without them, `hipcc` uses its default ones.
- `TFEL_HIPCC_NVCC_FLAGS`: flags of `nvcc` appended to the compiler by
  the `hip-hipcc` configuration, for the compilation and for the link:
  on the NVIDIA platform, the flags of `TFEL_NVCC_FLAGS`. Empty on the
  AMD platform.
- `TFEL_HIPCC_LINKER_FLAGS`: linker flags of the `hipcc` compiler: the
  directory of the runtime that `hipcc` links, as a run path. On the
  NVIDIA platform, this directory is `TFEL_CUDA_LIBRARY_DIR`: the toolkit
  used by `hipcc` (`CUDA_PATH`) must be this one. On the AMD platform, it
  is the one of the runtime of the `HIP` package found by `cmake`, which
  must be the one used by `hipcc`: it is also given as a link directory.
- `TFEL_HIP_INCLUDE_DIR`: paths to `HIP` headers

### Substitutions related to the `CUDA` platform

- `TFEL_NVCC_FLAGS`: flags of `nvcc` appended to the compiler by the
  `cuda-nvcc` configuration: host compiler of `nvcc` (`-ccbin`) given by
  the `CMAKE_CUDA_HOST_COMPILER` variable of `cmake` or, by default, by
  the `CUDAHOSTCXX` environment variable, and GPU architectures given by
  the `CMAKE_CUDA_ARCHITECTURES` variable of `cmake` or, by default, by
  the `CUDAARCHS` environment variable. Without host compiler, `nvcc`
  uses its default one. Without architectures, it uses its default ones.
  Empty if neither the `cuda-nvcc` configuration nor the `hip-hipcc`
  configuration on the NVIDIA platform is enabled.
- `TFEL_CUDA_PATH`: path to NVIDIA's `CUDA` toolkit as found by
  `CMake`'s `FindCUDAToolkit` module.
- `TFEL_CUDA_LIBRARY_DIR`: path to the libraries of the NVIDIA's `CUDA`
  toolkit as found by `CMake`'s `FindCUDAToolkit` module.
- `TFEL_CLANG_CUDA_PATH`: path to the `CUDA` toolkit used by `clang`
  (`cuda-clang` and `hip-clang` configurations), given by the
  `TFEL_CLANG_CUDA_PATH` variable of `cmake`. By default, the toolkit of
  `nvcc` is used. A version of `clang` only supports the versions of
  `CUDA` released before it.
- `TFEL_CLANG_CUDA_LIBRARY_DIR`: path to the libraries of this toolkit.
- `TFEL_CLANG_CUDA_FLAGS`: flags of `clang` for the GPU architectures of
  the `cuda-clang` and `hip-clang` configurations, given by the
  `CMAKE_CUDA_ARCHITECTURES` variable of `cmake` or, by default, by the
  `CUDAARCHS` environment variable (without architectures,
  `--cuda-gpu-arch=native`). Empty if neither the `cuda-clang`
  configuration nor the `hip-clang` configuration on the NVIDIA platform
  is enabled.

### Substitutions related to `Arcane`

Those substitutions are deduced from the installation of Arccore, the
core component of the Arcane framework, found in `Arccore_ROOT`, and from
its accelerator mode (`arcane` configuration):

- `TFEL_ARCANE_CXX_COMPILER`: compiler of the generated sources: the
  compiler that built Arccore, depending on its accelerator mode: its
  `CUDA` compiler (`clang++` or `nvcc`), its `HIP` compiler (`clang++`
  on the AMD platform, `nvcc` on the NVIDIA platform) or its `SYCL`
  compiler (`acpp` or `icpx`), or the one given by the
  `TFEL_ARCANE_CUDA_COMPILER`, `TFEL_ARCANE_HIP_COMPILER` or
  `TFEL_ARCANE_SYCL_COMPILER` variable of `cmake`. If Arccore is built
  without accelerator, the `C++` compiler of `TFEL`, or the one given by
  the `TFEL_ARCANE_HOST_COMPILER` variable of `cmake`.
- `TFEL_ARCANE_CXX_FLAGS`: compilation flags: language of the `C++`
  sources with `CUDA` and `HIP` (`-x cuda` or `-x hip` with `clang++`,
  `-x cu` with `nvcc`), GPU architectures given by the
  `TFEL_ARCANE_GPU_ARCHITECTURES` variable of `cmake` with `CUDA` and
  `HIP` (by default, the ones of Arccore; if it is false, the default
  ones of `nvcc`, or the GPUs of the machine with `clang++`), `CUDA`
  toolkit of `clang` (`TFEL_CLANG_CUDA_PATH`) with `CUDA`, prefix of the
  `HIP` package found by `cmake` on the AMD platform (`--hip-path`,
  except with old versions of `HIP`), exclusion of the device functions
  from the overloads in the compilation for the host with `clang++`
  (`CUDA`, and `HIP` on the AMD platform), support of lambdas as
  template arguments with `nvcc` (`--extended-lambda`), host compiler of
  `nvcc` (see below), and include directories of Arccore and of `HIP` as
  system directories. With `SYCL`, the flags of the `SYCL` sources of
  Arccore, or the ones given by the `TFEL_ARCANE_SYCL_FLAGS` variable of
  `cmake`, are added.
- `TFEL_ARCANE_LINKER_FLAGS`: linker flags: libraries of Arccore and
  their directory, shared `CUDA` runtime with `nvcc` and with `clang++`
  (`CUDA`), host compiler of `nvcc` (see below), runtime of the `HIP`
  package found by `cmake` on the AMD platform (`--hip-link`,
  `--hip-path`, and its directory as a link directory and as a run
  path), and flags of the `SYCL` sources with `SYCL`.

With `CUDA`, the host compiler of `nvcc` (`-ccbin`) is given by the
`CMAKE_CUDA_HOST_COMPILER` variable of `cmake` or, by default, by the
`CUDAHOSTCXX` environment variable. With `HIP` on the NVIDIA platform,
it is given by `CMAKE_HIP_HOST_COMPILER` or, by default, by
`HIPHOSTCXX`. Without such a compiler, `nvcc` uses its default host
compiler.

### Substitutions related to `Kokkos`

Those substitutions are read in the `Kokkos::kokkoscore` target of the
installation of Kokkos found by `cmake` (`kokkos` configuration):

- `TFEL_KOKKOS_CXX_COMPILER`: compiler of the codes using Kokkos: the
  compiler used to build Kokkos, or its `nvcc_wrapper` if Kokkos is built
  by `nvcc`.
- `TFEL_KOKKOS_CXX_FLAGS`: compilation flags of Kokkos: compile options,
  compile definitions and include directories of Kokkos and of the
  libraries it links, the `C++` compiler of `TFEL` as host compiler of
  `nvcc_wrapper` and the `-expt-relaxed-constexpr` flag of `nvcc` with
  `nvcc_wrapper`, and, if Kokkos is built with `OpenMP`, the `OpenMP`
  flags of the compiler of the host code (the one of Kokkos, or the one
  of `TFEL` with `nvcc_wrapper`) and the include directories of its
  `OpenMP` runtime.
- `TFEL_KOKKOS_LINKER_FLAGS`: linker flags of Kokkos: link options of
  Kokkos, `kokkoscore` library and its directory, libraries linked by
  Kokkos (for instance the ones of the `HIP` runtime), `OpenMP` flags
  and libraries of the `OpenMP` runtime if Kokkos is built with
  `OpenMP`, shared `CUDA` runtime if Kokkos is built with `CUDA`, and
  directory of the runtime of the `HIP` package found by `cmake` if
  Kokkos is built with `HIP`.

### Substitutions related to `TBB`

Those substitutions are read in the `TBB::tbb` target of the
installation of TBB found by `cmake`, for the compiler of each
configuration (all the `stlpar` configurations, except
`stlpar-parunseq-nvhpc-gpu`):

- `TFEL_TBB_GXX_CXX_FLAGS`, `TFEL_TBB_CLANGXX_CXX_FLAGS`,
  `TFEL_TBB_ICPX_CXX_FLAGS`, `TFEL_TBB_HIPSTDPAR_CXX_FLAGS` and
  `TFEL_TBB_ACPP_CXX_FLAGS`: compile options, compile definitions and
  include directories of TBB and of the libraries it links.
- `TFEL_TBB_GXX_LINKER_FLAGS`, `TFEL_TBB_CLANGXX_LINKER_FLAGS`,
  `TFEL_TBB_ICPX_LINKER_FLAGS`, `TFEL_TBB_HIPSTDPAR_LINKER_FLAGS` and
  `TFEL_TBB_ACPP_LINKER_FLAGS`: link options of TBB, `tbb` library and
  libraries it links, with their directories as run paths.
