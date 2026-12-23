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
(`/MAT/USER<NN>` cards, `NN` in `1..99`).

The interface is selected with:

~~~~{.cpp}
@Interface OpenRadioss;
~~~~

The interface is not built by default: TFEL must be configured with
`-Denable-openradioss=ON`. Otherwise `mfront` reports that no
interface named `OpenRadioss` is available.

The intended audience of this page is a user who wants to run an
MFront behaviour inside OpenRadioss: it covers what the interface
generates, the complete build procedure, the deck conventions
(`/MAT/USER<NN>` and `/PROP` cards), the OpenRadioss-specific keywords,
how failure/erosion and temperature are wired, how equations of state
(`/EOS/...` cards) relate to user materials, how to debug a failing
run, and the limitations established by extensive single-element
testing (the full analysis notes also live in the interface source,
`mfront/src/OpenRadiossInterface.cxx`).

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

# Step by step: from a behaviour file to a running model

This section walks through the complete workflow. Environment
variables used throughout:

| Variable            | Meaning (typical value)                                  |
|---------------------|----------------------------------------------------------|
| `RAD_USERLIB_SDK_PATH` | OpenRadioss SDK path (`$OPENRADIOSS_PATH/Tools/userlib_sdk/userlib_sdk`) |
| `RAD_USERLIB_ARCH`  | SDK platform (`linux64_gfortran`)                        |
| `FC`                | Fortran compiler (`gfortran`)                            |
| `RAD_CFG_PATH`      | Solver keyword database (`$OPENRADIOSS_PATH/hm_cfg_files`) |
| `RAD_USERLIB_LIBPATH` | directory holding the built `libraduser_linux64.so` (optional; see below) |

## 1. Environment

~~~~{.bash}
export OPENRADIOSS_PATH=/path/to/OpenRadioss
export RAD_USERLIB_SDK_PATH=$OPENRADIOSS_PATH/Tools/userlib_sdk/userlib_sdk
export RAD_USERLIB_ARCH=linux64_gfortran
export FC=gfortran
export LD_LIBRARY_PATH=$OPENRADIOSS_PATH/extlib/h3d/lib/linux64:\
$OPENRADIOSS_PATH/extlib/hm_reader/linux64/:$LD_LIBRARY_PATH
~~~~

## 2. Generate the behaviour sources

~~~~{.bash}
mfront --build --interface=OpenRadioss MyBehaviour.mfront
~~~~

This generates, in `src/`:

- the generic behaviour sources (`MyBehaviour.cxx` and
  `<Library>MyBehaviour-OpenRadioss.cxx`, where `<Library>` is the
  value of `@Library`, empty when it is not set) and the header
  `include/MFront/GenericBehaviour/<Library>MyBehaviour-OpenRadioss.hxx`;
- `lecmuserNN.f` — starter-side: reads the material properties from
  the deck, declares the number of material properties (`NUPARAM`)
  and user variables (`NUVAR`), and computes the initial stiffness;
- `luserNN.f` — engine-side routine integrating the behaviour for all
  elements of a group;
- `luserNN-interface.cxx` — C++ wrapper calling the generated
  behaviour through the generic-behaviour API.

`mfront --build` also tries to compile everything with the generated
`Makefile.mfront`. The Fortran sources need the SDK Fortran modules
(`law_user.mod`, `law_userso.mod`, ...) found through
`-fintrinsic-modules-path`, which the generated Makefile does not
know; if that build step fails, the sources are still complete and
the explicit build below is the reliable path.

## 3. Build the dynamic user library

~~~~{.bash}
cd src
# compile the Fortran side against the SDK modules
gfortran -fintrinsic-modules-path $RAD_USERLIB_SDK_PATH/$RAD_USERLIB_ARCH \
  -fPIC -O2 -fopenmp -DMYREAL8 -DR8 -ffixed-line-length-132 \
  -c lecmuser01.f luser01.f
# compile the C++ side
g++ -fPIC -O2 -c MyBehaviour.cxx MyBehaviour-OpenRadioss.cxx \
    luser01-interface.cxx -I ../include
# bundle and link through the SDK script
ar -rs mfront.a *.o
$RAD_USERLIB_SDK_PATH/$RAD_USERLIB_ARCH/build_userlib.bash \
  starter=lecmuser01.f engine=luser01.f library=mfront.a \
  link_flags="$(tfel-config --library-path) -lMFrontProfiling \
  -lTFELMaterial -lTFELMath -lTFELUtilities -lTFELException \
  -lTFELNUMODIS"
