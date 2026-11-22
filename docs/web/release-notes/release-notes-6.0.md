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

# New `TFEL/Math` features

## Products with the derivatives of the product of two tensors and of the Cauchy-Green tensors

Most components of the fourth order tensors returned by
`t2tot2<N, T>::tpld(B)`, `t2tot2<N, T>::tprd(A)`,
`t2tost2<N, T>::dCdF(F)` and `t2tost2<N, T>::dBdF(F)` are null whatever
the values of their argument. In 3D, only \(27\) of the \(81\)
components of the derivatives of the product of two tensors and \(27\)
of the \(54\) components of the derivatives of the Cauchy-Green tensors
are not null.

The products of those objects with a fourth order tensor (`t2tot2`,
`t2tost2`, `st2tot2`, `st2tost2`), or with one another, no longer compute
the terms which are null by construction:

~~~~{.cxx}
// each component is the sum of 3 terms in 3D, 9 terms were computed before
const t2tost2<3u, real> dS_dF = dS_dFe * t2tot2<3u, real>::tpld(iFp);
~~~~

The opposite of those derivatives and their products or divisions by a
scalar have the same null components: the terms which are null by
construction are not computed either in
`-t2tost2<3u, real>::dCdF(Fe) * dFe_dF / 2`.

The other terms are summed in the same order as in the standard product.
The results are thus unchanged, with the following exceptions:

- a non finite value of an operand is only propagated by the terms which
  are computed. The result is still non finite, but fewer of its
  components may be affected.
- a null component of the result may have a different sign.
- a compiler contracting floating-point expressions (see the
  `-ffp-contract` option of `gcc` and `clang`) may fuse different
  multiplications and additions, which may change the last bits of the
  result.

The standard product is still used when:

- the derivative is stored in a fourth order tensor before the product
  (`const t2tot2<3u, real> dFe_dF = t2tot2<3u, real>::tpld(iFp);`). The
  derivative can be stored as an expression to avoid this
  (`const auto dFe_dF = t2tot2<3u, real>::tpld(iFp);`).
- the derivative is composed with a fourth order tensor by the overloads
  of `tpld` and `tprd` which take two arguments.

The null components of an expression are described by the
`SparsityPattern` metafunction, declared in the
`TFEL/Math/ExpressionTemplates/SparseProductExpr.hxx` header.

# Acknowledgements

The authors are grateful to the many contributors to the `TFEL/MFront`
project. This research was conducted in the framework of the PLEIADES
project, which was supported financially by the CEA (Commissariat à
l’Énergie Atomique et aux Énergies Alternatives), EDF (Électricité de
France) and Framatome. Homogenization developments were conducted within
the framework of the AnoHonA ANR project (n° AAPG2023).

# Issues fixed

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
