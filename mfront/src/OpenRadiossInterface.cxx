/*!
 * \file   mfront/src/OpenRadiossInterface.cxx
 * \brief  OpenRadioss interface
 * \author Thomas Helfer
 * \date   10/04/2025 */

/*!
 * \page openradioss_interface_notes OpenRadioss interface: element
 * formulation (Ismstr) notes
 *
 * These notes document how the OpenRadioss element formulation flag
 * (\c Ismstr in /PROP/SOLID) interacts with this interface and with user
 * material laws in general. They capture findings that were established
 * both from the Radioss sources and from systematic single-element
 * testing; they are essential for correct use of this interface.
 *
 * The user-facing documentation (build procedure, interface keywords,
 * deck conventions, failure wiring) lives in docs/web/openradioss.md;
 * these notes carry the measurement-backed analysis behind it.
 *
 * \section openradioss_ismstr_values The Ismstr values
 *
 * \c Ismstr selects the strain measure the element computes and hands to
 * the material law (see the Radioss Reference Guide, /PROP/TYPE14):
 *
 * - \c Ismstr = 1: small strain (engineering) from time = 0, in a
 *   corotational frame. Engineering strains and stresses. Cheap and
 *   robust; an approximation at large deformation.
 * - \c Ismstr = 2: full geometric nonlinearities, with a possible
 *   engine-controlled switch to small strain (/DT/BRICK/CST). The strain
 *   increments carry a 2nd-order (Euler-Almansi) correction.
 * - \c Ismstr = 4 (default): full geometric nonlinearities; the strain
 *   increments carry the same 2nd-order correction as Ismstr = 2 and the
 *   element may auto-switch formulations when its volume becomes
 *   negative. /DT/BRICK/CST has no effect.
 * - \c Ismstr = 10: Lagrange-type total strain. The law works with
 *   true (total) strains and Cauchy stresses. The engine exports the
 *   deformation gradient F and the right stretch tensor U to user laws.
 * - \c Ismstr = 12: as 10, with a possible engine switch to total small
 *   strain (/DT/BRICK/CST), with a slight stress discontinuity at the
 *   switch. The deformation gradient is NOT exported to user laws for
 *   this value (see below), so it does not work with finite strain
 *   MFront laws even though the starter accepts it.
 *
 * For small strain formulations (1, 3, 11, or elements that switch to
 * small strain: 2, 12), the strains and stresses seen by the material
 * law are engineering strains and stresses; otherwise they are true
 * strains and Cauchy stresses.
 *
 * \section openradioss_userlaw_facts Empirical facts for user laws
 *
 * Established by reading the engine sources (usermat_solid.F, srho3.F,
 * m2law.F, sigeps44.F) and by systematic single-element testing:
 *
 * - The deformation gradient (USERBUF%FPSXX..) is only exported to user
 *   laws when Ismstr = 10; for any other flag the engine fills it
 *   with zeros (usermat_solid.F, MTN == 99 branch: FPSXX is assigned
 *   under `ISMSTR == 10` and zeroed in the `ISMSTR /= 10` branch).
 *   Note that Ismstr = 12 is also a total-strain formulation, but the
 *   starter accepts it and the deformation gradient still stays zero
 *   for a user law (verified: the run aborts on the empty-FPS guard).
 *   Finite strain MFront laws (DefaultFiniteStrain DSL) therefore
 *   REQUIRE Ismstr = 10.
 * - Strain-based MFront laws receive the SELF-ACCUMULATED corotational
 *   strain (sum of DEPS increments, cached in UVAR slots) as their
 *   strain measure. The engine's own accumulated strain
 *   (USERBUF%EPSXX..ZZ) is rotated by the element spin W every step;
 *   mixing that rotated measure with our increments corrupts the
 *   response under shear + spin (19.6% on a gamma=0.6 shear case).
 * - The temperature (USERBUF%TEMP) is passed through to MFront laws
 *   AS-IS. Without /HEAT or an adiabatic temperature the engine passes
 *   T = 0 (a zeroed null vector); a one-time engine warning informs the
 *   user when the temperature is zero or unset. Note that T = 0 may be
 *   a legitimate value (e.g. Celsius users), so no fallback is applied.
 * - Ismstr = 4 (default) limitation: user laws (SDK USER99 bridge)
 *   show degraded agreement under the auto-switching flag — decks using
 *   user laws should set Ismstr explicitly (1 for small-strain laws,
 *   10 for finite-strain laws).
 * - Native Radioss laws (LAW2/LAW44, m2law.F/sigeps44.F) give IDENTICAL
 *   results under Ismstr = 1, 2 and 4: they never integrate volumetric
 *   strain (the element routine strips the volumetric part of the strain
 *   rate: DAV = -mean(D)) and the pressure is applied from the density
 *   ratio (SIG -= K*AMU, AMU = RHO/RHO0 - 1 = J - 1). Their rate factor
 *   is evaluated once from the strain-rate tensor (MSTRAIN_RATE, VP=1).
 * - ISORTH = 1 (/PROP/TYPE6) limitation: for orthotropic elements the
 *   engine delivers the strain increments and the old stress in the
 *   element's orthotropic local frame (MREPLOC/MROTENS, usermat_solid.F),
 *   which ROTATES with the element (measured: ~14 degrees under a
 *   gamma = 0.6 simple shear). Self-accumulating those increments in a
 *   UVAR slot therefore mixes strains expressed in different frames, and
 *   the orthotropic response diverges from both the analytic solution
 *   and the native LAW12 (measured: sig_xy = 5824 vs 17000 = 0.94x of
 *   G12*gamma on a single-element shear). Isotropic laws are unaffected
 *   (a frame rotation changes nothing for an isotropic response).
 *   A frame-objective accumulation exists (@OpenRadiossFramePolicy,
 *   `objective`) but is experimental and opt-in, so the `legacy`
 *   default stays non-objective: orthotropic MFront laws should be
 *   used either with /PROP/TYPE6 and a fixed (non-rotating) frame, or
 *   without /PROP/TYPE6 when the orthotropy can live inside the law
 *   (e.g. a Hill tensor).
 * - User laws under the DEFAULT Ismstr = 4: the element auto-switches
 *   formulation when the accumulated strain exceeds a small threshold
 *   (~2%); after the switch, the DEPS seen by user laws may drop some
 *   components to exactly zero (observed for a superposed shear) while
 *   the native law continues to see them — an engine/SDK bridge
 *   limitation for user laws under the auto-switching flag.
 *
 * \section openradioss_volumetric The volumetric response
 *
 * Native solid laws never integrate volumetric strain: the pressure is
 * applied from the density ratio, SIG -= K*AMU with
 * AMU = RHO/RHO0 - 1 = J - 1. Feeding a strain-based MFront law the
 * accumulated corotational strain (whose volumetric part tends to
 * ln(J)) makes its Hooke pressure diverge from native by ln(J)/(J-1)
 * beyond stretch ~2 (measured 23-62% energy error at stretch 2.67-3).
 *
 * This interface corrects that: strain-based laws receive the
 * engine-maintained strain (see above) and the engine routine replaces
 * the hydrostatic part of the returned stress by the native pressure
 * K*(1 - RHO/RHO0) = -K*AMU, with the bulk modulus computed from the
 * law's elastic properties (E/nu or K/G) as a local variable in the
 * generated engine routine. With this,
 * strain-based MFront laws
 * match native laws to <= 0.2% energy at stretch up to 3 under
 * Ismstr = 1, and to <= 1% under Ismstr = 10.
 *
 * WARNING — limitation: the hydrostatic replacement applies to ALL
 * behaviours, including finite strain laws under Ismstr = 10. The
 * law's own compressibility is therefore OVERRIDDEN by the native
 * density-based pressure: for a hyperelastic law with volumetric
 * energy Wv(J), the returned pressure is K*(J-1) instead of the
 * thermodynamically consistent dWv/dJ (e.g. for Wv = K*(J-1)^2/2 the
 * consistent pressure is K*J*(J-1), a ~33% difference at J = 1.5).
 * Consequently:
 * - a compressible hyperelastic law written for this interface should
 *   be authored as a purely deviatoric (isochoric) formulation, or
 *   with a volumetric energy consistent with the linear EOS
 *   Wv = K*(J-1)^2/2;
 * - an incompressible (or nearly incompressible) hyperelastic law is
 *   unaffected in practice: the correction provides the pressure that
 *   the law deliberately does not return;
 * - the bulk modulus used is the exact effective modulus
 *   (inverse compliance sum) for orthotropic laws and the law's K
 *   for isotropic laws.
 * This override can be turned off per behaviour with
 * `@OpenRadiossVolumetricCorrection[OpenRadioss] behaviour` (the
 * emitted VMOD switch then keeps the law's own pressure), which is
 * exactly the deviation from the native volumetric treatment described
 * above; that is why `native` remains the default policy.
 *
 * \section openradioss_eos Equations of state (/EOS) and user materials
 *
 * Findings from the Radioss sources on the /EOS/... cards (checked
 * 2026-10, OpenRadioss tree) — they answer a recurring user question
 * and delimit what this interface can do:
 *
 * - /EOS is NOT restricted to fluids. For the compatible laws the
 *   split is the standard solid one: the law returns the deviatoric
 *   stress, the EOS computes P(mu,E) with mu = RHO/RHO0 - 1, and
 *   mmain.F assembles `lbuf%sig = lbuf%sig*off - pnew` (eosmain is
 *   called with IFLAG=0 before the law, IFLAG=1 after it; see
 *   mmain.F90:798-812 and 1949-1988). The /EOS card is linked to its
 *   /MAT by IDENTIFIER EQUALITY (hm_read_eos.F:162-177, error 1663
 *   otherwise). Laws declaring `INIT_MAT_KEYWORD(MATPARAM,"EOS")`:
 *   LAW2, 3, 4, 6, 10, 12, 36, 41, 44, 49, 51, 97, 102, 103, 109,
 *   131, 133, 151. With IEOS == 0 the law applies its own pressure
 *   P = BULK*AMU instead (m2law.F:432-441) — the treatment this
 *   interface reproduces with its native volumetric policy.
 * - User materials CANNOT use /EOS. hm_read_mat_user_99.F:166-168
 *   declares only "SOLID_ALL"/"SHELL_ALL", never "EOS", so
 *   COMPATIBILITY_EOS stays 0 and
 *   check_mat_elem_prop_compatibility.F:250-255 rejects the deck with
 *   message 824. The engine user-law path (usermat_solid.F,
 *   MTN == 99 -> ENG_USERLIB_SIGEPS99) never calls eosmain and stores
 *   the returned stress verbatim; the SDK (ULAWINTBUF in
 *   law_userso.F) has no pressure/EOS/energy channel. This is a
 *   Radioss-side limitation applying to ALL user laws (hand-written
 *   userlib included), not an interface choice.
 * - Consequently the pressure of an MFront user law is exactly what
 *   the volumetric policy makes of it (see the section above), and
 *   the engine's EOS energy update (EINT -= dV*(P+PSH)/2) never runs
 *   for user laws. An isothermal EOS can be implemented INSIDE the
 *   behaviour (finite strain + Ismstr = 10 gives J = det(F),
 *   `@OpenRadiossVolumetricCorrection behaviour` keeps the law's
 *   pressure); caloric EOS (Gruneisen, JWL, ...) cannot, as the
 *   internal energy is never forwarded to the behaviour. Full /EOS
 *   support would need OpenRadioss changes: declare the "EOS"
 *   compatibility in the user-material starter reader, call eosmain
 *   around the user-law call, and return deviatoric-only stress.
 *
 * \section openradioss_recommendations Practical recommendations
 *
 * - Strain-based laws (J2 plasticity, rate-dependent metals, visco-
 *   elasticity in the small-strain sense): Ismstr = 1 gives the
 *   cleanest validated behavior; the default Ismstr = 4 also works for
 *   the deviatoric response after the volumetric fix, but the
 *   auto-switch is the fragile path (see above).
 * - Finite strain laws (hyperelasticity, etc.): Ismstr = 10 is
 *   required (only flag exporting F).
 * - Ismstr = 2/12 are only interesting with /DT/BRICK/CST (the engine
 *   option that switches locally-unstable elements to small strain,
 *   with a slight stress discontinuity at the switch).
 * - Performance: the integration algorithm dominates the law cost
 *   (implicit Newton ~6x native, RungeKutta rk54 ~3x, one-pass
 *   closed-form return via the Default DSL ~1.4x native). For
 *   native-parity performance, author laws in the Default DSL with a
 *   closed-form radial return mirroring the native algorithm.
 */

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>

#include "TFEL/Raise.hxx"
#include "MFront/TargetsDescription.hxx"
#include "MFront/LibraryDescription.hxx"
#include "MFront/MFrontWarningMode.hxx"
#include "MFront/MFrontUtilities.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/OpenRadiossInterface.hxx"

namespace mfront {

  //! \brief size of a symmetric tensor (Kelvin storage) in 3D
  static constexpr unsigned StensorSize = 6u;
  //! \brief size of a deformation gradient (3D) in MFront's storage order
  static constexpr unsigned TensorSize = 9u;

  //! \brief description of the supported behaviour formulations
  enum class Formulation { SMALL_STRAIN, FINITE_STRAIN };

  /*!
   * \brief return the formulation associated with the behaviour
   * \param[in] bd: behaviour description
   */
  static Formulation getFormulation(const BehaviourDescription& bd) {
    if (bd.getBehaviourType() ==
        BehaviourDescription::STANDARDFINITESTRAINBEHAVIOUR) {
      return Formulation::FINITE_STRAIN;
    }
    tfel::raise_if(
        bd.getBehaviourType() !=
            BehaviourDescription::STANDARDSTRAINBASEDBEHAVIOUR,
        "OpenRadiossInterface::getFormulation: "
        "only small strain and finite strain behaviours are supported");
    return Formulation::SMALL_STRAIN;
  }  // end of getFormulation