cp libraduser_linux64.so ..
~~~~

(With `@Library MyLib;` set, `MyBehaviour-OpenRadioss.cxx` above is
named `MyLibMyBehaviour-OpenRadioss.cxx`, as described in §2.)

Notes:

- `FC` must point at a Fortran compiler (e.g. `gfortran`); the
  generated `Makefile.mfront` falls back to `gfortran` when `FC` is
  neither set in the environment nor passed to `make`, and supports
  `FFLAGS` plus `%.f`/`%.f90` rules. `FFLAGS` only receives `-I`
  include paths: the C++ flags from
  `tfel-config --cppflags --compiler-flags` (e.g. `-std=c++20`) are
  never forwarded to the Fortran compiler. When a library contains
  Fortran sources, the generated link rule uses `$(FC)` so the Fortran
  runtime of the selected compiler (e.g. `gfortran`, `flang` or `ifx`)
  is brought in without hard-coding a runtime library name.
- The `-DMYREAL8 -DR8` flags (double precision) and the `-fopenmp`
  flag must match the solver build; the SDK script sets them.
- The `TFELNUMODIS` library is required by the generated behaviour
  code.

## 4. Tell the solvers where the library is

The starter resolves `libraduser_linux64.so` by trying, in order:
`$RAD_USERLIB_LIBPATH`, the current working directory, then
`LD_LIBRARY_PATH`. Either export
`RAD_USERLIB_LIBPATH=/directory/holding/the/library` or run the
starter/engine from the library directory.

## 5. Run

~~~~{.bash}
starter_linux64_gf -i mymodel_0000.rad -np 1
engine_linux64_gf -nt 4 -i mymodel_0001.rad
~~~~

The engine's `/RUN` root name must match the starter root name (the
restart file `<root>_0000_0001.rst` must be visible to the engine).

# Material properties: the /MAT/USER<NN> card

The card carries the reference density on its own line, then the
material property values:

~~~~{.text}
/MAT/USER07/1
MyBehaviourTitle
#              RHO_I
              7.8E-9
#                  E                 nu
              210000.                 .3
~~~~

The properties are read by the starter as a list-directed Fortran
`READ`: values may be separated by blanks or one per line, and may
span several records.

The number of values and their order are fixed by the behaviour
declaration (`@MaterialProperty` blocks, in declaration order). If the
card provides fewer values than expected, the starter stops with an
explicit error listing the expected properties (glossary names) in
order. Properties declared as `@Parameter` in the behaviour are *not*
read from the card; their default value is baked into the library.

Units: MFront quantities (`@UseQt`) are converted to plain doubles;
the values on the card must be in the **model's unit system** (the
one declared in `/BEGIN`), not in SI units. All the constants of the
behaviour — properties and parameters alike — are expressed in the
model units.

The initial stiffness (`STIFINT`, used by the engine for the initial
time step estimate) and the reference wave speed are computed
automatically from the elastic properties:

- isotropic laws: the longitudinal modulus \(\lambda + 2\mu\) from
  YoungModulus/PoissonRatio or BulkModulus/ShearModulus;
- orthotropic laws: `MAX(E1, E2, E3)`, matching the initial-stiffness
  estimate used by the native orthotropic laws. This is not a strict
  upper bound on the longitudinal stiffness `C11` for positive Poisson
  ratios; use `MAX(C11, C22, C33)` (or a smaller time step) if a strict
  bound is required.

A purely deviatoric hyperelastic law without any volumetric property
falls back on three times the shear modulus (for the initial
stiffness / wave speed), with a warning. Note that the effective bulk
modulus handed to the `native` volumetric correction then defaults to
the shear modulus \(G\) — an arbitrary choice for a law with no
volumetric stiffness; such laws should use the `behaviour` correction
policy (or no correction) so their pressure is not silently built
from \(G\). If no
elastic property can be found at all, the generation fails for
small strain behaviours (the wave speed is mandatory) and falls back
on a zero stiffness with a warning for finite strain behaviours.

The engine's dynamic wave speed (`SOUNDSP`) is taken from the
behaviour's `@SpeedOfSound` computation when it is defined (as a
function of the current deformation), and from the reference modulus
otherwise — mirroring how the native laws handle stiffness growth.

# Element formulation (Ismstr) recommendations

`Ismstr` selects the strain measure the element computes and hands to
the material law (see the OpenRadioss Reference Guide, `/PROP/TYPE14`
and `/PROP/SOLID`).

