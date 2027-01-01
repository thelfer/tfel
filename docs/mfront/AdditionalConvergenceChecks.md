The `@AdditionalConvergenceChecks` keyword is meant to introduce a
code block stating if convergence has been reached. More
precisely, this code block is meant to modify a boolean variable
called `converged`. This boolean is `true` if the standard convergence
criterion has been reached, `false` otherwise.

One possible usage of this code block is multi-surfaces plasticity
treated by activating or deactivating statuses, as described by Simo
and Hughes. If the standard convergence criterion has been reached and
this code block sets `converged` to `false`, the resolution continues. If
the next evaluation of the implicit system fails, the increments of the
integration variables are divided by two, since the last correction is
negligible.

If a normalisation factor `nf` was given to the integration variable
`v` (see the `setNormalisationFactor` method), `dv` is, in this code
block, the normalised increment used by the solver: the updated value
of `v` is `v + nf * dv`, whereas `dv` is the physical increment in the
`@Integrator` code block.

# Example

Consider a two surfaces plastic behaviour. We will use an array of
booleans called `statuses`.

~~~~{.cpp}
@Brick StandardElasticity; // to have computeElasticPrediction

@LocalVariable bool statuses[2];

@Predictor{
  // initial status based of the elastic prediction
  auto sigel = computeElasticPrediction();
  for(unsigned short i=0;i!=2;++i){
	statuses[i] = ...
  }
} // end of @Predictor

@Integrator{
  for(unsigned short i=0;i!=2;++i){
    if(statuses[i]){
      ...
    }
  }
} // end of @Integrator

@AdditionalConvergenceChecks{
  if(converged){
    // check that the statuses are consistent with the current estimate
    for(unsigned short i=0;i!=2;++i){
      if((statuses[i]) && (dp[i] < 0)){
        // the i-th mechanism shall not be active
        statuses[i] = false;
        converged = false;
      }
      ...
    }
  }
} // end of @AdditionalConvergenceChecks
~~~~
