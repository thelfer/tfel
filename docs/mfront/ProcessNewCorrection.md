The `@ProcessNewCorrection` keyword introduces a code block called when
a new correction of the increments of the integration variables is
available.

This method can be used to:

- Limit the amplitude of the correction (see also the
  `setMaximumIncrementValuePerIteration` method).
- Implement a line-search algorithm.
- Implement the decondensation step when some integration variables were
  eliminated by static condensation.

This increment is stored in an array called `delta_zeros`. The
`delta_zeros` variable is not meant to be used directly by the users and
views to the corrections of the increments of the integration variables
are automatically declared in this code block.

Let `v` be an integration variable, then the variable `delta_dv` is a
view to the correction of the increment of this variable. If Unicode
notations are used, let `υ` be the symbolic name of `v`, then `δΔv` is
an alias for `delta_dv`.

The increments of the integration variables are not updated at this
stage of the resolution algorithm.

This code block is called for each correction applied to the increments:

- If the evaluation of the implicit system fails after the update of the
  increments, the last correction is rejected, divided by two, and
  treated by this code block again. The `@RejectCurrentCorrection` code
  block is called before, so that each call to this code block is followed
  by at most one call to the latter. The implicit system is also evaluated
  again for the previous increments, since this code block may use the
  variables computed by the `@Integrator` code block.
- If no correction has been computed yet, or if the
  `@AdditionalConvergenceChecks` code block has just changed the implicit
  system, the whole increments are divided by two instead. This code block
  is not called in this case.
- The limits set by the `setMaximumIncrementValuePerIteration` method and
  the physical bounds of the state variables are taken into account before
  calling this code block.

If a normalisation factor `nf` was given to the integration variable
`v` (see the `setNormalisationFactor` method), `dv` and `delta_dv` are,
in this code block, the normalised increment and correction used by
the solver: the physical increment is `nf * dv` and the physical
correction is `nf * delta_dv`, whereas `dv` is the physical increment
in the `@Integrator` code block.

## Example

The following code limits the amplitude of the correction given to the
increment of the elastic strain:

~~~~{.cpp}
@ProcessNewCorrection{
 constexpr const real δΔεᵉˡ_m = 1.e-4;
 const auto e = abs(δΔεᵉˡ);
 if(e > δΔεᵉˡ_m){
   δΔεᵉˡ *= δΔεᵉˡ_m / e;
 }
}
~~~~