It is a **property-card parameter**: the interface never reads it and
cannot see it, it only reacts to what the element delivers. On
`/PROP/TYPE14` `Ismstr` is the second field of the `Isolid Ismstr ...`
line of the card, and `Ismstr = 0` means "use the value defined in
`/DEF_SOLID`", whose default is `4` — so a card that leaves it unset
silently runs with `4`.

## The values the card offers

| `Ismstr` | As the card describes it | Implication for a user law |
|---|---|---|
| `0` | default: use the `/DEF_SOLID` value (itself `4`) | don't rely on it — set the flag explicitly |
| `1` | small strain from time = 0 | engineering strain and stress in a corotational frame. **Recommended for small strain laws** |
| `2` | full geometric nonlinearities, with a possible small-strain formulation under `/DT/BRICK/CST` | usable, but user laws show degraded agreement while the auto-switch is active; only interesting together with `/DT/BRICK/CST` |
| `3` | simplified small strain from time = 0 (non-objective formulation) | engineering strain, without objectivity. Accepted, but never exercised by our tests |
| `4` | full geometric nonlinearities (`/DT/BRICK/CST` has no effect) | the solver default; fine for small strain laws once the volumetric correction is in place, but the **fragile path** for user laws (see the limitations below) |
| `10` | Lagrange type total strain | total strain and Cauchy stress, and **the deformation gradient `F` is exported to user laws** — **required for finite strain laws** |
| `11`, `12` | engine-side variants of the total-strain formulation, *not offered* by `/PROP/TYPE14` or `/DEF_SOLID` | `12` is accepted by the starter but does **not** work with user laws, see below |

The strains and stresses seen by the law are engineering quantities for
`1` and `3` (and for `2`/`12` once the element has switched to small
strain); they are true strains and Cauchy stresses otherwise.

## Finite strain laws need `Ismstr = 10`, and only `10`

A finite strain behaviour reads the deformation gradient from the
`USERBUF%FPSXX..ZZ` channels. The engine fills them for user laws
(`MTN = 99`) **only when `Ismstr = 10`**: in `usermat_solid.F`,
`FPSXX` is assigned under `IF (ISMSTR == 10)` and zeroed by the
`ELSE` branch (`ISMSTR /= 10`) — for every other value, including
`12`.

The generated engine routine therefore checks `F` on the first
integrated element of each call, from cycle 1 on, and stops the run:

~~~~
 ** MFront/OpenRadioss error:
    the deformation gradient (FPS)
    is empty. A total strain element
    formulation is required: set
    Ismstr=10 in the /PROP card.
~~~~

Because that check lives inside the engine's OpenMP element loop and
stops it through the engine's `ARRET(2)`, the process may terminate
with a segmentation fault before the message is flushed to the output.
Either way the run stops, and the remedy is always the same: set
`Ismstr = 10` on the `/PROP` card.

Note that `Ismstr = 12`, although it selects the same Lagrange
total-strain formulation, does **not** satisfy the check: the starter
accepts it, but the deformation gradient stays zero for a user law and
the run stops as above. Neither `11` nor `12` is offered by
`/PROP/TYPE14` or `/DEF_SOLID` anyway.

## Practical summary

- small strain law: set `Ismstr = 1` in the `/PROP` card;
- finite strain law: set `Ismstr = 10`;
- never rely on the inherited value (`0` → `4`): the auto-switching
  default is the fragile path for user laws (see the limitations
  below) — set the flag explicitly;
- `Ismstr = 2` is only interesting together with `/DT/BRICK/CST` (the
  engine option switching locally-unstable elements to small strain,
  with a slight stress discontinuity at the switch).

## What the test suite exercises

The single-element regression decks use `1` (99 decks), `10` (86
decks), `4` (4 decks) and the inherited `0`/`4` (2 decks). The values
`2`, `3`, `11` and `12` are never used, so they are documented here
from the card descriptions and the engine sources rather than from
measurements.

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
@OpenRadiossVolumetricCorrection[OpenRadioss] behaviour;
~~~~

- `native` (default): the law's hydrostatic stress is replaced by
  \(-K\,(J-1)\), with \(K\) computed from the elastic properties: the
  isotropic bulk modulus for isotropic laws, and for orthotropic laws
  the exact effective bulk modulus
  \(K = 1/(s_{11}+s_{22}+s_{33}+2(s_{12}+s_{13}+s_{23}))\) read off
  the inverse compliance matrix. If no positive bulk modulus can be
  computed (missing orthotropic constants or a non-positive
  compliance matrix), the replacement is disabled at run time and the
  law's own pressure is kept, with a warning. Use
  this for incompressible or nearly incompressible laws and for
  native-parity comparisons of J2-type laws.
