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

# Required tools: fail early with an actionable message when one is missing.
for tool in sed grep awk mktemp; do
  command -v "$tool" > /dev/null 2>&1 \
    || fail "required tool '$tool' was not found in PATH"
done

# Portable in-place replacement helpers: GNU `sed -i` and its one-line
# `i\` insertion are not understood by BSD sed (macOS), so write to a
# temporary file and move it back instead.
in_place_sed() {  # file, sed arguments...
  local file="$1"
  shift
  sed "$@" "$file" > "$file.tmp" && mv "$file.tmp" "$file"
}

insert_strict_stiffness_policy() {  # file
  local file="$1"
  awk '!done && $0 == "@Integrator{" {
         print "@OpenRadiossStiffnessPolicy[OpenRadioss] strict;"
         done = 1
       }
       { print }' "$file" > "$file.tmp" && mv "$file.tmp" "$file"
}

SRC_ELASTIC="$BTEST/StandardElasticity/IsotropicStandardElasticity.mfront"
SRC_PLASTIC="$BTEST/StandardElasticity/IsotropicJ2Plasticity.mfront"
SRC_NO_STATE="$BTEST/ComputeThermalExpansion.mfront"
SRC_FS="$BTEST/CompressibleNeoHookeanBehaviour.mfront"
SRC_ORTHO="$HERE/OrthotropicStrict.mfront"
[ -f "$SRC_ELASTIC" ] || fail "test behaviours not found at $BTEST"
[ -f "$SRC_NO_STATE" ] || fail "no-state test behaviour not found at $BTEST"
[ -f "$SRC_FS" ] || fail "finite-strain test behaviour not found at $BTEST"
[ -f "$SRC_ORTHO" ] || fail "orthotropic test behaviour not found next to smoke.sh"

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

# 2b. generated-code contracts used by the generic integration:
#     - non-null scratch storage for the energy computations;
#     - eps_ets is read and written, so it cannot be intent(out);
#     - a behaviour without state variables still initialises the dummy
#       state slot which the wrapper reads.
grep -q 'double stored_energy\[STRESS_SIZE\]' \
  vol-behaviour/src/luser01-interface.cxx \
  || fail "no scratch storage for the internal energy"
grep -q 'STRESS_SIZE = 6u' vol-behaviour/src/luser01-interface.cxx \
  || fail "stress storage size is not asserted"
grep -q 'd.s0.stored_energy = stored_energy;' \
  vol-behaviour/src/luser01-interface.cxx \
  || fail "stored_energy pointer not wired"
grep -q 'intent(inout) :: eps_ets' vol-behaviour/src/luser01.f \
  || fail "eps_ets is not declared intent(inout)"
if grep -q 'e1\[%u\]=%g s0\[%u\]=%g' \
     vol-behaviour/src/luser01-interface.cxx; then
  fail "failure diagnostic prints the stress with the gradient loop bound"
fi
# EINT is engine-maintained and must not be overwritten by the interface
grep -q 'EINT is read-only' vol-behaviour/src/luser01.f \
  || fail "EINT read-only contract is not documented in the generated code"
# OFF is a double-precision array in the SDK contract
grep -q 'DOUBLE PRECISION OFF(NEL)' vol-behaviour/src/luser01.f \
  || fail "OFF is not declared double precision"
grep -q 'OFF is a double-precision array' vol-behaviour/src/luser01.f \
  || fail "OFF contract is not documented in the generated code"
# a behaviour without state variables still initialises the dummy slot
# which the wrapper reads
gen nostate "$SRC_NO_STATE"
grep -q 'STATEV_BTS(1) = 0.D0' nostate/src/luser01.f \
  || fail "dummy state slot is not initialised"
# finite-strain sub-stepping must reject non-positive determinants
gen fsincrement "$SRC_FS"
grep -q 'auto det3 =' fsincrement/src/luser01-interface.cxx \
  || fail "finite-strain sub-stepping has no determinant guard"
grep -q 'invalid_f' fsincrement/src/luser01-interface.cxx \
  || fail "finite-strain sub-stepping does not stop on an invalid F"
# strict orthotropic stiffness policy must use MAX(C11,C22,C33)
mkdir -p ortho
cp "$SRC_ORTHO" ortho/ortho.mfront
insert_strict_stiffness_policy ortho/ortho.mfront
(cd ortho && "$MFRONT" --interface=OpenRadioss ortho.mfront \
     > gen.log 2>&1) \
  || { cat ortho/gen.log 2>/dev/null; fail "strict stiffness generation"; }
