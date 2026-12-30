The `@MaximumIncrementValuePerIteration` keyword defines the maximum
absolute value of the correction applied to the increments of the
integration variables at each iteration of the non linear solver. This
keyword is followed by a strictly positive floating-point number.

This limit is applied to each component of the increments of all the
integration variables. If a normalisation factor was given to an
integration variable (see the `@IntegrationVariable` keyword), the limit
is applied to the physical value of the correction. The same value is thus
used for all the integration variables, whatever their units: a specific
limit shall be associated with a variable which is not a strain, such as a
stress.

The `setMaximumIncrementValuePerIteration` method defines the limit
associated with a specific variable, which is then used in place of the
one defined by this keyword.

## The maximum_increment_value_per_iteration parameter

The `@MaximumIncrementValuePerIteration` keyword defines the default value
of the `maximum_increment_value_per_iteration` parameter. This parameter
can be changed at runtime.

## Example

~~~~{.cpp}
@MaximumIncrementValuePerIteration 1.e-3;
~~~~
