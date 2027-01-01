---
title: Description of the `StandardElastoViscoPlasticity` brick
author: Thomas Helfer
date: 2020
lang: en-EN
documentclass: article
from: markdown+tex_math_single_backslash
geometry:
  - margin=2cm
papersize: a4
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tabPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
bibliography: bibliography.bib
---

\newcommand{\tenseur}[1]{\underline{#1}}
\newcommand{\tenseurq}[1]{\underline{\mathbf{#1}}}
\newcommand{\tns}[1]{{\underset{\tilde{}}{\mathbf{#1}}}}
\newcommand{\transpose}[1]{{#1^{\mathop{T}}}}
\newcommand{\absvalue}[1]{{\left|#1\right|}}
\newcommand{\tsigma}{\underline{\sigma}}
\newcommand{\sigmaeq}{\sigma_{\mathrm{eq}}}

\newcommand{\epsilonth}{\epsilon^{\mathrm{th}}}

\newcommand{\tepsilonto}{\underline{\epsilon}^{\mathrm{to}}}
\newcommand{\tepsilonel}{\underline{\epsilon}^{\mathrm{el}}}
\newcommand{\tepsilonp}{\underline{\epsilon}^{\mathrm{p}}}
\newcommand{\tepsilonvp}{\underline{\epsilon}^{\mathrm{vp}}}
\newcommand{\tepsilonth}{\underline{\epsilon}^{\mathrm{th}}}

\newcommand{\tepsilonvis}{\underline{\epsilon}^{\mathrm{vis}}}
\newcommand{\tdepsilonvis}{\underline{\dot{\epsilon}}^{\mathrm{vis}}}
\newcommand{\tdepsilonp}{\underline{\dot{\epsilon}}^{\mathrm{p}}}
\newcommand{\tdepsilonvp}{\underline{\dot{\epsilon}}^{\mathrm{vp}}}

\newcommand{\talpha}{\underline{\alpha}}
\newcommand{\tdalpha}{\underline{\dot{\alpha}}}
\newcommand{\txi}{\underline{\xi}}
\newcommand{\tdxi}{\underline{\dot{\xi}}}

\newcommand{\tDq}{{\underline{\mathbf{D}}}}
\newcommand{\trace}[1]{{\mathrm{tr}\paren{#1}}}
\newcommand{\deriv}[2]{{{\displaystyle \frac{\displaystyle \partial #1}{\displaystyle \partial #2}}}}
\newcommand{\dtot}{{{\mathrm{d}}}}
\newcommand{\paren}[1]{{\left(#1\right)}}
\newcommand{\nom}[1]{\textsc{#1}}
\newcommand{\bts}[1]{{\left.#1\right|_{t}}}
\newcommand{\mts}[1]{{\left.#1\right|_{t+\theta\,\Delta\,t}}}
\newcommand{\ets}[1]{{\left.#1\right|_{t+\Delta\,t}}}
\newcommand{\norm}[1]{\lVert #1\rVert}

This page describes the `StandardElastoViscoPlasticity` brick. This
brick is used to describe a specific class of strain based behaviours
based on an additive split of the total strain \(\tepsilonto\) into an
elastic part \(\tepsilonel\) and one or several inelastic strains
describing plastic (time-independent) flows and/or viscoplastic
(time-dependent) flows:
\[
\tepsilonto=\tepsilonel
+\sum_{i_{\mathrm{p}}=0}^{n_{\mathrm{p}}}\tepsilonp_{i_{\mathrm{p}}}
+\sum_{i_{\mathrm{vp}}=0}^{n_{\mathrm{vp}}}\tepsilonvp_{i_{\mathrm{vp}}}
\]

This equation defines the equation associated with the elastic strain
\(\tepsilonel\).

The brick decomposes the behaviour into two components:

- the stress potential which defines the relation between the elastic
  strain \(\tepsilonel\) and possibly some damage variables and the
  stress measure \(\tsigma\). As the definition of the elastic
  properties can be part of the definition of the stress potential, the
  thermal expansion coefficients can also be defined in the block
  corresponding to the stress potential.
- a list of inelastic flows.


> **Porous viscoplasticity**
>
> This page only introduces stress criteria which are not coupled with
> the evolution of the porosity. Stress criteria coupled with the
> evolution of porosity is described on a [dedicated
> page](StandardElastoViscoPlasticityBrick-PorousPlasticity.html).

## A detailed Example

~~~~{.cpp}
@Brick "StandardElastoViscoPlasticity" {
  // Here the stress potential is given by the Hooke law. We define:
  // - the elastic properties (Young modulus and Poisson ratio).
  //   Here the Young modulus is a function of the temperature.
  //   The Poisson ratio is constant.
  // - the thermal expansion coefficient
  // - the reference temperature for the thermal expansion
  stress_potential : "Hooke" {
    young_modulus : "2.e5 - (1.e5*((T - 100.)/960.)**2)",
    poisson_ratio : 0.3,
    thermal_expansion : "1.e-5 + (1.e-5  * ((T - 100.)/960.) ** 4)",
    thermal_expansion_reference_temperature : 0
  },
  // Here we define only one viscplastic flow defined by the Norton law,
  // which is based:
  // - the von Mises stress criterion
  // - one isotropic hardening rule based on Voce formalism
  // - one kinematic hardening rule following the Armstrong-Frederick law
  inelastic_flow : "Norton" {
    criterion : "Mises",
    isotropic_hardening : "Voce" {R0 : 200, Rinf : 100, b : 20},
    kinematic_hardening : "Armstrong-Frederick" {
      C : "1.e6 - 98500 * (T - 100) / 96",
      D : "5000 - 5* (T - 100)"
    },
    K : "(4200. * (T + 20.) - 3. * (T + 20.0)**2)/4900.",
    n : "7. - (T - 100.) / 160.",
    Ksf : 3
  }
};
~~~~

# List of available stress potentials

![Relations between stress potentials. The stress potentials usable by the end users are marked in red.](img/StressPotentials.svg
 "Relations between stress potentials")

## The Hooke stress potential

This stress potential implements the Hooke law, i.e. a linear relation
between the elastic strain and the stress, as follows:

\[
 \tsigma=\tenseurq{D}\,\colon\,\tepsilonel
\]
where \(\tenseurq{D}\) is the elastic stiffness tensor.

This stress potential applies to isotropic and orthotropic materials.
This stress potential provides:

- Automatic computation of the stress tensor at various stages of the
  behaviour integration.
- Automatic computation of the consistent tangent operator.
- Automatic support for plane stress and generalized plane stress
  modelling hypotheses (The axial strain is defined as an additional
  state variable and the associated equation in the implicit system is
  added to enforce the plane stress condition).
- Automatic addition of the standard terms associated with the elastic
  strain state variable.

The Hooke stress potential is fully described
[here](HookeStressPotential.html).

## The `IsotropicDamage` stress potential

This stress potential adds to the Hooke stress potential the description
of an isotropic damage. The relation
\[
 \tsigma=\left(1-d\right)\,\tenseurq{D}\,\colon\,\tepsilonel
\]
where \(\tenseurq{D}\) is the elastic stiffness tensor and \(d\) is the
isotropic damage variable.

This stress potential inherits all the features and options provided by
the Hooke stress potential. The Hooke stress potential is fully
described [here](HookeStressPotential.html).

## The `DDIF2` stress potential

The `DDIF2` behaviour is used to describe the brittle nature of nuclear
fuel ceramics and is usually coupled with a description of the
viscoplasticity of those ceramics (See for example
[@monerie_overall_2006,@salvo_experimental_2015;@salvo_experimental_2015-1]).

This stress potential adds to the Hooke stress potential the description
of cracking through an additional strain. As such, it inherits all the
features provided by the Hooke stress potential.

The Hooke stress potential is fully described
[here](HookeStressPotential.html).

The DDIF2 stress potential is fully described
[here](DDIF2StressPotential.html).

# Inelastic flows

## Generalities

### General form of an inelastic flow {#sec:StandardElastoViscoPlasticity:inelastic_flow_general_form}

All the inelastic flows described on this page have the same form. The
plastic strain rate \(\tdepsilonp\)
of a plastic flow, or the viscoplastic strain rate \(\tdepsilonvp\) of a
viscoplastic flow, is given by:

\[
\tdepsilonp=\dot{p}\,\tenseur{n}
\quad\text{or}\quad
\tdepsilonvp=\dot{p}\,\tenseur{n}
\quad\text{with}\quad
\tenseur{n}=\deriv{g}{\tsigma}
\]

where:

- \(p\) is the equivalent plastic strain (or the equivalent viscoplastic
  strain). Its rate \(\dot{p}\) gives the intensity of the flow.
- \(\tenseur{n}\) is the flow direction.
- \(g\) is the plastic potential (or the viscoplastic potential).

The elastic domain is described by the yield function \(f\):

\[
f\paren{\tsigma,p}= \phi\paren{\tsigma-\sum_{i}\tenseur{X}_{i}}-\sum_{i}R_{i}\paren{p}
\]

where:

- \(\phi\) is the stress criterion, given by the `criterion` option.
- \(\tenseur{X}_{i}\) are the back stresses, given by the kinematic
  hardening rules (`kinematic_hardening` option, optional).
- \(R_{i}\) are the contributions to the radius of the yield surface,
  given by the isotropic hardening rules (`isotropic_hardening` option,
  optional for the viscoplastic flows).
  The sum \(\sum_{i}R_{i}\paren{p}\) indicates that this radius may be
  defined by combining various predefined forms of isotropic hardening
  rules (Voce, Linear, etc.) defined hereafter.

The potential \(g\) is built on a second stress criterion \(\phi_{g}\),
given by the `flow_criterion` option:

\[
g\paren{\tsigma}= \phi_{g}\paren{\tsigma-\sum_{i}\tenseur{X}_{i}}
\]

If the `flow_criterion` option is not used, \(\phi_{g}\) is equal to
\(\phi\) and the flow is associated.

The inelastic flows only differ by the way the rate \(\dot{p}\) is
determined:

- for the `Plastic` flow, \(\dot{p}\) is the plastic multiplier,
  determined by the consistency conditions.
- for the viscoplastic flows, \(\dot{p}\) is an explicit function of the
  yield function \(f\), and possibly of \(p\).

In the following, \(\left<x\right>\) denotes the positive part of
\(x\).

### About the equivalent strain

Most inelastic flows introduce an equivalent strain as a measure of the
material's hardening. This equivalent strain is the variable \(p\)
introduced in Section
@sec:StandardElastoViscoPlasticity:inelastic_flow_general_form.

This state variable is named `p`+`id` where `id` is an identifier
associated with the inelastic flow. `id` is empty if only one inelastic
flow is defined and contains a number otherwise. More precisely, when
several inelastic flows are defined, `0` is the `id` of the first
inelastic flow, `1` is the `id` of the second inelastic flow, etc.

The default external name of the equivalent strain depends on the
inelastic flow selected:

- `EquivalentPlasticStrain`+`id` is used by plastic flows,
- `EquivalentViscoplasticStrain`+`id` is used by viscoplastic flows.

See Section
@sec:StandardElastoViscoPlasticity:equivalent_strain_external_name for
how to change the external name of the equivalent strain.

## List of available inelastic flows

### The `Plastic` inelastic flow

The plastic flow is defined by:

- a yield function \(f\)
- a plastic potential \(g\)

with the notations of Section
@sec:StandardElastoViscoPlasticity:inelastic_flow_general_form.

The plastic strain rate satisfies:
\[
\tdepsilonp=\dot{p}\,\tenseur{n}
\quad\text{with}\quad
\tenseur{n}=\deriv{g}{\tsigma}
\]

The rate \(\dot{p}\) of the equivalent plastic strain is the plastic
multiplier. It satisfies the Kuhn-Tucker relations:
\[
\left\{
\begin{aligned}
\dot{p}\,f\paren{\tsigma,p}&=0\\
\dot{p}&\geq 0\\
f\paren{\tsigma,p}&\leq 0
\end{aligned}
\right.
\]

The yield function \(f\) is defined by a stress criterion \(\phi\), a
set of kinematic hardening rules (optional), and at least one isotropic
hardening rule, as follows:

\[
f\paren{\tsigma,p}= \phi\paren{\tsigma-\sum_{i}\tenseur{X}_{i}}-\sum_{i}R_{i}\paren{p}
\]

The flow is associated if the `flow_criterion` option is not used.

#### Maximum equivalent stress in the `Plastic` flow

During the Newton iterations, the current estimate of the equivalent
stress \(\sigmaeq\) may be significantly higher than the elastic limit
\(R\). This may lead to a divergence of the Newton algorithm.

One may reject the Newton steps leading to such high values of the
elastic limit by specifying a relative threshold denoted \(\alpha\),
i.e. if \(\sigmaeq\) is greater than \(\alpha\,\cdot\,R\). A typical
value for \(\alpha\) is \(1.5\). This relative threshold is specified by
the `maximum_equivalent_stress_factor` option.

In some cases, rejecting steps may also lead to a divergence of the
Newton algorithm, so one may specify a relative threshold \(\beta\) on
the iteration number which deactivates this check, i.e. the check is
performed only if the current iteration number is below
\(\beta\,\cdot\,i_{\max{}}\) where \(i_{\max{}}\) is the maximum number
of iterations allowed for the Newton algorithm. A typical value for
\(\beta\) is \(0.4\). This relative threshold is specified by the
`equivalent_stress_check_maximum_iteration_factor` option.

##### Example

~~~~{.cxx}
@Brick StandardElastoViscoPlasticity{
  stress_potential : "Hooke" {young_modulus : 200e9, poisson_ratio : 0.3},
  inelastic_flow : "Plastic" {
    criterion : "Mises",
    isotropic_hardening : "Linear" {R0 : 150e6},
    maximum_equivalent_stress_factor : 1.5,
    equivalent_stress_check_maximum_iteration_factor: 0.4
  }
};
~~~~

### The `Norton` inelastic flow

The viscoplastic strain rate satisfies:
\[
\tdepsilonvp=\dot{p}\,\tenseur{n}
\quad\text{with}\quad
\tenseur{n}=\deriv{g}{\tsigma}
\]

The rate \(\dot{p}\) of the equivalent viscoplastic strain is given by
the Norton law:
\[
\dot{p}=A\,\left<\dfrac{f\paren{\tsigma,p}}{K}\right>^{n}
\quad\text{with}\quad
f\paren{\tsigma,p}=\phi\paren{\tsigma-\sum_{i}\tenseur{X}_{i}}-\sum_{i}R_{i}\paren{p}
\]

in which appear:

- a stress criterion \(\phi\)
- a viscoplastic potential \(g\)
- one or more kinematic hardening rules (optional), denoted \(\tenseur{X}_{i}\)
- one or more isotropic hardening rules (optional), denoted \(R_{i}\)
- the coefficients \(A\), \(K\) and \(n\), given by the options `A`, `K`
  and `n`. `A` is optional and equal to \(1\) by default.

#### Newton steps rejection

One may specify a relative threshold denoted \(K_{sf}\), given by the
`Ksf` option: if the estimate of \(f\) is greater than \(K_{sf}\,K\),
the Newton step is rejected.

### The `HyperbolicSine` inelastic flow

The viscoplastic strain rate satisfies:
\[
\tdepsilonvp=\dot{p}\,\tenseur{n}
\quad\text{with}\quad
\tenseur{n}=\deriv{g}{\tsigma}
\]

The rate \(\dot{p}\) of the equivalent viscoplastic strain is given by:
\[
\dot{p}=A\,\sinh\paren{\dfrac{\left<f\paren{\tsigma,p}\right>}{K}}^{n}
\quad\text{with}\quad
f\paren{\tsigma,p}=\phi\paren{\tsigma-\sum_{i}\tenseur{X}_{i}}-\sum_{i}R_{i}\paren{p}
\]

in which appear:

- a stress criterion \(\phi\)
- a viscoplastic potential \(g\)
- one or more kinematic hardening rules (optional), denoted \(\tenseur{X}_{i}\)
- one or more isotropic hardening rules (optional), denoted \(R_{i}\)
- the coefficients \(A\), \(K\) and \(n\), given by the options `A`, `K`
  and `n`. `A` and `n` are optional and equal to \(1\) by default.

#### Newton steps rejection

The exponential nature of the hyperbolic sinus function may lead to
divergence of the Newton method. To avoid this, one may specify a
relative threshold denoted \(K_{sf}\), given by the `Ksf` option: if the
estimate of \(f\) is greater than \(K_{sf}\,K\), the Newton step is
rejected.

### The `HarmonicSumOfNortonHoffViscoplasticFlows` inelastic flow 

The viscoplastic strain rate satisfies:
\[
\tdepsilonvp=\dot{p}\,\tenseur{n}
\quad\text{with}\quad
\tenseur{n}=\deriv{g}{\tsigma}
\]

The rate \(\dot{p}\) of the equivalent viscoplastic strain is defined
as:

\[
\dfrac{1}{\dot{p}}=\sum_{i=1}^{N}\dfrac{1}{\dot{p}_{i}}
\]

where \(\dot{p}_{i}\) has an expression similar to the Norton
viscoplastic flow:

\[
\dot{p}_{i}=A_{i}\,\left<\dfrac{f\paren{\tsigma,p}}{K_{i}}\right>^{n_{i}}
\quad\text{with}\quad
f\paren{\tsigma,p}=\phi\paren{\tsigma-\sum_{j}\tenseur{X}_{j}}-\sum_{j}R_{j}\paren{p}
\]

in which appear:

- a stress criterion \(\phi\)
- a viscoplastic potential \(g\)
- one or more kinematic hardening rules (optional), denoted \(\tenseur{X}_{j}\)
- one or more isotropic hardening rules (optional), denoted \(R_{j}\)
- the coefficients \(A_{i}\), \(K_{i}\) and \(n_{i}\), given by the
  options `A`, `K` and `n`, which are arrays of the same size \(N\).
  `A` is optional and its values are equal to \(1\) by default.

#### Example

~~~~{.cxx}
@Brick StandardElastoViscoPlasticity{
  stress_potential : "Hooke" {young_modulus : 150e9, poisson_ratio : 0.3},
  inelastic_flow : "HarmonicSumOfNortonHoffViscoplasticFlows" {
    criterion : "Mises",
    A : {8e-67, 8e-67},
    K : {1,1},
    n : {8.2,8.2}
  }
};
~~~~

### The `UserDefinedViscoplasticity` inelastic flow

The viscoplastic strain rate satisfies:
\[
\tdepsilonvp=\dot{p}\,\tenseur{n}
\quad\text{with}\quad
\tenseur{n}=\deriv{g}{\tsigma}
\]

The `UserDefinedViscoplasticity` inelastic flow allows the user to
specify the rate \(\dot{p}\) of the equivalent viscoplastic strain,
named `vp`, as a function of `f` and `p` where:

- `f` is the positive part \(\left<f\paren{\tsigma,p}\right>\) of the
  yield function
  \(f\paren{\tsigma,p}=\phi\paren{\tsigma-\sum_{i}\tenseur{X}_{i}}-\sum_{i}R_{i}\paren{p}\)
  where \(\phi\) is the stress criterion.
- `p` is the equivalent viscoplastic strain \(p\).

This function shall be given by a string option named `vp`. This
function must depend on `f`. Dependence on `p` is optional.

The function may also depend on other variables. Let `A` be such a
variable. The `UserDefinedViscoplasticity` flow will look if an option
named `A` has been given to the flow:


- If this option exists, it will be interpreted as a material
  coefficient as usual and this option can be a number, a formula or the
  name of an external `MFront` file.
- If this option does not exist, a suitable variable will be search in
  the variables defined in the behaviour (static variables, parameters,
  material properties, etc...).

If required, the derivatives of `vp` with respect to `f` and `p` can be
provided through the options `dvp_df` and `dvp_dp`. The derivatives
`dvp_df` and `dvp_dp` can depend on two additional variables, `vp` and
`seps`, which denotes the equivalent viscoplastic strain rate and a
stress threshold.

If those derivatives are not provided, automatic differentiation will be
used. The user shall be warned that the automatic differentiation
provided by the `tfel::math::Evaluator` class may result in inefficient
code. The functions `tgamma` and `lgamma` can't be differentiated: the
derivatives must be provided if `vp` uses them. The functions `abs`,
`max`, `min` and `H` are differentiated piecewise, the derivative of `H`
being null.

#### Example of usage {.unnumbered}

~~~~{.cxx}
@Parameter temperature Ta = 600;
@Parameter strain p0 = 1e-8;

@Brick StandardElastoViscoPlasticity{
  stress_potential : "Hooke" {young_modulus : 150e9, poisson_ratio : 0.3},
  inelastic_flow : "UserDefinedViscoplasticity" {
    criterion : "Mises",
    E : 8.2,
    A : "8e-67 * exp(- T / Ta)",
    m : 0.32,
    vp : "A * (f ** E) / ((p + p0) ** m)",
    dvp_df : "E * vp / (max(f, seps))"
    // dvp_dp is evaluated by automatic differentiation (which is not recommended)
  }
};
~~~~

## Common inelastic flows' options

### External name of the equivalent strain  {#sec:StandardElastoViscoPlasticity:equivalent_strain_external_name}

All inelastic flows allow changing the external name of the equivalent
strain with the `equivalent_strain_external_name` option.

#### Example of usage

~~~~{.cxx}
@Brick StandardElastoViscoPlasticity{
  stress_potential : Hooke{young_modulus : 150e9, poisson_ratio : 0.3},
  inelastic_flow : "Plastic" {
    criterion : "Mises",
    isotropic_hardening : "Linear" {R0 : 33e6, H : 438e6},
    equivalent_strain_external_name : "CumulatedEquivalentPlasticStrain"
  }
};
~~~~

### Newton steps rejections based on the change of the flow direction between two successive estimates {#sec:cosine_checks}

Some stress criteria (Hosford 1972, Barlat 2004, Mohr-Coulomb) show
sharp edges that may cause the failure of the standard Newton algorithm,
due to oscillations in the prediction of the flow direction.

Rejecting Newton steps leading to a too large variation of the flow
direction between the new estimate of the flow direction and the
previous estimate is a cheap and efficient method to overcome this
issue. This method can be viewed as a bisectional linesearch based on
the Newton prediction: the Newton step's magnitude is divided by two if
it results in a too large change in the flow direction.

More precisely, the change of the flow direction is estimated by the
computation of the cosine of the angle between the two previous
estimates:

\[
\cos\paren{\alpha_{\tenseur{n}}}=\dfrac{\tenseur{n}\,\colon\,\tenseur{n}_{p}}{\norm{\tenseur{n}}\,\norm{\tenseur{n}}}
\]

with \(\norm{\tenseur{n}}=\sqrt{\tenseur{n}\,\colon\,\tenseur{n}}\).

The Newton step is rejected if the value of
\(\cos\paren{\alpha_{\tenseur{n}}}\) is lower than a user defined
threshold. This threshold must be in the range \(\left[-1:1\right]\),
but due to the slow variation of the cosine near \(0\), a typical value
of this threshold is \(0.99\) which is equivalent to impose that the
angle between two successive estimates is below \(8\mbox{}^{\circ}\).

### Initial guess of the implicit system {#sec:StandardElastoViscoPlasticity:predictor}

The initial guess of the increments of the integration variables is
computed as follows:

- if no inelastic flow is active, the increment of the elastic strain is
  equal to the increment of the total strain. This is generally the solution.
- if a flow is active and if the stress and flow criteria of all the flows
  are `Mises`, this elastic prediction is corrected. For each active flow, a
  correction moves the stress along the flow direction to satisfy the
  linearised evolution of the equivalent strain. The equivalent strain and
  the back-strains are updated accordingly. The other variables are left
  unchanged. The corrections are repeated until the last one is lower than 1%
  of the increment of the equivalent strain. If this is not the case after
  eight corrections, or if no correction is admissible because the softening
  is steeper than the elastic unloading, the increments are initialised to
  zero. The flows which do not contribute to this estimate are initially
  considered inactive.
- if a flow is active and if one of the criteria is not `Mises`, the
  increments are initialised to zero: the correction is less efficient, as
  the flow direction varies from one correction to the next. This is also the
  case with the `DRS` kinematic hardening rule.

With the `Mises` criterion, this guess is given up if it proves to be bad:
the resolution starts again from null increments if the first correction of
the Newton algorithm can't be computed or is larger than half of the guess
(for the unknowns estimated by the brick), if the resolution fails later, or if
it requires more than fifteen iterations.
See [this page](implicit-dsl.html#sec:implicit_dsl:final_state) for details.
In this case, this guess is thus only used with the `NewtonRaphson` and
`NewtonRaphson_NumericalJacobian` algorithms, without `@ProcessNewCorrection`
code block.

This guess is not used, and the increments are initialised to zero:

- in plane stress and in axisymmetrical generalised plane stress,
- with the `DDIF2` stress potential,
- if the evolution of the porosity is taken into account,
- if the `@Integrator` code block of the user modifies the implicit equation
  associated with the elastic strain (`feel`), for example to add an inelastic
  strain which is not known by the brick,
- with the `5.2.0` compatibility mode.

A flow with an isotropic hardening rule is initially considered active if
the elastic prediction of the stress is outside the yield surface or on
this surface, up to rounding errors. This tolerance is not used with the
`5.2.0` compatibility mode, nor if the strain does not evolve. A
viscoplastic flow without isotropic hardening rule is always active.

The `@Predictor` keyword replaces this guess by the one of the user. In
particular, an empty block restores a null initial guess:

~~~~{.cpp}
@Predictor {}
~~~~

## List of available stress criteria

The following section describes stress criteria available by default.
However, the `StandardElastoViscoPlasticity` brick can also be extended
by the user:

- [this
  page](ExtendingStandardElastoViscoPlasticityBrick-StressCriterion.html)
  describes how to add a new stress criterion which is not coupled with
  the evolution of the porosity.
- [this
  page](ExtendingStandardElastoViscoPlasticityBrick-PorousStressCriterion.html)
  describes how to add a new stress criterion coupled with the evolution
  of the porosity.


### von Mises stress criterion

#### Definition

The von Mises stress is defined by:
\[
\sigmaeq=\sqrt{\dfrac{3}{2}\,\tenseur{s}\,\colon\,\tenseur{s}}=\sqrt{3\,J_{2}}
\]
where:
- \(\tenseur{s}\) is the deviatoric stress defined as follows:
\[
\tenseur{s}=\tsigma-\dfrac{1}{3}\,\trace{\tsigma}\,\tenseur{I}
\]
- \(J_{2}\) is the second invariant of \(\tenseur{s}\).

In terms of the eigenvalues of the stress, denoted by \(\sigma_{1}\),
\(\sigma_{2}\) and \(\sigma_{3}\), the von Mises stress can also be
defined by:
\[
\sigmaeq=\sqrt{\dfrac{1}{2}\paren{\absvalue{\sigma_{1}-\sigma_{2}}^{2}+\absvalue{\sigma_{1}-\sigma_{3}}^{2}+\absvalue{\sigma_{2}-\sigma_{3}}^{2}}}
\]

#### Options

This stress criterion does not have any option.

~~~~{.cpp}
    criterion : "Mises"
~~~~

### Drucker 1949 stress criterion

The Drucker 1949 stress is defined by:
\[
\sigmaeq=\sqrt{3}\sqrt[6]{J_{2}^3-c\,J_{3}^{2}}
\]
where:

- \(J_{2}=\dfrac{1}{2}\,\tenseur{s}\,\colon\,\tenseur{s}\) is the second
  invariant of \(\tenseur{s}\).
- \(J_{3}=\mathrm{det}\paren{\tenseur{s}}\) is the third invariant of
  \(\tenseur{s}\).
- \(\tenseur{s}\) is the deviatoric stress defined as follows:
\[
\tenseur{s}=\tsigma-\dfrac{1}{3}\,\trace{\tsigma}\,\tenseur{I}
\]

### Example

~~~~{.cpp}
    criterion : "Drucker 1949" {c : 1.285}
~~~~

#### Options

The user must provide the \(c\) coefficient.

### Hosford 1972 stress criterion

The Hosford equivalent stress is defined by (see @hosford_generalized_1972):
\[
\sigmaeq^{H}=\sqrt[a]{\dfrac{1}{2}\paren{\absvalue{\sigma_{1}-\sigma_{2}}^{a}+\absvalue{\sigma_{1}-\sigma_{3}}^{a}+\absvalue{\sigma_{2}-\sigma_{3}}^{a}}}
\]
where \(\sigma_{1}\), \(\sigma_{2}\) and \(\sigma_{3}\) are the eigenvalues of the
stress.

Therefore, when \(a\) goes to infinity, the Hosford stress reduces to
the Tresca stress. When \(n = 2\) the Hosford stress reduces to the
von Mises stress.

![Comparison of the Hosford stress \(a=100,a=8\) and the von Mises stress in plane stress](img/HosfordStress.svg
 "Comparison of the Hosford stress \(a=100,a=8\) and the von Mises
 stress in plane stress"){width=70%}

### Options

The Hosford exponent `a` is mandatory.

Specifying the eigen solver using the `eigen_solver` option is optional.
This option can have the value `default` or the value `Jacobi`.

### Example

~~~~{.cpp}
    criterion : "Hosford" {a : 6}
~~~~

### Notes

The Hosford yield surface may have sharp edges which may lead to
divergence of the Newton algorithm du to oscillations of the flow
direction. Specifying a threshold for the angle between. See Section
@sec:cosine_checks for details.

#### Options

The user must provide the Hosford exponent \(a\).

### Isotropic Cazacu 2004 stress criterion

In order to describe yield differential effects, the isotropic Cazacu
2004 equivalent stress criterion is defined by (see
@cazacu_criterion_2004):

\[
\sigmaeq=\sqrt[3]{J_{2}^{3/2} - c \, J_{3}}
\]

where:

- \(J_{2}=\dfrac{1}{2}\,\tenseur{s}\,\colon\,\tenseur{s}\) is the second
  invariant of \(\tenseur{s}\).
- \(J_{3}=\mathrm{det}\paren{\tenseur{s}}\) is the third invariant of
  \(\tenseur{s}\).
- \(\tenseur{s}\) is the deviatoric stress defined as follows:
\[
\tenseur{s}=\tsigma-\dfrac{1}{3}\,\trace{\tsigma}\,\tenseur{I}
\]

### Example

~~~~{.cpp}
    criterion : "Isotropic Cazacu 2004" {c : -1.056}
~~~~

### Hill stress criterion

This `Hill` criterion, also called `Hill1948` criterion, is based on the
equivalent stress \(\sigmaeq^{H}\) defined as follows:
\[
\begin{aligned}
\sigmaeq^{H}&=\sqrt{\tsigma\,\colon\,\tenseurq{H}\,\colon\,\tsigma}\\
	        &=\sqrt{F\,\paren{\sigma_{11}-\sigma_{22}}^2+
                    G\,\paren{\sigma_{22}-\sigma_{33}}^2+
			        H\,\paren{\sigma_{33}-\sigma_{11}}^2+
					2\,L\sigma_{12}^{2}+
					2\,M\sigma_{13}^{2}+
					2\,N\sigma_{23}^{2}}
\end{aligned}
\]

> **Warning** This convention is given in the book of Lemaître et
> Chaboche and seems to differ from the one described in most other
> books.

#### Options

This stress criterion has \(6\) mandatory options: `F`, `G`, `H`, `L`,
`M`, `N`. Each of these options must be interpreted as material
property.

> **Orthotropic axis convention** If an orthotropic axis convention
> is defined (See the `@OrthotropicBehaviour` keyword' documentation), 
> the coefficients of the Hill tensor can be exchanged for some
> modelling hypotheses. The coefficients `F`, `G`, `H`, `L`, `M`, `N`
> must always correspond to the three dimensional case.

### Example

~~~~{.cpp}
    criterion : "Hill" {F : 0.371, G : 0.629, H : 4.052, L : 1.5, M : 1.5, N : 1.5},
~~~~

### Cazacu 2001 stress criterion

![Plane stress yield surface (\(\sigma_{xy}=0\) and \(\sigma_{xy}=0.45\,\sigma_{0}\)) of 2090-T3 alloy sheet as predicted by the generalization of the Drucker yield criterion using generalized invariants (See @cazacu_generalization_2001, Figure 6).](img/Cazacu2001_2090-T3.svg
 "Plane stress yield surface (\(\sigma_{xy}=0\) and
 \(\sigma_{xy}=0.45\,\sigma_{0}\)) of 2090-T3 alloy sheet as predicted
 by the generalization of the Drucker yield criterion using
 generalized invariants (See @cazacu_generalization_2001, Figure
 3)"){width=80%}

Within the framework of the theory of representation, generalizations
to orthotropic conditions of the invariants of the deviatoric stress
have been proposed by Cazacu and Barlat (see
@cazacu_generalization_2001):

- The generalization of \(J_{2}\) is denoted \(J_{2}^{O}\). It is
  defined by:
  \[
  J_{2}^{O}= a_6\,s_{yz}^2+a_5\,s_{xz}^2+a_4\,s_{xy}^2+\frac{a_2}{6}\,(s_{yy}-s_{zz})^2+\frac{a_3}{6}\,(s_{xx}-s_{zz})^2+\frac{a_1}{6}\,(s_{xx}-s_{yy})^2
  \]
  where the \(\left.a_{i}\right|_{i\in[1:6]}\) are six coefficients
  describing the orthotropy of the material.
- The generalization of \(J_{3}\) is denoted \(J_{3}^{O}\). It is
  defined by:
  \[
  \begin{aligned}
  J_{3}^{O}=
  &\frac{1}{27}\,(b_1+b_2)\,s_{xx}^3+\frac{1}{27}\,(b_3+b_4)\,s_{yy}^3+\frac{1}{27}\,(2\,(b_1+b_4)-b_2-b_3)\,s_{zz}^3\\
  &-\frac{1}{9}\,(b_1\,s_{yy}+b_2s_{zz})\,s_{xx}^2\\
  &-\frac{1}{9}\,(b_3\,s_{zz}+b_4\,s_{xx})\,s_{yy}^2\\
  &-\frac{1}{9}\,((b_1-b_2+b_4)\,s_{xx}+(b_1-b_3+b_4)\,s_{yy})\,s_{zz}^2\\
  &+\frac{2}{9}\,(b_1+b_4)\,s_{xx}\,s_{yy}\,s_{zz}\\
  &-\frac{s_{xz}^2}{3}\,(2\,b_9\,s_{yy}-b_8\,s_{zz}-(2\,b_9-b_8)\,s_{xx})\\
  &-\frac{s_{xy}^2}{3}\,(2\,b_{10}\,s_{zz}-b_5\,s_{yy}-(2\,b_{10}-b_5)\,s_{xx})\\
  &-\frac{s_{yz}^2}{3}\,((b_6+b_7)\,s_{xx}-b_6\,s_{yy}-b_7\,s_{zz})\\
  &+2\,b_{11}\,s_{xy}\,s_{xz}\,s_{yz}
  \end{aligned}
  \]
  where the \(\left.b_{i}\right|_{i\in[1:11]}\) are eleven coefficients
  describing the orthotropy of the material.

Those invariants may be used to generalize isotropic yield criteria
based on \(J_{2}\) and \(J_{3}\) invariants to orthotropy. The Cazacu
2001 equivalent stress criterion is defined as the orthotropic
counterpart of the Drucker 1949 yield criterion, as follows (see
@cazacu_generalization_2001):

\[
\sigmaeq=\sqrt{3}\sqrt[6]{\left(J_{2}^{O}\right)^3-c\,\left(J_{3}^{O}\right)^{2}}
\]

#### Options

This criterion requires the following options:

- `a`, as an array of \(6\) material properties.
- `b`, as an array of \(11\) material properties.
- `c`, as a material property.

#### Example

~~~~{.cpp}
    criterion : "Cazacu 2001" {
      a : {0.586, 1.05, 0.823, 0.96, 1, 1},
      b : {1.44, 0.061, -1.302, -0.281, -0.375, 1, 1, 1, 1, 0.445, 1},
      c : 1.285
    },
~~~~

#### Restrictions

Proper support of orthotropic axes conventions has not been implemented
yet for the computation of the \(J_{2}^{O}\) and \(J_{3}^{O}\). Thus,
the following restrictions apply:

- if no orthotropic axis convention is defined, only the
  `Tridimensional` modelling hypothesis is supported.q
- if the `Plate` orthotropic axis convention is used, only the
  `Tridimensional` and `PlaneStress` modelling hypotheses are supported.
- if the `Pipe` orthotropic axis convention is used, only their
  `Tridimensional`, `Axisymmetrical`,
  `AxisymmetricalGeneralisedPlainStrain`, and
  `AxisymmetricalGeneralisedPlainStres` modelling hypotheses are
  supported.


### Orthotropic Cazacu 2004 stress criterion

![Plane stress yield loci for a magnesium sheet (See @cazacu_criterion_2004, Figure 6).](img/Cazacu2004.svg "Plane stress yield loci for a magnesium sheet"){width=80%}

Using the invariants \(J_{2}^{O}\) and \(J_{3}^{O}\) previously defined,
Cazacu and Barlat proposed the following criterion (See @cazacu_criterion_2004):

\[
\sigmaeq=\sqrt[3]{\left(J_{2}^{O}\right)^{3/2} - c\,J_{3}^{O}}
\]

#### Options

This criterion requires the following options:

- `a`, as an array of \(6\) material properties.
- `b`, as an array of \(11\) material properties.
- `c`, as a material property.

#### Example

~~~~{.cpp}
    criterion : "Orthotropic Cazacu 2004" {
      a : {0.586, 1.05, 0.823, 0.96, 1, 1},
      b : {1.44, 0.061, -1.302, -0.281, -0.375, 1, 1, 1, 1, 0.445, 1},
      c : 1.285
    },
~~~~

#### Restrictions

Proper support of orthotropic axes conventions has not been implemented
yet for the computation of the \(J_{2}^{O}\) and \(J_{3}^{O}\). Thus,
the following restrictions apply:

- if no orthotropic axis convention is defined, only the
  `Tridimensional` modelling hypothesis is supported.q
- if the `Plate` orthotropic axis convention is used, only the
  `Tridimensional` and `PlaneStress` modelling hypotheses are supported.
- if the `Pipe` orthotropic axis convention is used, only the
  `Tridimensional`, `Axisymmetrical`,
  `AxisymmetricalGeneralisedPlainStrain`, and
  `AxisymmetricalGeneralisedPlainStres` modelling hypotheses are
  supported.

### Barlat 2004 stress criterion

The Barlat equivalent stress is defined as follows (See @barlat_linear_2005):
\[
\sigmaeq^{B}=
\sqrt[a]{
  \frac{1}{4}\left(
  \sum_{i=0}^{3}
  \sum_{j=0}^{3}
  \absvalue{s'_{i}-s''_{j}}^{a}
  \right)
}
\]

where \(s'_{i}\) and \(s''_{i}\) are the eigenvalues of two
transformed stresses \(\tenseur{s}'\) and \(\tenseur{s}''\) by two
linear transformation \(\tenseurq{L}'\) and \(\tenseurq{L}''\):
\[
\left\{
\begin{aligned}
\tenseur{s}'  &= \tenseurq{L'} \,\colon\,\tsigma \\
\tenseur{s}'' &= \tenseurq{L''}\,\colon\,\tsigma \\
\end{aligned}
\right.
\]

The linear transformations \(\tenseurq{L}'\) and \(\tenseurq{L}''\)
are defined by \(9\) coefficients (each) which describe the material
orthotropy. There are defined through auxiliary linear transformations
\(\tenseurq{C}'\) and \(\tenseurq{C}''\) as follows:
\[
\begin{aligned}
\tenseurq{L}' &=\tenseurq{C}'\,\colon\,\tenseurq{M} \\
\tenseurq{L}''&=\tenseurq{C}''\,\colon\,\tenseurq{M}
\end{aligned}
\]
where \(\tenseurq{M}\) is the transformation of the stress to its deviator:
\[
\tenseurq{M}=\tenseurq{I}-\dfrac{1}{3}\tenseur{I}\,\otimes\,\tenseur{I}
\]

The linear transformations \(\tenseurq{C}'\) and \(\tenseurq{C}''\) of
the deviator stress are defined as follows:
\[
\tenseurq{C}'=
\begin{pmatrix}
0 & -c'_{12} & -c'_{13} & 0 & 0 & 0 \\
-c'_{21} & 0 & -c'_{23} & 0 & 0 & 0 \\
-c'_{31} & -c'_{32} & 0 & 0 & 0 & 0 \\
0 & 0 & 0 & c'_{44} & 0 & 0 \\
0 & 0 & 0 & 0 & c'_{55} & 0 \\
0 & 0 & 0 & 0 & 0 & c'_{66} \\
\end{pmatrix}
\quad
\text{and}
\quad
\tenseurq{C}''=
\begin{pmatrix}
0 & -c''_{12} & -c''_{13} & 0 & 0 & 0 \\
-c''_{21} & 0 & -c''_{23} & 0 & 0 & 0 \\
-c''_{31} & -c''_{32} & 0 & 0 & 0 & 0 \\
0 & 0 & 0 & c''_{44} & 0 & 0 \\
0 & 0 & 0 & 0 & c''_{55} & 0 \\
0 & 0 & 0 & 0 & 0 & c''_{66} \\
\end{pmatrix}
\]

When all the coefficients \(c'_{ji}\) and \(c''_{ji}\) are equal to
\(1\), the Barlat equivalent stress reduces to the Hosford equivalent
stress.

#### Options

This stress criterion has \(3\) mandatory options:

- the coefficients of the first linear transformation \(\tenseurq{L}'\),
  as `l1`;
- the coefficients of the second linear transformation
  \(\tenseurq{L}''\), as `l2`;
- the Barlat exponent \(a\)

> **Orthotropic axis convention** If an orthotropic axis convention
> is defined (See the `@OrthotropicBehaviour` keyword' documentation), 
> the coefficients of the linear transformationscan be exchanged for some
> modelling hypotheses. The coefficients given by the user must always
> correspond to the three dimensional case.

Specifying the eigen solver using the `eigen_solver` option is optional.
This option can have the value `default` or the value `Jacobi`.

### Example

~~~~{.cpp}
    criterion : "Barlat" {
      a : 8,
      l1 : {-0.069888, 0.079143, 0.936408, 0.524741, 1.00306, 1.36318, 0.954322,
            1.06906, 1.02377},
      l2 : {0.981171, 0.575316, 0.476741, 1.14501, 0.866827, -0.079294, 1.40462,
            1.1471, 1.05166}
    }
~~~~

### Notes

The Barlat 2004 yield surface may have sharp edges which may lead to
divergence of the Newton algorithm du to oscillations of the flow
direction. Specifying a threshold for the angle between. See Section
@sec:cosine_checks for details.

### Saving the stress criterion

All inelastic flows allows the save the value of the stress
criterion at `t+\theta\,\Delta\,t` in a dedicated auxiliary state
variable by setting the `save_stress_criterion` option to `true`.

The external name of this auxiliary state variable defaults to
`EquivalentStress` + id, where id is the identifier of the inelastic
flow. This name can be changed using the
`stress_criterion_external_name` option.

#### Example of usage

~~~~{.cxx}
@Brick StandardElastoViscoPlasticity{
  stress_potential : Hooke{young_modulus : 150e9, poisson_ratio : 0.3},
  inelastic_flow : "Plastic" {
    criterion : "Mises",
    isotropic_hardening : "Linear" {R0 : 33e6, H : 438e6},
    stress_criterion_external_name : "StressCriterion",
    save_stress_criterion : true
  }
};
~~~~

## List of available isotropic hardening rules

> **Note**
>
> The following hardening rules can be combined to define
> more complex hardening rules. For example, the following
> code adds to Voce hardening:
>
> ~~~~{.cpp}
>    isotropic_hardening : "Voce" {R0 : 600e6, Rinf : 900e6, b : 1},
>    isotropic_hardening : "Voce" {R0 : 0, Rinf : 300e6, b : 10},
> ~~~~
>
> The previous code is equalivent to the following hardening rule:
> 
> \[
> R\paren{p}=R_{0}^{0}+\paren{R_{\infty}^{0}-R_{0}^{0}}\,\paren{1-\exp\paren{-b^{0}\,p}}+R_{\infty}^{1}\,\paren{1-\exp\paren{-b^{1}\,p}}
> \]
>
> with:
> 
> - \(R_{0}^{0}=600\,.\,10^{6}\,Pa\) 
> - \(R_{\infty}^{0}=900\,.\,10^{6}\,Pa\) 
> - \(R_{\infty}^{1}=300\,.\,10^{6}\,Pa\) 
> - \(b^{0}=1\) 
> - \(b^{1}=10\) 

### The `Linear` isotropic hardening rule

The `Linear` isotropic hardening rule is defined by:
\[
R\paren{p}=R_{0}+H\,p
\]

#### Options

The `Linear` isotropic hardening rule expects one of the two following
material properties:

- `R0`: the yield strength
- `H`: the hardening slope

> **Note**
>
> If one of the previous material property is not defined, the generated
> code is optimised and there will be no parameter asscoiated with it.
> To avoid this, you must define the material property and assign
> it to a zero value.

#### Example

The following code can be added in a block defining an inelastic flow:

~~~~{.cpp}
    isotropic_hardening : "Linear" {R0 : 120e6, H : 438e6},
~~~~

### The `Swift` isotropic hardening rule

The `Swift` isotropic hardening rule is defined by:
\[
R\paren{p}=R_{0}\,\paren{\dfrac{p+p_{0}}{p_{0}}}^{n}
\]

#### Options

The `Swift` isotropic hardening rule expects three material properties:

- `R0`: the yield strength
- `p0`
- `n`

#### Example

The following code can be added in a block defining an inelastic flow:

~~~~{.cpp}
    isotropic_hardening : "Swift" {R0 : 120e6, p0 : 1e-8, n : 5.e-2}
~~~~

### The `Power` isotropic hardening rule (since TFEL 3.4)

The `Power` isotropic hardening rule is defined by:
\[
R\paren{p}=R_{0}\,\paren{p+p_{0}}^{n}
\]

#### Options

The `Power` isotropic hardening rule expects at least the following
material properties:

- `R0`: the coefficient of the power law
- `n`: the exponent of the power law

The `p0` material property is *optional* and generally is considered a
numerical parameter to avoir an initial infinite derivative of the power
law when the exponent is lower than \(1\).

#### Example

The following code can be added in a block defining an inelastic flow:

~~~~{.cpp}
    isotropic_hardening : "Linear" {R0 : 50e6},
    isotropic_hardening : "Power" {R0 : 120e6, p0 : 1e-8, n : 5.e-2}
~~~~

### The `Voce` isotropic hardening rule

The `Voce` isotropic hardening rule is defined by:
\[
R\paren{p}=R_{\infty}+\paren{R_{0}-R_{\infty}}\,exp\paren{-b\,p}
\]

#### Options

The `Voce` isotropic hardening rule expects three material properties:

- `R0`: the yield strength
- `Rinf`: the utimate strength
- `b`

#### Example

The following code can be added in a block defining an inelastic flow:

~~~~{.cpp}
    isotropic_hardening : "Voce" {R0 : 200, Rinf : 100, b : 20}
~~~~

### User defined isotropic hardening rule

The `UserDefined` isotropic hardening rule allows the user to specify
the radius of the yield surface as a function of the equivalent plastic
strain `p`.

This function shall be given by a string option named `R` and must
depend on `p`. The function may also depend on other variables. Let `A`
be such a variable. The `UserDefined` isotropic hardening rule will look
if an option named `A` has been given:

- If this option exists, it will be interpreted as a material
  coefficient as usual and this option can be a number, a formula or the
  name of an external `MFront` file.
- If this option does not exist, a suitable variable will be search in
  the variables defined in the behaviour (static variables, parameters,
  material properties, etc...).

If required, the derivative of `R` with respect to `p` can be provided
through the option `dR_dp`. The derivative `dR_dp` can depend on the
variable `R`.

If this derivative is not provided, automatic differentiation will be
used. The user shall be warned that the automatic differentiation
provided by the `tfel::math::Evaluator` class may result in inefficient
code. The functions `tgamma` and `lgamma` can't be differentiated: the
derivative must be provided if `R` uses them. The functions `abs`,
`max`, `min` and `H` are differentiated piecewise, the derivative of `H`
being null.

#### Example of usage {.unnumbered}

~~~~{.cxx}
@Parameter stress R0 = 200e6;
@Parameter stress Hy = 40e6;
@Parameter real b = 100;

@Brick StandardElastoViscoPlasticity{
  stress_potential : "Hooke" {young_modulus : 150e9, poisson_ratio : 0.3},
  inelastic_flow : "Plastic" {
    criterion : "Mises",
    isotropic_hardening : "UserDefined" {
      R : "R0 + Hy * (1 - exp(-b * p))",     // Yield radius
      dR_dp : "b * (R0 + Hy - R)"
    }
  }
};
~~~~

### Isotropic harderning rule based defined by points

The `Data` isotropic hardening rule allows the user to define an
isotropic hardening rule using a curve defined by a set of pairs of
equivalent strain and equivalent stress.

This isotropic hardening rule can be parametrised using three entries:

- `values`: which must a dictionary giving the value of the yield
  surface radius as a function of the equivalent plastic strain.
- `interpolation`: which allows to select the interpolation type.
  Possible values are `linear` (default choice) and `cubic_spline`.
- `extrapolation`: which allows to select the extrapolation type.
  Possible values are `bound_to_last_value` (or `constant`, or the
  boolean value `false`) and `extrapolation` (or the boolean value
  `true`, default choice).

#### Example of usage

~~~~{.cxx}
@Brick StandardElastoViscoPlasticity{
  stress_potential : "Hooke" {young_modulus : 150e9, poisson_ratio : 0.3},
  inelastic_flow : "Plastic" {
    criterion : "Mises",
    isotropic_hardening : "Data" {
      values : {0 : 150e6, 1e-3 : 200e6, 2e-3 : 400e6},
      interpolation : "linear"
    }
  }
};
~~~~

### Strain rate sensitive isotropic hardening rule

The `StrainRateSensitive` isotropic hardening rule is defined by:
\[
 R\paren{p, \dot{p}} = R_{0}\paren{p}\,R_{rs}\paren{\dot{p}},
\]

where:

- \(R_{0}\paren{p}\) is the yield radius corresponding to an infinitely
  slow loading. It can be built by summing any isotropic hardening rule
  already implemented in the `StandardElastoViscoPlasticity\ brick.
- \(R_{rs}\paren{\dot{p}}\) is a correction describing the strain rate
  sensitivity. \(R_{rs}\paren{0}\) must be equal to 1.

This isotropic hardening rule can be parametrised using the following
options:

- `rate_independent_isotropic_hardening`: this option introduces a
  contribution to \(R_{0}\paren{p}\). This option can be repeated
  multiple times.
- `rate_sensitivity_factor`: this option introduces the rate sensitivity
  factor \(R_{rs}\paren{\dot{p}}\). The list of available rate sensitivity
  factors is given in section @sec:rate_sensitivity_factors.

#### Example of usage

~~~~{.cxx}
@Brick StandardElastoViscoPlasticity{
  stress_potential : "Hooke" {young_modulus : 210e9, poisson_ratio : 0.3},
  inelastic_flow : "Plastic" {
    criterion : "Mises",
    isotropic_hardening : "StrainRateSensitive" {
      rate_independent_isotropic_hardening :
          "Swift" {R0 : "alpha * Ks * (p0s ** ns)", p0 : "p0s", n : "ns"},
      rate_independent_isotropic_hardening : "Voce" {
        R0 : "(1 - alpha) * Q1 * (1 - Q2)",
        Rinf : "(1 - alpha) * Q1",
        b : "Q3"
      },
      rate_sensitivity_factor :
          "CowperSymonds" {dp0 : "dp0cs", n : "ncs", Rs_eps : 1e-8}
    }
  }
};
~~~~

#### List of rate sensitivity factors {#sec:rate_sensitivity_factors}

##### Cowper-Symonds's rate sensitivity factor

\[
R_{rs}\paren{\dot{p}}=1+A\,\left(\frac{\dot{p}}{\dot{p}_{0}}\right)^{n}
\]

When the exponent \(n\) is lower than one, the following regularised
version, based on the user defined value \(R_{\epsilon}\) is available:

\[
R_{rs}\paren{\dot{p}}=1+
\left\{
\begin{aligned}
R_{\epsilon}\,\left(\frac{\dot{p}}{\dot{p}_{\epsilon}}\right) &&\text{if}&&\dot{p}<\dot{p}_{\epsilon}\\
A\,\left(\frac{\dot{p}}{\dot{p}_{0}}\right)^{n} &&\text{if}&&\dot{p}\geq\dot{p}_{\epsilon}
\end{aligned}
\right.
\]

##### Johnson-Cook's rate sensitivity factor

\[
R_{rs}\paren{\dot{p}}=1+
\left\{
\begin{aligned}
0                                         &&\text{if}&&\dot{p}<\dot{p}_{0}\\
A\,\log\left(\frac{\dot{p}}{\dot{p}_{0}}\right)&&\text{if}&&\dot{p}\geq\dot{p}_{0}
\end{aligned}
\right.
\]

### Saving the yield surface's radius

All inelastic flows allows the save the value of the yield surface's
radius at `t+\theta\,\Delta\,t` in a dedicated auxiliary state variable
by setting the `save_yield_surface_radius` option to `true`.

The external name of this auxiliary state variable defaults to
`YieldSurfaceRadius` + id, where id is the identifier of the inelastic
flow. This name can be changed using the
`yield_surface_radius_external_name` option.

#### Example of usage

~~~~{.cxx}
@Brick StandardElastoViscoPlasticity{
  stress_potential : Hooke{young_modulus : 150e9, poisson_ratio : 0.3},
  inelastic_flow : "Plastic" {
    criterion : "Mises",
    isotropic_hardening : "Linear" {R0 : 33e6, H : 438e6},
    isotropic_hardening : "Voce" {R0 : 0, Rinf: 50e6, b : 20},
    yield_surface_radius_external_name : "YieldStrength",
    save_yield_surface_radius : true
  }
};
~~~~

## List of available kinematic hardening rules

### The `Prager` kinematic hardening rule

#### Example

The following code can be added in a block defining an inelastic flow:

~~~{.cpp}
    kinematic_hardening : "Prager" {C : 33e6},
~~~

### The `Armstrong-Frederick` kinematic hardening rule


The `Armstrong-Frederick` kinematic hardening rule can be described as
follows (see @armstrong_mathematical_1966):
\[
\left\{
\begin{aligned}
\tenseur{X}&=\dfrac{2}{3}\,C\,\tenseur{a} \\
\tenseur{\dot{a}}&=\dot{p}\,\tenseur{n}-D\,\dot{p}\,\tenseur{a} \\
\end{aligned}
\right.
\]

#### Example

The following code can be added in a block defining an inelastic flow:

~~~{.cpp}
    kinematic_hardening : "Armstrong-Frederick" {C : 1.5e9, D : 5}
~~~

### The `Burlet-Cailletaud` kinematic hardening rule

The `Burlet-Cailletaud` kinematic hardening rule is defined as follows
(see @burlet_modelling_1987):

\[
\left\{
\begin{aligned}
\tenseur{X}&=\dfrac{2}{3}\,C\,\tenseur{a} \\
\tenseur{\dot{a}}&=\dot{p}\,\tenseur{n}
-\eta\,D\,\dot{p}\,\tenseur{a}
-\paren{1-\eta}\,D\,\dfrac{2}{3}\,\dot{p}\,\paren{\tenseur{a}\,\colon\,\tenseur{n}}\,\tenseur{n} \\
\end{aligned}
\right.
\]

#### Example

The following code can be added in a block defining an inelastic flow:

~~~{.cpp}
    kinematic_hardening : "Burlet-Cailletaud" {C : 250e7, D : 100, eta : 0}
~~~

### The `Chaboche 2012` kinematic hardening rule

The `Chaboche 2012` kinematic hardening rule is defined as follows
(see @chaboche_cyclic_2012):

\[
\tenseur{\dot{a}}
=\tenseur{\dot{\varepsilon}}^{p}-\frac{3\,D}{2\,C}\,\Phi\left(p\right)\,
\Psi^{\left(\tenseur{X}\right)}\left(\tenseur{X}\right)\,\dot{p}\,\tenseur{X}
=\tenseur{\dot{\varepsilon}}^{p}-
D\,\Phi\left(p\right)\,\Psi\left(\tenseur{a}\right)\dot{p}\,\tenseur{a}
\]

with:

- \(\tenseur{X}=\frac{2}{3}\,C\,\tenseur{a}\)
- \(
\Phi\left(p\right)=\phi_{\infty}+
\left(1-\phi_{\infty}\right)\,\exp\left(-b\,p\right)
\)
- \(
\Psi^{\left(\tenseur{X}\right)}\left(\tenseur{X}\right)=
\frac{\left<D\,J\left(\tenseur{X}\right)-\omega\,C\right>^{m}}{\left(1-\omega\right)^{m}}\,
\frac{1}{\left(D\,J\left(\tenseur{X}\right)\right)^{m}}
\)
- \(
\Psi\left(\tenseur{a}\right)=
\frac{\left<D\,J\left(\tenseur{a}\right)-\frac{3}{2}\omega\right>^{m}}{\left(1-\omega\right)^{m}}\,
\frac{1}{\left(D\,J\left(\tenseur{a}\right)\right)^{m}}
\)

#### Example

The following code can be added in a block defining an inelastic flow:

~~~~{.cpp}
    kinematic_hardening : "Chaboche 2012" {
      C : 250e7,
      D : 100,
      m : 2,
      w : 0.6
    }
~~~~

#### Properties of this rule

In this section, \(\Phi=1\). The dynamic recovery only acts above the
threshold \(J\left(\tenseur{X}\right)=\omega\,C/D\). Under a monotonic
loading, \(J\left(\tenseur{X}\right)\) saturates at \(C/D\), whatever the
values of \(m\) and \(\omega\).

Two particular cases are worth noting:

- For \(m=1\), this is the rule used in @chaboche_cyclic_2012.
- For \(\omega=0\), \(\Psi=1\): the exponent \(m\) has no effect, and this
  is the `Armstrong-Frederick` rule.

The values of \(m\) and \(\omega\) (option `w`) are not checked: \(\omega=1\)
leads to a division by zero, and for \(m<1\), the derivative of \(\Psi\) is
singular at the threshold.

#### Comparison with the literature

For \(m\neq 1\), this rule is not the same as the ones found in the
literature, so parameters identified for one of them can't be used as they
are in another one.

Under a uniaxial loading and with \(\Phi=1\), the kinematic variable evolves
as:

\[
\dot{X}=C\,\dot{\varepsilon}^{p}-R\,\dot{p}\,\mathrm{sign}\left(X\right)
\]

The three forms below only differ by the dynamic recovery \(R\), given as a
function of \(x=D\,\left|X\right|/C\). They are identical for \(m=1\).

| Source | \(R/C\) |
|---|---|
| This rule | \(\left<\dfrac{x-\omega}{1-\omega}\right>^{m}\,x^{1-m}\) |
| @chaboche_cyclic_2012, equation 7, with \(m_{1}=m_{2}=m\) | \(D^{m-1}\,\left<\dfrac{x-\omega}{1-\omega}\right>^{m}\,x^{1-m}\) |
| @chaboche_review_2008, equation 124 | \(\left<\dfrac{x-\omega}{1-\omega}\right>^{m}\) |

**Equation 7 of @chaboche_cyclic_2012.** This paper only uses
\(m_{1}=m_{2}=1\). With \(m_{1}=m_{2}=m\), its equation describes the same
family of laws as this rule, but with other values of the parameters: the
values \(\left(D,\omega\right)\) of the paper correspond to the values
\(\left(D',\omega'\right)\) of this rule such that:

\[
\dfrac{\omega'}{D'}=\dfrac{\omega}{D}
\quad\text{and}\quad
\dfrac{D'}{\left(1-\omega'\right)^{m}}=\left(\dfrac{D}{1-\omega}\right)^{m}
\]

This rule has a single exponent: the case \(m_{1}\neq m_{2}\) can't be
expressed.

**Equation 124 of @chaboche_review_2008.** No change of the parameters
removes the factor \(x^{1-m}\). Both forms have the same threshold and the
same saturation, and their tensile curves are close: for
\(C=2.5\,10^{9}\,\mathrm{Pa}\), \(D=100\), \(m=2\) and \(\omega=0.6\), the
largest difference on \(X\) is \(0.33\,\mathrm{MPa}\).

The ratcheting differs. The following table gives the plastic strain per
stabilized cycle, with one kinematic variable with the same values of \(C\)
and \(D\), an elastic limit of \(120\,\mathrm{MPa}\) and a stress between
\(-132\,\mathrm{MPa}\) and \(144\,\mathrm{MPa}\). This single loading only
gives an order of magnitude.

| \(\omega\) | \(m\) | This rule | Equation 124 | Ratio |
|---|---|---|---|---|
| 0.6 | 1 | \(6.643\,10^{-3}\) | \(6.643\,10^{-3}\) | 1.00 |
| 0.6 | 2 | \(3.736\,10^{-3}\) | \(2.958\,10^{-3}\) | 1.26 |
| 0.6 | 4 | \(1.802\,10^{-3}\) | \(1.163\,10^{-3}\) | 1.55 |
| 0.3 | 2 | \(1.095\,10^{-2}\) | \(6.971\,10^{-3}\) | 1.57 |
| 0 | 2 | \(2.284\,10^{-2}\) | \(1.105\,10^{-2}\) | 2.07 |

### Delobelle-Robinet-Schaffler (DRS) kinematic hardening rule

The Delobelle-Robinet-Schaffler (DRS) kinematic hardening rule has been
introduced to describe orthotropic viscoplasticity of Zircaloy alloys
[@delobelle_model_1996;@schaffler_thermomechanical_1999]. It describes
both dynamic and static recovery by the following evolution law:
\[
\tenseur{\dot{a}}=
\dot{p}\,\tenseurq{E}_{c}\,\colon\,\tenseur{n}
-D\,\dot{p}\,\tenseurq{R}_{d}\,\colon\,\tenseur{a}
-f\,\paren{\frac{a_{\mathrm{eq}}}{a_{0}}}^{m}\,\deriv{a_{\mathrm{eq}}}{\tenseur{a}}
\]
with \(a_{\mathrm{eq}}=\sqrt{\tenseur{a}\,\colon\,\tenseurq{R}_{s}\,\colon\,\tenseur{a}}\) and 
\(\deriv{a_{\mathrm{eq}}}{\tenseur{a}}=\frac{\tenseurq{R}_{s}\,\colon\,\tenseur{a}}{a_{\mathrm{eq}}}\)

The three fourth order tensors \(\tenseurq{E}_{c}\),
\(\tenseurq{R}_{d}\) and \(\tenseurq{R}_{s}\) are assumed to have the
same structure as the Hill tensors and are defined by \(6\) components
(see [this page](tensors.html) for details).

The `f` and `a0` parameters are optional and defaults to \(1\).

This kinematic hardening rule requires the behaviour to be orthotropic
(see the `@OrthotropicBehaviour` keyword).

#### Example

~~~~{.cxx}
    kinematic_hardening : "DRS" {
      C : 150.e9,  // kinematic moduli
      D : 1e2,    // back-strain callback coefficient
      f : 10,
      m : 5,
      Ec : {0.33, 0.33, 0.33, 1, 1, 1},
      Rs : {0.33, 0.63, 0.33, 1, 1, 1},
      Rd : {0.33, 0.33, 0.33, 1, 1, 1}  //
    },
~~~~

# References
