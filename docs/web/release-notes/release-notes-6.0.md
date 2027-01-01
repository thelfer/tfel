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
list, and changes specific to Version 6.0. It differs from the `5.2.0`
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
  before it is computed,
- the default value of the perturbation used to compute a numerical
  approximation of the jacobian, which is \(10^{-8}\) rather than one tenth
  of the convergence criterion, and the default value of the criterion used
  by the `@CompareToNumericalJacobian` keyword, which is \(10^{-6}\)
  rather than the convergence criterion (see Issue #1560),
- the default values of the `@Theta` and `@Epsilon` keywords in implicit
  schemes, including the isotropic domain specific languages, which are
  \(1\) rather than \(0.5\) and \(10^{-12}\) rather than \(10^{-8}\)
  [respectively](#sec:tfel:6.0:mfront:theta_epsilon) (see Issue #1560),
- the optimisation flags used by `mfront --obuild`, such as `-O3` instead of
  `-O2` (see Issue #1512).

The results of Version 5.2 are restored by the `compatibility_mode`
option of the domain specific language:

~~~~{.cxx}
@DSL Implicit{
  compatibility_mode : "5.2.0"
};
~~~~

or, for all the files treated by a run of `mfront`, by the
`--default-compatibility-mode=5.2.0` command line argument. The mode
declared by a file is transmitted to the other `MFront` files it calls,
such as a material property or a model (see Issue #1550).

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

## Implicit schemes: default values of `@Theta` and `@Epsilon` {#sec:tfel:6.0:mfront:theta_epsilon}

**The results of a behaviour which does not use the `@Theta` keyword are
modified**, since the default value of this keyword is now \(1\) rather
than \(0.5\). With this value, the oscillations of the stress are much less
frequent when the time step is large and a plastic yield criterion is
satisfied at the end of the time step. The previous value is generally more
accurate if the time steps are small. To keep it, it must be given
explicitly:

~~~~{.cpp}
@Theta 0.5;
~~~~

The default value of `@Theta` was already \(1\) for the
`IsotropicPlasticMisesFlow` domain specific language.

If the `@Epsilon` keyword is not used, the convergence criterion is now
\(10^{-12}\) rather than \(10^{-8}\). The previous value could lead to
inaccurate stresses and tangent operators, and generated a warning. A
behaviour may not reach the new value because of rounding errors, in
particular if an integration variable is much greater than a strain. A
[normalisation factor](Implicit-keywords.html#normalisation-factors) must
then be given to this variable, or a higher value to `@Epsilon`.

Those default values are not modified in the `5.2.0` compatibility mode.

## Implicit schemes: normalisation factors and invalid declarations {#sec:tfel:6.0:mfront:implicit_schemes}

The defects described in Issue #1560 are fixed whatever the compatibility
mode. The behaviours which were correctly integrated are not affected,
except in the following cases.

### Normalisation factors compensated by hand

If a normalisation factor is given to an integration variable `X`, the
increment of this variable is now the physical one in all the cases listed
below. It was previously the normalised one, i.e. the physical increment
divided by the factor.

| Code block                                  | Symbols concerned                                                          |
|:--------------------------------------------|:---------------------------------------------------------------------------|
| `@ComputeStress`                            | `dX`, `this->dX` and `zeros(i)`                                            |
| `@ComputeStress`                            | `X`, if the factor is declared after this block or for a given hypothesis  |
| `@Integrator`                               | `this->dX` and `zeros(i)`                                                  |
| `@Integrator`                               | `dX`, if the factor is declared after this block or for a given hypothesis |
| `@Predictor`                                | `zeros(i)`, and `dX` if it is only modified by a method of `@Private`      |
| methods of the `@Private` code block        | `dX` and `this->dX`, if called by one of the previous code blocks          |

Similarly, the residual and the jacobian are now normalised by `MFront` in
the following cases:

- `@Integrator` modifies `jacobian(i,j)` directly, without using the name of
  the block, i.e. `dfX_ddY`.
- `@Integrator` returns before its end (`return true;`).

A behaviour which compensated one of those defects by applying the factor
by hand must be updated by removing this operation. The only behaviours
concerned are the ones which call the `setNormalisationFactor` method.

The increments and the corrections are still normalised in the
`@AdditionalConvergenceChecks`, `@ProcessNewCorrection`,
`@ProcessNewEstimate` and `@RejectCurrentCorrection` code blocks, as
documented.

### Limit defined by `@MaximumIncrementValuePerIteration`

If a normalisation factor is given to an integration variable, the limit
defined by the `@MaximumIncrementValuePerIteration` keyword is now applied
to the physical value of the corrections of this variable, as the one
defined by the `setMaximumIncrementValuePerIteration` method. It was
previously applied to the normalised value: the limit on the physical value
was multiplied by the factor.

This limit may become far too small for a variable which is not a strain. In
this case, a specific limit must be given to this variable:

~~~~{.cpp}
@MaximumIncrementValuePerIteration 1.e-2;
@StateVariable stress R;
R.setNormalisationFactor(150.e9);
R.setMaximumIncrementValuePerIteration(1.5e9);
~~~~

With the `UserDefined` algorithm, the limits are only applied if the
algorithm calls the `computeNewCorrection` method of the derived class.

### Default perturbation used to compute a jacobian numerically

If a state variable is lower than the new default value, \(10^{-8}\), its
perturbed value may be negative, which some behaviours do not support. A
lower value must then be given to such a behaviour. The previous default
value was one tenth of the convergence criterion:

~~~~{.cpp}
@Epsilon 1.e-10;
@PerturbationValueForNumericalJacobianComputation 1.e-11;
~~~~

### Tangent operators neglecting the derivatives of the elastic properties

The tangent operators computed by the bricks, and most of the ones written
in the `@TangentOperator` code block, neglect the derivatives of the elastic
material properties with respect to the state variables. If the jacobian is
computed numerically, their accuracy may be lower for such behaviours, since
this jacobian now takes those derivatives into account. If the convergence
of the equilibrium iterations is affected, the missing term can be added in
the `@TangentOperator` code block, using `getPartialJacobianInvert`, or an
analytical jacobian can be used.

### Code blocks called more often

- `@ProcessNewEstimate` is also called for the perturbed estimates used to
  compute a numerical approximation of the jacobian. The
  `perturbatedSystemEvaluation` boolean variable is then `true`. If this
  code block changes the status of a mechanism, **it must be updated** so
  that this change is only made if `perturbatedSystemEvaluation` is `false`.
  Otherwise, a perturbed estimate could deactivate this mechanism. The
  same holds for a call to `computeNumericalJacobian`, which is rejected if
  this variable is not tested.
- `@ProcessNewCorrection` is also called when a correction is divided by
  two. The implicit system is evaluated once more in this case, for the
  behaviours which use this code block only.

### Declarations now rejected

The following declarations had no effect or did not work properly:

- `fX.setMaximumIncrementValuePerIteration`, where `fX` is an implicit
  equation. The limit must be set for the integration variable `X`.
- A null value given to
  `@PerturbationValueForNumericalJacobianComputation`.
- `@CompareToNumericalJacobian` placed after a code block.
- A bound on a component which does not exist for any modelling hypothesis.

The following calls are rejected if a normalisation factor is defined,
since those methods use the physical increments:

- `computeNumericalJacobian` in the `@Integrator` code block. The
  `NewtonRaphson_NumericalJacobian` algorithm shall be used.
- `computeThermodynamicForces` or `computeFdF` in the code blocks which use
  the normalised increments (`@InitializeJacobian`,
  `@InitializeJacobianInvert`, `@AdditionalConvergenceChecks`,
  `@ProcessNewCorrection`, `@ProcessNewEstimate` and
  `@RejectCurrentCorrection`). The `computeResidual` method shall be called
  instead.

## Values of the `unroll_inner_loop` option of the `TDLS` linear solver

This option is no longer a boolean. Its values are the names of the
unrolling policies of the `TDLS` library:

- `forced`, which replaces `true`,
- `compiler_choice`, which replaces `false`,
- `forbidden`, which is new.

~~~~{.cxx}
@LinearSystemSolver TDLS{
  unroll_inner_loop : "compiler_choice"
};
~~~~

This option requires a version of `TDLS` later than 0.3.0.

## New options of the `TDLS` linear solver

The `TDLS` linear solver supports five new options, named after the
parameters of the `TiledLUppConfig` class that they set:

- `pivot_search`, which defines where the pivot of a column is searched:
  `in_column_deferred`, `in_column_immediate` or `in_tile`,
- `row_interchange`: `logical` or `physical`,
- `pass_width`, the number of right-hand sides solved together by a
  substitution,
- `inline_functions`: `forced`, `compiler_choice` or `forbidden`,
- `runtime_indices`: `tested` or `indexed`.

~~~~{.cxx}
@LinearSystemSolver TDLS{
  pivot_search : "in_column_immediate",
  row_interchange : "physical"
};
~~~~

Those options require a version of `TDLS` later than 0.3.0. With such a
version, the pivot is searched in the whole column by default and the
`out_of_tile_search_strategy` and `out_of_tile_search_threshold` options
only have an effect if `pivot_search` is `in_tile`.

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

## Products with the derivatives of the product of two tensors and of the Cauchy-Green tensors {#sec:tfel:6.0:tfel_math:sparse_products}

Many components of the fourth order tensors returned by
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
  multiplications and additions, which may change the rounding errors of
  the result.

The standard product is still used with:

- a derivative stored in a fourth order tensor before the product
  (`const t2tot2<3u, real> dFe_dF = t2tot2<3u, real>::tpld(iFp);`). The
  derivative can be stored as an expression to avoid this
  (`const auto dFe_dF = t2tot2<3u, real>::tpld(iFp);`).
- the sum or the difference of two derivatives.
- the derivatives of the product of two symmetric tensors, returned by
  `st2tot2<N, T>::tpld(B)` and `st2tot2<N, T>::tprd(A)`.

The overloads of `tpld` and `tprd` which take two arguments, such as
`t2tot2<N, T>::tpld(B, C)`, are unchanged: they already took into account
the null components of the derivative with respect to `A`, but not those
of `C`.

The types of the expressions describing those derivatives and their
products have changed. The `eval` function can be used if a derivative or
a product must have the same type as another one, for instance in a
conditional expression.

The null components of an expression are described by the
`SparsityPattern` metafunction, declared in the
`TFEL/Math/ExpressionTemplates/SparseProductExpr.hxx` header.

# New features of `MFront`

## Variables left uninitialized {#sec:tfel:6.0:mfront:uninitialized_variables}

By default, the local variables declared by the user, and the integration
variables which are not state variables, are set to zero when the
behaviour is built, i.e. at each integration point and at each time step,
if they are arrays or if their types are fixed size mathematical objects.
The scalar integration variables are also set to zero. Those values are
never read when the variable is assigned before being used, which is
generally the case.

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

## Implicit schemes: cost of the Newton algorithm {#sec:tfel:6.0:mfront:newton_cost}

The code generated for the `NewtonRaphson` and
`NewtonRaphson_NumericalJacobian` algorithms is cheaper.

- The residual is evaluated and the jacobian is decomposed at one place of
  the code. On GPUs, the kernels are smaller, and are faster when the
  points of a block do not converge in the same number of iterations.
- The jacobian of the converged point, used to compute the consistent
  tangent operator, is only decomposed if this is useful:
    - It is not decomposed if the tangent operator does not use it for the
      kind of operator requested. `MFront` recognizes two forms in the
      `@TangentOperator` code block:
      `if (smt == CONSISTENTTANGENTOPERATOR) {...}` and
      `if (smt == ELASTIC) {...} else {...}`. The jacobian is decomposed
      for all the requests if it is used elsewhere in this code block.
    - On CPUs, it is not decomposed if the point remains elastic, i.e. if
      its first columns are the ones of the identity.
- The numerical jacobian is computed using the inverse of the
  perturbation, rather than a division for each component. The division is
  kept in the `5.2.0`
  [compatibility mode](mfront-compatibility-modes.html), whose results are
  not modified.

## `StandardElastoViscoPlasticity` brick: initial guess of the increments {#sec:tfel:6.0:mfront:brick_initial_guess}

The resolution of the implicit system starts from a corrected elastic
prediction if the stress and flow criteria of all the inelastic flows are
`Mises`, rather than from null increments. Fewer iterations are generally
required. If this estimate proves to be bad, the resolution starts again from
null increments. With the other criteria, the elastic prediction is only used
if no inelastic flow is active. The [page of the
brick](StandardElastoViscoPlasticityBrick.html#sec:StandardElastoViscoPlasticity:predictor)
describes this guess and the cases in which it is not used.

Null increments are still used in the `5.2.0` compatibility mode.

## Implicit schemes: start from the last estimate of the state variables {#sec:tfel:6.0:mfront:final_state}

With the `generic` interface, the resolution of the implicit system can start
from the internal state variables given by the calling solver at the end of
the time step, i.e. generally from the solution found at the previous global
iteration. A bad estimate is given up after its first correction.

The calling solver must request it, since it must initialize those variables,
which are usually only an output of the behaviour. Nothing changes for the
other ones. The generated libraries declare the behaviours which support this
request.

The `use_final_state_as_initial_estimate` option of the domain specific
languages disables this feature if it is `false`, which is its default value
in the `5.2.0` compatibility mode. The [page devoted to implicit
schemes](implicit-dsl.html#sec:implicit_dsl:final_state) describes the
conditions to fulfil and the behaviours which support this request.

## Offloading of the `stlpar` backend to AMD and Intel GPUs {#sec:tfel:6.0:mfront:stlpar_offload}

The computations of the `stlpar` backend of the `generic-parallel`
interface, based on the parallel algorithms of the `C++` standard library,
were only offloaded to NVIDIA GPUs by `nvc++`. Three other compilers are
now supported, by the following configurations:

- `stlpar-parunseq-hipstdpar`: AMD GPUs, with the `clang++` compiler of
  ROCm (`--hipstdpar`);
- `stlpar-parunseq-icpx-sycl`: default `SYCL` device, for instance an Intel
  GPU, with `icpx -fsycl` and oneDPL;
- `stlpar-parunseq-acpp-generic`: default `SYCL` device, for instance an
  AMD, Intel or NVIDIA GPU, with `acpp --acpp-stdpar` (AdaptiveCpp).

The memory space given by the generated libraries now depends on the
execution policy: it is `device` only for the policies whose computations
are offloaded by the compiler. See the [documentation of the
interface](generic-parallel-material-property-interface.html) for details.

# Acknowledgements

The authors are grateful to the many contributors to the `TFEL/MFront`
project. This research was conducted in the framework of the PLEIADES
project, which was supported financially by the CEA (Commissariat à
l’Énergie Atomique et aux Énergies Alternatives), EDF (Électricité de
France) and Framatome. Homogenization developments were conducted within
the framework of the AnoHonA ANR project (n° AAPG2023).

# Issues fixed

## Issue 1584: [gallery] `FichantLaBorderieDamageAndTorelliLoadInducedThermalStrainBehaviour`: null secant and tangent operators returned without failure

The integration now fails if the secant or the tangent operator is
requested, as this behaviour does not compute them. A null operator was
previously returned.

For more details, see <https://github.com/thelfer/tfel/issues/1584>

## Issue 1561: [mfront] the check of the standard bounds of an external material property is inverted

When an elastic material property or a Hill tensor is computed by an
external `MFront` material property, the violation of the standard bounds
of its inputs is now reported. An error or a warning, depending on the out
of bounds policy, was previously reported when those bounds were satisfied.

For more details, see <https://github.com/thelfer/tfel/issues/1561>

## Issue 1560: [mfront] Defects of the `NewtonRaphson` and `NewtonRaphson_NumericalJacobian` algorithms

The following defects of the implicit schemes are fixed:

- The normalisation factors are taken into account in all cases:
  declaration after a code block or for a given modelling hypothesis, use
  of `this->dX`, methods of the `@Private` code block, early
  `return true;`, direct accesses to the jacobian, integer values. A factor
  can also be a parameter, a variable with a unicode name, or `young`,
  `nu`, `lambda` and `mu`.
- The numerical approximation of the jacobian takes into account the
  elastic material properties, the stiffness tensor, the Hill tensors and
  the local variables which depend on the current estimate. A perturbed
  residual which is not finite is rejected.
- The default linear solver reports a failure if the matrix or the solution
  contains values which are not finite. This also applies to the direct calls
  to `TinyMatrixSolve` if its `use_exceptions` template parameter is `false`.
  Its version throwing exceptions and the functions `invert` and `det` are
  not modified.
- `@ProcessNewCorrection` and `@RejectCurrentCorrection` are called
  consistently when a correction is divided by two.
- A failure following a change of the system made by
  `@AdditionalConvergenceChecks` is properly handled.
- The limits given by `@MaximumIncrementValuePerIteration` and
  `@PhysicalBounds` are correctly applied.
- If a variable is out of the bounds declared by a material property
  depending on the state variables, the correction is divided by two. This
  previously led to the failure of the integration. The name of the material
  property is now only displayed if the `--debug` option of `mfront` is
  used.
- An evaluation which fails for a null estimate is attempted again until the
  maximum number of iterations is reached, as before: the system may have
  been changed by the previous attempt. This is now documented.
- The variables computed by the code blocks are consistent with the
  solution when the algorithm computes the jacobian numerically. They could
  previously be associated with a perturbed estimate.
- The scalar variables declared by `@IntegrationVariable` are set to zero.
- `@NumericallyComputedJacobianBlocks` accepts several modelling hypotheses,
  names containing underscores and unicode names.

The [consequences](#sec:tfel:6.0:mfront:implicit_schemes) on existing
behaviours are described above. The documentation of the related keywords
is completed.

For more details, see <https://github.com/thelfer/tfel/issues/1560>

## Issue 1550: [mfront] the compatibility mode of a file is not transmitted to the files it calls

The [compatibility mode](mfront-compatibility-modes.html#called-files) of a
file is now transmitted to the other `MFront` files it calls (material
properties, models and behaviours), unless those files declare their own
mode.

`mfront` now reports an error if a file which does not declare its
compatibility mode is called by files using different ones, as the
generated sources would depend on the order in which those files are
treated. If those files are treated by successive commands in the same
directory, a warning is reported.

A behaviour called by another one is no longer required to use the `@DSL`
keyword.

For more details, see <https://github.com/thelfer/tfel/issues/1550>

## Issue 1548: [mfront] remaining useless initializations in the generated code

The objects which can't be read by a code block before being assigned are
no longer set to zero, as described in the
[section](#sec:tfel:6.0:mfront:uninitialized_variables) devoted to the
variables left uninitialized. The results are unchanged.

For more details, see <https://github.com/thelfer/tfel/issues/1548>

## Issue 1546: [tfel-math] `fpclassify`, `isnan` and `isfinite` are not usable at compile time with `long double`

The `fpclassify`, `isnan` and `isfinite` functions of the
`tfel::math::ieee754` namespace are now `constexpr` for `long double`, as
for `float` and `double`.

For more details, see <https://github.com/thelfer/tfel/issues/1546>

## Issue 1544: [mfront] generic-parallel: offload the stlpar backend to AMD and Intel GPUs

The computations of the `stlpar` backend can be offloaded by the `clang++`
compiler of ROCm, by `icpx` and by `acpp`, as described in the
[section](#sec:tfel:6.0:mfront:stlpar_offload) devoted to `MFront`.

For more details, see <https://github.com/thelfer/tfel/issues/1544>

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

The flags of Version 5.2 are returned by the new `--compatibility-mode`
option of `tfel-config`, for instance `tfel-config --oflags
--compatibility-mode=5.2.0`. `mfront --obuild` uses this option for the
sources generated from the files which declare a
[compatibility mode](mfront-compatibility-modes.html#optimisation-flags),
with the `make` and the `cmake` generators.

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

## Issue 1496: [tfel-math] products with tpld, tprd, dCdF and dBdF: terms associated with null components

The products with those derivatives no longer compute the terms which are
null by construction, as described in this
[section](#sec:tfel:6.0:tfel_math:sparse_products).

For more details, see <https://github.com/thelfer/tfel/issues/1496>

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
