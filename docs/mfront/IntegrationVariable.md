The `IntegrationVariable` keyword introduces one or several new
integration variables. It is followed by a type name and the name(s)
of the variable(s) declared, separated by commas.

The integration variables names must be valid `C++` identifiers.

The following characters are legal as the first character of an
identifier, or any subsequent character:

`_` `a` `b` `c` `d` `e` `f` `g` `h` `i` `j` `k` `l` `m`
`n` `o` `p` `q` `r` `s` `t` `u` `v` `w` `x` `y` `z`
`A` `B` `C` `D` `E` `F` `G` `H` `I` `J` `K` `L` `M`
`N` `O` `P` `Q` `R` `S` `T` `U` `V` `W` `X` `Y` `Z`

The following characters are legal as any character in an identifier
except the first:

`0` `1` `2` `3` `4` `5` `6` `7` `8` `9`

## Arrays

One may declare an array of integration variables by specifying the array
size after the integration variable name.

## Normalisation factors

The implicit schemes work better, and the convergence criterion is only
meaningful, if all the unknowns, on the one hand, and all the implicit
equations, on the other hand, have the same magnitude. For an integration
variable `v` (which may be a state variable), the
`setNormalisationFactor` method defines:

- the normalisation factor of the increment of the variable:
  `v.setNormalisationFactor(nf)` states that the unknown used by the
  solver is `dv / nf`.
- the normalisation factor of the associated implicit equation:
  `fv.setNormalisationFactor(nf)` states that the residual used by the
  solver is `fv / nf`.

~~~~{.cpp}
@StateVariable stress R;
R.setNormalisationFactor(1.e9);
fR.setNormalisationFactor(1.e9);
~~~~

The normalisation factor is either a strictly positive number, a material
property, a parameter or a local variable, which must be initialized in
the `@InitializeLocalVariables` code block and declared before calling
this method. If the elastic material properties are defined by the
`@ElasticMaterialProperties` keyword before calling this method and don't
depend on the state variables, the `young`, `nu`, `lambda` and `mu`
variables can also be used for isotropic behaviours.

`MFront` handles those factors automatically: `dv` is the physical
increment in the `@Predictor`, `@ComputeStress`, `@Integrator` and
`@TangentOperator` code blocks, and the residual and the jacobian are
normalised after the call to the `@Integrator` code block.

The normalised increments are used in the `@InitializeJacobian`,
`@InitializeJacobianInvert`, `@AdditionalConvergenceChecks`,
`@ProcessNewCorrection`, `@ProcessNewEstimate` and
`@RejectCurrentCorrection` code blocks:

- The jacobian given by `@InitializeJacobian`, or its inverse given by
  `@InitializeJacobianInvert`, must be the normalised one.
- The implicit system can be evaluated by calling the `computeResidual`
  method. The `computeThermodynamicForces` and `computeFdF` methods, which
  use the physical increments, can't be called directly.

## Maximum increment value per iteration

For an integration variable `v` (which may be a state variable), the
`setMaximumIncrementValuePerIteration` method limits the absolute value of
the correction applied to each component of the increment of this variable
at each iteration of the non linear solver:

~~~~{.cpp}
@StateVariable strain p;
p.setMaximumIncrementValuePerIteration(1.e-3);
~~~~

This value is the default value of the
`v_maximum_increment_value_per_iteration` parameter. It is not normalised.
See also the `@MaximumIncrementValuePerIteration` keyword.

## Uninitialized integration variables

The `setUninitialized` method states that the values of an integration
variable which is not a state variable shall be left uninitialized when
the behaviour is built, rather than set to zero (see the
`@LocalVariable` keyword for details). The variable must then be
assigned before the integration, in the `@InitializeLocalVariables` code
block for instance.

~~~~{.cpp}
@IntegrationVariable StrainStensor evp;
evp.setUninitialized();
~~~~

## Example

~~~~{.cpp}
// scalar integration variable
@IntegrationVariable strain p;
// symmetric tensors integration variable
@IntegrationVariable StrainStensor evp,evp2;
~~~~
