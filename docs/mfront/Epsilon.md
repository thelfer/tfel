The `@Epsilon` keyword let the user define the convergence criterion
value. It is followed by a positive floating-point number.

For an implicit scheme, the algorithm has converged when the norm of the
residual, divided by the number of unknowns, is lower than this value. The
default value of the implicit schemes, \(10^{-12}\), is generally a good
choice in double precision. A lower value, such as \(10^{-14}\), helps to
detect an inexact jacobian when a behaviour is developed, but some
behaviours can't reach it because of rounding errors. In single precision,
a higher value, such as \(10^{-6}\), must be used.

Up to Version 5.2, this default value was \(10^{-8}\). It can be restored
by the [`compatibility_mode`](mfront-compatibility-modes.html) option.

## The epsilon parameter

The `@Epsilon` keyword defines the default value for the `epsilon`
parameter. This parameter can be changed at runtime.

## Example

~~~~{.cpp}
@Epsilon 1.e-12;
~~~~

