The `@RejectCurrentCorrection` keyword introduces a code block called
when the current correction is rejected, i.e. when the implicit system
can't be evaluated or solved after the update of the increments by this
correction. The correction is then divided by two and treated as a new
correction (see the `@ProcessNewCorrection` keyword). The
Levenberg-Marquardt and Powell dog leg algorithms may also reject a
correction to compute another one.

This code block is not called if no correction has been computed yet, nor
if the `@AdditionalConvergenceChecks` code block has just changed the
implicit system: the whole increments are then divided by two.

This method can be used to reject the decondensation step when some
integration variables were eliminated by static condensation.

This increment is stored in an array called `delta_zeros`. The
`delta_zeros` variable is not meant to be used directly by the users and
views to the corrections of the increments of the integration variables
are automatically declared in this code block.

Let `v` be an integration variable, then the variable `delta_dv` is a
view to the correction of the increment of this variable. If Unicode
notations are used, let `υ` be the symbolic name of `v`, then `δΔv` is
an alias for `delta_dv`.

If a normalisation factor `nf` was given to the integration variable
`v` (see the `setNormalisationFactor` method), `dv` and `delta_dv` are,
in this code block, the normalised increment and correction used by
the solver: the physical increment is `nf * dv` and the physical
correction is `nf * delta_dv`, whereas `dv` is the physical increment
in the `@Integrator` code block.
