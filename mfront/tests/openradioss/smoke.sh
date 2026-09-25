#!/bin/bash
# OpenRadioss interface generation smoke test.
#
# Exercises the documented interface keywords at GENERATION time (no
# solver, no Fortran compiler needed): file production, the volumetric
# correction policies (VMOD differential), the DPLA/SIGY channel wiring
# (PLAIDX/SIGYIDX) and the @OpenRadiossMaterialNumber file naming. It
# also checks that a behaviour can be regenerated in place while a
# second behaviour claiming the same material number is refused, and
# that the Kelvin sqrt(2) factor is emitted in double precision. It
# also checks that the generated Makefile defaults FC and keeps the
# C++ flags out of the Fortran rules, and that a behaviour declaring
# an @InitializeFunction generated for two interfaces reusing the
# generic-interface machinery defines it once per hypothesis rather
# than once per interface. The frame policy is accepted for
# any behaviour; its transform emission is orthotropic-gated and
# validated by the external OpenRadioss suite (or_test
# objective-study), so only generation success is asserted here.
#
# Usage: smoke.sh <mfront-binary> <behaviours-test-dir>
# Note: the interface enforces ONE behaviour per material number per
# directory, so every case generates in its own subdirectory.
set -u
MFRONT="${1:?usage: smoke.sh <mfront> <behaviours-dir>}"
BTEST="${2:?usage: smoke.sh <mfront> <behaviours-dir>}"
HERE="$(cd "$(dirname "$0")" && pwd)"
W="$(mktemp -d)"
trap 'rm -rf "$W"' EXIT
cd "$W" || exit 1
fail() { echo "OPENRADIOSS SMOKE FAILED: $1"; exit 1; }

SRC_ELASTIC="$BTEST/StandardElasticity/IsotropicStandardElasticity.mfront"
SRC_PLASTIC="$BTEST/StandardElasticity/IsotropicJ2Plasticity.mfront"
[ -f "$SRC_ELASTIC" ] || fail "test behaviours not found at $BTEST"

gen() {  # name, law.mfront [, expected-user-file]
  local expect="${3:-src/luser01.f}"
  mkdir -p "$1" && cp "$2" "$1/" \
    && (cd "$1" && "$MFRONT" --interface=OpenRadioss "$(basename "$2")" \
          > gen.log 2>&1) \
    && [ -f "$1/$expect" ] \
    || { cat "$1/gen.log" 2>/dev/null; fail "$1 generation"; }
}

# 1/2. volumetric correction policies: the runtime switch VMOD selects
#      the native pressure replacement (1) or the law's own pressure (0)
cp "$SRC_ELASTIC" beh.mfront
printf '\n@OpenRadiossVolumetricCorrection[OpenRadioss] behaviour;\n' >> beh.mfront
gen vol-behaviour beh.mfront
VMOD=$(grep -oE "VMOD += +[0-9]+" vol-behaviour/src/luser01.f | grep -oE "[0-9]+$")
[ "$VMOD" = "0" ] || fail "behaviour policy: VMOD=$VMOD (expected 0)"
cp "$SRC_ELASTIC" nat.mfront
printf '\n@OpenRadiossVolumetricCorrection[OpenRadioss] native;\n' >> nat.mfront
gen vol-native nat.mfront
VMOD=$(grep -oE "VMOD += +[0-9]+" vol-native/src/luser01.f | grep -oE "[0-9]+$")
[ "$VMOD" = "1" ] || fail "native policy: VMOD=$VMOD (expected 1)"

# 3. plasticity: the DPLA channel is wired (PLAIDX points at the
#    EquivalentPlasticStrain isv, a positive 1-based slot) and the
#    yield-stress channel stays idle for this law (SIGYIDX = 0)
gen plastic "$SRC_PLASTIC"
PLAIDX=$(grep -oE "PLAIDX += +[0-9]+" plastic/src/luser01.f | grep -oE "[0-9]+$")
[ -n "$PLAIDX" ] && [ "$PLAIDX" -gt 0 ] \
  || fail "PLAIDX not wired (EquivalentPlasticStrain channel)"
SIGYIDX=$(grep -oE "SIGYIDX += +[0-9]+" plastic/src/luser01.f | grep -oE "[0-9]+$")
[ "$SIGYIDX" = "0" ] || fail "unexpected SIGYIDX=$SIGYIDX"

