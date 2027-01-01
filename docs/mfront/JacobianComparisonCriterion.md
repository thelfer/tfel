The `@JacobianComparisonCriterion` keyword defines the criterion value
used for the comparison of the user-defined jacobian to a numerically
computed one. This keyword must be followed by a positive
floating-point number.

By default, the criterion is equal to \(10^{-6}\). If the `5.2.0`
[compatibility mode](https://thelfer.github.io/tfel/web/mfront-compatibility-modes.html)
is used, the default value is the convergence criterion (see the
`@Epsilon` keyword), which is generally too low.

In single precision, a higher value, such as \(10^{-3}\), must be used.

## The jacobianComparisonCriterion parameter

The `@JacobianComparisonCriterion` keyword defines the default value
for the `jacobianComparisonCriterion` parameter. This parameter can be
changed at runtime.

## Example

~~~~{.cpp}
@JacobianComparisonCriterion 1.e-6;
~~~~


