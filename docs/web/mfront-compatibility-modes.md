---
title: Compatibility modes in `MFront`
author: Thomas Helfer
date: 10/11/2026
lang: en-EN
link-citations: true
colorlinks: true
figPrefixTemplate: "$$i$$"
tblPrefixTemplate: "$$i$$"
secPrefixTemplate: "$$i$$"
eqnPrefixTemplate: "($$i$$)"
---

`MFront` generates assets which are used in studies that must remain
reproducible for many years. A development which does not fix an
explicit bug but changes the results of the generated code or the
behaviour of `MFront` itself, such as a new default value of an option
or a new default behaviour of a working keyword, is therefore handled
by a compatibility mode: the new behaviour is used by default from a
given version on, whereas users who need the previous one can restore
it by selecting an older compatibility mode. This policy is stated in
the
[coding guidelines](coding-guidelines.html#backward-compatibility).

The two developments which motivated this mechanism are the use of
more accurate and up-to-date values of the physical constants and the
evolution of the `PowellDogLeg` algorithms to a more robust and
classical version. Those evolutions do not correct bugs: they change
the default behaviour of `MFront` and the results of the generated
code for the better.

Compatibility modes are a version number: the mode associated with a
change is the version in which this change becomes the default. Such
evolutions of the default behaviour shall only be introduced on major
versions. The `future` compatibility mode allows testing them, or
anticipating them, before they become the default.

The way the compatibility modes are implemented in the `TFEL`
libraries is described in
[this page](tfel-compatibility-modes.html).

# Available compatibility modes

| Compatibility mode | Description |
|---|---|
| `5.2.0` | Values and behaviours of Version 5.2. First version supporting compatibility modes. |
| `6.0.0` | Values and behaviours of Version 6.0, which are used by default. |
| `future` | Values and behaviours of the next major version. |

A compatibility mode is a version: a mode will be added for each
version introducing a change of the default behaviour.

The `6.0.0` mode differs from the `5.2.0` mode by:

- the [values of the physical constants](physical-constants.html), which
  are the `CODATA` 2022 values with all their published digits,
- the `PowellDogLeg` algorithms, which implement the
  [classical trust region method](behaviours.html),
- the default value of the `declare_uninitialized_internal_solver_objects`
  option: the internal objects of the non linear solver and the local
  variables added by `MFront` itself, which are computed before being used,
  are no longer set to zero,
- the default value of the
  `@PerturbationValueForNumericalJacobianComputation` keyword, which is
  \(10^{-8}\) rather than one tenth of the convergence criterion, and the
  default value of the `@JacobianComparisonCriterion` keyword, which is
  \(10^{-6}\) rather than the convergence criterion,
- the computation of the numerical jacobian in implicit schemes, which
  uses the inverse of the perturbation rather than a division for each
  component, as this is faster,
- the default values of the `@Epsilon` and `@Theta` keywords in implicit
  schemes, including the isotropic domain specific languages such as
  `IsotropicMisesCreep`, which are \(10^{-12}\) rather than \(10^{-8}\)
  and \(1\) rather than \(0.5\) respectively,
- the optimisation flags used by `mfront --obuild` (`-O3` instead of `-O2`,
  for instance), as described [below](#optimisation-flags).

## Default compatibility mode

By default, no compatibility mode is declared: the generated code uses
the greatest compatibility mode known by `MFront`, that is to say the
mode of the current version (`6.0.0` in Version 6.0). A default mode
can be declared globally, for all the files treated by a run of the
tool, using the `--default-compatibility-mode` command line argument, as
explained below.

Declaring a compatibility mode makes the results of the generated code
independent of the version of the `TFEL` libraries used to compile it
(except for the `future` compatibility mode): the generated code uses
the entities of the mode it asks for, whatever this version is, as
described [in the next section](#effect-on-the-generated-code).
Declaring the `5.2.0` mode thus restores the results that Version 5.2
gives by default.

# Setting the compatibility mode

## Globally: the `--default-compatibility-mode` argument

The `--default-compatibility-mode` argument declares a compatibility mode for
all the files treated by a run of the tool. It is supported by `mfront`,
`mfront-doc` and `mfront-query`, but only `mfront` generates code:

~~~~{.bash}
$ mfront --obuild --interface=generic --default-compatibility-mode=5.2.0 *.mfront
~~~~

The accepted values are a version, such as `5.2.0` or `5.3.1`, or the
`future` mode. A version which is not itself a known compatibility mode
is associated with the greatest known compatibility mode which does not
exceed it, which is reported by a warning: requesting `5.3.0` gives the
`5.2.0` mode. A version strictly lower than `5.2.0` is rejected.

> **Note**
>
> The default compatibility mode does not take precedence over
> the `compatibility_mode` `DSL` option, see below.

## For a given file: the `compatibility_mode` `DSL` option

The compatibility mode of a single file is set by the
`compatibility_mode` option of the domain specific language, which is
available for all `DSL`s. This option has precedence over the default
compatibility mode.

It can be defined in the `MFront` file itself, using the `@DSL`
keyword, as in the following behaviour:

~~~~{.cxx}
// Norton.mfront
@DSL Default{
  compatibility_mode : "5.2.0"
};
~~~~

The name of the domain specific language follows the `@DSL` keyword:
`Default` for a behaviour, `DefaultModel` for a model, `MaterialProperty`
for a material property, and so on.

It can also be defined on the command line, using the `--dsl-option`
argument, or one of its variants `--behaviour-dsl-option`,
`--material-property-dsl-option` and `--model-dsl-option`:

~~~~{.bash}
$ mfront --obuild --interface=generic --dsl-option=compatibility_mode:\"5.2.0\" Norton.mfront
~~~~

As for any option expecting a string value, special care must be taken
with the quotes.

Finally, it can be defined in the configuration file passed with the
`--configuration-file` argument, in the `dsl_options` section or in one
of the sections dedicated to a kind of material knowledge:

~~~~{.json}
dsl_options : {
  compatibility_mode : "5.2.0"
}
~~~~

As any `DSL` option, this option is listed by the `--list-dsl-options`
argument:

~~~~{.bash}
$ mfront --list-dsl-options=DefaultModel
- disable_runtime_checks        : boolean stating if interfaces shall remove as much runtime checks as possible. ...
...
- compatibility_mode            : string giving the version to which the MFront file shall comply.
...
~~~~

> **Note**
>
> To supersede the compatibility mode declared in a file from the command
> line, use the standard `--dsl-option` argument as follows:
>
> ~~~~{.bash}
> $ mfront --dsl-option=compatibility_mode:\"6.0.0\" ...
> ~~~~

## For the files called by another file {#called-files}

The compatibility mode of a file is transmitted to the other `MFront`
files it calls, such as a material property, a model or a behaviour, and
to the files that those files call. The compatibility mode of a called
file is thus, by order of precedence:

- the one given on the command line, or in a configuration file, by the
  `compatibility_mode` option,
- the one declared by the called file itself,
- the one of the calling file,
- the one given by the `--default-compatibility-mode` argument.

The names of the sources generated from a file do not depend on its
compatibility mode. A file which does not declare its mode can thus not be
shared by files using different ones:

- `mfront` reports an error if those files are treated by the same command,
- `mfront` reports a warning if those files are treated by successive
  commands in the same directory, since the sources generated by the first
  command are replaced. This warning is based on the sources listed in the
  `src/targets.lst` file: it does not concern the files which only generate
  headers, such as the ones using the `Model` domain specific language. It
  is also reported once when the compatibility mode of a file has been
  changed on purpose.

There are two solutions:

- the shared file declares its compatibility mode, which is then used by all
  the files which call it,
- the files using different modes are treated in separate directories.

# Effect on the generated code

When a compatibility mode is declared, the generated code only refers to
the entities of this mode: those are duplicated, one copy per mode, in
the `TFEL` libraries, as described in
[this page](tfel-compatibility-modes.html). The results it gives do not
depend on the version of the `TFEL` libraries used to compile it, except
for bug fixes. When no compatibility mode is declared, the generated
code refers to the entities of the greatest compatibility mode known by
`MFront`, that is to say the mode of the current version, and follows
therefore the current behaviour of that version.

The code blocks of a file are not modified: a code block which uses
`tfel::PhysicalConstants` or `tfel::constants` explicitly gets the
values of the current version, whatever the mode of the file. The
`PhysicalConstants` alias described below follows this mode.

For instance, the alias giving access to the physical constants in the
generated code is:

~~~~{.cxx}
// no compatibility mode declared, in Version 6.0, or compatibility mode 6.0.0
using PhysicalConstants [[maybe_unused]] =
    tfel::v6_0_0::PhysicalConstants<NumericType, false>;
~~~~

~~~~{.cxx}
// compatibility mode 5.2.0
using PhysicalConstants [[maybe_unused]] =
    tfel::v5_2_0::PhysicalConstants<NumericType, false>;
~~~~

~~~~{.cxx}
// future compatibility mode
using PhysicalConstants [[maybe_unused]] =
    tfel::future::PhysicalConstants<NumericType, false>;
~~~~

For an asset which uses quantities (`@UseQt`), the second template
argument of the alias is `use_qt` instead of `false`.

The physical constants used in the formulas given as strings, for
instance in the options of a brick, such as `Cste::R` in
`"A * exp(-Q / (Cste::R * T))"`, are also those of the compatibility mode
of the file.

The Powell dog leg solvers are also versioned. A behaviour using the
`PowellDogLeg_NewtonRaphson` or
`PowellDogLeg_NewtonRaphson_NumericalJacobian` algorithm inherits from:

~~~~{.cxx}
// no compatibility mode declared, in Version 6.0, or compatibility mode 6.0.0
tfel::math::v6_0_0::TinyPowellDogLegNewtonRaphsonSolver<...>
~~~~

~~~~{.cxx}
// compatibility mode 5.2.0
tfel::math::v5_2_0::TinyPowellDogLegNewtonRaphsonSolver<...>
~~~~

~~~~{.cxx}
// future compatibility mode
tfel::math::future::TinyPowellDogLegNewtonRaphsonSolver<...>
~~~~

A behaviour using the `PowellDogLeg_Broyden` algorithm inherits from the
`TinyPowellDogLegBroydenSolver` class of the same namespaces.

The physical constants and the Powell dog leg solvers are, at the time
of writing, the only entities of the `TFEL` libraries whose behaviour is
subject to a compatibility mode. Any other entity, such as a brick or
another non linear solver, shall be treated in the same way: the code
generated for an asset which declares a compatibility mode uses the
implementation designated by this mode.

# Optimisation flags {#optimisation-flags}

When a compatibility mode is declared, the sources generated from the file
are compiled by `mfront --obuild` with the optimisation flags of this mode,
whatever the generator (`make` or `cmake`). Those flags are given by the
`--compatibility-mode` option of `tfel-config`:

~~~~{.bash}
$ tfel-config --oflags --compatibility-mode=5.2.0
~~~~

The mode of each source is saved in the `src/targets.lst` file, so that the
libraries can be built by another call to `mfront`.

The following points shall be noted:

- With the `make` generator, the flags given by the `CXXFLAGS` environment
  variable or by a configuration file replace those flags. This is the case
  of the configuration files of the `generic-parallel` interface delivered
  with `TFEL`, which use `-O3` in all the modes.
- The `octave` interface, which calls the `mkoctfile` command, uses the flags
  of the current version in all the modes.
- The projects which do not use `mfront --obuild` must pass the
  `--compatibility-mode` option to `tfel-config` themselves.
- If a library gathers files using different modes, a template function of
  `TFEL` used by several of them may be compiled with the flags of any of
  those modes, as the linker only keeps one instance of it. The
  `--default-compatibility-mode` argument ensures that no file of a library
  is forgotten.

# Knowing the compatibility mode of an asset

When a compatibility mode is declared for an asset, it is recorded in
the generated code as an exported string symbol, whose name is the name
of the entry point suffixed by `_compatibility_mode`:

~~~~{.cxx}
MFRONT_EXPORT_SYMBOL(const char*, Norton_compatibility_mode, "5.2.0");
~~~~

This symbol is generated whatever the way the mode has been declared, by
the `compatibility_mode` option of the `DSL` of the file, by the file which
calls it or by the `--default-compatibility-mode` argument: it is not
generated when no compatibility mode is declared. The `ExternalLibraryManager` class of the
`TFEL/System` library returns it:

~~~~{.cxx}
auto& elms =
    tfel::system::ExternalLibraryManager::getExternalLibraryManager();
std::cout << elms.getCompatibilityMode("libBehaviour.so", "Norton")
          << '\n';
~~~~

~~~~{.python}
>>> import tfel.system
>>> m = tfel.system.ExternalLibraryManager.getExternalLibraryManager()
>>> m.getCompatibilityMode("libBehaviour.so", "Norton")
'5.2.0'
~~~~

An empty string is returned when no compatibility mode is declared for
the asset: it then uses the greatest compatibility mode known by the
version of `MFront` which generated it.

The `compatibility_mode` attribute of a behaviour is reported by the
`--attributes` query of `mfront-query`, which lists the names of the
attributes of a behaviour, when a compatibility mode is declared, by the
file or by the `--default-compatibility-mode` argument:

~~~~{.bash}
$ mfront-query --attributes Norton.mfront
automatic_declaration_of_the_temperature_as_first_external_state_variable
compatibility_mode use_stress_update_algorithm ...
~~~~

# The `future` compatibility mode

The `future` compatibility mode introduces changes which shall be the
default of the next major version. It allows users to test them in
advance and to prepare their assets, whereas the values and the
behaviours of the current version are left unchanged.

An asset generated with the `future` mode is thus expected to behave in
the same way as the same asset generated with the version which will
make those changes the default. This is the reason why the code
generated in the `future` mode refers to the constants of the next major
version, `tfel::future::PhysicalConstants`, and not to those of the
current version.

The `future` mode is by nature unstable: new changes can be added to it
until the corresponding major version is released. As long as no such
change has been introduced, it gives the same results as the mode of the
current version: this is the case in Version 6.0, where the `future` and
`6.0.0` modes are equivalent.

# Adding a new compatibility mode

A development which changes the default behaviour of `MFront` or the
results of the code it generates, without fixing an explicit bug, shall
be gated by the compatibility mode of the file it compiles. Such a
development proceeds as follows:

1. Determine the version which shall make the new behaviour the
   default. If the development of this version has not started yet, the
   change is added to the `future` mode only.
2. When the development of this version starts, declare its mode in
   `MFront`, if this is not already done, in
   `mfront/include/MFront/CompatibilityMode.hxx`, by adding a new
   version and inserting it in the `known_compatibility_modes` array.
   This mode is then the default one:

   ~~~~{.cxx}
   static inline constexpr auto v6_0_0 =
       Version{.major = 6, .minor = 0, .patch = 0};
   ~~~~

   The name of the version in this array is the name of the `C++`
   namespace used by the versioned entities of the `TFEL` libraries, as
   described in the
   [corresponding section](tfel-compatibility-modes.html#adding-a-new-compatibility-mode).

3. Use the compatibility mode in the code generator, using the
   `getEffectiveCompatibilityMode` function, which returns the mode
   declared by the material knowledge description or, if it declares
   none, the greatest known compatibility mode, that is to say the mode
   of the current version. An asset which declares no mode thus has the
   behaviour of the current version. A change which becomes the default
   in Version 6.0 is gated as follows:

   ~~~~{.cxx}
   const auto v = getEffectiveCompatibilityMode(d);
   if (v > CompatibilityMode::v5_2_0) {
     // new behaviour: `6.0.0` and `future` modes, or no mode in Version 6.0
   } else {
     // previous behaviour: `5.2.0` mode
   }
   ~~~~

   This comparison is meant for the changes of the code generator
   itself. A versioned entity of the `TFEL` libraries is selected by one
   explicit branch per mode (`v == CompatibilityMode::future`,
   `v == CompatibilityMode::v6_0_0`, ...), as in the
   `writePhysicalConstantsAlias` function, so that the code generated in
   a given mode keeps naming the entities of this mode.

4. Test both behaviours: a test behaviour, or model, or material
   property, generated with each mode, and an `MTest` file checking the
   results it gives, as the `PhysicalConstants_v5_2_0` and
   `PhysicalConstants_v6_0_0` test models do.
5. If the change affects the `TFEL` libraries, follow the checklist of
   the
   [corresponding section](tfel-compatibility-modes.html#adding-a-new-compatibility-mode).
6. Describe the change in the release notes of the version which
   introduces it, in the section describing the compatibility modes.

The unit test `CompatibilityModeTest` checks the behaviour of the
`CompatibilityMode` structure: a new mode shall be added to this test.

# See also

- [Compatibility modes in the `TFEL` libraries](tfel-compatibility-modes.html)
- [Coding guidelines](coding-guidelines.html#backward-compatibility)
- [Options common to all `DSL`s](Default-keywords.html#options-common-to-all-dsls)