  //! \brief size of the gradient array for the given formulation
  static unsigned getGradientSize(const Formulation f) {
    return f == Formulation::FINITE_STRAIN ? TensorSize : StensorSize;
  }  // end of getGradientSize

  //! \brief number of extra UVAR slots used by the interface
  static unsigned getExtraUVARCount(const Formulation f,
                                    const bool frame_objective) {
    // small strain: 6 slots for the accumulated strain (see the engine
    // routine comment)
    // finite strain: 9 slots for the previous deformation gradient
    // orthotropic laws + frame policy 'objective': 9 more slots for the
    // previous material-frame rotation R (USERBUF%R11..R33) so that the
    // stored tensors can be re-expressed in the current local frame
    return (f == Formulation::FINITE_STRAIN ? TensorSize : StensorSize) +
           (frame_objective ? TensorSize : 0u);
  }  // end of getExtraUVARCount

  //! \brief 1-based buffer slot of the (i,j) component of a 3D tensor
  //! stored in MFront (TFEL) order. TFEL stores 3D tensors
  //! diagonal-first: [XX,YY,ZZ,XY,YX,XZ,ZX,YZ,ZY] — see
  //! TFEL/Math/Tensor (tensor::Id returns the three ones first, and
  //! operator() maps (0,1)->3, (1,0)->4, (0,2)->5, (2,0)->6,
  //! (1,2)->7, (2,1)->8). NOT row-major.
  static unsigned tslot(const unsigned i, const unsigned j) {
    if (i == j) {
      return i;  // (1,1)->1, (2,2)->2, (3,3)->3
    }
    if ((i == 1u) && (j == 2u)) {
      return 4u;  // XY
    } else if ((i == 2u) && (j == 1u)) {
      return 5u;  // YX
    } else if ((i == 1u) && (j == 3u)) {
      return 6u;  // XZ
    } else if ((i == 3u) && (j == 1u)) {
      return 7u;  // ZX
    } else if ((i == 2u) && (j == 3u)) {
      return 8u;  // YZ
    }
    return 9u;  // (3,2) ZY
  }  // end of tslot

  // The names of the generated sources and the symbol they export are
  // composed in several places (the ownership check, the build targets,
  // the emitters and the Fortran bind(C) clause). They are gathered
  // here so that renaming one of them cannot desynchronise the build
  // from the emitted code.

  //! \brief name of the generated starter source (`lecmuserNN.f`)
  static std::string lecmuserFileName(const std::string& mnum) {
    return "lecmuser" + mnum + ".f";
  }  // end of lecmuserFileName

  //! \brief name of the generated engine source (`luserNN.f`)
  static std::string luserFileName(const std::string& mnum) {
    return "luser" + mnum + ".f";
  }  // end of luserFileName

  //! \brief name of the generated C++ wrapper (`luserNN-interface.cxx`)
  static std::string wrapperFileName(const std::string& mnum) {
    return "luser" + mnum + "-interface.cxx";
  }  // end of wrapperFileName

  //! \brief symbol shared by the Fortran wrapper and its C++ definition
  static std::string wrapperSymbol(const std::string& mnum) {
    return "openradioss_luser" + mnum + "_interface";
  }  // end of wrapperSymbol

  /*!
   * \brief check that the sources generated for a given material number
   * belong to the behaviour about to be generated before they are
   * overwritten.
   *
   * The generated wrapper embeds the include of the behaviour-specific
   * header, which identifies its owner. Two behaviours sharing a material
   * number would silently overwrite each other's sources, so that case
   * must be reported; regenerating the *same* behaviour in place (the
   * normal edit/regenerate loop) must be allowed.
   * \param[in] mnum: zero-padded material number
   * \param[in] lecmuser_f: name of the generated starter source
   * \param[in] luser_f: name of the generated engine source
   * \param[in] interface_name: name of this interface, used to locate the
   * behaviour-specific include among the generic ones
   * \param[in] expected_header: behaviour-specific header included by the
   * wrapper of the behaviour being generated
   */
  static void checkGeneratedSourcesOwnership(
      const std::string& mnum,
      const std::string& lecmuser_f,
      const std::string& luser_f,
      const std::string& interface_name,
      const std::string& expected_header) {
    const auto wrapper_f = "src/" + wrapperFileName(mnum);
    auto wrapper = std::ifstream(wrapper_f);
    if (!wrapper) {
      // no wrapper: the sources can't be attributed to a behaviour, so
      // they may only be leftovers of an interrupted generation
      for (const auto& f2check : {lecmuser_f, luser_f}) {
        if (std::ifstream("src/" + f2check)) {
          tfel::raise(
              "file 'src/" + f2check + "' exists but '" + wrapper_f +
              "' does not: the previous generation in this directory was "
              "interrupted. Remove 'src/" +
              f2check + "' and run mfront again.");
        }
      }
      return;
    }
    const auto include_prefix =
        std::string("#include \"MFront/GenericBehaviour/");
    const auto expected = include_prefix + expected_header + "\"";
    // the wrapper also includes generic headers such as
    // MFront/GenericBehaviour/BehaviourData.hxx: only the include of the
    // behaviour-specific header identifies the owner
    const auto interface_suffix = "-" + interface_name + ".hxx\"";
    const auto is_owner_include = [&include_prefix,
                                   &interface_suffix](const std::string& l) {
      return (l.compare(0, include_prefix.size(), include_prefix) == 0) &&
             (l.size() >= include_prefix.size() + interface_suffix.size()) &&
             (l.compare(l.size() - interface_suffix.size(),
                        interface_suffix.size(), interface_suffix) == 0);
    };
    auto line = std::string{};
    auto owner = std::string{};
    while (std::getline(wrapper, line)) {
      if (line == expected) {
        // same behaviour: regenerating in place is expected
        return;
      }
      if (owner.empty() && is_owner_include(line)) {
        owner = line.substr(include_prefix.size(),
                            line.size() - include_prefix.size() - 1u);
      }
    }
    tfel::raise(
        "material number " + mnum +
        " has already been generated in this directory for another "
        "behaviour: the existing sources were generated for '" +
        (owner.empty() ? std::string("an unknown behaviour") : owner) +
        "' while this behaviour expects '" + expected_header +
        "'. Material numbers must be unique within a library: either give "
        "this behaviour another number (@OpenRadiossMaterialNumber), "
        "generate it in a dedicated directory, or remove the stale "
        "generated files (including 'src/lecmuser" +
        mnum + ".f', 'src/luser" + mnum + ".f', 'src/luser" + mnum +
        "-interface.cxx', and the previous behaviour's '-OpenRadioss.cxx' "
        "source and '.hxx' header) if they no longer correspond to this "
        "behaviour (for example after renaming the behaviour or its "
        "@Library).");
  }  // end of checkGeneratedSourcesOwnership

  std::string OpenRadiossInterface::getName() { return "OpenRadioss"; }

  const char* const OpenRadiossInterface::volumetricCorrectionPolicy =
      "openradioss::volumetricCorrectionPolicy";

  const char* const OpenRadiossInterface::materialNumber =
      "openradioss::materialNumber";

  const char* const OpenRadiossInterface::framePolicy =
      "openradioss::framePolicy";

  const char* const OpenRadiossInterface::stiffnessPolicy =
      "openradioss::stiffnessPolicy";

  unsigned short OpenRadiossInterface::getMaterialNumber(
      const BehaviourDescription& bd) {
    return bd.getAttribute<unsigned short>(OpenRadiossInterface::materialNumber,
                                           1u);
  }  // end of getMaterialNumber

  std::string OpenRadiossInterface::getMaterialNumberString(
      const BehaviourDescription& bd) {
    const auto mnum = std::to_string(getMaterialNumber(bd));
    // zero-padded on two digits, matching the LECMUSERNN / LUSERNN
    // Radioss naming conventions
    return std::string(2 - std::min(std::string::size_type{2}, mnum.size()),
                       '0') +
           mnum;
  }  // end of getMaterialNumberString

  std::string OpenRadiossInterface::getInterfaceName() const {
    return "OpenRadioss";
  }

  std::string OpenRadiossInterface::getLibraryName(
      const BehaviourDescription& bd) const {
    // same as the generic interface, except for the last-resort name
    if ((bd.getLibrary().empty()) && (bd.getMaterialName().empty())) {
      return "OpenRadiossBehaviour";
    }
    return GenericBehaviourInterface::getLibraryName(bd);
  }  // end of getLibraryName

  void OpenRadiossInterface::getTargetsDescription(
      TargetsDescription& td, const BehaviourDescription& bd) {
    GenericBehaviourInterface::getTargetsDescription(td, bd);
    const auto lib = this->getLibraryName(bd);
    auto& l = td.getLibrary(lib);
    const auto mnum = getMaterialNumberString(bd);
    insert_if(l.sources, lecmuserFileName(mnum));
    insert_if(l.sources, luserFileName(mnum));
    insert_if(l.sources, wrapperFileName(mnum));
  }  // end of getTargetsDescription

  std::pair<bool, OpenRadiossInterface::tokens_iterator>
  OpenRadiossInterface::treatKeyword(BehaviourDescription& bd,
                                     const std::string& k,
                                     const std::vector<std::string>& i,
                                     tokens_iterator current,
                                     const tokens_iterator end) {
    auto throw_if = [](const bool c, const std::string& m) {
      tfel::raise_if(c, "OpenRadiossInterface::treatKeyword: " + m);
    };
    auto check_interface_restriction = [&i, &k] {
      if (i.empty()) {
        reportWarning("keyword '" + k +
                      "' is used without being restricted "
                      "to the `OpenRadioss` interface, which could be a "
                      "portability issue. Please add [OpenRadioss] after "
                      "the keyword (i.e. replace '" +
                      k + "' by '" + k + "[OpenRadioss]')");
      }
    };
    if (k == "@OpenRadiossVolumetricCorrection") {
      if (!i.empty()) {
        if (std::find(i.begin(), i.end(), this->getName()) == i.end()) {
          return {false, current};
        }
      } else {
        check_interface_restriction();
      }
      throw_if(
          bd.hasAttribute(OpenRadiossInterface::volumetricCorrectionPolicy),
          "the volumetric correction policy has already been defined");
      throw_if(current == end, "unexpected end of file");
      const auto policy = [&current, &throw_if]() -> std::string {
        if ((current->value == "native") || (current->value == "behaviour")) {
          return current->value;
        }
        throw_if(true, "invalid volumetric correction policy '" +
                           current->value +
                           "', expected 'native' or 'behaviour'");
        return {};
      }();
      bd.setAttribute(OpenRadiossInterface::volumetricCorrectionPolicy, policy,
                      false);
      throw_if(++current == end, "unexpected end of file");
      throw_if(current->value != ";",
               "expected ';', read '" + current->value + "'");
      ++(current);
      return {true, current};
    }
    if (k == "@OpenRadiossFramePolicy") {
      if (!i.empty()) {
        if (std::find(i.begin(), i.end(), this->getName()) == i.end()) {
          return {false, current};
        }
      } else {
        check_interface_restriction();
      }
      throw_if(bd.hasAttribute(OpenRadiossInterface::framePolicy),
               "the frame policy has already been defined");
      throw_if(current == end, "unexpected end of file");
      const auto policy = [&current, &throw_if]() -> std::string {
        if ((current->value == "objective") || (current->value == "legacy")) {
          return current->value;
        }
        throw_if(true, "invalid frame policy '" + current->value +
                           "', expected 'objective' or 'legacy'");
        return {};
      }();
      bd.setAttribute(OpenRadiossInterface::framePolicy, policy, false);
      throw_if(++current == end, "unexpected end of file");
      throw_if(current->value != ";",
               "expected ';', read '" + current->value + "'");
      ++(current);
      return {true, current};
    }
    if (k == "@OpenRadiossStiffnessPolicy") {
      if (!i.empty()) {
        if (std::find(i.begin(), i.end(), this->getName()) == i.end()) {
          return {false, current};
        }
      } else {
        check_interface_restriction();
      }
      throw_if(bd.hasAttribute(OpenRadiossInterface::stiffnessPolicy),
               "the stiffness policy has already been defined");
      throw_if(current == end, "unexpected end of file");
      const auto policy = [&current, &throw_if]() -> std::string {
        if ((current->value == "native") || (current->value == "strict")) {
          return current->value;
        }
        throw_if(true, "invalid stiffness policy '" + current->value +
                           "', expected 'native' or 'strict'");
        return {};
      }();
      bd.setAttribute(OpenRadiossInterface::stiffnessPolicy, policy, false);
      throw_if(++current == end, "unexpected end of file");
      throw_if(current->value != ";",
               "expected ';', read '" + current->value + "'");
      ++(current);
      return {true, current};
    }
    if (k == "@OpenRadiossMaterialNumber") {
      if (!i.empty()) {
        if (std::find(i.begin(), i.end(), this->getName()) == i.end()) {
          return {false, current};
        }
      } else {
        check_interface_restriction();
      }
      throw_if(bd.hasAttribute(OpenRadiossInterface::materialNumber),
               "the material number has already been defined");
      throw_if(current == end, "unexpected end of file");
      const auto n = [&current, &end, &throw_if]() -> unsigned short {
        try {
          const auto v = CxxTokenizer::readUnsignedInt(current, end);
          if (v > 99u) {
            tfel::raise("value out of range");
          }
          return static_cast<unsigned short>(v);
        } catch (std::exception& e) {
          throw_if(true,
                   "could not read the material number (an integer in "
                   "[1:99]): " +
                       std::string(e.what()));
        }
        return 0;
      }();
      throw_if((n < 1) || (n > 99), "invalid material number '" +
                                        std::to_string(n) +
                                        "', expected an integer in [1:99]");
      bd.setAttribute(OpenRadiossInterface::materialNumber, n, false);
      throw_if(current == end, "unexpected end of file");
      throw_if(current->value != ";",
               "expected ';', read '" + current->value + "'");
      ++(current);
      return {true, current};
    }
    if (!i.empty()) {
      if (std::find(i.begin(), i.end(), this->getName()) != i.end()) {
        tfel::raise("unsupported key '" + k + "'");
      }
    }
    return {false, current};
  }  // end of OpenRadiossInterface::treatKeyword