- `behaviour`: the law's own hydrostatic stress is returned as-is.
  Use this for compressible hyperelastic laws whose volumetric energy
  is deliberately not \(K\,(J-1)^2/2\). Note that the engine still
  applies its own density-based pressure *on top of the material
  stress* for the internal energy bookkeeping, exactly as it does for
  native laws.

**Damage laws MUST use the `behaviour` policy.** The `native`
replacement applies an *undamaged* bulk modulus: the pressure
\(-K\,(J-1)\) is computed from the pristine elastic properties and
added to the degraded stress returned by the law. As the damage grows
the law's own (degraded) hydrostatic stress is discarded and replaced
by an undamaged pressure, so the returned stress stops softening and
can even harden under growing damage. Measured on an isotropic-damage
Hooke law: the lateral Poisson response drifted to an effective
\(\nu\approx0.5\) and the softening deviated by 60% at high damage
before switching to `behaviour`. Any behaviour coupling a damage (or
other stiffness-degrading) internal variable to its stress — the
`IsotropicDamage` stress potential of the `StandardElastoViscoPlasticity`
brick, continuum-damage laws, softening plasticity — must declare:

~~~~{.cpp}
@OpenRadiossVolumetricCorrection[OpenRadioss] behaviour;
~~~~

(The same applies to strongly anisotropic compressibility: the `native`
policy's effective \(K\) misrepresents the material's volumetric
response there and
its pressure replacement is unstable; use `behaviour` or no correction.)

# Equations of state (`/EOS`) and user materials

Radioss can attach an equation of state to a material through the
`/EOS/...` cards (`/EOS/GRUNEISEN`, `/EOS/POLYNOMIAL`,
`/EOS/MURNAGHAN`, `/EOS/TABULATED`, `/EOS/NOBLE-ABEL`, ...). This is
**not** restricted to fluids. For the compatible laws the split is the
standard one for solids under high pressure or shock loading: the
material law computes the **deviatoric** stress only, the EOS computes
the pressure \(P(\mu, E)\) from the compression
\(\mu = \rho/\rho_0 - 1\) and the specific internal energy, and the
engine assembles the total stress \(\sigma \leftarrow \sigma_{dev} -
P\,I\). In `mmain.F` the EOS dispatcher (`eosmain`) runs before the
law (pressure derivatives, sound speed) and after it (updated
pressure, internal energy bookkeeping). The `/EOS` card is linked to
its material by **identifier equality**: the identifier of the
`/EOS/<TYPE>/<id>` card must be the identifier of its `/MAT` card.

The laws that accept an `/EOS` card are those declaring the engine's
`EOS` compatibility: LAW2 (Johnson-Cook), LAW3, LAW4, LAW6, LAW10,
LAW12, LAW36, LAW41, LAW44 (Cowper-Symonds), LAW49, LAW51, LAW97,
LAW102, LAW103, LAW109, LAW131, LAW133, LAW151. When *no* `/EOS` is
attached, these laws apply their own pressure
\(P = K\,(\rho/\rho_0 - 1)\) — which is exactly the treatment this
interface reproduces (see the volumetric correction section).

## User materials cannot be combined with an `/EOS` card

**No user material — `/MAT/USER01` ... `/MAT/USER99`, and likewise the
other user paths (LAW29/30/31, LAW100) — can be given an `/EOS`
card.** This is a Radioss limitation, not an interface choice, and it
applies identically to hand-written user library laws and to
behaviours generated by this interface:

- the starter's user-material reader (`hm_read_mat_user_99.F`) never
  declares the `EOS` compatibility keyword, so the deck consistency
  check (`check_mat_elem_prop_compatibility.F`) rejects the model with
  message 824, *"equation of state ... material type %d is not
  compatible"*;
- the engine's user-law path (`usermat_solid.F`, `MTN = 99`) stores
  the stress returned by the user routine verbatim; it never calls the
  EOS dispatcher and never subtracts an EOS pressure;
- the user library SDK exposes no pressure channel: the
  `ULAWINTBUF` structure carries `RHO0`, `TEMP` and `DVOL`, but no
  pressure, no density ratio and no internal energy
  (see the data channels section).

