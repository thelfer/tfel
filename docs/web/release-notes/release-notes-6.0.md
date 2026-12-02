---
title: Release notes of the 6.0 version of `TFEL`, `MFront` and `MTest`
author: Thomas Helfer, Antoine Martin
date: 2026
lang: en-EN
numbersections: true
documentclass: article
from: markdown+tex_math_single_backslash
geometry:
  - margin=2cm
papersize: a4
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

\newcommand{\tenseurq}[1]{\underline{\underline{\mathbf{#1}}}}
\newcommand{\paren}[1]{{\left(#1\right)}}
\newcommand{\tenseur}[1]{\underline{#1}}
\newcommand{\tepsilonto}{\tenseur{\varepsilon}^{\mathrm{to}}}
\newcommand{\tsigma}{\underline{\sigma}}
\newcommand{\trace}[1]{{\mathrm{tr}\paren{#1}}}
\newcommand{\bts}[1]{{\left.#1\right|_{t}}}
\newcommand{\mts}[1]{{\left.#1\right|_{t+\theta\,\Delta\,t}}}
\newcommand{\ets}[1]{{\left.#1\right|_{t+\Delta\,t}}}


This page describes the new functionalities of Version 6.0 of the
`TFEL` project.

# Known incompatibilities

## The `6.0.0` compatibility mode is the default one

The results of a `MFront` file which declares no
[compatibility mode](mfront-compatibility-modes.html) are those of the
`6.0.0` mode (see Issue #1386). This mode introduces the changes of the
`future` mode of Version 5.2, i.e. it differs from the `5.2.0` mode by:

- the [values of the physical constants](physical-constants.html), which
  are the `CODATA` 2022 values with all their published digits,
- the `PowellDogLeg_NewtonRaphson`,
  `PowellDogLeg_NewtonRaphson_NumericalJacobian` and
  `PowellDogLeg_Broyden` algorithms, which implement the classical trust
  region method. The `@PowellDogLegTrustRegionSize` keyword gives the
  initial radius of the trust region, and no longer a fixed limit of the
  corrections.

The results of Version 5.2 are restored by the `compatibility_mode`
option of the domain specific language:

~~~~{.cxx}
@DSL Implicit{
  compatibility_mode : "5.2.0"
};
~~~~

or, for all the files treated by a run of `mfront`, by the
`--default-compatibility-mode=5.2.0` command line argument. This argument
also applies to the other `MFront` files called by a file, such as a
material property or a model, contrary to the mode declared in a file by
the `@DSL` keyword.

In the same way, the names of the `TFEL` libraries which do not mention a
compatibility mode, such as `tfel::PhysicalConstants` or
`tfel::math::TinyPowellDogLegNewtonRaphsonSolver`, refer to the entities
of the `6.0.0` mode, including when they are used in the code blocks of a
`MFront` file. The names of the `5.2.0` mode, such as
`tfel::v5_2_0::PhysicalConstants`, remain available. The same applies to
the constants of the `Python` and `Fortran` bindings and to those used in
the formulas evaluated by `MTest`, such as `Cste::R`.

A `C++` class which inherits from the unversioned
`TinyPowellDogLegNewtonRaphsonSolver` class with its own workspace must
now provide the `powell_dogleg_jacobian_1` and `powell_dogleg_fzeros_1`
members in this workspace.

# Acknowledgements

The authors are grateful to the many contributors to the `TFEL/MFront`
project. This research was conducted in the framework of the PLEIADES
project, which was supported financially by the CEA (Commissariat à
l’Énergie Atomique et aux Énergies Alternatives), EDF (Électricité de
France) and Framatome. Homogenization developments were conducted within
the framework of the AnoHonA ANR project (n° AAPG2023).

# Issues fixed

## Issue 1512: [cmake] [tests] `-O2` by default slower than `-O3` with `gcc`, tests failing with `-ffast-math`, a test failing randomly

`TFEL` and the shared libraries built by `mfront --obuild` are now
compiled with `-O3` by `gcc`, `clang`, `icpx`, `icpc` and `nvc++` (`-O2`
previously). For the 347 behaviours of the tests called by an `mtest`
test, an integration is on average 8.9 % faster with `gcc` 14 (167
behaviours are more than 5 % faster, 17 are more than 5 % slower) and
2.3 % faster with `clang` 22 (76 and 20). With `-ffast-math`, it is
12.4 % and 7.8 % faster. No difference is measured with `nvc++` 25.11.

The `optimisation_flags` of the configuration files of the
`generic-parallel` interface delivered with `TFEL` now also use `-O3`.

`-fno-finite-math-only` now follows `-ffast-math` with `gcc` and `clang`
(options `enable-fast-math` and `mfront --obuild=level2`). Without it,
`clang` removes the checks based on `tfel::math::ieee754` and `gcc` may
call the vector mathematical functions of the `glibc`, which are only
accurate when rounding to nearest.

The product of a `tmatrix` and a `tvector` no longer copies the vector
for each component of the result.

The tolerances of three unit tests of `TFEL/Math` are now at the
rounding level. The `IsotropicDamageHookeLaw_nj` test behaviour now
defines `@Epsilon`. The stress criterion of an `mtest` test which failed
randomly in 1 to 2 % of the runs is now the one of the solver.

With `nvc++`, `-Kieee` is now used unless `enable-fast-math` is set and
the formula evaluator is compiled with `-Mnobuiltin`: by default,
`nvc++` calls its own mathematical functions, which are only accurate
when rounding to nearest. `-ffinite-math-only` is no longer used. All
the tests pass with `nvc++` 25.11. With `enable-fast-math`, `nvc++`
keeps its own mathematical functions and about 100 tests of the
rounding modes other than to nearest fail.

For more details, see <https://github.com/thelfer/tfel/issues/1512>

## Issue 1492: [mfront] partial inverse of the jacobian computed by a single substitution

With the `Default` and `TDLS` linear solvers, the blocks of the inverse
of the jacobian matrix returned by the `getPartialJacobianInvert`
function object are now computed by a single substitution with a matrix
of right-hand sides, rather than by one substitution per column.

The former code can be recovered with the `simultaneous_substitutions`
option of those solvers:

~~~~{.cpp}
@LinearSystemSolver Default{simultaneous_substitutions: false};
~~~~

For more details, see <https://github.com/thelfer/tfel/issues/1492>

## Issue 1488: [tfel-material] [mfront] copies of the tangent operator in the conversions generated by MFront

In the code generated by `MFront`, the final conversion of the tangent
operator is now computed directly in the storage of `Dt`, rather than in
a temporary object copied into `Dt`. The results are unchanged.

The `FiniteStrainBehaviourTangentOperator` class now has an assignment
operator for `T2toT2` objects, such as `DPK1_DF`, as for the other types
of tangent operators.

For more details, see <https://github.com/thelfer/tfel/issues/1488>

## Issue 1485: [tfel-material] [mfront] direct conversions of DTAU_DF and DTAU_DDF to DPK1_DF

The derivatives of the Kirchhoff stress with respect to the deformation
gradient (`DTAU_DF`) and to the deformation gradient increment
(`DTAU_DDF`) are now converted directly to the derivative of the first
Piola-Kirchhoff stress with respect to the deformation gradient
(`DPK1_DF`), in 1D, 2D and 3D, without computing any intermediate
tangent operator. The code generated by `MFront` uses those conversions
when a behaviour computing `DTAU_DF` or `DTAU_DDF` must return
`DPK1_DF`.

The
`convertKirchhoffStressDerivativeToFirstPiolaKirchhoffStressDerivative`
functions are available in `TFEL/Math` to convert `DTAU_DF` to
`DPK1_DF`.

For more details, see <https://github.com/thelfer/tfel/issues/1485>

## Issue 1386: [mfront] add `6.0.0` as a new compatibility mode

The `6.0.0` compatibility mode is available and is used by default, as
described in the section devoted to the known incompatibilities. The
`future` mode is equivalent to this mode as long as no change is
introduced for the next major version.

The physical constants used in the formulas given as strings in a
`MFront` file, such as `Cste::R` in the options of a brick, are now those
of the compatibility mode of the file: the mode was ignored. The
`Evaluator` class gives access to the values of a given mode, as in
`Cste::v5_2_0::R`.

The `--default-compatibility-mode` command line argument is taken into
account by `mfront-query` and `mfront-doc`, which ignored it.

For more details, see <https://github.com/thelfer/tfel/issues/1386>