  std::set<OpenRadiossInterface::Hypothesis>
  OpenRadiossInterface::getModellingHypothesesToBeTreated(
      const BehaviourDescription& bd) const {
    const auto& bh = bd.getModellingHypotheses();
    tfel::raise_if(bh.find(ModellingHypothesis::TRIDIMENSIONAL) == bh.end(),
                   "OpenRadiossInterface::getModellingHypothesesToBeTreated: "
                   "the 'Tridimensional' hypothesis is required");
    return {ModellingHypothesis::TRIDIMENSIONAL};
  }  // end of getModellingHypothesesToBeTreated

  void OpenRadiossInterface::endTreatment(const BehaviourDescription& bd,
                                          const FileDescription& fd) const {
    constexpr auto h = ModellingHypothesis::TRIDIMENSIONAL;
    const auto& d = bd.getBehaviourData(h);
    // --- checks
    if (!bd.isTemperatureDefinedAsTheFirstExternalStateVariable()) {
      tfel::raise(
          "the temperature must be defined as the first external state "
          "variable to be compatible with the OpenRadioss's interface");
    }
    if (d.getExternalStateVariables().size() != 1u) {
      tfel::raise(
          "external state variables other than the temperature are not "
          "supported by OpenRadioss's interface");
    }
    if (bd.getSymmetryType() != mfront::ISOTROPIC &&
        bd.getSymmetryType() != mfront::ORTHOTROPIC) {
      tfel::raise(
          "only isotropic or orthotropic behaviours are "
          "supported by OpenRadioss's interface");
    }
    const auto formulation = getFormulation(bd);
    const auto gsize = getGradientSize(formulation);
    const auto is_finite_strain = formulation == Formulation::FINITE_STRAIN;
    // volumetric correction policy ('native' by default)
    const auto volumetric_behaviour =
        bd.getAttribute<std::string>(
            OpenRadiossInterface::volumetricCorrectionPolicy, "native") ==
        "behaviour";
    // frame policy: for orthotropic behaviours the engine hands the law
    // tensors expressed in the element's orthotropic local frame
    // (/PROP/TYPE6, MREPLOC/MROTENSNS), which ROTATES with the element.
    // The 'objective' policy makes the generated engine routine store
    // the local-frame rotation R (USERBUF%R11..R33) in extra UVAR slots
    // and re-express the stored tensors in the current local frame at
    // each call (Q = R_new^T R_old; one-sided for two-point tensors,
    // two-sided for strains). It is OPT-IN while the strain-measure
    // semantics of the engine's ISORTH path are under verification (a
    // first attempt made the ortho/ LAW12 shear gate worse — see
    // tests/single-element/ortho/README.md); 'legacy' (the default)
    // keeps the pre-5.2 behaviour bit-exact. Isotropic behaviours never
    // see a rotation (USERBUF%R11..R33 is all zeros without
    // /PROP/TYPE6, verified empirically): the extra slots and transforms
    // are only emitted for orthotropic behaviours.
    const auto is_orthotropic = bd.getSymmetryType() == mfront::ORTHOTROPIC;
    const auto frame_objective =
        is_orthotropic &&
        (bd.getAttribute<std::string>(OpenRadiossInterface::framePolicy,
                                      "legacy") == "objective");
    const auto strict_stiffness =
        is_orthotropic &&
        (bd.getAttribute<std::string>(OpenRadiossInterface::stiffnessPolicy,
                                      "native") == "strict");
    // user material law number (1..99), selected by the
    // @OpenRadiossMaterialNumber keyword. The generated files and
    // entry symbols are numbered accordingly, so that several MFront
    // behaviours can be linked into a single dynamic user library and
    // selected independently through the /MAT/USER<NN> cards.
    const auto mnum = getMaterialNumberString(bd);
    const auto lecmuser_f = lecmuserFileName(mnum);
    const auto luser_f = luserFileName(mnum);
    // Fail on a material number already owned by another behaviour
    // BEFORE the generic sources are rewritten, so that a refused
    // generation leaves the sources of that other behaviour intact.
    const auto interface_name = this->getInterfaceName();
    checkGeneratedSourcesOwnership(
        mnum, lecmuser_f, luser_f, interface_name,
        bd.getLibrary() + bd.getClassName() + "-" + interface_name + ".hxx");

    GenericBehaviourInterface::endTreatment(bd, fd);

    // material properties
    const auto mprops = this->buildMaterialPropertiesList(bd, h);
    const auto nprops = [&mprops] {
      auto r = SupportedTypes::TypeSize{};
      if (!mprops.first.empty()) {
        const auto& m = mprops.first.back();
        r = m.offset;
        r += SupportedTypes::getTypeSize(m.type, m.arraySize);
        r -= mprops.second;
      }
      return r.getValueForModellingHypothesis(h);
    }();
    const auto nstatev = mfront::getTypeSize(d.getPersistentVariables())
                             .getValueForModellingHypothesis(h);
    // The engine zero-initialises UVAR, so nstatev == 0 is a valid
    // configuration (purely elastic laws without persistent variables).
    // However, the generated Fortran working arrays STATEV_BTS/ETS and
    // the C wrapper arrays isv0/isv1 must have a non-zero size
    // (zero-sized arrays and the corresponding `DO J = 1,0` loops are
    // legal Fortran, but zero-sized C arrays are not and the Fortran
    // <-> C interface declares fixed extents). We therefore allocate a
    // single dummy slot whose value is never used: the wrapper copies
    // it through unchanged and the behaviour never reads or writes it,
    // because the generated behaviour code knows there are no state
    // variables. The wrapper's ESTATEV constant is tied to this
    // decision; it must NOT be reduced to 0.
    const auto estatev = nstatev == 0 ? 1u : unsigned(nstatev);
    const auto nuvar =
        unsigned(nstatev) + getExtraUVARCount(formulation, frame_objective);
    const auto name = bd.getLibrary() + bd.getClassName();

    // persistent deformation gradient state variables must be
    // initialised to the identity at the first call: the engine
    // zero-initialises UVAR and a zero deformation gradient is
    // meaningless (the FiniteStrainSingleCrystal brick, for instance,
    // stores the elastic part of the deformation gradient in a
    // persistent state variable and inverts it — leaving it at zero
    // yields NaN stresses at the first call).
    const auto fgradients = [&d, &h]() {
      std::vector<std::pair<unsigned, std::string>> r;
      const auto& pv = d.getPersistentVariables();
      for (const auto& v : pv) {
        if ((v.type == "DeformationGradientTensor") && (v.arraySize == 1u)) {
          const auto o =
              mfront::getOffset(pv, v.name).getValueForModellingHypothesis(h);
          r.emplace_back(static_cast<unsigned>(o), v.name);
        }
      }
      return r;
    }();

    // --- failure / erosion wiring -------------------------------------
    // Radioss failure models are driven by USERBUF%DPLA (incremental
    // plastic strain) and elements can be deleted by writing OFF=0.
    // Both are tied to MFront state variables through their glossary
    // (or entry) names:
    //  - EquivalentPlasticStrain / EquivalentViscoplasticStrain (or a
    //    state variable simply named 'p'): plastic strain
    //  - Broken: element is deleted when the variable is non-zero
    //  - Damage: element is deleted when the variable reaches 1
    const auto find_statevar =
        [&d, &h](const std::initializer_list<const char*> names) -> int {
      const auto& pv = d.getPersistentVariables();
      for (const auto n : names) {
        // findByExternalName resolves the glossary name, else the entry
        // name, else the variable name itself: the one lookup that
        // covers all three cases
        const auto p = findByExternalName(pv, n);
        if (p != pv.end()) {
          const auto o =
              mfront::getOffset(pv, p->name).getValueForModellingHypothesis(h);
          return static_cast<int>(o) + 1;
        }
      }
      return 0;
    };
    const auto plaidx = find_statevar(
        {"EquivalentPlasticStrain", "EquivalentViscoplasticStrain", "p"});
    const auto brkidx = find_statevar({"Broken"});
    const auto dmgidx = brkidx == 0 ? find_statevar({"Damage"}) : 0;
    const auto sigyidx = find_statevar({"YieldStrength", "YieldStress"});
    const auto has_pla = plaidx != 0;

    // ============================================================
    // helper lambdas for Fortran code generation
    // ============================================================

    //! \brief emit a Fortran line, wrapping long expressions at 72 columns
    auto emit_wrapped = [](std::ostream& os, const std::string& head,
                           const std::string& expr) {
      // a head of 66 characters or more leaves no room for an expression
      // and would make the loop below emit an unbounded sequence of empty
      // continuation lines.
      tfel::raise_if(
          head.size() >= 66u,
          "OpenRadiossInterface::emit_wrapped: header is too long ('" + head +
              "')");
      auto remaining = expr;
      auto first = true;
      while (!remaining.empty()) {
        const auto width =
            first ? std::string::size_type{66 -
                                           std::min(std::string::size_type{66},
                                                    head.size())}
                  : std::string::size_type{66};
        const auto len = std::min(width, remaining.size());
        os << (first ? "      " + head : "     &") << remaining.substr(0, len)
           << '\n';
        remaining = remaining.substr(len);
        first = false;
      }
    };

    // ============================================================
    // lecmuserNN.f: starter routine (reads material parameters)
    // ============================================================
    // The material number has already been checked against the sources
    // generated by a previous run (checkGeneratedSourcesOwnership).
    auto out = std::ofstream("src/" + lecmuser_f);
    if (!out) {
      tfel::raise("could not open file 'src/" + lecmuser_f + "'");
    }
    out << "      SUBROUTINE LECMUSER" << mnum
        << "(IIN,IOUT,UPARAM,MAXUPARAM,NUPARAM,\n"
        << "     .                NUVAR,IFUNC,MAXFUNC,NFUNC,STIFINT,\n"
        << "     .                USERBUF)\n"
        << "      USE LAW_USER\n"
        << "      IMPLICIT NONE\n"
        << "      INTEGER IIN,IOUT,MAXUPARAM,NUPARAM,NUVAR,J,\n"
        << "     .        MAXFUNC,NFUNC,IFUNC(MAXFUNC)\n"
        << "      DOUBLE PRECISION   UPARAM(MAXUPARAM),STIFINT\n"
        << "      INTEGER UPERR\n"
        << "      TYPE(ULAWBUF) :: USERBUF\n";
    if (strict_stiffness && is_orthotropic) {
      out << "      DOUBLE PRECISION\n"
          << "     .    ORS11, ORS12, ORS13, ORS22, ORS23, ORS33,\n"
          << "     .    ORDET, C11, C22, C33\n";
    }
    out << "      NUPARAM = " << nprops << "\n"
        << "      IF(NUPARAM.GT.MAXUPARAM)THEN\n"
        << "        WRITE(IOUT,*)' ** ERROR : NUPARAM GT MAXUPARAM'\n"
        << "        WRITE(IOUT,*)'      NUPARAM =',NUPARAM,\n"
        << "     .               ' MAXUPARAM =',MAXUPARAM\n"
        // ARRET is required here: the starter keeps going after a plain
        // RETURN while NUPARAM still exceeds MAXUPARAM, and later code
        // loops over UPARAM(1:NUPARAM), i.e. overruns the array.
        << "        CALL ARRET(2)\n"
        << "      ENDIF\n";
    if (nprops != 0) {
      // List-directed READ: reads all NUPARAM values from the IIN stream.
      // Values are whitespace-separated and can span multiple records.
      // The /MAT/USER01 card must provide NUPARAM values after the
      // density line, one per line for clarity.
      //
      // The READ is guarded by IOSTAT so that a short /MAT/USER01 card
      // (fewer values than expected) produces an explicit, instructive
      // error instead of a bare Fortran runtime 'End of file' message.
      out << "C     USER PARAMETERS (one value per line)\n"
          << "      READ(IIN,*,IOSTAT=UPERR) (UPARAM(J), J = 1, NUPARAM)\n"
          << "      IF (UPERR.NE.0) THEN\n"
          << "        WRITE(IOUT,*)' ** ERROR : could not read ',NUPARAM,\n"
          << "     .     ' material property values from the /MAT/USER" << mnum
          << " card'\n"
          << "        WRITE(IOUT,*)'    Provide ',NUPARAM,\n"
          << "     .     ' numeric values (one per line, or separated by'\n"
          << "        WRITE(IOUT,*)'    blanks) after the density line.'\n"
          << "        WRITE(IOUT,*)'    Expected properties (in order):'\n";
      for (const auto& mp : mprops.first) {
        out << "        WRITE(IOUT,*)'      - " << mp.getExternalName()
            << "'\n";
      }
      out << "        CALL ARRET(2)\n"
          << "      END IF\n";
    }
    out << "C     NUMBER OF USER ELEMENT VARIABLES\n";
    out << "      NUVAR = " << nuvar << "\n";
    // The interface does not use Radioss functions, but NFUNC is an
    // output of the LECMUSERNN contract (see st_lecm99.F) and the
    // starter passes it uninitialised (hm_read_mat_user_99.F declares
    // a local NFUNC without initialising it): it must be set
    // explicitly.
    out << "      NFUNC = 0\n";
    // --- initial stiffness (STIFINT) and wave speed (ALONG)
    // exact external-name lookup (glossary > entry > variable name)
    const auto get_uparam_index = [&mprops, &h](const std::string& n) {
      for (const auto& mp : mprops.first) {
        if (mp.getExternalName() == n) {
          auto o = mp.offset;
          o -= mprops.second;
          return static_cast<int>(o.getValueForModellingHypothesis(h)) + 1;
        }
      }
      return -1;
    };
    // case-insensitive lookup on the raw variable name, used when the
    // variable has no glossary or entry name (e.g. 'K' for BulkModulus)
    const auto get_uparam_index_by_name = [&mprops, &h](const std::string& n) {
      for (const auto& mp : mprops.first) {
        if (mp.hasGlossaryName() || mp.hasEntryName()) {
          continue;
        }
        if (makeLowerCase(mp.name) == makeLowerCase(n)) {
          auto o = mp.offset;
          o -= mprops.second;
          return static_cast<int>(o.getValueForModellingHypothesis(h)) + 1;
        }
      }
      return -1;
    };
    const auto get_numeric_value = [&d,
                                    &findByExternalName_ = findByExternalName](
                                       const std::string& n, double& v) {
      const auto& ps = d.getParameters();
      auto p = findByExternalName_(ps, n);
      if (p == ps.end()) {
        // fall back on the raw parameter name (case-insensitive), only
        // if the parameter has no glossary or entry name
        p = std::find_if(
            ps.begin(), ps.end(), [&n](const VariableDescription& candidate) {
              return (!candidate.hasGlossaryName()) &&
                     (!candidate.hasEntryName()) &&
                     (makeLowerCase(candidate.name) == makeLowerCase(n));
            });
        if (p == ps.end()) {
          return false;
        }
      }
      if (!d.hasFloattingPointParameterDefaultValue(p->name)) {
        // a parameter may have no default value (it is then expected on
        // the mfront command line): let `quantity` try the next spelling
        // and eventually report the interface-specific diagnostic.
        return false;
      }
      v = d.getFloattingPointParameterDefaultValue(p->name);
      return true;
    };
    const auto fortran_double = [](const double v) {
      char b[32];
      std::snprintf(b, sizeof(b), "%.17E", v);
      auto r = std::string(b);
      const auto pos = r.find('E');
      if (pos != std::string::npos) {
        r[pos] = 'D';
      }
      return r;
    };
    const auto quantity =
        [&](const std::initializer_list<const char*> ns) -> std::string {
      for (const auto n : ns) {
        const auto s = std::string{n};
        const auto i = get_uparam_index(s);
        if (i == -1) {
          const auto i2 = get_uparam_index_by_name(s);
          if (i2 != -1) {
            return "UPARAM(" + std::to_string(i2) + ")";
          }
        } else {
          return "UPARAM(" + std::to_string(i) + ")";
        }
        double v;
        if (get_numeric_value(s, v)) {
          return "(" + fortran_double(v) + ")";
        }
      }
      return "";
    };
    // longitudinal elastic stiffness (lambda + 2 mu) for STIFINT and SOUNDSP
    auto stiffness_expr = std::string{};
    // bulk modulus expression (for the volumetric correction in luser01)
    auto bulk_expr = std::string{};
    // isotropic candidates, also used as a fallback for orthotropic
    // behaviours which do not expose all the orthotropic constants
    auto iso_stiffness_expr = std::string{};
    auto iso_bulk_expr = std::string{};
    auto deviatoric_fallback = false;
    {
      const auto E = quantity({"YoungModulus", "E", "ym"});
      const auto nu = quantity({"PoissonRatio", "nu", "nup"});
      if ((!E.empty()) && (!nu.empty())) {
        const auto den = "(1.d0+" + nu + ")*(1.d0-2.d0*" + nu + ")";
        iso_stiffness_expr = E + "*(1.d0-" + nu + ")/(" + den + ")";
        iso_bulk_expr = E + "/(3.d0*(1.d0-2.d0*" + nu + "))";
      } else {
        const auto K = quantity({"BulkModulus", "K", "bulk"});
        const auto G = quantity({"ShearModulus", "G", "mu"});
        if ((!K.empty()) && (!G.empty())) {
          iso_stiffness_expr = K + "+4.d0*" + G + "/3.d0";
          iso_bulk_expr = K;
        } else if (K.empty() && (!G.empty()) && is_finite_strain) {
          // purely deviatoric hyperelastic law: the volumetric stiffness is
          // undefined; use three times the shear modulus with a warning
          iso_stiffness_expr = "3.d0*" + G;
          iso_bulk_expr = G;
          deviatoric_fallback = true;
        }
      }
    }
    // orthotropic constants, looked up once: they drive the initial
    // stiffness, the bulk-modulus computation and the optional strict
    // time-step policy.
    const auto ortho_E1 =
        is_orthotropic ? quantity({"YoungModulus1", "E1"}) : std::string{};
    const auto ortho_E2 =
        is_orthotropic ? quantity({"YoungModulus2", "E2"}) : std::string{};
    const auto ortho_E3 =
        is_orthotropic ? quantity({"YoungModulus3", "E3"}) : std::string{};
    const auto ortho_nu12 =
        is_orthotropic ? quantity({"PoissonRatio12", "nu12"}) : std::string{};
    const auto ortho_nu23 =
        is_orthotropic ? quantity({"PoissonRatio23", "nu23"}) : std::string{};
    const auto ortho_nu13 =
        is_orthotropic ? quantity({"PoissonRatio13", "nu13"}) : std::string{};
    const auto has_ortho_constants =
        (!ortho_E1.empty()) && (!ortho_E2.empty()) && (!ortho_E3.empty()) &&
        (!ortho_nu12.empty()) && (!ortho_nu23.empty()) && (!ortho_nu13.empty());
    // orthotropic candidates. They take precedence over the isotropic
    // aliases when both are available: an orthotropic behaviour must not
    // silently use an isotropic bulk/stiffness just because it also
    // exposes YoungModulus/PoissonRatio.
    auto ortho_stiffness_expr = std::string{};
    if (is_orthotropic) {
      auto es = std::vector<std::string>{};
      for (const auto& e : {ortho_E1, ortho_E2, ortho_E3}) {
        if (!e.empty()) {
          es.push_back(e);
        }
      }
      // Match the native orthotropic laws' initial-stiffness estimate:
      // take the maximum Young modulus. This is not a strict upper bound
      // on the longitudinal stiffness C11 (which is larger than E1 for
      // positive Poisson ratios), but it is the choice made by the native
      // laws; use MAX(C11,C22,C33) explicitly if a strict bound is
      // required.
      if (es.size() == 1u) {
        ortho_stiffness_expr = es[0];
      } else if (es.size() > 1u) {
        ortho_stiffness_expr = "MAX(" + es[0];
        for (auto i = std::vector<std::string>::size_type{1u}; i != es.size();
             ++i) {
          ortho_stiffness_expr += "," + es[i];
        }
        ortho_stiffness_expr += ")";
      }
      if (ortho_stiffness_expr.empty() && is_finite_strain) {
        // orthotropic fallbacks
        if (!ortho_E1.empty()) {
          ortho_stiffness_expr = ortho_E1;
        } else {
          const auto G12 = quantity({"ShearModulus12", "G12"});
          if (!G12.empty()) {
            ortho_stiffness_expr = G12;
          }
        }
      }
    }
    if (!ortho_stiffness_expr.empty()) {
      stiffness_expr = ortho_stiffness_expr;
    } else {
      stiffness_expr = iso_stiffness_expr;
    }
    // the bulk expression is used by isotropic behaviours and as a
    // fallback for orthotropic behaviours which do not expose all the
    // orthotropic constants. The exact orthotropic bulk modulus is
    // preferred in the generated engine routine when it is available.
    bulk_expr = iso_bulk_expr;
    if (deviatoric_fallback && (stiffness_expr == iso_stiffness_expr)) {
      out << "      WRITE(IOUT,*)' ** WARNING : no bulk modulus'\n"
          << "      WRITE(IOUT,*)'    found for the initial stiffness'\n"
          << "      WRITE(IOUT,*)'    (STIFINT). Using 3 times the'\n"
          << "      WRITE(IOUT,*)'    shear modulus as a fallback.'\n";
    }
    auto stifint_emitted = false;
    if (strict_stiffness && has_ortho_constants) {
      out << "C     strict stiffness policy: use the largest longitudinal\n"
          << "C     stiffness MAX(C11,C22,C33), derived from the compliance\n"
          << "C     matrix, instead of the native MAX(E1,E2,E3) estimate.\n"
          << "      ORS11 = 1.D0/" << ortho_E1 << "\n"
          << "      ORS12 = -(" << ortho_nu12 << ")/" << ortho_E1 << "\n"
          << "      ORS13 = -(" << ortho_nu13 << ")/" << ortho_E1 << "\n"
          << "      ORS22 = 1.D0/" << ortho_E2 << "\n"
          << "      ORS23 = -(" << ortho_nu23 << ")/" << ortho_E2 << "\n"
          << "      ORS33 = 1.D0/" << ortho_E3 << "\n"
          << "      ORDET = ORS11*(ORS22*ORS33-ORS23*ORS23)\n"
          << "     .      - ORS12*(ORS12*ORS33-ORS23*ORS13)\n"
          << "     .      + ORS13*(ORS12*ORS23-ORS22*ORS13)\n"
          << "      IF (ORDET.GT.0.D0) THEN\n"
          << "        C11 = (ORS22*ORS33-ORS23*ORS23)/ORDET\n"
          << "        C22 = (ORS11*ORS33-ORS13*ORS13)/ORDET\n"
          << "        C33 = (ORS11*ORS22-ORS12*ORS12)/ORDET\n"
          << "        STIFINT = MAX(C11,C22,C33)\n"
          << "      ELSE\n";
      emit_wrapped(out, "        STIFINT = ", ortho_stiffness_expr);
      out << "        WRITE(IOUT,*)' ** WARNING : singular orthotropic'\n"
          << "        WRITE(IOUT,*)'    compliance matrix; using the native'\n"
          << "        WRITE(IOUT,*)'    MAX(E1,E2,E3) estimate for STIFINT.'\n"
          << "      END IF\n";
      stifint_emitted = true;
    } else if (strict_stiffness) {
      out << "      WRITE(IOUT,*)' ** WARNING : strict stiffness policy'\n"
          << "      WRITE(IOUT,*)'    requested but the orthotropic "
             "constants'\n";
      if (!ortho_stiffness_expr.empty()) {
        out << "      WRITE(IOUT,*)'    are incomplete; using the available'\n"
            << "      WRITE(IOUT,*)'    Young moduli for STIFINT.'\n";
      } else if (stiffness_expr.empty()) {
        out << "      WRITE(IOUT,*)'    are incomplete and no elastic "
               "property'\n"
            << "      WRITE(IOUT,*)'    is available for STIFINT.'\n";
      } else {
        out << "      WRITE(IOUT,*)'    are incomplete; using the available'\n"
            << "      WRITE(IOUT,*)'    isotropic elastic properties for "
               "STIFINT.'\n";
      }
    }
    if (stifint_emitted) {
      // STIFINT was written by the strict-policy block above.
    } else if (stiffness_expr.empty()) {
      if (is_finite_strain) {
        out << "      STIFINT = 0.D0\n"
            << "      WRITE(IOUT,*)' ** WARNING : no elastic material'\n"
            << "      WRITE(IOUT,*)'    property found to compute the'\n"
            << "      WRITE(IOUT,*)'    initial stiffness (STIFINT).'\n";
      } else {
        tfel::raise(
            "No way to compute the longitudinal elastic stiffness "
            "(lambda + 2 mu), required for the initial stiffness (STIFINT) "
            "and the speed of sound (SOUNDSP).\n"
            "Please define either YoungModulus and PoissonRatio or "
            "BulkModulus and ShearModulus as material properties (or "
            "parameters) of your behaviour.");
      }
    } else {
      emit_wrapped(out, "STIFINT = ", stiffness_expr);
    }
    out << "      RETURN\n"
        << "      END\n";
    out.close();

    // ============================================================
    // luserNN.f: engine routine (integrates the behaviour per element)
    // ============================================================
    out.open("src/" + luser_f);
    if (!out) {
      tfel::raise("could not open file 'src/" + luser_f + "'");
    }
    out << "      SUBROUTINE LUSER" << mnum << " (\n"
        << "     1     NEL    ,NUPARAM,NUVAR   ,NFUNC   ,IFUNC   ,NPF    ,\n"
        << "     2     TF     ,TIME   ,TIMESTEP,UPARAM  ,RHO     ,VOLUME ,\n"
        << "     3     EINT   ,NGL    ,SOUNDSP ,VISCMAX ,UVAR    ,OFF     ,\n"
        << "     4     SIGY   ,PLA    ,USERBUF)\n"
        << "\n"
        << "      USE LAW_USERSO\n"
        << "      IMPLICIT NONE\n"
        << "      INTEGER NEL, NUPARAM, NUVAR, NGL(NEL), IDX\n"
        << "      INTEGER NPF(*), NFUNC, IFUNC(NFUNC)\n"
        << "      DOUBLE PRECISION\n"
        << "     .   TIME,TIMESTEP,UPARAM(NUPARAM),\n"
        << "     .   RHO(NEL), VOLUME(NEL), EINT(NEL)\n"
        << "C     EINT is read-only for this interface: the engine adds the\n"
        << "C     internal-energy work increment after the user-law call.\n"
        << "      DOUBLE PRECISION TF(*)\n"
        << "      DOUBLE PRECISION SOUNDSP(NEL),VISCMAX(NEL)\n"
        << "      TYPE(ULAWINTBUF) :: USERBUF\n"
        << "      DOUBLE PRECISION UVAR(NEL,NUVAR)\n"
        << "C     OFF is a double-precision array (1=active, 0=deleted),\n"
        << "C     matching the SDK contract: OFF is my_real (DOUBLE\n"
        << "C     PRECISION in the double-precision build targeted here)\n"
        << "C     in Tools/userlib_sdk/source/interface_routines/\n"
        << "C     eng_sigeps99.F, and the SDK solid user-law template\n"
        << "C     (examples/USER_material_laws_for_solids_and_shells/\n"
        << "C     Solids/luser01.f) declares DOUBLE PRECISION OFF(NEL).\n"
        << "      DOUBLE PRECISION OFF(NEL),PLA(NEL), SIGY(NEL)\n"
        << "C     working arrays\n"
        << "      DOUBLE PRECISION\n"
        << "     .    SOUNDSP0, RHO0,\n"
        << "     .    EPS_BTS(" << gsize << "), EPS_ETS(" << gsize << "),\n"
        << "     .    SIG_BTS(6), SIG_ETS(6),\n"
        << "     .    STATEV_BTS(" << estatev << "), STATEV_ETS(" << estatev
        << "),\n"
        << "     .    T, ALONG, SQRT2,\n"
        << "     .    PMU, SL, THIRD, ONE, BULKV";
    if (formulation == Formulation::SMALL_STRAIN) {
      out << ",\n     .    ACC_EPS(6)";
    }
    if (is_finite_strain) {
      out << ",\n     .    FPREV0, FSUM";
    }
    if (is_orthotropic) {
      out << ",\n     .    ORS11, ORS12, ORS13, ORS22, ORS23, ORS33,"
             "\n     .    ORDET, ORDEN";
    }
    if (strict_stiffness && has_ortho_constants) {
      out << ",\n     .    C11, C22, C33";
    }
    if (frame_objective) {
      out << ",\n     .    R9N(9), R9P(9), Q33(3,3), E33(3,3), X33(3,3),"
             "\n     .    RNUM";
    }
    out << "\n";
    out << "      INTEGER J, PLAIDX, BRKIDX, DMGIDX, SIGYIDX, VMOD";
    if (frame_objective) {
      out << ", II, KK";
    }
    out << "\n";
    out << "      LOGICAL TEMPCHK";
    if (is_finite_strain) {
      out << ", FPSCHK";
    }
    if (is_orthotropic) {
      out << ", ORWARN";
    }
    out << "\n";
    out << "      SAVE TEMPCHK";
    if (is_finite_strain) {
      out << ", FPSCHK";
    }
    if (is_orthotropic) {
      out << ", ORWARN";
    }
    out << "\n";
    out << "C     The flags above only gate one-time diagnostics; they are "
           "not\n"
        << "C     part of the material state. No OpenMP directive is emitted:\n"
        << "C     Radioss owns task scheduling. Under concurrent user-law\n"
        << "C     calls, a one-time message may be printed more than once\n"
        << "C     (or missed); this never affects the material state.\n";
    out << "      DATA TEMPCHK /.TRUE./";
    if (is_finite_strain) {
      out << ", FPSCHK /.TRUE./";
    }
    if (is_orthotropic) {
      out << ", ORWARN /.TRUE./";
    }
    out << "\n";
    // C-interface to the C++ wrapper. The bind name is numbered
    // like the files, so that several behaviours coexist in one
    // dynamic user library.
    out << "      interface\n"
        << "         subroutine mfront_luser" << mnum << "_wrapper(\n"
        << "     .         sig_ets, soundsp, statev_ets,\n"
        << "     .         eps_bts, eps_ets, sig_bts,\n"
        << "     .         statev_bts, props, rho, T, dt)\n"
        << "     .       bind(c,name='" << wrapperSymbol(mnum) << "')\n"
        << "         use, intrinsic :: iso_c_binding, only: c_double\n"
        << "         implicit none\n"
        << "         real(kind=c_double), dimension(6), intent(out) :: "
           "sig_ets\n"
        << "         real(kind=c_double), intent(inout) :: soundsp\n"
        << "         real(kind=c_double), dimension(" << estatev
        << "), intent(out) :: statev_ets\n"
        << "         real(kind=c_double), dimension(" << gsize
        << "), intent(in) :: eps_bts\n"
        << "         real(kind=c_double), dimension(" << gsize
        << "), intent(inout) :: eps_ets\n"
        << "         real(kind=c_double), dimension(6), intent(in) :: "
           "sig_bts\n"
        << "         real(kind=c_double), dimension(" << estatev
        << "), intent(in) :: statev_bts\n"
        << "         real(kind=c_double), dimension(" << nprops
        << "), intent(in) :: props\n"
        << "         real(kind=c_double), intent(in), value :: rho\n"
        << "         real(kind=c_double), intent(in), value :: T\n"
        << "         real(kind=c_double), intent(in), value :: dt\n"
        << "         end subroutine mfront_luser" << mnum << "_wrapper\n"
        << "      end interface\n"
        << "      PLAIDX = " << plaidx << "\n"
        << "      BRKIDX = " << brkidx << "\n"
        << "      DMGIDX = " << dmgidx << "\n"
        << "      SIGYIDX = " << sigyidx << "\n"
        << "      SQRT2  = SQRT(2.D0)\n"
        << "      THIRD  = 1.D0/3.D0\n"
        << "      ONE    = 1.D0\n"
        << "      BULKV  = 0.D0\n"
        // volumetric correction policy: 'native' (default) replaces
        // the hydrostatic part of the returned stress by the
        // density-based pressure; 'behaviour' keeps the law's own
        // hydrostatic stress (@OpenRadiossVolumetricCorrection
        // behaviour;).
        << "      VMOD   = " << (volumetric_behaviour ? 0 : 1) << "\n"
        << "C     empty-FPS guard: checked on the first integrated element\n"
        << "C     only, then latched off (cheap sanity check for a global\n"
        << "C     Ismstr misconfiguration)\n";
    if (nstatev == 0) {
      // The C wrapper always uses ESTATEV slots (a dummy slot is kept
      // when the behaviour has no state variables). Initialise that slot
      // so that the wrapper never reads an undefined Fortran local.
      out << "      STATEV_BTS(1) = 0.D0\n"
          << "      STATEV_ETS(1) = 0.D0\n";
    }
    // longitudinal stiffness for the sound speed. This is the default
    // value; the strict orthotropic policy may override it in the
    // compliance block below.
    if (stiffness_expr.empty()) {
      out << "      ALONG  = 0.D0\n";
    } else {
      emit_wrapped(out, "ALONG  = ", stiffness_expr);
    }
    if (is_orthotropic) {
      // orthotropic strain-based laws: the engine's volumetric
      // correction replaces the hydrostatic part of the returned
      // stress with K*(1-RHO/RHO0), matching the native laws. Use
      // the exact effective bulk modulus of the orthotropic
      // stiffness matrix:
      //   K_eff = 1/(S11+S22+S33+2*(S12+S13+S23)),  S = inv(C)
      // with S the compliance built from the engineering constants
      // (the former Voigt average of C overestimates K by orders of
      // magnitude for strongly anisotropic materials).
      const auto OE1 = quantity({"YoungModulus1", "E1"});
      const auto OE2 = quantity({"YoungModulus2", "E2"});
      const auto OE3 = quantity({"YoungModulus3", "E3"});
      const auto ONU12 = quantity({"PoissonRatio12", "nu12"});
      const auto ONU23 = quantity({"PoissonRatio23", "nu23"});
      const auto ONU13 = quantity({"PoissonRatio13", "nu13"});
      if ((!OE1.empty()) && (!OE2.empty()) && (!OE3.empty()) &&
          (!ONU12.empty()) && (!ONU23.empty()) && (!ONU13.empty())) {
        out << "C     orthotropic effective bulk modulus (exact: the inverse\n"
            << "C     of the compliance sum S11+S22+S33+2(S12+S13+S23);\n"
            << "C     the former Voigt average of the stiffness matrix\n"
            << "C     overestimates K by orders of magnitude for strongly\n"
            << "C     anisotropic materials, measured 22x on a 175:1 E ratio)\n"
            << "      ORS11 = 1.D0/" << OE1 << "\n"
            << "      ORS12 = -(" << ONU12 << ")/" << OE1 << "\n"
            << "      ORS13 = -(" << ONU13 << ")/" << OE1 << "\n"
            << "      ORS22 = 1.D0/" << OE2 << "\n"
            << "      ORS23 = -(" << ONU23 << ")/" << OE2 << "\n"
            << "      ORS33 = 1.D0/" << OE3 << "\n"
            << "      ORDET = ORS11*(ORS22*ORS33-ORS23*ORS23)\n"
            << "     .      - ORS12*(ORS12*ORS33-ORS23*ORS13)\n"
            << "     .      + ORS13*(ORS12*ORS23-ORS22*ORS13)\n"
            << "      ORDEN = ORS11+ORS22+ORS33\n"
            << "     .      + 2.D0*(ORS12+ORS13+ORS23)\n"
            // the orthotropic-quality warnings are guarded by ORWARN
            // (a SAVE variable) so they print once per task, not once
            // per cycle
            << "      IF ((ORDEN.GT.0.D0).AND.(ORDET.GT.0.D0)) THEN\n"
            << "        BULKV = 1.D0/ORDEN\n";
        if (strict_stiffness) {
          out << "        C11 = (ORS22*ORS33-ORS23*ORS23)/ORDET\n"
              << "        C22 = (ORS11*ORS33-ORS13*ORS13)/ORDET\n"
              << "        C33 = (ORS11*ORS22-ORS12*ORS12)/ORDET\n"
              << "        ALONG = MAX(C11,C22,C33)\n";
        }
        out << "      ELSE\n"
            << "        BULKV = 0.D0\n"
            << "        IF (ORWARN) THEN\n"
            << "        WRITE(6,*)' ** WARNING : singular compliance'\n"
            << "        WRITE(6,*)'    matrix (zero determinant),'\n"
            << "        WRITE(6,*)'    no effective bulk modulus for'\n"
            << "        WRITE(6,*)'    the volumetric correction'\n"
            << "        WRITE(6,*)'    (BULKV = 0); correction disabled.'\n"
            << "        END IF\n"
            << "      END IF\n"
            << "      IF (BULKV.LE.0.D0) THEN\n"
            << "        IF (ORWARN) THEN\n"
            << "        WRITE(6,*)' ** WARNING : non-positive effective'\n"
            << "        WRITE(6,*)'    bulk modulus (BULKV =',BULKV,\n"
            << "     .     '), correction disabled.'\n"
            << "        ORWARN = .FALSE.\n"
            << "        END IF\n"
            << "      END IF\n";
      } else if (!bulk_expr.empty()) {
        // Orthotropic behaviour exposing only isotropic aliases: use the
        // isotropic bulk modulus as a fallback rather than silently
        // disabling the volumetric correction.
        out << "      IF (ORWARN) THEN\n"
            << "      WRITE(6,*)' ** WARNING : orthotropic behaviour"
               " without'\n"
            << "      WRITE(6,*)'    YoungModulus1/2/3 and"
               " PoissonRatio12/23/13,'\n"
            << "      WRITE(6,*)'    using the available isotropic modulus"
               " as a'\n"
            << "      WRITE(6,*)'    fallback for the volumetric"
               " correction.'\n"
            << "      ORWARN = .FALSE.\n"
            << "      END IF\n";
        emit_wrapped(out, "BULKV = ", bulk_expr);
      } else {
        // luser01.f has no IOUT unit: warnings go to the standard
        // output (unit 6), as the engine does in its own routines.
        out << "      IF (ORWARN) THEN\n"
            << "      WRITE(6,*)' ** WARNING : orthotropic behaviour"
               " without'\n"
            << "      WRITE(6,*)'    YoungModulus1/2/3 and"
               " PoissonRatio12/23/13,'\n"
            << "      WRITE(6,*)'    no effective bulk modulus for the"
               " volumetric'\n"
            << "      WRITE(6,*)'    correction (disabled, BULKV = 0).'\n"
            << "      ORWARN = .FALSE.\n"
            << "      END IF\n";
      }
    } else if (!bulk_expr.empty()) {
      emit_wrapped(out, "BULKV = ", bulk_expr);
    }
    // If no positive bulk modulus is available (missing or invalid
    // orthotropic constants, or no recognised elastic property),
    // replacing the hydrostatic stress would remove the law's pressure
    // and add nothing. Keep the law's own pressure in that case; the
    // correction block below is guarded by BULKV > 0.
    // element loop
    out << "      DO IDX = 1,NEL\n"
        << "        SIG_BTS(1) = USERBUF%SIGOXX(IDX)\n"
        << "        SIG_BTS(2) = USERBUF%SIGOYY(IDX)\n"
        << "        SIG_BTS(3) = USERBUF%SIGOZZ(IDX)\n"
        << "        SIG_BTS(4) = USERBUF%SIGOXY(IDX)*SQRT2\n"
        << "        SIG_BTS(5) = USERBUF%SIGOZX(IDX)*SQRT2\n"
        << "        SIG_BTS(6) = USERBUF%SIGOYZ(IDX)*SQRT2\n"
        << "        RHO0       = USERBUF%RHO0(IDX)\n"
        << "        T          = USERBUF%TEMP(IDX)\n"
        << "        IF (TEMPCHK.AND.(IDX.EQ.1)) THEN\n"
        << "          TEMPCHK = .FALSE.\n"
        << "          IF ((T.NE.T).OR.(T.LE.0.D0)) THEN\n"
        << "            PRINT *,'** MFront/OpenRadioss warning: the'\n"
        << "            PRINT *,'   temperature is zero or unset. Laws'\n"
        << "            PRINT *,'   using the Temperature external'\n"
        << "            PRINT *,'   state variable will see T=0.'\n"
        << "            PRINT *,'   Define the initial temperature'\n"
        << "            PRINT *,'   (e.g. /HEAT) if your law uses T.'\n"
        << "          END IF\n"
        << "        END IF\n"
        << "        SOUNDSP0   = SOUNDSP(IDX)\n";
    if (nstatev != 0) {
      out << "        DO J = 1," << nstatev << "\n"
          << "          STATEV_BTS(J) = UVAR(IDX,J)\n"
          << "        END DO\n";
      for (const auto& fg : fgradients) {
        const auto o = fg.first;
        std::string fsum = "FSUM = ";
        for (unsigned j = 0; j != 9u; ++j) {
          if (j != 0u) {
            fsum += "+";
          }
          fsum += "ABS(STATEV_BTS(" + std::to_string(o + j + 1u) + "))";
        }
        emit_wrapped(out, "", fsum);
        out << "        IF (FSUM.EQ.0.D0) THEN\n";
        for (unsigned j = 0; j != 3u; ++j) {
          out << "          STATEV_BTS(" << o + j + 1u << ") = 1.D0\n";
        }
        for (unsigned j = 3; j != 9u; ++j) {
          out << "          STATEV_BTS(" << o + j + 1u << ") = 0.D0\n";
        }
        out << "        END IF\n";
      }
    }
    // integrate only active elements with a positive time step. All
    // post-processing and write-back stay inside this branch so that
    // killed elements (OFF = 0) are never touched.
    out << "        IF ((OFF(IDX).EQ.1).AND.(TIMESTEP.GT.0.D0)) THEN\n";
    if (frame_objective) {
      // frame-objective handling for orthotropic behaviours under
      // /PROP/TYPE6: the engine hands the law tensors expressed in the
      // element's orthotropic local frame (MREPLOC/MROTENSNS), which
      // ROTATES with the element. The stored tensors (accumulated
      // strain / previous deformation gradient / persistent
      // deformation-gradient state variables) live in the PREVIOUS
      // local frame: re-express them in the current frame with
      // Q = R_new^T R_old before feeding the law. Q = identity when
      // the frame is not rotated (no /PROP/TYPE6: USERBUF%R11..R33 is
      // all zeros, verified empirically) or between two equal frames.
      // USERBUF%R is the local->global rotation (columns = material
      // axes in global coordinates); the component transform
      // old-local -> new-local is therefore Q = R_new^T R_old
      // (single-sided for two-point tensors, two-sided for strains).
      const auto rbase =
          unsigned(nstatev) + getExtraUVARCount(formulation, false) + 1u;
      out << "          R9N(1) = USERBUF%R11(IDX)\n"
          << "          R9N(2) = USERBUF%R12(IDX)\n"
          << "          R9N(3) = USERBUF%R13(IDX)\n"
          << "          R9N(4) = USERBUF%R21(IDX)\n"
          << "          R9N(5) = USERBUF%R22(IDX)\n"
          << "          R9N(6) = USERBUF%R23(IDX)\n"
          << "          R9N(7) = USERBUF%R31(IDX)\n"
          << "          R9N(8) = USERBUF%R32(IDX)\n"
          << "          R9N(9) = USERBUF%R33(IDX)\n";
      for (unsigned j = 0; j != 9u; ++j) {
        out << "          R9P(" << j + 1u << ") = UVAR(IDX," << rbase + j
            << ")\n";
      }
      out << "          RNUM = 0.D0\n"
          << "          DO J = 1,9\n"
          << "            RNUM = RNUM + ABS(R9P(J))\n"
          << "          END DO\n"
          << "          IF (RNUM.EQ.0.D0) THEN\n"
          << "C           first call (or frame-less element): Q = I\n"
          << "            DO II = 1,3\n"
          << "              DO KK = 1,3\n"
          << "                Q33(II,KK) = 0.D0\n"
          << "              END DO\n"
          << "              Q33(II,II) = 1.D0\n"
          << "            END DO\n"
          << "          ELSE\n"
          << "C           Q = R_new^T R_old (component transform\n"
          << "C           old-local -> new-local):\n"
          << "C           Q(i,j) = sum_k R_new(k,i) * R_old(k,j)\n"
          << "            DO II = 1,3\n"
          << "              DO KK = 1,3\n"
          << "                Q33(II,KK) = 0.D0\n"
          << "                DO J = 1,3\n"
          << "                  Q33(II,KK) = Q33(II,KK) +\n"
          << "     .                R9N(3*(J-1)+II)*R9P(3*(J-1)+KK)\n"
          << "                END DO\n"
          << "              END DO\n"
          << "            END DO\n"
          << "C           when Q is numerically the identity (fixed frame),\n"
          << "C           skip the transform entirely: keeps the legacy\n"
          << "C           path bit-exact\n"
          << "            RNUM = 0.D0\n"
          << "            DO II = 1,3\n"
          << "              DO KK = 1,3\n"
          << "                IF (II.EQ.KK) THEN\n"
          << "                  RNUM = RNUM + ABS(Q33(II,KK)-1.D0)\n"
          << "                ELSE\n"
          << "                  RNUM = RNUM + ABS(Q33(II,KK))\n"
          << "                END IF\n"
          << "              END DO\n"
          << "            END DO\n"
          << "            IF (RNUM.LE.1.D-12) THEN\n"
          << "              DO II = 1,3\n"
          << "                DO KK = 1,3\n"
          << "                  IF (II.EQ.KK) THEN\n"
          << "                    Q33(II,KK) = 1.D0\n"
          << "                  ELSE\n"
          << "                    Q33(II,KK) = 0.D0\n"
          << "                  END IF\n"
          << "                END DO\n"
          << "              END DO\n"
          << "            END IF\n"
          << "          END IF\n";
      // store the current frame for the next call
      for (unsigned j = 0; j != 9u; ++j) {
        out << "          UVAR(IDX," << rbase + j << ") = R9N(" << j + 1u
            << ")\n";
      }
      // rotate the persistent deformation-gradient state variables
      // (single-sided: two-point tensors, spatial side rotates):
      // F_new(i,k) = sum_j Q(i,j) F_old(j,k). MFront 3D tensor storage
      // is diagonal-first [XX,YY,ZZ,XY,YX,XZ,ZX,YZ,ZY] (TFEL
      // TFEL/Math/Tensor order — NOT row-major), so tensor(i,j) lives
      // at STATEV_BTS(o + tslot(i,j)). The statements below are written
      // out explicitly: the mapping never changes, and the generated
      // Fortran stays readable. The product is computed into X33
      // before overwriting (in-place would alias).
      for (const auto& fg : fgradients) {
        const auto o = fg.first;  // 0-based offset within the isv array
        out << "          X33(1,1) =\n"
            << "     .            Q33(1,1)*STATEV_BTS(" << o + tslot(1, 1)
            << ")+\n"
            << "     .            Q33(1,2)*STATEV_BTS(" << o + tslot(2, 1)
            << ")+\n"
            << "     .            Q33(1,3)*STATEV_BTS(" << o + tslot(3, 1)
            << ")\n"
            << "          X33(1,2) =\n"
            << "     .            Q33(1,1)*STATEV_BTS(" << o + tslot(1, 2)
            << ")+\n"
            << "     .            Q33(1,2)*STATEV_BTS(" << o + tslot(2, 2)
            << ")+\n"
            << "     .            Q33(1,3)*STATEV_BTS(" << o + tslot(3, 2)
            << ")\n"
            << "          X33(1,3) =\n"
            << "     .            Q33(1,1)*STATEV_BTS(" << o + tslot(1, 3)
            << ")+\n"
            << "     .            Q33(1,2)*STATEV_BTS(" << o + tslot(2, 3)
            << ")+\n"
            << "     .            Q33(1,3)*STATEV_BTS(" << o + tslot(3, 3)
            << ")\n"
            << "          X33(2,1) =\n"
            << "     .            Q33(2,1)*STATEV_BTS(" << o + tslot(1, 1)
            << ")+\n"
            << "     .            Q33(2,2)*STATEV_BTS(" << o + tslot(2, 1)
            << ")+\n"
            << "     .            Q33(2,3)*STATEV_BTS(" << o + tslot(3, 1)
            << ")\n"
            << "          X33(2,2) =\n"
            << "     .            Q33(2,1)*STATEV_BTS(" << o + tslot(1, 2)
            << ")+\n"
            << "     .            Q33(2,2)*STATEV_BTS(" << o + tslot(2, 2)
            << ")+\n"
            << "     .            Q33(2,3)*STATEV_BTS(" << o + tslot(3, 2)
            << ")\n"
            << "          X33(2,3) =\n"
            << "     .            Q33(2,1)*STATEV_BTS(" << o + tslot(1, 3)
            << ")+\n"
            << "     .            Q33(2,2)*STATEV_BTS(" << o + tslot(2, 3)
            << ")+\n"
            << "     .            Q33(2,3)*STATEV_BTS(" << o + tslot(3, 3)
            << ")\n"
            << "          X33(3,1) =\n"
            << "     .            Q33(3,1)*STATEV_BTS(" << o + tslot(1, 1)
            << ")+\n"
            << "     .            Q33(3,2)*STATEV_BTS(" << o + tslot(2, 1)
            << ")+\n"
            << "     .            Q33(3,3)*STATEV_BTS(" << o + tslot(3, 1)
            << ")\n"
            << "          X33(3,2) =\n"
            << "     .            Q33(3,1)*STATEV_BTS(" << o + tslot(1, 2)
            << ")+\n"
            << "     .            Q33(3,2)*STATEV_BTS(" << o + tslot(2, 2)
            << ")+\n"
            << "     .            Q33(3,3)*STATEV_BTS(" << o + tslot(3, 2)
            << ")\n"
            << "          X33(3,3) =\n"
            << "     .            Q33(3,1)*STATEV_BTS(" << o + tslot(1, 3)
            << ")+\n"
            << "     .            Q33(3,2)*STATEV_BTS(" << o + tslot(2, 3)
            << ")+\n"
            << "     .            Q33(3,3)*STATEV_BTS(" << o + tslot(3, 3)
            << ")\n"
            << "          STATEV_BTS(" << o + tslot(1, 1) << ") = X33(1,1)\n"
            << "          STATEV_BTS(" << o + tslot(2, 2) << ") = X33(2,2)\n"
            << "          STATEV_BTS(" << o + tslot(3, 3) << ") = X33(3,3)\n"
            << "          STATEV_BTS(" << o + tslot(1, 2) << ") = X33(1,2)\n"
            << "          STATEV_BTS(" << o + tslot(2, 1) << ") = X33(2,1)\n"
            << "          STATEV_BTS(" << o + tslot(1, 3) << ") = X33(1,3)\n"
            << "          STATEV_BTS(" << o + tslot(3, 1) << ") = X33(3,1)\n"
            << "          STATEV_BTS(" << o + tslot(2, 3) << ") = X33(2,3)\n"
            << "          STATEV_BTS(" << o + tslot(3, 2) << ") = X33(3,2)\n";
      }
    }
    if (formulation == Formulation::SMALL_STRAIN) {
      // Accumulate DEPS into UVAR slots: the law's total strain is the
      // sum of the native DE increments (the same increments the
      // built-in laws integrate). Self-accumulation is required: the
      // engine's own accumulated strain (USERBUF%EPSXX..ZZ) is rotated
      // by the element spin W every step, and RungeKutta/Implicit laws
      // derive their stress from the total strain — mixing the rotated
      // measure with our increments corrupts the response under shear
      // + spin (measured 19.6% on a gamma=0.6 shear case vs 2.2% with
      // self-accumulation).
      //
      // Volumetric: the law's Hooke response K*trace(eps) uses the
      // accumulated measure (tends to ln(J)), while native applies the
      // pressure from the density ratio (SIG -= K*AMU with
      // AMU = RHO/RHO0 - 1 = J - 1). The returned stress therefore has
      // its hydrostatic part replaced by -K*AMU = K*(1-RHO/RHO0) in the
      // engine routine, matching native exactly at any stretch. The
      // deviatoric response of isochoric J2-type laws is unaffected.
      const auto base = unsigned(nstatev) + 1u;
      out << "          DO J = 1,6\n"
          << "            ACC_EPS(J) = UVAR(IDX," << base << " + J - 1)\n"
          << "          END DO\n";
      if (frame_objective) {
        // re-express the accumulated strain in the current local frame:
        // E' = Q E Q^T. ACC_EPS is MFront's stensor (Kelvin) storage
        // [XX,YY,ZZ,sqrt2*XY,sqrt2*XZ,sqrt2*YZ]: build the full 3x3
        // matrix, rotate (two steps: E Q^T into X33, then Q X33 into
        // E33), extract back.
        out << "          E33(1,1) = ACC_EPS(1)\n"
            << "          E33(2,2) = ACC_EPS(2)\n"
            << "          E33(3,3) = ACC_EPS(3)\n"
            << "          E33(1,2) = ACC_EPS(4)/SQRT2\n"
            << "          E33(2,1) = E33(1,2)\n"
            << "          E33(1,3) = ACC_EPS(5)/SQRT2\n"
            << "          E33(3,1) = E33(1,3)\n"
            << "          E33(2,3) = ACC_EPS(6)/SQRT2\n"
            << "          E33(3,2) = E33(2,3)\n";
        // step 1: X = E Q^T  (X(j,k) = sum_l E(j,l) Q(k,l))
        for (unsigned j = 1u; j <= 3u; ++j) {
          for (unsigned k = 1u; k <= 3u; ++k) {
            out << "          X33(" << j << "," << k << ") =\n"
                << "     .            E33(" << j << ",1)*Q33(" << k << ",1)+\n"
                << "     .            E33(" << j << ",2)*Q33(" << k << ",2)+\n"
                << "     .            E33(" << j << ",3)*Q33(" << k << ",3)\n";
          }
        }
        // step 2: E' = Q X  (E'(i,k) = sum_j Q(i,j) X(j,k))
        for (unsigned i = 1u; i <= 3u; ++i) {
          for (unsigned k = 1u; k <= 3u; ++k) {
            out << "          E33(" << i << "," << k << ") =\n"
                << "     .            Q33(" << i << ",1)*X33(1," << k << ")+\n"
                << "     .            Q33(" << i << ",2)*X33(2," << k << ")+\n"
                << "     .            Q33(" << i << ",3)*X33(3," << k << ")\n";
          }
        }
        out << "          ACC_EPS(1) = E33(1,1)\n"
            << "          ACC_EPS(2) = E33(2,2)\n"
            << "          ACC_EPS(3) = E33(3,3)\n"
            << "          ACC_EPS(4) = SQRT2*E33(1,2)\n"
            << "          ACC_EPS(5) = SQRT2*E33(1,3)\n"
            << "          ACC_EPS(6) = SQRT2*E33(2,3)\n"
            << "          DO J = 1,6\n"
            << "            EPS_BTS(J) = ACC_EPS(J)\n"
            << "          END DO\n";
      } else {
        out << "          DO J = 1,6\n"
            << "            EPS_BTS(J) = ACC_EPS(J)\n"
            << "          END DO\n";
      }
      // EPS_ETS (end-of-step accumulated strain) is computed in both
      // branches: the frame branch transforms ACC_EPS first, the legacy
      // branch accumulates directly
      out << "          EPS_ETS(1) = ACC_EPS(1)+USERBUF%DEPSXX(IDX)\n"
          << "          EPS_ETS(2) = ACC_EPS(2)+USERBUF%DEPSYY(IDX)\n"
          << "          EPS_ETS(3) = ACC_EPS(3)+USERBUF%DEPSZZ(IDX)\n"
          << "          EPS_ETS(4) = ACC_EPS(4)+USERBUF%DEPSXY(IDX)/SQRT2\n"
          << "          EPS_ETS(5) = ACC_EPS(5)+USERBUF%DEPSZX(IDX)/SQRT2\n"
          << "          EPS_ETS(6) = ACC_EPS(6)+USERBUF%DEPSYZ(IDX)/SQRT2\n";
      out << "          DO J = 1,6\n"
          << "            UVAR(IDX," << base << " + J - 1) = EPS_ETS(J)\n"
          << "          END DO\n";
    } else {
      // finite strain: feed the deformation gradient from FPS
      const auto base = unsigned(nstatev) + 1u;
      out << "          FPREV0 = 0.D0\n"
          << "          DO J = 1,9\n"
          << "            EPS_BTS(J) = UVAR(IDX," << base << " + J - 1)\n"
          << "            FPREV0 = FPREV0 + ABS(EPS_BTS(J))\n"
          << "          END DO\n"
          << "          IF (FPREV0.EQ.0.D0) THEN\n"
          << "            EPS_BTS(1) = 1.D0\n"
          << "            EPS_BTS(2) = 1.D0\n"
          << "            EPS_BTS(3) = 1.D0\n"
          << "            EPS_BTS(4) = 0.D0\n"
          << "            EPS_BTS(5) = 0.D0\n"
          << "            EPS_BTS(6) = 0.D0\n"
          << "            EPS_BTS(7) = 0.D0\n"
          << "            EPS_BTS(8) = 0.D0\n"
          << "            EPS_BTS(9) = 0.D0\n"
          << "          END IF\n";
      if (frame_objective) {
        // re-express the stored (previous-frame) deformation gradient
        // in the current local frame: F' = Q F (single-sided,
        // two-point tensor, spatial side rotates). The incoming
        // USERBUF%FPS is already expressed in the current local frame
        // (usermat_solid.F rotates it with MROTENSNS for ISORTH
        // elements). MFront 3D tensor storage is diagonal-first
        // [XX,YY,ZZ,XY,YX,XZ,ZX,YZ,ZY] — see tslot(). Written out
        // explicitly: the mapping never changes.
        out << "          E33(1,1) = EPS_BTS(" << tslot(1, 1) << ")\n"
            << "          E33(1,2) = EPS_BTS(" << tslot(1, 2) << ")\n"
            << "          E33(1,3) = EPS_BTS(" << tslot(1, 3) << ")\n"
            << "          E33(2,1) = EPS_BTS(" << tslot(2, 1) << ")\n"
            << "          E33(2,2) = EPS_BTS(" << tslot(2, 2) << ")\n"
            << "          E33(2,3) = EPS_BTS(" << tslot(2, 3) << ")\n"
            << "          E33(3,1) = EPS_BTS(" << tslot(3, 1) << ")\n"
            << "          E33(3,2) = EPS_BTS(" << tslot(3, 2) << ")\n"
            << "          E33(3,3) = EPS_BTS(" << tslot(3, 3) << ")\n";
        // X = Q F  (X(i,k) = sum_j Q(i,j) F(j,k))
        for (unsigned i = 1u; i <= 3u; ++i) {
          for (unsigned k = 1u; k <= 3u; ++k) {
            out << "          X33(" << i << "," << k << ") =\n"
                << "     .            Q33(" << i << ",1)*E33(1," << k << ")+\n"
                << "     .            Q33(" << i << ",2)*E33(2," << k << ")+\n"
                << "     .            Q33(" << i << ",3)*E33(3," << k << ")\n";
          }
        }
        // back to MFront tensor order (diagonal-first — see tslot());
        // written out explicitly: the mapping never changes
        out << "          EPS_BTS(" << tslot(1, 1) << ") = X33(1,1)\n"
            << "          EPS_BTS(" << tslot(2, 2) << ") = X33(2,2)\n"
            << "          EPS_BTS(" << tslot(3, 3) << ") = X33(3,3)\n"
            << "          EPS_BTS(" << tslot(1, 2) << ") = X33(1,2)\n"
            << "          EPS_BTS(" << tslot(2, 1) << ") = X33(2,1)\n"
            << "          EPS_BTS(" << tslot(1, 3) << ") = X33(1,3)\n"
            << "          EPS_BTS(" << tslot(3, 1) << ") = X33(3,1)\n"
            << "          EPS_BTS(" << tslot(2, 3) << ") = X33(2,3)\n"
            << "          EPS_BTS(" << tslot(3, 2) << ") = X33(3,2)\n";
      }
      out << "          EPS_ETS(1) = USERBUF%FPSXX(IDX)\n"
          << "          EPS_ETS(2) = USERBUF%FPSYY(IDX)\n"
          << "          EPS_ETS(3) = USERBUF%FPSZZ(IDX)\n"
          << "          EPS_ETS(4) = USERBUF%FPSXY(IDX)\n"
          << "          EPS_ETS(5) = USERBUF%FPSYX(IDX)\n"
          << "          EPS_ETS(6) = USERBUF%FPSXZ(IDX)\n"
          << "          EPS_ETS(7) = USERBUF%FPSZX(IDX)\n"
          << "          EPS_ETS(8) = USERBUF%FPSYZ(IDX)\n"
          << "          EPS_ETS(9) = USERBUF%FPSZY(IDX)\n"
          << "          IF (FPSCHK.AND.USERBUF%NCYCLE.GT.0) THEN\n"
          << "            IF ((ABS(EPS_ETS(1))+ABS(EPS_ETS(2))+"
             "ABS(EPS_ETS(3))\n"
          << "     .          +ABS(EPS_ETS(4))+ABS(EPS_ETS(5))+"
             "ABS(EPS_ETS(6))\n"
          << "     .          +ABS(EPS_ETS(7))+ABS(EPS_ETS(8))+"
             "ABS(EPS_ETS(9)))\n"
          << "     .          .LT.1.E-12) THEN\n"
          << "              PRINT *,'** MFront/OpenRadioss error:'\n"
          << "              PRINT *,'   the deformation gradient (FPS)'\n"
          << "              PRINT *,'   is empty. A total strain element'\n"
          << "              PRINT *,'   formulation is required: set'\n"
          << "              PRINT *,'   Ismstr=10 in the /PROP card.'\n"
          << "              CALL ARRET(2)\n"
          << "            END IF\n"
          << "            FPSCHK = .FALSE.\n"
          << "          END IF\n";
      out << "          DO J = 1," << TensorSize << "\n"
          << "            UVAR(IDX," << base << " + J - 1) = EPS_ETS(J)\n"
          << "          END DO\n";
    }
    out << "          CALL MFRONT_LUSER" << mnum
        << "_WRAPPER(SIG_ETS, SOUNDSP0,\n"
        << "     .       STATEV_ETS, EPS_BTS, EPS_ETS, SIG_BTS, STATEV_BTS,\n"
        << "     .       UPARAM, RHO0, T, TIMESTEP)\n"
        << "        DO J = 1,6\n"
        << "          IF (SIG_ETS(J).NE.SIG_ETS(J)) THEN\n"
        << "            PRINT *,'** MFront/OpenRadioss error: NaN in'\n"
        << "            PRINT *,'   stress component ',J,' element ',IDX\n"
        << "            PRINT *,'   at cycle ',USERBUF%NCYCLE\n"
        << "            PRINT *,'   behaviour returned NaN stress. Check'\n"
        << "            PRINT *,'   the material parameters and the'\n"
        << "            PRINT *,'   deformation state.'\n"
        << "            CALL ARRET(2)\n"
        << "          END IF\n"
        << "        END DO\n"
        << "        IF ((VMOD.EQ.1).AND.(BULKV.GT.0.D0)) THEN\n"
        << "C         native volumetric correction: replace the\n"
        << "C         hydrostatic part of the returned stress by the\n"
        << "C         density-based pressure (matches the built-in\n"
        << "C         laws; overrides the law's own compressibility)\n"
        << "          PMU = BULKV*(ONE-RHO(IDX)/RHO0)\n"
        << "          SL = THIRD*(SIG_ETS(1)+SIG_ETS(2)+SIG_ETS(3))\n"
        << "          SIG_ETS(1) = SIG_ETS(1)-SL+PMU\n"
        << "          SIG_ETS(2) = SIG_ETS(2)-SL+PMU\n"
        << "          SIG_ETS(3) = SIG_ETS(3)-SL+PMU\n"
        << "        END IF\n"
        << "        USERBUF%SIGNXX(IDX) = SIG_ETS(1)\n"
        << "        USERBUF%SIGNYY(IDX) = SIG_ETS(2)\n"
        << "        USERBUF%SIGNZZ(IDX) = SIG_ETS(3)\n"
        << "        USERBUF%SIGNXY(IDX) = SIG_ETS(4)/SQRT2\n"
        << "        USERBUF%SIGNZX(IDX) = SIG_ETS(5)/SQRT2\n"
        << "        USERBUF%SIGNYZ(IDX) = SIG_ETS(6)/SQRT2\n"
        << "        IF (SOUNDSP0.GT.0) THEN\n"
        << "          SOUNDSP(IDX) = SOUNDSP0\n"
        << "        ELSE\n"
        // reference density ON PURPOSE: sqrt(stiffness/RHO0) is what
        // reproduces the native laws' time-step treatment bit-exactly
        // (the mfront-vs-native extreme pairs hold cycle parity only
        // with RHO0; a current-density variant shifts the cycle counts
        // in both directions and breaks the parity gates). The
        // theoretical non-conservatism under compression is an open
        // upstream question about the engine's own sound-speed
        // treatment.
        << "          SOUNDSP(IDX) = SQRT(ALONG/RHO0)\n"
        << "        END IF\n"
        // the interface exposes no viscous-strength channel: the
        // engine's VISCMAX stays zero (no artificial-viscosity
        // contribution from the user law to the time-step heuristics)
        << "        VISCMAX(IDX) = 0.0\n";
    if (has_pla) {
      // incremental + accumulated plastic strain (failure-model and HEPH
      // data). SIGY: laws tracking their current yield stress expose it
      // through a YieldStrength/YieldStress state variable (used by the
      // HEPH hourglass treatment); otherwise it is left untouched.
      out << "        IF (PLAIDX.GT.0) THEN\n"
          << "          USERBUF%DPLA(IDX) = STATEV_ETS(PLAIDX)\n"
          << "     .                      - STATEV_BTS(PLAIDX)\n"
          << "          PLA(IDX) = STATEV_ETS(PLAIDX)\n"
          << "        END IF\n"
          << "        IF (SIGYIDX.GT.0) THEN\n"
          << "          SIGY(IDX) = STATEV_ETS(SIGYIDX)\n"
          << "        ELSE\n"
          // no yield-stress state variable: make sure that a value
          // left by another law in the task-persistent array cannot be
          // consumed by the hourglass/failure treatment
          << "          SIGY(IDX) = 1.E30\n"
          << "        END IF\n";
    } else {
      // non-elastoplastic law: HEPH compatibility values. DPLA must
      // also be zeroed: the USERBUF buffer is task-persistent and
      // would otherwise leak the value of whatever plastic element
      // was integrated last into failure models consuming DPLA.
      out << "        USERBUF%DPLA(IDX) = 0.D0\n"
          << "        PLA(IDX) = 0.D0\n"
          << "        SIGY(IDX) = 1.E30\n";
    }
    if (brkidx != 0) {
      out << "        IF (BRKIDX.GT.0) THEN\n"
          << "          IF ((STATEV_ETS(BRKIDX).GT.0.5D0).AND.\n"
          << "     .        (OFF(IDX).EQ.1)) THEN\n"
          << "            OFF(IDX) = 0.D0\n"
          << "            PRINT *,'** MFront/OpenRadioss: element ',IDX,\n"
          << "     .              ' deleted (Broken variable set)'\n"
          << "          END IF\n"
          << "        END IF\n";
    }
    if (dmgidx != 0) {
      out << "        IF (DMGIDX.GT.0) THEN\n"
          << "          IF ((STATEV_ETS(DMGIDX).GE.1.D0).AND.\n"
          << "     .        (OFF(IDX).EQ.1)) THEN\n"
          << "            OFF(IDX) = 0.D0\n"
          << "            PRINT *,'** MFront/OpenRadioss: element ',IDX,\n"
          << "     .              ' deleted (Damage reached 1)'\n"
          << "          END IF\n"
          << "        END IF\n";
    }
    if (nstatev != 0) {
      out << "        DO J = 1," << nstatev << "\n"
          << "          UVAR(IDX,J) = STATEV_ETS(J)\n"
          << "        END DO\n";
    }
    // close the active-element branch opened above
    out << "        ENDIF\n";
    // (the Fortran-side DEBUG dump was removed: it was unreachable
    // (DEBUG hardcoded to 0) and superseded by the C++-side
    // -DMFRONT_OR_DEBUG dump, which is the documented mechanism)
    out << "      END DO\n"
        << "      RETURN\n"
        << "      END\n";
    out.close();

    // ============================================================
    // luser01-interface.cxx: C++ wrapper (calls the gb behaviour)
    // ============================================================
    const auto header = name + "-" + this->getInterfaceName() + ".hxx";
    const auto f = this->getFunctionNameForHypothesis(name, h);
    // the C symbol is numbered like the files, so that the wrapper of
    // each behaviour is uniquely resolved inside the dynamic library
    const auto csym = wrapperSymbol(mnum);
    const auto wrapper_f = wrapperFileName(mnum);
    out.open("src/" + wrapper_f);
    if (!out) {
      tfel::raise("could not open file 'src/" + wrapper_f + "'");
    }
    out << "#include <cstdlib>\n"
        << "#include <cstdio>\n"
        << "#include <cmath>\n"
        << "#include \"MFront/GenericBehaviour/BehaviourData.hxx\"\n"
        << "#include \"MFront/GenericBehaviour/" << header << "\"\n\n"
        << "#ifdef __cplusplus\n"
        << "extern \"C\" {\n"
        << "#endif\n\n"
        // Fortran ARRET (engine/source/system/arret.F): error
        // termination, resolved at load time against the engine.
        // Declared with an explicit interface to match the Fortran
        // call sites (ARRET(2)).
        << "void arret_(const int*);\n\n"
        << "void " << csym << "(\n"
        << "    double* const sig_ets, double* const speed_of_sound,\n"
        << "    double* const statev_ets, double* const eps_bts,\n"
        << "    double* const eps_ets, const double* const sig_bts,\n"
        << "    const double* const statev_bts, const double* const mps,\n"
        << "    const double rho, const double T, const double dt) {\n"
        // thread_local: the engine calls this routine concurrently from
        // OpenMP threads (LUSER01 is called per element group on the
        // task's data, but failures can happen simultaneously); a
        // shared static buffer would be a data race.
        << "  static thread_local char error_msg[512];\n"
        << "  constexpr unsigned GSIZE = " << gsize << "u;\n"
        << "  constexpr unsigned ESTATEV = " << estatev << "u;\n"
        << "  // OpenRadioss only supports 3D behaviours, whose stress and\n"
        << "  // energy objects have six components.\n"
        << "  constexpr unsigned STRESS_SIZE = 6u;\n"
        << "  // Request flags for the generic-behaviour integration, see\n"
        << "  // mfront/include/MFront/GenericBehaviour/Integrate.hxx:\n"
        << "  //  - K[0] = 100: K[0] > 50 selects the 'bs' (speed of\n"
        << "  //    sound) branch and gives Ke = K[0] - 100 = 0, so the\n"
        << "  //    NOSTIFFNESSREQUESTED branch (Ke < 0.5) is taken: no\n"
        << "  //    tangent operator is requested, but the speed of sound\n"
        << "  //    is computed. Radioss rebuilds its own stiffness from\n"
        << "  //    SOUNDSP/VISCMAX, so the tangent operator is never used;\n"
        << "  //  - K[1] = 0: Cauchy stress measure (what Radioss user laws\n"
        << "  //    must return, including at Ismstr=10);\n"
        << "  //  - K[2] = 0: unused (no tangent operator exported).\n"
        << "  double K[3] = {100.0, 0.0, 0.0};\n"
        << "  double rdt;\n"
        << "  mfront_gb_BehaviourData d;\n"
        << "  d.error_message = error_msg;\n"
        << "  d.K = K;\n"
        << "  d.rdt = &rdt;\n"
        << "  d.speed_of_sound = speed_of_sound;\n"
        << "  double e0[GSIZE], e1[GSIZE], sig0[STRESS_SIZE];\n"
        << "  double isv0[ESTATEV];\n"
        << "  // Scratch storage for the generic integration. It computes\n"
        << "  // the internal/dissipated energy when the behaviour defines\n"
        << "  // the corresponding method, but the Radioss user-law API has\n"
        << "  // no energy channel. The pointers must not be null:\n"
        << "  // Integrate.hxx dereferences them unconditionally in that\n"
        << "  // case. The values are discarded.\n"
        << "  double stored_energy[STRESS_SIZE] = {0.0};\n"
        << "  double dissipated_energy[STRESS_SIZE] = {0.0};\n"
        << "  for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "    e0[i] = eps_bts[i];\n"
        << "    e1[i] = eps_ets[i];\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != STRESS_SIZE; ++i) {\n"
        << "    sig0[i] = sig_bts[i];\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != ESTATEV; ++i) {\n"
        << "    isv0[i] = statev_bts[i];\n"
        << "    statev_ets[i] = statev_bts[i];\n"
        << "  }\n"
        << "  d.s0.gradients = e0;\n"
        << "  d.s0.thermodynamic_forces = sig0;\n"
        << "  d.s0.mass_density = &rho;\n"
        << "  d.s0.material_properties = mps;\n"
        << "  d.s0.internal_state_variables = isv0;\n"
        << "  d.s0.stored_energy = stored_energy;\n"
        << "  d.s0.dissipated_energy = dissipated_energy;\n"
        << "  d.s0.external_state_variables = &T;\n"
        << "  d.s1.gradients = e1;\n"
        << "  d.s1.thermodynamic_forces = sig_ets;\n"
        << "  d.s1.mass_density = &rho;\n"
        << "  d.s1.material_properties = mps;\n"
        << "  d.s1.internal_state_variables = statev_ets;\n"
        << "  d.s1.stored_energy = stored_energy;\n"
        << "  d.s1.dissipated_energy = dissipated_energy;\n"
        << "  d.s1.external_state_variables = &T;\n"
        << "  d.dt = dt;\n"
        << "#ifdef MFRONT_OR_DEBUG\n"
        << "  auto dump = [&](const char* tag, int rc) {\n"
        << "    fprintf(stderr, \"MFRONTDBG %s r=%i rdt=%g dt=%.17g\\n\", "
           "tag,\n"
        << "           rc, rdt, d.dt);\n"
        << "    for (unsigned i = 0; i != GSIZE; ++i)\n"
        << "      fprintf(stderr, \"  e0[%u]=%.17g e1[%u]=%.17g\\n\", i,\n"
        << "             d.s0.gradients[i], i, d.s1.gradients[i]);\n"
        << "    for (unsigned i = 0; i != STRESS_SIZE; ++i)\n"
        << "      fprintf(stderr, \"  s0[%u]=%.17g s1[%u]=%.17g\\n\", i,\n"
        << "             d.s0.thermodynamic_forces[i], i,\n"
        << "             d.s1.thermodynamic_forces[i]);\n"
        << "    for (unsigned i = 0; i != ESTATEV; ++i)\n"
        << "      fprintf(stderr, \"  isv0[%u]=%.17g isv1[%u]=%.17g\\n\", i,\n"
        << "             d.s0.internal_state_variables[i], i,\n"
        << "             d.s1.internal_state_variables[i]);\n"
        << "  };\n"
        << "#else\n"
        << "  auto dump = [](const char*, int) {};\n"
        << "#endif\n"
        << "  rdt = 1.0;\n"
        << "  const int arret_code = 2;\n"
        << "  error_msg[0] = '\\0';\n";
    if (is_finite_strain) {
      out << "  // Linear interpolation of F is used only as a fallback when\n"
          << "  // the behaviour asks for a smaller time step or fails. "
             "Reject\n"
          << "  // sub-steps whose interpolated deformation gradient is not\n"
          << "  // invertible instead of feeding a non-physical state to the\n"
          << "  // behaviour.\n"
          << "  auto det3 = [](const double* const f) {\n"
          << "    // MFront 3D tensor order: [XX,YY,ZZ,XY,YX,XZ,ZX,YZ,ZY]\n"
          << "    return f[0] * (f[1] * f[2] - f[7] * f[8]) -\n"
          << "           f[3] * (f[4] * f[2] - f[7] * f[6]) +\n"
          << "           f[5] * (f[4] * f[8] - f[1] * f[6]);\n"
          << "  };\n"
          << "  bool invalid_f = false;\n";
    }
    out << "  auto r = " << f << "(&d);\n"
        << "  dump(\"full_step\", int(r));\n"
        // sub-stepping: on dt reduction proposal (r==0) or failure (r<0),
        // integrate sequentially in sub-steps
        << "  unsigned nsub = 1u;\n"
        << "  for (unsigned attempt = 0; (r <= 0) && (attempt != 7u)"
        << (is_finite_strain ? " && !invalid_f" : "") << ";\n"
        << "       ++attempt) {\n"
        // avoid overflow when a behaviour returns a tiny positive rdt:
        // 1.0/rdt may be huge (or inf) and must be capped before the
        // conversion to unsigned
        << "    const double rdt_request =\n"
        << "        (rdt > 0.) ? (1.0 / rdt) : 2.0;\n"
        << "    nsub = (attempt == 0u)\n"
        << "        ? ((r == 0)\n"
        << "               ? ((rdt_request >= 100.0)\n"
        << "                      ? 100u\n"
        << "                      : ((rdt_request <= 2.0)\n"
        << "                             ? 2u\n"
        << "                             : unsigned(std::ceil(rdt_request))))\n"
        << "               : 2u)\n"
        << "        : 2u * nsub;\n"
        << "    if (nsub < 2u) nsub = 2u;\n"
        << "    if (nsub > 100u) nsub = 100u;\n"
        << "    for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "      e0[i] = eps_bts[i];\n"
        << "    }\n"
        << "    for (unsigned i = 0; i != STRESS_SIZE; ++i) {\n"
        << "      sig0[i] = sig_bts[i];\n"
        << "    }\n"
        << "    for (unsigned i = 0; i != ESTATEV; ++i) {\n"
        << "      isv0[i] = statev_bts[i];\n"
        << "      statev_ets[i] = statev_bts[i];\n"
        << "    }\n"
        << "    for (unsigned i = 1; i <= nsub; ++i) {\n"
        << "      const double a = double(i) / double(nsub);\n"
        << "      for (unsigned k = 0; k != GSIZE; ++k) {\n"
        << "        e1[k] = eps_bts[k] + a * (eps_ets[k] - eps_bts[k]);\n"
        << "      }\n";
    if (is_finite_strain) {
      out << "      if (!(det3(e1) > 0.0)) {\n"
          << "        fprintf(stderr, \"MFront/OpenRadioss: non-positive\"\n"
          << "                        \" deformation gradient determinant\"\n"
          << "                        \" in sub-stepping\\n\");\n"
          << "        r = -1;\n"
          << "        invalid_f = true;\n"
          << "        break;\n"
          << "      }\n";
    }
    out << "      d.dt = dt / double(nsub);\n"
        << "      rdt = 1.0;\n"
        << "      error_msg[0] = '\\0';\n"
        << "      r = " << f << "(&d);\n"
        << "      dump(\"sub_step\", int(r));\n"
        << "      if (r <= 0) break;\n"
        << "      for (unsigned k = 0; k != GSIZE; ++k) e0[k] = e1[k];\n"
        << "      for (unsigned k = 0; k != STRESS_SIZE; ++k) sig0[k] = "
           "sig_ets[k];\n"
        << "      for (unsigned k = 0; k != ESTATEV; ++k)\n"
        << "        isv0[k] = statev_ets[k];\n"
        << "    }\n"
        << "  }\n"
        << "  if (r <= 0) {\n"
        << "    // the sub-stepping attempts are exhausted: accepting a\n"
        << "    // partially integrated state (r==0) would leave the stored\n"
        << "    // gradients and state variables inconsistent, so treat it\n"
        << "    // as a failure\n"
        << "    fprintf(stderr, \"MFront/OpenRadioss: integration "
           "failed\\n\");\n"
        << "    if (r == 0) {\n"
        << "      fprintf(stderr, \"MFront/OpenRadioss: persistent dt\"\n"
        << "                      \" reduction request could not be\"\n"
        << "                      \" satisfied after sub-stepping\\n\");\n"
        << "    } else if (error_msg[0] != '\\0') {\n"
        << "      fprintf(stderr, \"MFront/OpenRadioss: %s\\n\", error_msg);\n"
        << "    }\n"
        << "    fprintf(stderr, \"MFront/OpenRadioss: dt=%g rdt=%g\\n\", dt,\n"
        << "           *(d.rdt));\n"
        << "    for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "      fprintf(stderr, \"  e0[%u]=%g e1[%u]=%g\\n\", i,\n"
        << "             d.s0.gradients[i], i, d.s1.gradients[i]);\n"
        << "    }\n"
        << "    for (unsigned i = 0; i != STRESS_SIZE; ++i) {\n"
        << "      fprintf(stderr, \"  s0[%u]=%g\\n\", i,\n"
        << "             d.s0.thermodynamic_forces[i]);\n"
        << "    }\n"
        // Terminate through the engine's own error machinery
        // (ARRET(2): error termination with MPI abort and proper
        // output-file handling) instead of std::abort(), so the run
        // leaves diagnostic traces in the Radioss listing files.
        // arret_ is resolved at load time against the engine; see
        // engine/source/system/arret.F.
        << "    fflush(stderr);\n"
        << "    arret_(&arret_code);\n"
        << "    // arret_ does not return; std::abort() is a safety net\n"
        << "    // (e.g. broken ARRET resolution in a non-engine harness).\n"
        << "    std::abort();\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "    eps_ets[i] = e1[i];\n"
        << "  }\n"
        << "} /* end of " << csym << " */\n\n"
        << "#ifdef __cplusplus\n"
        << "} /* end of extern \"C\" */\n"
        << "#endif\n";
    out.close();
  }  // end of endTreatment

  OpenRadiossInterface::~OpenRadiossInterface() = default;

}  // end of namespace mfront
