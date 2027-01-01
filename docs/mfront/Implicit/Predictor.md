The `@Predictor` keyword introduces a code block which defines the initial
estimate of the increments of the integration variables. By default, this
estimate is null.

This code block is called once, before the first iteration of the non
linear solver. The increment of an integration variable `v` is `dv`. If a
normalisation factor was given to this variable (see the
`@IntegrationVariable` keyword), `dv` is the physical increment in this
code block: the normalisation is made by `MFront`. The `computeResidual`
and `computeNumericalJacobian` methods, which use the normalised
increments, must then not be called.

If the evaluation of the implicit system fails for this initial estimate,
it is divided by two.

This code block may also be used to initialize the local variables used
by the `@Integrator` code block, such as the status of a plastic
mechanism.

## Example

~~~~{.cpp}
@StateVariable strain p;
@AuxiliaryStateVariable strainrate vp;

@Predictor{
  // the strain rate of the previous time step is used
  dp = vp * dt;
}
~~~~
