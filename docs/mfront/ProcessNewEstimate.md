The `@ProcessNewEstimate` keyword introduces a code block called after
the update of the increments of the integration variables.

This method may be used to compute local variables dependent on the
updated value of the integration variables.

If a normalisation factor `nf` was given to the integration variable
`v` (see the `setNormalisationFactor` method), `dv` is, in this code
block, the normalised increment used by the solver: the updated value
of `v` is `v + nf * dv`, whereas `dv` is the physical increment in the
`@Integrator` code block.

The elastic material properties, the stiffness tensor and the Hill
tensors dependent on the value of the state variables (for example, a
Young modulus depending on the porosity), if any, are updated by `MFront`
before calling this code block.

The stress and the variables computed by the `@ComputeStress` and
`@Integrator` code blocks shall not be used by this code block: their
values are those of the previous evaluation of the implicit system.

This code block is also called for the perturbed values of the
increments used to compute a numerical approximation of the jacobian. The
`perturbatedSystemEvaluation` boolean variable is `true` in this case and
the modifications of the increments made by this code block are ignored.
The modifications of the other variables are kept: a code block which
changes the status of a mechanism, or calls `computeNumericalJacobian`,
must do nothing in this case.

~~~~{.cpp}
@ProcessNewEstimate {
  // a perturbed estimate shall not deactivate the plastic mechanism
  if ((!perturbatedSystemEvaluation) && (active) && (dp < 0)) {
    active = false;
    dp = 0;
  }
}
~~~~
