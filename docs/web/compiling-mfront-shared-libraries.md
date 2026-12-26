---
title: Compilation process used by `MFront`
author: Thomas Helfer, Maxence Wangermez
date: 1/07/2020
lang: en-EN
link-citations: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

# General overview

`mfront` handles the compilation of shared libraries. More precisely,
the compilation phase is delegated to external tools called generators
in the `mfront` wording. `mfront` currently supports two generators:
`make` and `cmake`.

In both cases, the compilation process can be affected by defining any
of the following *optional* environment variables:

- `TFELHOME`: this variable must contain the path where `mfront` is
  installed. This variable is used by `tfel-config` to return the path
  to the header files and libraries delivered by the TFEL
  project. This variable thus affects the output of the following
  commands (see `tfel-config --help` for details):
  - `tfel-config --includes` and `tfel-config --include-path`
  - `tfel-config --libs` and `tfel-config --library-path`
- `CXX`: this variable defines the `C++` compiler to be used. Note
  that this choice must be consistent with the compiler used to
  compile `mfront` if the compiler flags defined by default by
  `mfront` are used (see below). With the `make` generator, the
  compiler given by the configuration files or by `MFRONT_CXX_COMPILER`
  takes precedence over it.
  
- `CXXFLAGS`: this variable defines the compiler flags to be used. If
  this variable is not defined, `mfront` will use the following outputs
  of `tfel-config` (see `tfel-config --help` for details): `tfel-config
  --warning --compiler-flags --cppflags --cxx-standard`. When the
  configuration files give compilation or optimisation flags for the
  `C++` sources, the default flags of `mfront` (`-Wall -Wfatal-errors
  -ansi`, and the flags of `--obuild` and `-g` below) are not used, and
  `CXXFLAGS` replaces the optimisation flags of the files.
- `LDFLAGS`: this variable defines flags passed to the linker, after the
  ones given by the configuration files.

Those compiler flags are completed by the following outputs of
`tfel-config` depending on the level of optimisation requested by the
user using the `--obuild` command line option of `mfront`:

- with `--obuild=level0`: `tfel-config --oflags0`
- with `--obuild=level1` (or simply `--obuild`): `tfel-config --oflags`
- with `--obuild=level2`: `tfel-config --oflags --oflags2`

If a [compatibility mode](mfront-compatibility-modes.html#optimisation-flags)
is declared for a `MFront` file, it is passed to `tfel-config` for the
sources generated from this file, for instance `tfel-config --oflags
--compatibility-mode=5.2.0`.

If the `-g` command line option is passed to `mfront`, those flags are
completed by the following output of `tfel-config`: `tfel-config
--debug-flags`.

# Variables affecting the `make` generator

- `MAKE`:  executable to be used 
- `MFRONT_C_COMPILER`, `MFRONT_CXX_COMPILER`, `MFRONT_CUDA_COMPILER` and
  `MFRONT_HIP_COMPILER`: compilers of the `C`, `C++`, `CUDA` and `HIP`
  sources, if not blank. They take precedence over the compilers given
  by the configuration files (see the `--configuration-file` option),
  which take precedence over `CC`, `CXX`, `CUDACXX` and `HIPCXX`.
- `MFRONT_CUDA_FLAGS` and `MFRONT_HIP_FLAGS`: flags of the `CUDA` and
  `HIP` sources. They replace the optimisation flags given by the
  configuration files, as `CXXFLAGS` does for the `C++` sources.

# Variables affecting the `cmake` generator

- `CMAKE`: executable to be used 
- `CMAKE_GENERATOR`: name of the `cmake`' build system generatorto be
  used.

