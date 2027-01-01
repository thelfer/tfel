The `@DSL` keyword specify the domain specific language (dsl) used.

The list of available dsl's is returned by the `--list-dsl` option of
`mfront`:

~~~~{.bash}
$ mfront --list-dsl
~~~~

As the time of writting this notice, the following dsl's are available:

- `DefaultDSL`: this parser is the most generic one as it does not
  make any restriction on the behaviour or the integration method that
  may be used.
- `DefaultCZMDSL`: this parser is the most generic one as it does not
  make any restriction on the behaviour or the integration method that
  may be used.
- `DefaultFiniteStrainDSL`: this parser is the most generic one as it
  does not make any restriction on the behaviour or the integration
  method that may be used.
- `Implicit`: this parser provides a generic integrator based on an
  implicit scheme. The elastic strain is automatically defined as a
  state variable
- `ImplicitII`: this parser provides a generic integrator based on a
  theta method. Unlike `Implicit`, the elastic strain is not
  automatically defined as a state variable.
- `ImplicitFiniteStrain`: this parser provides a generic integrator
  based on a theta method..
- `IsotropicMisesCreep`: this parser is used for standard creep
  behaviours of the form \(\dot{p}=f(s)\) where \(p\) is the equivalent
  creep strain and \(s\) the equivalent mises stress.
- `IsotropicPlasticMisesFlow`: this parser is used for standard
  plastics behaviours with yield surface of the form \(f(s,p)=0\)
  where \(p\) is the equivalent creep strain and \(s\) the equivalent
  mises stress.
- `IsotropicStrainHardeningMisesCreep`: this parser is used for
  standard strain hardening creep behaviours of the form
  \(\dot{p}=f(s,p)\) where \(p\) is the equivalent creep strain and
  \(s\) the equivalent mises stress.
- `MaterialLaw`: this parser is used to define material properties.
- `Model`: this parser is used to define simple material models.
- `MultipleIsotropicMisesFlows `: this parser is used to define
  behaviours combining several isotropic flows. Supported flow type
  are 'Creep' (\(\dot{p}=f(s)\)) 'StrainHardeningCreep'
  (\(\dot{p}=f(s,p)\)) and 'Plasticity' (\(f(p,s)=0\)) where \(p\) is
  the equivalent plastic strain and \(s\) the equivalent mises stress.
- `RungeKutta`: this parser provides a generic integrator based on one
  of the many Runge-Kutta algorithm.

## DSL options

A DSL' behaviour may be changed using options defined either in the
`MFront` file using a JSON-like syntax or as a command line
argument.

The options related to a specific `DSL` can be retrieved using the
`--list-dsl-options` command line argument, as follows:

~~~~{.bash}
$ mfront --list-dsl-options=Model
- parameters_as_static_variables: boolean stating if the parameter shall be treated as static variables.
- build_identifier              : string specifying a build identifier. This option shall only be specified on the command line.
~~~~

### Defining `DSL` options in the MFront file

Options can be passed to a DSL as follows:

~~~~{.cxx}
@DSL Default{
  parameters_as_static_variables : true
};
~~~~

The `compatibility_mode` option, which is common to all DSLs, is
specified in the same way:

~~~~{.cxx}
@DSL Default{
  compatibility_mode : "5.2.0"
};
~~~~

### Defining `DSL` options on the command line:

`MFront` have various command line arguments to define options passed to DSLs:

- `--dsl-option`, which allows to define options passed to domain
  specific languages.
- `--behaviour-dsl-option`, which allows to define options passed to
  domain specific languages related to behaviours.
- `--material-property-dsl-option`, which allows to define options
  passed to domain specific languages related to material properties.
- `--model-dsl-option`, which allows to define options passed to domain
  specific languages related to models.

For example, the `--dsl-option` can be used as follows:

~~~~{.bash}
$ mfront --obuild --interface=cyrano --dsl-option=build_identifier:\"Cyrano-3.2\" Elasticity.mfront
~~~~

This example illustrates that special care must be taken when defining
an option expecting a string value.

### Options common to all DSLs

The following options are available for all DSLs:

- `build_identifier` (string), which must be associated to a string
  value. However, the `build_identifier` is not meant to be directly
  specified in the `MFront` source file. It shall rather be defined on
  the command line.
- `parameters_as_static_variables` (boolean), which states if parameters
  shall be treated as static variables.
- `parameters_initialization_from_file` (boolean), which states if
  parameters can be modified from a external state file. This feature is
  only implemented by a few interfaces and is enabled by default.
- `default_out_of_bounds_policy` (string), which selects the default out
  of bounds policy. Allowed values ar `None` (the default), `Warning` or
  `Strict`.
- `out_of_bounds_policy_runtime_modification` (boolean), which states if
  the out of bounds policy can be changed at runtime. By default, this
  option is `true`.
- `compatibility_mode` (string), which selects the compatibility mode of
  the file. The value is either a version, such as `5.2.0`, or `future`,
  which gives the behaviour of the next major version. A version which is
  not a known compatibility mode is associated with the greatest known
  compatibility mode which does not exceed it, which is reported by a
  warning. A version strictly lower than `5.2.0` is rejected. This option
  has precedence over the default compatibility mode, which can be set
  globally using the `--default-compatibility-mode` command line argument: when no
  compatibility mode is declared, the generated code uses the entities and
  the algorithms of the version of `MFront` which generates it.
  The compatibility mode of a file is transmitted to the other `MFront`
  files it calls, unless they declare their own compatibility mode.
  The compatibility mode of a file is recorded in the generated code as
  the `<entry point>_compatibility_mode` symbol, which is returned by the
  `ExternalLibraryManager::getCompatibilityMode` method. This symbol is
  only generated when a compatibility mode is declared. Compatibility
  modes are described at
  <https://thelfer.github.io/tfel/web/mfront-compatibility-modes.html>.


### Options common to all DSLs related to behaviours

- `automatic_declaration_of_the_temperature_as_first_external_state_variable`
  (boolean), which states if the temperature shall be automatically
  declared as an external state variable.
- `overriding_parameters`, which allows to specify overriding
  parameters. This parameters must be a map associating variables names
  and default values of the overriding parameters.
- `use_uninitialized_variables` (boolean), which gives the default value
  of the options `declare_uninitialized_local_variables` and
  `declare_uninitialized_internal_solver_objects`.
- `declare_uninitialized_local_variables` (boolean), which states if the
  arrays of local variables and the local variables whose types are fixed
  size mathematical objects, declared by the user, are left uninitialized
  when the behaviour is built, rather than set to zero, which is the
  default. The `setUninitialized` method of a variable has precedence over
  this option.
- `declare_uninitialized_internal_solver_objects` (boolean), which states
  if the internal objects which are computed by the generated code before
  being used are left uninitialized when the behaviour is built, i.e. the
  internal objects of the non linear solver (residual, jacobian, etc.) and
  the local variables that `MFront` itself adds (stiffness tensor, Hill
  tensors, variables of the bricks, intermediate values of the Runge-Kutta
  algorithms, etc.). By default, this is the case, except in the `5.2.0`
  compatibility mode. This option has no effect on user defined non linear
  solvers.
- `use_final_state_as_initial_estimate` (boolean, `true` by default,
  `false` with the `5.2.0` compatibility mode), which states if the
  resolution of the implicit system can start from the state variables
  given by the calling solver at the end of the time step, if the calling
  solver requests it. This option only affects implicit schemes. See
  <https://thelfer.github.io/tfel/web/implicit-dsl.html> for details.

## Example

~~~~{.cpp}
@DSL Implicit;
~~~~

