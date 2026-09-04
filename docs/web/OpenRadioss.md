---
title: MFront interface for OpenRadioss
author: Fernando Oleo Blanco, Thomas Helfer
date: September 4, 2026
lang: en-EN
numbersections: true
link-citations: true
colorlinks: true
---

\newcommand{\tenseur}[1]{\underline{#1}}
\newcommand{\tenseurq}[1]{\underline{\mathbf{#1}}}

This page describes the `OpenRadioss` interface of `MFront`, which
generates user material laws for the OpenRadioss explicit solver
through the `USER99` bridge of the OpenRadioss `userlib` SDK
(`/MAT/USER1i` cards, `i` in `1..99`).

The interface is selected with:

~~~~{.cpp}
@Interface OpenRadioss;
~~~~

# Supported behaviours

- **Small strain behaviours** (`Default` DSL, implicit DSLs, explicit
  DSLs, ...), isotropic or orthotropic.
- **Finite strain behaviours** (`DefaultFiniteStrain` DSL), isotropic
  or orthotropic.

Only the `Tridimensional` modelling hypothesis is supported. The
temperature must be the first external state variable, and no other
external state variable is supported (explicit dynamics feeds a single
temperature value).

Behaviour formulations not covered above (e.g. plane stress) are
rejected at compile time of the `.mfront` file.

# Building a behaviour and the user library

The interface generates three source files (`lecmuser01.f`,
`luser01.f` and `luser01-interface.cxx`) plus the generic-behaviour
sources. A complete build of the dynamic user library
(`libraduser_linux64.so`) is performed by the SDK script:

~~~~{.bash}
mfront --build --interface=OpenRadioss MyBehaviour.mfront
cd src
# build the behaviour objects (mfront's Makefile.mfront builds all
# sources; the Fortran files need the SDK include path)
...
# then link the dynamic user library
$RAD_USERLIB_SDK_PATH/$RAD_USERLIB_ARCH/build_userlib.bash \
  starter=lecmuser01.f engine=luser01.f library=mfront.a \
  link_flags="$(tfel-config --library-path) -lMFrontProfiling \
  -lTFELMaterial -lTFELMath -lTFELUtilities -lTFELException \
  -lTFELNUMODIS"
~~~~

`FC` must point to a Fortran compiler (e.g. `gfortran`); the `FFLAGS`
support added to `mfront`'s generated Makefiles handles the `.f`
sources when using `mfront --build`.

Set `RAD_USERLIB_LIBPATH` (or run the solver from the library
directory) so the starter finds `libraduser_linux64.so`.

# Material properties: the /MAT/USER1i card

The material properties of the behaviour are read by the starter from
the `/MAT/USER1i` card, after the density line, as a list-directed
Fortran `READ`: values may be separated by blanks or one per line, and
may span several records.

The number of values and their order are fixed by the behaviour
declaration (`@MaterialProperty` blocks, in declaration order). If the
card provides fewer values than expected, the starter stops with an
explicit error listing the expected properties (glossary names) in
order. Properties declared as `@Parameter` in the behaviour are *not*
read from the card; their default value is baked into the library.

The initial stiffness (`STIFINT`) and the reference wave speed are
computed automatically from the elastic properties:

- isotropic laws: the longitudinal modulus \(\lambda + 2\mu\) from
  YoungModulus/PoissonRatio or BulkModulus/ShearModulus;
- orthotropic laws: `MAX(E1, E2, E3)`, so that the engine's stable
  time step reflects the stiffest material direction (the same
  conservative choice as the native orthotropic laws).

A purely deviatoric hyperelastic law without any volumetric property
falls back on three times the shear modulus, with a warning.

# Element formulation (Ismstr) recommendations

`Ismstr` selects the strain measure the element computes and hands to
the material law (see the OpenRadioss Reference Guide, `/PROP/TYPE14`
and `/PROP/SOLID`):

- `Ismstr = 1`: small strain (engineering) from time = 0, in a
  corotational frame. Recommended for **small strain laws**.
- `Ismstr = 2`, `4` (default): full geometric nonlinearities; the
  element may auto-switch formulations. User laws show degraded
  agreement under the auto-switching flag; set `Ismstr` explicitly.
- `Ismstr = 10`, `12`: Lagrange-type total strain. The engine exports
  the deformation gradient `F` (USERBUF `FPS` fields) to user laws.
  **Required for finite strain behaviours**; for any other flag `F`
  is filled with zeros and the interface aborts with an explicit
  error.

# Volumetric response and the `@OpenRadiossVolumetricCorrection` keyword

Native Radioss solid laws never integrate volumetric strain: the
pressure is applied from the density ratio,
\(\sigma \leftarrow \sigma - K\,(J-1)\,I\). To match this behaviour
(and avoid the pressure divergence beyond moderate stretches), the
interface replaces the hydrostatic part of the stress returned by the
behaviour by the density-based pressure. This is the **default
policy** (`native`).

A behaviour may opt out and keep its own compressibility with:

~~~~{.cpp}
@OpenRadiossVolumetricCorrection behaviour;
~~~~

- `native` (default): the law's hydrostatic stress is replaced by
  \(-K\,(J-1)\), with \(K\) computed from the elastic properties
  (Voigt average of the stiffness matrix for orthotropic laws). Use
  this for incompressible or nearly incompressible laws and for
  native-parity comparisons of J2-type laws.
- `behaviour`: the law's own hydrostatic stress is returned as-is.
  Use this for compressible hyperelastic laws whose volumetric energy
  is deliberately not \(K\,(J-1)^2/2\). Note that the engine still
  applies its own density-based pressure *on top of the material
  stress* for the internal energy bookkeeping, exactly as it does for
  native laws.

# Several user materials in one model: `@OpenRadiossMaterialNumber`

By default the interface generates the `USER1` material law (files
`lecmuser01.f`/`luser01.f`). To define **several** MFront behaviours in
one dynamic user library — and select them independently through
several `/MAT/USER1i` cards in the same model — give each behaviour a
distinct material number:

~~~~{.cpp}
@OpenRadiossMaterialNumber 7;
~~~~

The number (an integer in `[1:99]`) selects the generated law number:
behaviour `ElasticN7` with `@OpenRadiossMaterialNumber 7` generates
`lecmuser07.f`, `luser07.f`, `luser07-interface.cxx` and the C symbol
`openradioss_luser07_interface`, and is driven by a `/MAT/USER07`
card. Building the user library then links all the behaviours together
(pass all the generated starter and engine files to
`build_userlib.bash`):

~~~~{.bash}
build_userlib.bash starter="lecmuser07.f lecmuser12.f" \
  engine="luser07.f luser12.f" library=mfront.a ...
~~~~

Each `/MAT/USER1i` card in the deck dispatches to the routine with the
matching number `i`. Numbers must be unique within a library: if two
behaviours declare the same number and are generated in the same
directory, `mfront` fails at generation time with an explicit error
(the second generation would otherwise silently overwrite the first
behaviour's sources). Generating each behaviour in its own directory
and linking the results together also works, in which case duplicate
numbers are reported as duplicate symbols by the linker.

# Failure and erosion

State variables drive the failure-model data and element deletion:

- `EquivalentPlasticStrain` / `EquivalentViscoplasticStrain` (or a
  state variable named `p`): feeds `USERBUF%DPLA` (incremental) and
  `PLA` (accumulated), consumed by Radioss failure models.
- `YieldStrength` / `YieldStress`: feeds `SIGY` (HEPH hourglass
  treatment). Laws without it get `SIGY = 1e30`.
- `Broken` (non-zero): the element is deleted (`OFF = 0`).
- `Damage` (reaches 1): the element is deleted (`OFF = 0`).

# Known limitations

- **Orthotropic elements under finite rotation** (`/PROP/TYPE6`,
  `ISORTH = 1`): the engine delivers strain increments and old stress
  in the element's orthotropic local frame, which rotates with the
  element. The interface self-accumulates the strain increments, which
  is only valid in a fixed frame; orthotropic results therefore
  diverge under finite rotation (isotropic laws are unaffected). Until
  frame-objective accumulation is implemented, prefer placing the
  orthotropy inside the law (e.g. a Hill tensor on an isotropic
  element) or keep the element frame fixed.
- **Temperature**: passed through as-is. Without `/HEAT` (or an
  adiabatic treatment) the engine passes `T = 0`; a one-time warning
  is emitted. `T = 0` may be legitimate (Celsius users).
- **Performance**: the integration algorithm dominates the law cost.
  Implicit Newton is ~6x slower than a native radial return,
  Runge-Kutta rk54 ~3x, and a one-pass closed-form return written in
  the `Default` DSL ~1.4x.

# Diagnostics

- The behaviour integration is sub-stepped (up to ~100 sub-steps) when
  it fails or requests a smaller time step; persistent failure
  terminates the run through the engine's `ARRET(2)` error machinery,
  after printing the state (gradients, stresses, time step) on
  stderr.
- A NaN stress returned by the behaviour is detected and aborts the
  run with the element id and cycle number.
- Compiled with `-DMFRONT_OR_DEBUG`, the wrapper dumps every
  integration attempt (gradients, stresses, state variables, `rdt`)
  to stderr with full precision.