# 4. material number: USER2 file naming
cp "$SRC_ELASTIC" num.mfront
printf '\n@OpenRadiossMaterialNumber[OpenRadioss] 2;\n' >> num.mfront
gen matnum num.mfront src/luser02.f
[ -f matnum/src/luser02.f ] || fail "luser02.f not generated (material number)"

# 5. frame policy accepted at generation time
cp "$SRC_ELASTIC" frame.mfront
printf '\n@OpenRadiossFramePolicy[OpenRadioss] objective;\n' >> frame.mfront
gen frame frame.mfront

# 6. regenerating the same behaviour in place must succeed (the normal
#    edit/regenerate loop): the sources already present belong to this
#    behaviour, so they are rewritten rather than refused
(cd vol-behaviour && "$MFRONT" --interface=OpenRadioss beh.mfront \
     > regen.log 2>&1) \
  || { cat vol-behaviour/regen.log 2>/dev/null; \
       fail "regeneration of the same behaviour"; }
[ -f vol-behaviour/src/luser01.f ] || fail "regeneration dropped luser01.f"

# 7. a DIFFERENT behaviour claiming the same material number must still
#    be refused, without touching the sources of the first one
cp "$SRC_PLASTIC" vol-behaviour/clash.mfront
printf '\n@OpenRadiossMaterialNumber[OpenRadioss] 1;\n' >> \
  vol-behaviour/clash.mfront
if (cd vol-behaviour && "$MFRONT" --interface=OpenRadioss clash.mfront \
      > clash.log 2>&1); then
  cat vol-behaviour/clash.log 2>/dev/null
  fail "material number conflict not detected"
fi
grep -q "IsotropicStandardElasticity-OpenRadioss.hxx" \
  vol-behaviour/src/luser01-interface.cxx \
  || fail "refused generation overwrote the other behaviour's wrapper"

# 8. the sqrt(2) Kelvin factor must be evaluated in double precision
grep -q "SQRT2  = SQRT(2.D0)" vol-behaviour/src/luser01.f \
  || fail "SQRT2 is not computed in double precision"

# 9. generated Makefile: a usable Fortran toolchain and no C++ flags in
#    the Fortran flags (FC is unset so that the generator emits its own
#    default instead of picking up the environment)
mkdir -p makefile && cp "$SRC_ELASTIC" makefile/beh.mfront
(cd makefile && unset FC; "$MFRONT" --omake --interface=OpenRadioss \
     beh.mfront > om.log 2>&1) \
  || { cat makefile/om.log 2>/dev/null; fail "makefile generation"; }
MK=makefile/src/Makefile.mfront
[ -f "$MK" ] || fail "Makefile.mfront not generated"
grep -q "FC := gfortran" "$MK" || fail "no FC default in Makefile.mfront"
grep -q "^FINCLUDES :=" "$MK" || fail "no FINCLUDES in Makefile.mfront"
grep -q "^FFLAGS :=.*FINCLUDES" "$MK" || fail "FFLAGS ignores FINCLUDES"
if grep -E "^(FFLAGS|FINCLUDES) :=" "$MK" | grep -q -- "-std=c++"; then
  fail "C++ flags leak into the Fortran flags"
fi
grep -q "lecmuser01\.o" "$MK" || fail "Fortran objects missing from Makefile.mfront"

# 10. a behaviour declaring an @InitializeFunction, generated for two
#     interfaces that both reuse the generic-interface machinery
#     (generic + OpenRadioss), must define it once per hypothesis
#     specialisation and not once per interface (the two interfaces
#     emit byte-identical definitions, which does not compile)
mkdir -p dual && cp "$HERE/DualInterfaceInitialize.mfront" dual/
(cd dual && "$MFRONT" --interface=generic --interface=OpenRadioss \
     DualInterfaceInitialize.mfront > dual.log 2>&1) \
  || { cat dual/dual.log 2>/dev/null; fail "dual-interface generation"; }
[ -f dual/include/MFront/GenericBehaviour/DualInterfaceInitialize-generic.hxx ] \
  && [ -f dual/include/MFront/GenericBehaviour/DualInterfaceInitialize-OpenRadioss.hxx ] \
  || fail "dual-interface generation did not process both interfaces"
HDR=dual/include/TFEL/Material/DualInterfaceInitialize.hxx
DEFS=$(grep -c "void executeInitStateInitializeFunction(" "$HDR")
BODIES=$(grep -c "struct DualInterfaceInitialize<.*> final" "$HDR")
[ "$DEFS" = "$BODIES" ] \
  || fail "initialize function defined $DEFS times for $BODIES hypothesis specialisations"

echo "OPENRADIOSS SMOKE PASSED"