grep -q 'STIFINT = MAX(C11,C22,C33)' ortho/src/lecmuser01.f \
  || fail "strict policy does not use MAX(C11,C22,C33) for STIFINT"
grep -q 'ALONG = MAX(C11,C22,C33)' ortho/src/luser01.f \
  || fail "strict policy does not use MAX(C11,C22,C33) for ALONG"

# The generated sources must not contain OpenMP directives: Radioss owns
# task scheduling.
if grep -q '!\$OMP' vol-behaviour/src/luser01.f \
     fsincrement/src/luser01.f ortho/src/luser01.f; then
  fail "OpenMP directives must not be generated"
fi

# strict-policy fallback with long parameter defaults must stay inside
# fixed-form columns in both generated routines
mkdir -p ortho-params
cp "$SRC_ORTHO" ortho-params/ortho.mfront
in_place_sed ortho-params/ortho.mfront \
  -e 's/@MaterialProperty stress E1;/@Parameter E1 = 123456.78901234567;/' \
  -e 's/@MaterialProperty stress E2;/@Parameter E2 = 234567.89012345678;/' \
  -e 's/@MaterialProperty stress E3;/@Parameter E3 = 345678.90123456789;/'
insert_strict_stiffness_policy ortho-params/ortho.mfront
(cd ortho-params && "$MFRONT" --interface=OpenRadioss ortho.mfront \
     > gen.log 2>&1) \
  || { cat ortho-params/gen.log 2>/dev/null; \
       fail "strict stiffness generation with parameter defaults"; }
for f in ortho-params/src/lecmuser01.f ortho-params/src/luser01.f; do
  if awk 'length > 72 { exit 1 }' "$f"; then
    :
  else
    fail "strict policy generated a fixed-form line longer than 72 columns"
  fi
done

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
grep -Fq "remove the stale generated files" vol-behaviour/clash.log \
  || fail "ownership error does not mention removing stale generated sources"

# 8. the sqrt(2) Kelvin factor must be evaluated in double precision
grep -q "SQRT2  = SQRT(2.D0)" vol-behaviour/src/luser01.f \
  || fail "SQRT2 is not computed in double precision"

# 9. generated Makefile: a usable Fortran toolchain and no C++ flags in
#    the Fortran flags (FC is unset so that the generator emits its own
#    default instead of picking up the environment). INCLUDES contains a
#    C++ flag and a Fortran-compatible include path: only the latter must
#    reach FINCLUDES.
mkdir -p makefile && cp "$SRC_ELASTIC" makefile/beh.mfront
(cd makefile && unset FC; \
   INCLUDES="-std=c++17 -I/fortran-test-include \
-I\"/fortran test include\"" \
   "$MFRONT" --omake --interface=OpenRadioss beh.mfront > om.log 2>&1) \
  || { cat makefile/om.log 2>/dev/null; fail "makefile generation"; }
MK=makefile/src/Makefile.mfront
[ -f "$MK" ] || fail "Makefile.mfront not generated"
grep -q "FC := gfortran" "$MK" || fail "no FC default in Makefile.mfront"
grep -q "^FINCLUDES :=" "$MK" || fail "no FINCLUDES in Makefile.mfront"
grep -q "^FFLAGS :=.*FINCLUDES" "$MK" || fail "FFLAGS ignores FINCLUDES"
grep '^FINCLUDES :=' "$MK" | grep -q -- "-I/fortran-test-include" \
  || fail "Fortran include path from INCLUDES was dropped"
grep '^FINCLUDES :=' "$MK" | grep -Fq -- '-I"/fortran test include"' \
  || fail "quoted Fortran include path from INCLUDES was dropped"
if grep -E "^(FFLAGS|FINCLUDES) :=" "$MK" | grep -q -- "-std=c++"; then
  fail "C++ flags leak into the Fortran flags"
fi
grep -q "lecmuser01\.o" "$MK" || fail "Fortran objects missing from Makefile.mfront"
grep -Eq '^[[:space:]]+@?\$\(FC\) .*-shared ' "$MK" \
  || fail "Fortran library is not linked with FC in Makefile.mfront"
if grep -q -- "-lgfortran" "$MK"; then
  fail "Makefile.mfront hard-codes -lgfortran"
fi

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
