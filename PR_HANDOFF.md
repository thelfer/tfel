# Upstream PR handoff — TFEL OpenRadioss interface

Branch: `734-openradioss-finite-strain` (49 commits vs `origin/master`,
wip history intentionally left as-is per session decision).
Remote: `git@github.com:thelfer/tfel.git` (issue #734 is the interface
work item).

## What to push / PR

    git push -u origin 734-openradioss-finite-strain
    # then open the PR on github.com/thelfer/tfel against master,
    # referencing issue #734

Nothing has been pushed from this session; review the branch first
(`git log --oneline origin/master..HEAD`).

## PR description (draft)

Title: **MFront OpenRadioss interface: user-law bridge, keywords, docs**

Body:

This implements/extends the MFront interface generating user material
laws for the OpenRadioss explicit solver (issue #734). Highlights:

- `@OpenRadiossMaterialNumber` — several user laws in one dynamic
  library, selected via `/MAT/USER1i`; duplicate-number detection at
  generation time.
- `@OpenRadiossFramePolicy` — orthotropic behaviours under
  `/PROP/TYPE6`: opt-in `objective` frame-objective accumulation
  (stores R in extra UVAR slots, re-expresses stored tensors with
  Q = R_new^T R_old) versus the default `legacy`; the frame is a safe
  no-op for PROP-less elements (USERBUF R is all zeros). The tensor
  component mapping originally used row-major indexing, which scrambles
  6 of 9 components under TFEL's diagonal-first tensor storage; fixed
  (index-math simulation over 200 random rotations per site +
  generated-code inspection) and kept opt-in-experimental: the
  end-to-end rotating-frame comparison against an independent reference
  is still open. Validated bit-exact for finite-strain laws incl.
  restart pickup (identity-frame paths).
- `@OpenRadiossVolumetricCorrection` — optional volumetric handling:
  `native` (density-based pressure replacement, for native parity of
  J2-type laws) vs `behaviour` (the law's own hydrostatics — required
  for damage laws and strongly anisotropic compressibility).
- **Exact orthotropic bulk modulus** — BULKV (used by the `native`
  policy) was the Voigt average of the stiffness matrix (22.5x the
  true K on a 175:1 E ratio); replaced with the exact
  1/(S11+S22+S33+2(S12+S13+S23)). BEHAVIORAL CHANGE: baseline
  regeneration required for laws using the `native` policy.
- Robustness: empty-FPS abort for finite-strain laws under
  Ismstr not in {10,12}, NaN and divergence diagnostics with
  element/cycle context, integration-failure termination through the
  engine's ARRET(2), WRITE-card continuation and card-name fixes,
  orthotropic sound speed, EPS_ETS end-of-step strain on all branches,
  MFRONT_OR_DEBUG dumps at %.17g.
- Docs: `docs/web/OpenRadioss.md` (workflow, cards, Ismstr
  recommendations, the complete data-channel reference, frame policy,
  volumetric-correction policies incl. the damage-law requirement,
  failure wiring, debugging methodology).
- Validation: an external test suite (not part of this PR) covers
  single-element rate sweeps, restarts, threading determinism,
  crystal plasticity (FCC/BCC/HCP/Huang with machine-precision replays),
  Gmsh/hexa geometry cases, damage-law softening + erosion, and a
  native-LAW36-vs-twin dogbone comparison; isotropic/ortho baselines
  are bit-exact under the default policies.

Known limitations (documented): user laws under Ismstr=4 (the default)
receive a DEPS measure that is neither the clean small-strain nor the
total-strain measure — decks should set Ismstr explicitly. For
orthotropic laws under a rotating /PROP/TYPE6 frame, the native law's
internal measure is not reproducible from the user-law channels; the
`objective` policy remains opt-in-experimental.

## Repo-level smoke test (part of the PR)

`mfront/tests/openradioss/smoke.sh` (registered as
`mfront-openradioss-smoke` under `HAVE_OPENRADIOSS`, runs in ~0.3 s,
generation-only): volumetric-correction policies (VMOD 0/1
differential), the DPLA/SIGY channel wiring (PLAIDX>0 for the J2 law,
SIGYIDX=0), `@OpenRadiossMaterialNumber` file naming (luser02.f) and
frame-policy acceptance. Gives upstream reviewers something runnable
in-repo; the full behavioural validation lives in the external suite.

## Validation evidence (external suite, or_test)

- crystal plasticity: single-brick suite (FCC/BCC duality 0.1%),
  tet10 dogbone Schmid ratio 1.540, structured-hexa bar 1.529
  (ideal 1.5), 8-grain polycrystal RVE, MTest replays at machine
  precision for FCC/BCC/HCP/Huang + the LAW36 twin and a damage law
  (both bit-exact through the engine's accepted states); the
  rate-sweep extremes (50/s, 500/s) replay at machine precision too
  (~1e-13), proving the measured rate dependence is law physics.
- 29/29 fast suite gates green (with per-gate exit-code enforcement,
  inline baseline drift checking, a deck BC audit, a script
  path-reference audit incl. hardcoded-path and frame-glob
  detectors); baseline bit-exact across the frame-policy and
  exact-BULKV commits.
- native-law comparisons: /MAT/LAW36 vs the MFront twin on the dogbone
  (identical erosion counts, <0.74% gauge stress).
- sound speed: the sqrt(stiffness/RHO0) fallback reproduces the native
  time-step treatment bit-exactly (mfront-vs-native extreme pairs hold
  cycle parity only with the reference density — a current-density
  variant shifts cycle counts in both directions and breaks parity;
  the theoretical non-conservatism under compression is an open
  upstream question about the engine's own sound-speed treatment).

## Upstream notes packaged (separate from the PR)

- Ismstr=4 engine notice for USER laws (patch sketch + repro):
  or_test tests/single-element/ismstr4-investigation/README.md.
- Engine error-exit segfault under OpenMP (repro + fix directions):
  or_test tests/single-element/nan-probe/UPSTREAM_NOTE.md.
- User-law cycle-table energy accounting: I-ENERGY overcounts EXT-WORK
  by a growing factor on perfectly stable runs, and the cycle-table
  ERROR% column is meaningless for user-law runs. Evidence (2026-09):
  crystal single-brick runs with every driven node BC-fixed and zero
  mass scaling (MAS.ERR = 0 throughout, constant dt) show I-ENERGY
  exceeding EXT-WORK by ~19x at cycle 10, growing to ~740x by the end
  (e.g. crystal_r50 at 50/s: I-ENERGY 0.2171E+06 vs EXT-WORK 2.927E+02
  at cycle 600); the ERROR% column reads 99.9% throughout. The law's
  returned stress is verified correct against MTest replays at machine
  precision, so this is engine-side bookkeeping of the user-law
  internal energy, not a law/interface error. Practical consequence:
  suite gates must not use the cycle-table ERROR% as a stability or
  quality signal for user-law runs — use MAS.ERR = 0 instead. Repro:
  or_test tests/single-element/crystal-rates (run.sh gate comment) and
  the metric-convention note in or_test tests/README.md.