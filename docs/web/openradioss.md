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

The interface is not built by default: TFEL must be configured with
`-Denable-openradioss=ON`. Otherwise `mfront` reports that no
interface named `OpenRadioss` is available.

The intended audience of this page is a user who wants to run an
MFront behaviour inside OpenRadioss: it covers what the interface
generates, the complete build procedure, the deck conventions
(`/MAT/USER1i` and `/PROP` cards), the OpenRadioss-specific keywords,
how failure/erosion and temperature are wired, how to debug a failing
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
  never forwarded to the Fortran compiler.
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

# Material properties: the /MAT/USER1i card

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
- orthotropic laws: `MAX(E1, E2, E3)`, so that the engine's stable
  time step reflects the stiffest material direction (the same
  conservative choice as the native orthotropic laws).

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

Practical summary:

- small strain law: set `Ismstr = 1` in the `/PROP` card;
- finite strain law: set `Ismstr = 10`;
- the default `Ismstr = 4` works for small strain laws after the
  volumetric correction but is the fragile path (see the limitations
  below) — do not rely on it for production decks with user laws.

`Ismstr = 2`/`12` are only interesting together with `/DT/BRICK/CST`
(the engine option switching locally-unstable elements to small
strain, with a slight stress discontinuity at the switch).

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
  the inverse compliance matrix. Use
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

# Several user materials in one model: `@OpenRadiossMaterialNumber`

By default the interface generates the `USER1` material law (files
`lecmuser01.f`/`luser01.f`). To define **several** MFront behaviours in
one dynamic user library — and select them independently through
several `/MAT/USER1i` cards in the same model — give each behaviour a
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

Each `/MAT/USER1i` card in the deck dispatches to the routine with the
matching number `i`. Numbers must be unique within a library: if two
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
state variables) relate to the rotating frame. The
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
automatically in the generated `NUVAR`. The keyword is accepted for
isotropic behaviours too, where it has no effect: the frame transform
and the extra slots are only emitted for orthotropic ones.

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
| in | `FPSXX..ZZ` (9) | deformation gradient — non-zero only for `Ismstr` 10/12 |
| in | `UPSXX..XZ` | plastic strain (built-in bookkeeping) |
| in | `DEPSXX..ZX` | strain increment for this call |
| in | `SIGOXX..ZX` | old stress (the engine's `SIGL` local-stress buffer for `ISORTH` elements) |
| in | `RHO0`, `TEMP`, `DVOL` | density, temperature, volumetric strain |
| in/out | `TB`, `BFRAC` | high-explosive burn |
| out | `SIGNXX..ZX`, `SIGVXX..ZX`, `DPLA` | stress, viscous stress, plastic strain increment (failure models consume `DPLA`) |

There is **no** user work buffer for solid laws in this SDK (no
scratch space the law can allocate). Therefore:

- **persistent per-element law data** (internal state variables) is
  stored in `UVAR`, sized by `NUVAR`; the interface sets `NUVAR` from
  the behaviour's persistent variables plus the interface slots
  (accumulated strain, interface deformation gradient, and the frame
  slots of the `objective` policy). The starter's `LECMUSER` routine
  declares `NUVAR`;
- **model-level data** is passed through `UPARAM` (`NUPARAM` values
  read by `LECMUSER` from the `/MAT/USER1i` card) plus the standard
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
  treatment). The two cases are distinct: a law with **no**
  plastic-strain variable (the previous bullet) is assigned
  `SIGY = 1e30`, whereas a plastic law that does not declare a
  yield-stress variable is left untouched — the generated routine
  never writes that channel for it.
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
  stderr.
- A NaN stress returned by the behaviour is detected and aborts the
  run with the element id and cycle number.
- An empty deformation gradient (finite strain behaviour under an
  element formulation that does not export `F`) aborts with an
  explicit `Ismstr=10 or 12` message.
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