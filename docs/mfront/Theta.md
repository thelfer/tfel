The `@Theta` keyword is used to define the default value of the
\(\theta\) parameter used by implicit schemes. If this keyword is not
used, the default value is \(1\).

With \(\theta=1\), the oscillations of the stress are much less frequent
when the time step is large and a plastic yield criterion is satisfied at
the end of the time step. A value of \(0.5\) is generally more accurate if
the time steps are small.

Up to Version 5.2, the default value was \(0.5\), except for the
`IsotropicPlasticMisesFlow` domain specific language. It can be restored
by the [`compatibility_mode`](mfront-compatibility-modes.html) option.

The value given to \(\theta\) must be in the range \(]0:1]).

The value of \(\theta\) can be changed at runtime by modifying the
`theta` parameter (see the `@Parameter` keyword).

## Example

~~~~{.cpp}
@Theta 0.5;
~~~~