The pressure of a user material is therefore exactly what the
interface makes of it: the density-based replacement
\(-K\,(J-1)\,I\) (default `native` policy) or the behaviour's own
hydrostatic stress (`@OpenRadiossVolumetricCorrection behaviour`).
Even the engine's energy update driven by the EOS
(\(E_{int} \mathrel{-}= \Delta V\,(P + P_{SH})/2\)) only runs through
`eosmain`, i.e. never for a user law.

## Implementing an EOS inside the behaviour

For an *isothermal* EOS — the pressure is a function of the
compression alone (linear bulk, Murnaghan, Tait, ...) — the whole EOS
can live in the behaviour:

- use a **finite strain** formulation with `Ismstr = 10`, so the law
  receives the deformation gradient and can form \(J = \det F\);
- declare
  `@OpenRadiossVolumetricCorrection[OpenRadioss] behaviour;` so the
  interface does not overwrite the law's hydrostatic stress;
- give the volumetric part of the behaviour's energy the desired EOS
  form instead of the default \(K\,(J-1)^2/2\).

Two limitations of this route:

- **caloric** EOS (Grüneisen, JWL, Tillotson, ...) cannot be
  reproduced faithfully: the specific internal energy is not forwarded
  to the behaviour, and the EOS-driven energy update of the engine
  never runs for user laws (see above);
- the sound speed driving the engine time step is the value the
  behaviour reports through `@SpeedOfSound` (or the interface's
  fallback \(\sqrt{(\lambda+2\mu)/\rho_0}\)), not the EOS derivatives
  \(\partial P/\partial\mu\), \(\partial P/\partial E\) used for
  native `/EOS` laws. For shock-type loading, make sure the reported
  sound speed reflects the EOS stiffness.

Full `/EOS` support for user materials would require changes in
OpenRadioss itself — declare the `EOS` compatibility in the
user-material starter reader, call the EOS dispatcher around the
user-law call, and have the law return the deviatoric stress only. It
cannot be enabled from this interface alone.

# Several user materials in one model: `@OpenRadiossMaterialNumber`

By default the interface generates the `USER1` material law (files
`lecmuser01.f`/`luser01.f`). To define **several** MFront behaviours in
one dynamic user library — and select them independently through
several `/MAT/USER<NN>` cards in the same model — give each behaviour a
distinct material number:

~~~~{.cpp}
@OpenRadiossMaterialNumber[OpenRadioss] 7;
~~~~

The number (an integer in `[1:99]`) selects the generated law number:
behaviour `ElasticN7` with `@OpenRadiossMaterialNumber[OpenRadioss] 7`
generates
`lecmuser07.f`, `luser07.f`, `luser07-interface.cxx` and the C symbol
`openradioss_luser07_interface`, and is driven by a `/MAT/USER07`
card. Building the user library then links all the behaviours together
(pass all the generated starter and engine files to
`build_userlib.bash`):

~~~~{.bash}
build_userlib.bash starter="lecmuser07.f lecmuser12.f" \
  engine="luser07.f luser12.f" library=mfront.a ...
~~~~

