# Upstream PR handoff — TFEL OpenRadioss interface

Branch: `734-openradioss-finite-strain` (44 commits vs `origin/master`,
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
  no-op for PROP-less elements (USERBUF R is all zeros).
- `@OpenRadiossVolumetricCorrection` — optional native-like volumetric
  handling (pressure from the density ratio).
- Robustness: empty-FPS abort for finite-strain laws under
  Ismstr not in {10,12}, NaN and divergence diagnostics with
  element/cycle context, WRITE-card continuation and card-name fixes,
  orthotropic sound speed, EPS_ETS end-of-step strain on all branches.
- Docs: `docs/web/OpenRadioss.md` (workflow, cards, Ismstr
  recommendations, channels, failure wiring, debugging methodology).
- Validation: an external test suite (not part of this PR) covers
  single-element rate sweeps, restarts, threading determinism,
  crystal plasticity, Gmsh/hexa geometry cases; orthotropic/isotropic
  baselines are bit-exact under the default policies.

Known limitation (documented): user laws under Ismstr=4 (the default)
receive a DEPS measure that is neither the clean small-strain nor the
total-strain measure — decks should set Ismstr explicitly. For
orthotropic laws under a rotating /PROP/TYPE6 frame, the native law's
internal measure is not reproducible from the user-law channels; the
`objective` policy remains opt-in-experimental.

## Validation evidence (external suite, or_test)

- crystal plasticity: single-brick suite (FCC/BCC duality 0.1%),
  tet10 dogbone Schmid ratio 1.540, structured-hexa bar 1.529
  (ideal 1.5), 8-grain polycrystal RVE, MTest replay at 4.8e-10.
- 22/22 suite cases green with the `legacy` default; baselines
  bit-exact across the frame-policy commit.
