The `@PerturbationValueForNumericalJacobianComputation` keyword let the
user defines the perturbation value used to compute the numerical
jacobian.

If \(Y\) is the vector of integration variables and \(F\) the function
defining the implicit system, the \(j^{\text{th}}\) column of the
numerical jacobian \(J^{n}\) is defined by the centered finite difference
formulae:
\[
J^{n}(i,j)=\frac{F_{i}(Y_{j}^{+\epsilon})-F_{i}(Y_{j}^{-\epsilon})}{2\,\epsilon}
\]
where:
\[
Y_{j}^{\pm\epsilon}(k)=
\left\{
  \begin{aligned}
    Y(k)              & \text{ if } &k \neq j \\
    Y(j)\pm\epsilon & \text{ if } &k =    j
  \end{aligned}
\right.
\]

By default, the perturbation value is \(10^{-8}\). If the `5.2.0`
[compatibility mode](https://thelfer.github.io/tfel/web/mfront-compatibility-modes.html)
is used, the default value is one tenth of the convergence criterion (see
the `@Epsilon` keyword), which is generally too low.

## Choice of the perturbation value

The perturbation is absolute: the same value is used for all the unknowns,
whatever their magnitudes. The value \(10^{-8}\) is a good choice for
unknowns homogeneous to a strain. It is too small for large unknowns, such
as a stress expressed in Pascal, for which the perturbation is lower than
the rounding errors. The `setNormalisationFactor` method shall then be
used so that all the unknowns have the same magnitude (see the
`@IntegrationVariable` keyword): the perturbation is applied to the
normalised unknowns.

Conversely, a lower value must be given if an unknown, or the state
variable associated with it, is lower than the perturbation, as a
normalised dislocation density may be. The perturbed value of this state
variable could otherwise be negative.

In single precision, a higher value, such as \(10^{-5}\), must be used.

## The numerical_jacobian_epsilon parameter

The `@PerturbationValueForNumericalJacobianComputation` keyword defines
the default value of the `numerical_jacobian_epsilon` parameter. This
parameter can be changed at runtime.

## Example

~~~~{.cpp}
@PerturbationValueForNumericalJacobianComputation 1.e-7;
~~~~