Each `/MAT/USER<NN>` card in the deck dispatches to the routine with the
matching number `NN`. Numbers must be unique within a library: if two
behaviours declare the same number and are generated in the same
directory, `mfront` fails at generation time with an explicit error
(the second generation would otherwise silently overwrite the first
behaviour's sources). Generating each behaviour in its own directory
and linking the results together also works, in which case duplicate
numbers are reported as duplicate symbols by the linker.

# Orthotropic behaviours and the rotating element frame: `@OpenRadiossFramePolicy`

When an orthotropic behaviour is used with an orthotropic element
property (`/PROP/TYPE6`, `ISORTH=1`), the engine expresses the strain
increments it hands to the law in the element's orthotropic local
frame (`MREPLOC`/`MROTENSNS` in `usermat_solid.F`), which **rotates
with the element**, and rotates the returned stress back to global
coordinates. The frame itself is exported to the law through
`USERBUF%R11..R33` (columns = material axes in global coordinates);
without `/PROP/TYPE6` it is all zeros and the frame is irrelevant.

The interface then has to decide how tensors the law persists across
calls (accumulated strain, previous deformation gradient, persistent
deformation-gradient state variables) relate to the rotating frame. The
`@OpenRadiossFramePolicy` keyword selects the strategy:

~~~~{.cpp}
@OpenRadiossFramePolicy[OpenRadioss] legacy;     // default
~~~~

- `legacy` (the default): the stored tensors are never re-expressed;
  the law works with the raw sum of the local-frame increments. This
  is bit-exact with all validated baselines and is correct for fixed
  element frames.
- `objective` (experimental, opt-in): the generated routine stores the
  local frame `R` in extra `UVAR` slots and re-expresses the stored
  tensors in the current local frame at each call with
  \(Q = R_{new}^T R_{old}\) (single-sided for two-point tensors such
  as deformation gradients, two-sided for strains). `Q` snaps to the
  identity for PROP-less elements and between equal frames, so the
  extra slots are a safe no-op otherwise.

`objective` is **experimental** because a first validation against the
native orthotropic law (`/MAT/LAW12`) on a rotating-frame shear gate
did not improve agreement: the engine's own accumulated strain for
`ISORTH` elements carries the same non-objective accumulation as the
`legacy` path, and the native law's internal measure is not
reconstructible from the channels exposed to user laws. Until this is
settled engine-side, keep the default for production decks and prefer,
for orthotropic behaviours under finite rotation:

- putting the orthotropy inside the law (a Hill-type anisotropy tensor
  expressed in the global frame), or
- keeping the element frame fixed.

The extra `UVAR` slots required by `objective` are accounted for
automatically in the generated `NUVAR`. Only persistent
`DeformationGradientTensor` variables are rotated; other tensor state
variables are not handled by the current implementation. The keyword is
accepted for isotropic behaviours too, where it has no effect: the frame
transform and the extra slots are only emitted for orthotropic ones.

# Orthotropic initial-stiffness policy: `@OpenRadiossStiffnessPolicy`

The starter uses the material law's `STIFINT` to estimate the initial
stable time step, and the engine uses the law's `SOUNDSP` afterward.
For orthotropic behaviours the native Radioss laws use the largest
Young modulus as a simple estimate. This is the default policy of the
interface and matches the native choice:

~~~~{.cpp}
@OpenRadiossStiffnessPolicy[OpenRadioss] native;   // default
~~~~

`MAX(E1, E2, E3)` is not a strict upper bound on the longitudinal
stiffness `C11` when Poisson coupling is significant. For conservative
time-step estimates, select the strict policy:

~~~~{.cpp}
@OpenRadiossStiffnessPolicy[OpenRadioss] strict;
~~~~

The strict policy computes `MAX(C11, C22, C33)` from the orthotropic
compliance matrix for both `STIFINT` and the reference speed of sound.
It requires `YoungModulus1/2/3` and `PoissonRatio12/23/13`; if those
constants are missing, the native estimate is used with a warning.
The policy has no effect on isotropic behaviours.

# Data channels between the engine and a user law

The complete channel set is the `ULAWINTBUF` structure
(`Tools/userlib_sdk/source/modules/law_userso.F` in the user library
SDK). Everything a law can see or return goes through it:

| direction | fields | meaning |
|---|---|---|
| in | `NCYCLE`, `ID`, `IPTR/IPTS/IPTT` | cycle and element addressing |
| in | `R11..R33` | element's orthotropic local frame (columns = material axes in global coordinates); all zeros without `/PROP/TYPE6` |
| in | `EPSPXX..ZX` | strain rate (current local frame for `ISORTH` elements) |
| in | `EPSXX..ZX` | the engine's own accumulated strain |
| in | `FPSXX..ZZ` (9) | deformation gradient — non-zero only for `Ismstr = 10` |
| in | `UPSXX..XZ` | plastic strain (built-in bookkeeping) |
| in | `DEPSXX..ZX` | strain increment for this call |
| in | `SIGOXX..ZX` | old stress (the engine's `SIGL` local-stress buffer for `ISORTH` elements) |
| in | `RHO0`, `TEMP`, `DVOL` | density, temperature, volumetric strain |
| in/out | `TB`, `BFRAC` | high-explosive burn |
| out | `SIGNXX..ZX`, `SIGVXX..ZX`, `DPLA` | stress, viscous stress, plastic strain increment (failure models consume `DPLA`) |

The `EINT` argument of the generated `LUSER` routine is read-only for
the interface: the engine accumulates the internal-energy work increment
after the user-law call. The interface does not overwrite it.

The `OFF` argument is a double-precision array (`OFF = 1` for active
elements, `OFF = 0` for deleted elements), matching the SDK contract:
`OFF` is declared as `my_real` (i.e. `DOUBLE PRECISION` in the
double-precision build targeted by this interface) in
`Tools/userlib_sdk/source/interface_routines/eng_sigeps99.F`, and the
SDK solid user-law template
(`examples/USER_material_laws_for_solids_and_shells/Solids/luser01.f`)
declares `DOUBLE PRECISION OFF(NEL)`. Killed elements (`OFF = 0`) and
zero or negative time steps are skipped entirely: the interface does not
integrate, post-process or write back their state.

There is **no** user work buffer for solid laws in this SDK (no
scratch space the law can allocate). Therefore:

- **persistent per-element law data** (internal state variables) is
  stored in `UVAR`, sized by `NUVAR`; the interface sets `NUVAR` from
  the behaviour's persistent variables plus the interface slots
  (accumulated strain, interface deformation gradient, and the frame
  slots of the `objective` policy). The starter's `LECMUSER` routine
  declares `NUVAR`;
- **model-level data** is passed through `UPARAM` (`NUPARAM` values
  read by `LECMUSER` from the `/MAT/USER<NN>` card) plus the standard
  table/function mechanisms (`/FUNCT` etc. via the starter).

Anything a law needs beyond these channels must be declared and stored
in the generated starter subroutine.

# Failure and erosion

State variables drive the failure-model data and element deletion:

- `EquivalentPlasticStrain` / `EquivalentViscoplasticStrain` (or a
  state variable named `p`): feeds `USERBUF%DPLA` (incremental) and
  `PLA` (accumulated), consumed by Radioss failure models
  (`/FAIL/JOHNSON`, ...). Laws without such a variable get
  `DPLA = 0` and `PLA = 0`.
- `YieldStrength` / `YieldStress`: feeds `SIGY` (HEPH hourglass
  treatment). A law that does not declare a yield-stress variable is
  assigned `SIGY = 1e30`, whether or not it also declares a
  plastic-strain variable: the engine does not initialise that
  channel before calling a user law, so leaving it untouched would
  reuse a stale value from another material.
- `Broken` (non-zero): the element is deleted (`OFF = 0`) with a
  message on the engine output.
- `Damage` (reaches 1): the element is deleted (`OFF = 0`).

The two deletion channels are mutually exclusive: if a law declares
both `Broken` and `Damage`, only the `Broken` channel is wired and the
`Damage` criterion is silently ignored — declare at most one of them.

Radioss failure models (`/FAIL/...`) can be attached to the material
as usual; they consume the `DPLA`/`SIGY` data above.

# Temperature

The behaviour's temperature external state variable is fed with
`USERBUF%TEMP` as-is. Two consequences:

- Without `/HEAT` (or an adiabatic treatment) the engine passes
  `T = 0`; the interface emits a one-time warning. `T = 0` may be
  legitimate (Celsius users), so no fallback is applied — laws that
  actually use the temperature should be run in thermal decks or get
  the initial temperature defined (e.g. `/HEAT` with
  `Initial_temperature`).
- The temperature is not updated by the behaviour: adiabatic heating
  from plastic work must be handled by the solver (`/HEAT`),
  not by the law.

# Known limitations

- **Orthotropic elements under finite rotation** (`/PROP/TYPE6`,
  `ISORTH = 1`): the engine delivers strain increments and old stress
  in the element's orthotropic local frame, which rotates with the
  element (measured: ~14 degrees under a \(\gamma = 0.6\) simple
  shear). The interface self-accumulates the strain increments, which
  is only valid in a fixed frame; orthotropic results therefore
  diverge under finite rotation (isotropic laws are unaffected). A
  frame-objective accumulation exists (`@OpenRadiossFramePolicy`, see
  above) but is experimental and opt-in, so the `legacy` default stays
  non-objective: until it is validated, prefer placing the orthotropy
  inside the law (e.g. a Hill tensor on an isotropic element) or keep
  the element frame fixed. Orthotropic laws on
  `/PROP/TYPE14` (isotropic element) elements work normally.
- **Strain rate**: the interface does not feed the behaviour with the
  element strain rate (`USERBUF%EPSP*`). Rate-dependent laws must
  evaluate the rate effect from the time step and their own state
  (as the Cowper-Symonds and Johnson-Cook test behaviours do), or be
  written in a DSL whose integrator derives it from the strain
  increment. Native laws get the rate factor evaluated once per cycle
  from the strain-rate tensor — user laws see a different (and
  law-dependent) treatment, which is one source of the residual
  differences against native laws at high rates.
- **External state variables other than the temperature** are not
  supported (explicit dynamics only feeds one value).
- **Equations of state** (`/EOS/...` cards) cannot be attached to user
  materials: the starter rejects the model (message 824), the engine
  user-law path has no EOS handling, and no pressure/energy channel
  reaches the law. See the `Equations of state` section for the
  details and for implementing an isothermal EOS inside the
  behaviour.
- **Restart**: verified bit-exact for strain-based laws (the UVAR
  state is fully restartable). Finite strain laws storing a
  deformation gradient in a persistent state variable get that
  variable initialised to the identity on the first call — this also
  covers the restart path.
- **Performance**: the integration algorithm dominates the law cost.
  Implicit Newton is ~6x slower than a native radial return,
  Runge-Kutta rk54 ~3x, and a one-pass closed-form return written in
  the `Default` DSL ~1.4x. For native-parity performance, author laws
  in the `Default` DSL with a closed-form return.
- **Cycle re-entry**: the interface commits its bookkeeping (the
  self-accumulated strain, the previous deformation gradient, the
  stored frame, the DPLA increment) at every law call, so a cycle
  re-executed by the engine at a corrected time step (e.g. a
  `/DT/BRICK/CST` small-strain switch or a time-step management
  re-drive) accumulates those increments twice. This mirrors the
  native laws' own UVAR handling (same hazard), but the
  self-accumulation makes user laws more sensitive to it. Prefer deck
  configurations that do not re-drive cycles with user laws, or accept
  the resulting (typically small) state error; the restart and
  thread-determinism validations do not exercise a re-drive.

# Debugging and diagnostics

## Normal diagnostics

- The behaviour integration is sub-stepped (up to ~100 sub-steps) when
  it fails or requests a smaller time step; persistent failure
  terminates the run through the engine's `ARRET(2)` error machinery,
  after printing the state (gradients, stresses, time step) on
  stderr. Finite-strain sub-stepping interpolates the deformation
  gradient linearly and rejects sub-steps with `det(F) <= 0`.
- A NaN stress returned by the behaviour is detected and aborts the
  run with the element id and cycle number.
- One-time diagnostics (zero/unset temperature, empty deformation
  gradient, orthotropic bulk-modulus warnings) are gated by shared
  `SAVE` flags. No OpenMP directive is generated: Radioss owns task
  scheduling. Under concurrent user-law calls, such a message may be
  printed more than once (or missed); the flags never affect the
  material state.
- An empty deformation gradient (finite strain behaviour under an
  element formulation that does not export `F`) aborts with an explicit
  "set `Ismstr=10` in the `/PROP` card" message — see the element
  formulation section for why `12` does not count and for the caveat
  about the abort dumping core.
- Starter-side failures (too many properties, short `/MAT` card)
  produce explicit messages in the material listing
  (`SO<root>_00NN.scr`), including the expected property list in
  order.
- The one-time temperature warning described above.

## Instrumented builds

Compile the wrapper with `-DMFRONT_OR_DEBUG` to dump every
integration attempt (gradients, stresses, state variables, proposed
`rdt`) to stderr with full precision — this is the most direct way to
see exactly what the engine feeds the behaviour:

~~~~{.bash}
g++ -DMFRONT_OR_DEBUG ... -c luser01-interface.cxx
~~~~

Note that `stderr` is unbuffered in the engine; instrumented code
should use `std::fprintf(stderr, ...)`.

## Single-element methodology

Most interface issues reproduce on a single 8-node brick. The
recommended workflow, used to validate this interface:

1. author the behaviour with an MTest cross-check (generic interface)
   to validate the law itself, independent of the solver;
2. run a single-element OpenRadioss deck under a controlled loading
   (imposed displacement) and compare against the analytic or MTest
   solution;
3. for mfront-vs-native comparisons, use identical decks with
   `/MAT/LAWxx` on the native side and set `Ismstr` explicitly.

# Known remaining differences against native laws

Even when everything is wired correctly, user laws differ slightly
from the native implementations of the same model:

- the volumetric treatment is matched by construction (see the
  volumetric correction section), but the rate factor and the sound
  speed update differ in detail;
- the corotational strain accumulation under spin (shear + rotation)
  leaves a residual difference (~2% energy on a strong shear case)
  against native laws, which integrate the rotated rate
  objectively;
- for orthotropic laws under a rotating `/PROP/TYPE6` frame the
  difference is larger and structural (see the
  `@OpenRadiossFramePolicy` section);
- the integration algorithm differences (implicit Newton vs radial
  return) show up as small differences on loading-unloading cycles.

These are inherent to the user-law bridge, not bugs; the single
element tests in the OpenRadioss test suite quantify them per loading
family.