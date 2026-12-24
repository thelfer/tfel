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
`future` mode of Version 5.2, i.e. the first two items of the following
list, and a change specific to Version 6.0. It differs from the `5.2.0`
mode by:

- the [values of the physical constants](physical-constants.html), which
  are the `CODATA` 2022 values with all their published digits,
- the `PowellDogLeg_NewtonRaphson`,
  `PowellDogLeg_NewtonRaphson_NumericalJacobian` and
  `PowellDogLeg_Broyden` algorithms, which implement the classical trust
  region method. The `@PowellDogLegTrustRegionSize` keyword gives the
  initial radius of the trust region, and no longer a fixed limit of the
  corrections,
- the internal objects of the non linear solvers (residual, jacobian, etc.)
  and the local variables added by `MFront` itself (stiffness tensor, Hill
  tensors, etc.), which are
  [left uninitialized](#sec:tfel:6.0:mfront:uninitialized_variables) when
  the behaviour is built, since they are computed before being used. The
  results are only affected if a code block reads one of those objects
  before it is computed.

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

## Fixed size arrays left uninitialized {#sec:tfel:6.0:tfel_math:uninitialized}

The default constructors of the fixed size mathematical objects
(`fsarray`, `tvector`, `tmatrix`, `stensor`, `tensor`, `st2tost2`,
`t2tot2`, `t2tost2`, `st2tot2`, etc.) set their values to zero. This is
unchanged.

Those objects now have an explicit constructor, selected by the
`tfel::math::uninitialized` tag, which leaves their values uninitialized:

~~~~{.cxx}
tmatrix<6, 6, double> m(tfel::math::uninitialized);
~~~~

This constructor is meant for objects whose values are all assigned
before being read, when the compiler can't remove the initialization by
itself. This is typically the case of data members assigned in a method
called after the constructor, and of the objects built on the stack of a
kernel running on a GPU, where writing those zeros is not negligible.

The values of class type, such as quantities or nested arrays, are built
by their default constructors.

### Non linear solvers

The non linear solvers and the workspaces that they allocate on the stack
have a constructor selected by the same tag, which leaves uninitialized
the data members computed before being used:

- the residual, for all the solvers,
- the jacobian matrix, and the saved values of the residual and of this
  matrix, for the algorithms which are not based on the Broyden updates,
  i.e. the Newton-Raphson algorithm, its Powell dog leg variant and the
  Levenberg-Marquardt algorithm.

The other data members, such as the unknowns and the correction, are
still set to zero, as are all of them by the default constructors.

# New features of `MFront`

## Variables left uninitialized {#sec:tfel:6.0:mfront:uninitialized_variables}

By default, the local variables declared by the user, and the integration
variables which are not state variables, are set to zero when the
behaviour is built, i.e. at each integration point and at each time step,
if they are arrays or if their types are fixed size mathematical objects.
Those values are never read when the variable is assigned before being
used, which is generally the case.

### The `setUninitialized` method

The `setUninitialized` method states that the values of such a variable
shall be left uninitialized:

~~~~{.cpp}
@LocalVariable Stensor4 De;
De.setUninitialized();
~~~~

It is up to the user to guarantee that the variable is assigned before
being used. See the documentation of the `@LocalVariable` and
`@IntegrationVariable` keywords for details.

### New options of the domain specific languages

The following boolean options are available:

- `declare_uninitialized_local_variables`, which leaves uninitialized all
  the local variables declared by the user which are arrays or whose types
  are fixed size mathematical objects, except the ones for which
  `setUninitialized(false)` is called. This option is `false` by default.
- `declare_uninitialized_internal_solver_objects`, which leaves
  uninitialized the internal objects which are computed by the generated
  code before being used. This option is `true` by default, and `false` in
  the `5.2.0` [compatibility mode](mfront-compatibility-modes.html). Those
  objects are:
    - the internal objects of the non linear solver of the implicit
      behaviours (residual, jacobian, etc.),
    - the local variables that `MFront` itself adds: stiffness tensor, Hill
      tensors, variables of the bricks, intermediate values of the
      Runge-Kutta algorithms, etc.
- `use_uninitialized_variables`, which gives the default value of the two
  previous options. In particular, both are disabled if this option is
  explicitly set to `false`.

~~~~{.cpp}
@DSL Implicit{
  use_uninitialized_variables : true
};
~~~~

### Gradients in the `generic` interface

The constructors of the behaviour data and of the integration data
generated by the `generic` interface, which take a
`mfront::gb::BehaviourData` object as argument, leave the tensorial
gradients uninitialized. Those gradients were set to zero before being
assigned by the constructor of the behaviour, which is unchanged.

### Objects which are assigned before any code block

The following objects can't be read by a code block before being assigned.
They are left uninitialized whatever the options and the compatibility
mode, since the results can't be affected:

- the variables assigned by the constructors of the behaviour data and of
  the integration data generated by the `generic` interface: thermodynamic
  forces, stiffness tensor and thermal expansion coefficient tensor given
  by the calling solver, arrays of material properties, of state variables
  and of external state variables, increments of the external state
  variables,
- the local variables of the generated methods: matrix computed by the
  partial inverse of the jacobian, pivots of the `TDLS` linear solver,
  local system of the `MultipleIsotropicMisesFlows` domain specific
  language, elastic prediction and stiffness tensor of the bricks,
- the local variables of the functions which integrate the finite strain
  behaviours and of the functions which rotate the gradients, the
  thermodynamic forces and the tangent operators in the `generic`
  interface.

# Acknowledgements

The authors are grateful to the many contributors to the `TFEL/MFront`
project. This research was conducted in the framework of the PLEIADES
project, which was supported financially by the CEA (Commissariat à
l’Énergie Atomique et aux Énergies Alternatives), EDF (Électricité de
France) and Framatome. Homogenization developments were conducted within
the framework of the AnoHonA ANR project (n° AAPG2023).

# Issues fixed

## Issue 1548: [mfront] remaining useless initializations in the generated code

The objects which can't be read by a code block before being assigned are
no longer set to zero, as described in the
[section](#sec:tfel:6.0:mfront:uninitialized_variables) devoted to the
variables left uninitialized. The results are unchanged.

For more details, see <https://github.com/thelfer/tfel/issues/1548>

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

## Issue 1490: [tfel-math] [mfront] fixed size arrays left uninitialized when they are assigned before being read

The fixed size arrays can be left uninitialized, as described in the
[section](#sec:tfel:6.0:tfel_math:uninitialized) devoted to `TFEL/Math`
and in the
[section](#sec:tfel:6.0:mfront:uninitialized_variables) devoted to
`MFront`.

For more details, see <https://github.com/thelfer/tfel/issues/1490>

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
