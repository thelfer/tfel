/*!
 * \file   mfront/src/OpenRadiossInterface.cxx
 * \brief  OpenRadioss interface
 * \author Thomas Helfer
 * \date   10/04/2025
 */

#include <iostream>
#include <cstdio>

#include <fstream>
#include "TFEL/Raise.hxx"
#include "TFEL/Glossary/Glossary.hxx"
#include "TFEL/Glossary/GlossaryEntry.hxx"
#include "MFront/TargetsDescription.hxx"
#include "MFront/LibraryDescription.hxx"
#include "MFront/MFrontUtilities.hxx"
#include "MFront/BehaviourDescription.hxx"
#include "MFront/OpenRadiossInterface.hxx"

/*
  TODOs and Current limitations

  - Currently 2D shells are not supported.
  - The materials are generated with the ID = 1, therefore, only one material
  is supported currently. In order to have serveral MFront generated materials
  in OpenRadioss, this interface should be updated (maybe by adding a RADIOSS)
  specific compilation flag/keyword that would allow the user to select the
  material number.
  - Double precision is used throughout the code, it is unlikely that we will
  ever support single precision routines.
  - Internal state variables do not seem to be correctly supported.
  - Finite strain behaviours are supported through the deformation gradient
  (FPS), which Radioss only provides with the total strain element
  formulation (Ismstr=10). The previous deformation gradient is stored in
  9 dedicated user variables; small strain behaviours keep using the 6
  user variables holding the accumulated strain.
  - Small/large strains: OpenRadioss defaults to a large strain formulation,
  but may dynamically change to a small strain approach if the time-step is
  small. The total strain (EPS) provided to user material laws is *not* the
  measure integrated by the incremental stress update (SIG_new = SIG_old +
  C:DEPS): EPS and sum(DEPS) differ, strongly so for the shear components
  under finite deformation (a factor ~4.5 was measured). Therefore, the
  engine routine accumulates the strain increments (DEPS) in dedicated user
  variable slots (the last 6 NUVAR entries) and feeds that consistent total
  strain to the behaviour.
  - Objectivity: Radioss does *not* apply any Jaumann/corotational
  correction to user material laws for isotropic solid elements. The stored
  stress is passed unrotated (USERBUF%SIGOXX = SO1, a direct copy, see
  eng_get_law_user_var.F), GAMA is the identity for isotropic laws
  (s4forc3.F) and the built-in laws perform plain SIG += C:DEPS updates in
  the global frame (m1law.F). The MREPLOC/MROTENS machinery is only used to
  build orthotropic material frames. The accumulated strain fed to the
  behaviour is therefore kept in the global frame as well, consistently
  with Radioss' native behaviour. In the small strain formulations
  (ISMSTR 11/12), Radioss rotates the stored total strain by the element
  rigid body spin (usermat_solid.F), which provides a first-order
  objectivity for total-strain based laws.
  - The speed of sound is computed from the elastic material properties
  (c = sqrt((lambda + 2 mu) / rho0)), which requires the behaviour to define
  either YoungModulus and PoissonRatio or BulkModulus and ShearModulus.
  MFront itself has no speed-of-sound support yet; once available, the value
  computed by the behaviour could be used instead.
  - Stress tensor storage: stresses and strains are exchanged using plain
  engineering conventions (tensor shear stresses, engineering gamma shear
  strains) and converted to/from MFront's Kelvin storage (sqrt(2) * shear
  components) in the generated engine routine.
  - Plastic and viscous deformation/stresses need to be figured out
*/

namespace mfront {

  std::string OpenRadiossInterface::getName() { return "OpenRadioss"; }

  std::string OpenRadiossInterface::getInterfaceName() const {
    return "OpenRadioss";
  }

  std::string OpenRadiossInterface::getLibraryName(
      const BehaviourDescription& bd) const {
    if (bd.getLibrary().empty()) {
      if (!bd.getMaterialName().empty()) {
        return bd.getMaterialName() + "-" + this->getInterfaceName();
      } else {
        return "OpenRadiossBehaviour";
      }
    }
    return bd.getLibrary() + "-" + this->getInterfaceName();
  }  // end of getLibraryName

  void OpenRadiossInterface::getTargetsDescription(
      TargetsDescription& td, const BehaviourDescription& bd) {
    GenericBehaviourInterface::getTargetsDescription(td, bd);
    const auto lib = this->getLibraryName(bd);
    auto& l = td.getLibrary(lib);
    insert_if(l.sources, "lecmuser01.f");
    insert_if(l.sources, "luser01.f");
    insert_if(l.sources, "luser01-interface.cxx");
  }  // end of getTargetsDescription

  std::pair<bool, OpenRadiossInterface::tokens_iterator>
  OpenRadiossInterface::treatKeyword(BehaviourDescription&,
                                     const std::string& k,
                                     const std::vector<std::string>& i,
                                     tokens_iterator current,
                                     const tokens_iterator) {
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
    // TODO shell elements are also supported
    tfel::raise_if(bh.find(ModellingHypothesis::TRIDIMENSIONAL) == bh.end(),
                   "OpenRadiossInterface::getModellingHypothesesToBeTreated : "
                   "the 'Tridimensional' hypothesis is not supported by the behaviour, "
                   "which is required for the OpenRadioss interface");
    return {ModellingHypothesis::TRIDIMENSIONAL};
  }  // end of getModellingHypothesesToBeTreated

  void OpenRadiossInterface::endTreatment(const BehaviourDescription& bd,
                                          const FileDescription& fd) const {
    constexpr auto h = ModellingHypothesis::TRIDIMENSIONAL;
    const auto& d = bd.getBehaviourData(h);

    if (!bd.isTemperatureDefinedAsTheFirstExternalStateVariable()) {
      tfel::raise(
          "the temperature must be defined as the first external state "
          "variable to be compatible with the OpenRadioss's interface");
    }
    // TODO, check if external variables are supported!
    if(d.getExternalStateVariables().size() != 1u){
      tfel::raise(
          "external state variables other than the temperature are not "
          "supported by OpenRadioss's interface");
    }

    // TODO Anisotropic behaviours are also supported, delete
    if (bd.getSymmetryType() != mfront::ISOTROPIC && bd.getSymmetryType() != mfront::ORTHOTROPIC) {
      tfel::raise(
          "only isotropic or orthotropic behaviours are "
          "supported by OpenRadioss's interface");
    }

    // Finite strain behaviours are supported through the deformation
    // gradient (FPS) provided by Radioss, which requires the total strain
    // element formulation (Ismstr=10). Small strain behaviours are
    // supported through the accumulated strain increments, see the
    // generated engine routine below.
    const auto is_finite_strain =
        bd.getBehaviourType() ==
        BehaviourDescription::STANDARDFINITESTRAINBEHAVIOUR;
    if (!is_finite_strain &&
        bd.getBehaviourType() !=
            BehaviourDescription::STANDARDSTRAINBASEDBEHAVIOUR) {
      tfel::raise(
          "Only small strain and finite strain behaviours are "
          "supported by OpenRadioss's interface.");
    }
    // size of the gradient: strain (6) or deformation gradient (9)
    const auto gsize = is_finite_strain ? 9u : 6u;

    GenericBehaviourInterface::endTreatment(bd, fd);
    // generating the starter sources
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
    auto out = std::ofstream("src/lecmuser01.f");
    if (!out) {
      tfel::raise("could not open file 'src/lecmuser01.f'");
    }
    out << "      SUBROUTINE "
        << "LECMUSER01(IIN,IOUT,UPARAM,MAXUPARAM,NUPARAM, \n"
        << "     .                NUVAR,IFUNC,MAXFUNC,NFUNC,STIFINT,\n"
        << "     .                USERBUF)\n"
        << "      USE LAW_USER\n"
        << "      IMPLICIT NONE\n"
        << "      INTEGER IIN,IOUT,MAXUPARAM,NUPARAM,NUVAR,J,\n"
        << "     .        MAXFUNC,NFUNC,IFUNC(MAXFUNC)\n"
        << "      DOUBLE PRECISION   UPARAM(MAXUPARAM),STIFINT\n"
        << "      TYPE(ULAWBUF) :: USERBUF\n"
        << "      NUPARAM = " << nprops << "\n"
        << "      IF(NUPARAM.GT.MAXUPARAM)THEN\n"
        << "        WRITE(IOUT,*)' ** ERROR : NUPARAM GT MAXUPARAM'\n"
        << "        WRITE(IOUT,*)'      NUPARAM =',NUPARAM,\n"
        << "     .               ' MAXUPARAM =',MAXUPARAM\n"
        << "        RETURN\n"
        << "      ENDIF\n";
    if (nprops != 0) {
      out << "C\n"
          << "C-----------------------------------------------\n"
          << "C     INPUT FILE READING (USER DATA)\n"
          << "C-----------------------------------------------\n"
          << "\n"
          // List-directed READ: reads all NUPARAM values from the IIN
          // stream. Values are whitespace-separated and can span multiple
          // records. This avoids the hm_reader 80-char line limitation
          // for laws with many properties. The /MAT/USER01 card must
          // provide NUPARAM values after the density line.
          << "      READ(IIN,*) (UPARAM(J), J = 1, NUPARAM)\n";
    }
    out << "C-------------------------------------------------\n"
        << "C     NUMBER OF USER ELEMENT VARIABLES AND CURVES\n"
        << "C-------------------------------------------------\n";
    const auto nstatev = mfront::getTypeSize(d.getPersistentVariables())
                             .getValueForModellingHypothesis(h);
    // 6 extra slots are reserved at the end of the user variables to store
    // the accumulated (total) strain of small strain behaviours, 9 for the
    // previous deformation gradient of finite strain behaviours, see the
    // note in the generated engine routine below.
    out << "      NUVAR = " << nstatev + (is_finite_strain ? 9u : 6u) << '\n';
    // TODO, we are not setting the number of curves that the material
    // is going to use... Do we even want to allow for such a thing?

    // Longitudinal elastic stiffness (lambda + 2 mu). This is the stiffness
    // modulus expected in STIFINT (see the userlib documentation: used for
    // the initial time step computation) and it gives the elastic wave speed
    // c = sqrt((lambda + 2 mu) / rho0) used for SOUNDSP. Supported inputs,
    // in priority order:
    // - YoungModulus and PoissonRatio
    // - BulkModulus and ShearModulus
    // Each quantity may either be a material property (then referenced
    // through UPARAM, whose values are read from the input deck at runtime)
    // or a constant parameter.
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
    const auto get_numeric_value = [&d](const std::string& n, double& v) {
      const auto& ps = d.getParameters();
      const auto p = findByExternalName(ps, n);
      if (p == ps.end()) {
        return false;
      }
      v = d.getFloattingPointParameterDefaultValue(p->name);
      return true;
    };
    const auto fortran_double = [](const double v) {
      char b[32];
      std::snprintf(b, sizeof(b), "%.17E", v);
      auto r = std::string(b);
      auto pos = r.find('E');
      if (pos != std::string::npos) {
        r[pos] = 'D';
      }
      return r;
    };
    // returns a Fortran expression evaluating to the glossary quantity `n`,
    // or an empty string if it is neither a material property nor a parameter
    const auto quantity = [&](const std::string& n) -> std::string {
      const auto i = get_uparam_index(n);
      if (i != -1) {
        return "UPARAM(" + std::to_string(i) + ")";
      }
      double v;
      if (get_numeric_value(n, v)) {
        return "(" + fortran_double(v) + ")";
      }
      return "";
    };
    auto stiffness_expr = std::string{};
    {
      const auto e = quantity(tfel::glossary::Glossary::YoungModulus);
      const auto nu = quantity(tfel::glossary::Glossary::PoissonRatio);
      if ((!e.empty()) && (!nu.empty())) {
        stiffness_expr = e + "*(1.d0-" + nu + ")"
                         "/((1.d0+" + nu + ")*(1.d0-2.d0*" + nu + "))";
      } else {
        const auto k = quantity(tfel::glossary::Glossary::BulkModulus);
        const auto g = quantity(tfel::glossary::Glossary::ShearModulus);
        if ((!k.empty()) && (!g.empty())) {
          stiffness_expr = k + "+4.d0*" + g + "/3.d0";
        }
      }
    }
    if (stiffness_expr.empty()) {
      // Orthotropic fallbacks: rough estimates of the longitudinal stiffness
      // along the material direction 1, only meant for the initial time step
      // and the sound speed estimate.
      const auto e1 = quantity(tfel::glossary::Glossary::YoungModulus1);
      if (!e1.empty()) {
        stiffness_expr = e1;
      } else {
        const auto g12 = quantity(tfel::glossary::Glossary::ShearModulus12);
        if (!g12.empty()) {
          stiffness_expr = g12;
        }
      }
    }
    // Fixed-form Fortran emitter, wrapping expressions over 72 columns
    // using continuation lines.
    const auto emit_wrapped = [&out](const std::string& head,
                                     const std::string& expr) {
      auto remaining = expr;
      auto first = true;
      while (!remaining.empty()) {
        const auto width =
            first ? std::string::size_type{66 - std::min(
                                                  std::string::size_type{66},
                                                  head.size())}
                  : std::string::size_type{66};
        const auto len = std::min(width, remaining.size());
        if (first) {
          out << "      " << head << remaining.substr(0, len) << '\n';
        } else {
          out << "     &" << remaining.substr(0, len) << '\n';
        }
        remaining = remaining.substr(len);
        first = false;
      }
    };
    if (stiffness_expr.empty()) {
      if (is_finite_strain) {
        // Finite strain behaviours may compute the speed of sound
        // themselves (returned through the SOUNDSP0 plumbing, see the
        // generated engine routine). The initial stiffness then only
        // affects the time step estimated by the starter.
        out << "C-------------------------------------------------\n"
            << "C     INITIAL STIFFNESS                           \n"
            << "C-------------------------------------------------\n"
            << "      STIFINT = 0.D0\n"
            << "      WRITE(IOUT,*)' ** WARNING : no elastic material'\n"
            << "      WRITE(IOUT,*)'    property found to compute the'\n"
            << "      WRITE(IOUT,*)'    initial stiffness (STIFINT).'\n"
            << "      WRITE(IOUT,*)'    Define BulkModulus/ShearModulus'\n"
            << "      WRITE(IOUT,*)'    or YoungModulus/PoissonRatio for'\n"
            << "      WRITE(IOUT,*)'    a better initial time step.'\n";
      } else {
        tfel::raise(
            "No way to compute the longitudinal elastic stiffness "
            "(lambda + 2 mu), required for the initial stiffness (STIFINT) "
            "and the speed of sound (SOUNDSP).\n"
            "Please define either YoungModulus and PoissonRatio or BulkModulus "
            "and ShearModulus as material properties (or parameters) of your "
            "behaviour.\n"
            "Example: young.setGlossaryName(\"YoungModulus\");\n"
            "         nu.setGlossaryName(\"PoissonRatio\");");
      }
    } else {
    out << "C-------------------------------------------------\n"
        << "C     INITIAL STIFFNESS                           \n"
        << "C-------------------------------------------------\n";
    emit_wrapped("STIFINT = ", stiffness_expr);
    }

    // C
    // C-------------------------------------------------
    // C     OUTPUT FILE PRINT
    // C-------------------------------------------------
    //       WRITE(IOUT,1000)
    //       WRITE(IOUT,1100)E,NU,FID,SCAL
    // C
    //  1000 FORMAT(
    //      & 5X,'  "+ bd.getClassName() + " ',/,
    //      & 5X,'          compiled with TFEL ',/,
    //      & 5X,'                                            ',/,
    //      & 5X,'         ---------------------              ',/,
    //      & 5X,'             only SOLIDS !!!                ',/,
    //      & 5X,'         ---------------------              ',//)
    //  1100 FORMAT(
    //      & 5X,'E . . . . . . . . . . . . . . . . . . .=',E12.4/
    //      & 5X,'NU. . . . . . . . . . . . . . . . . . .=',E12.4/
    //      & 5X,'Temperature FUNCTION ID . . . . . . . .=',I10/
    //      & 5X,'Scaling factor for FUNCTION Ordinate. .=',E12.4//)
    // C
    // C-------------------------------------------------
    out << "      RETURN\n"
        << "      END\n";
    out.close();
    // generating the engine source for solids
    out.open("src/luser01.f");
    if (!out) {
      tfel::raise("could not open file 'src/luser01.f'");
    }
    const auto estatev = nstatev == 0 ? 1 : nstatev;
    out << "      SUBROUTINE LUSER01 (\n"
        << "     1     NEL    ,NUPARAM,NUVAR   ,NFUNC   ,IFUNC   ,NPF    ,\n"
        << "     2     TF     ,TIME   ,TIMESTEP,UPARAM  ,RHO     ,VOLUME , \n"
        << "     3     EINT   ,NGL    ,SOUNDSP ,VISCMAX ,UVAR    ,OFF     , \n"
        << "     4     SIGY   ,PLA    ,USERBUF) \n"
        << "\n"
        << "      USE LAW_USERSO \n"
        << "      IMPLICIT NONE\n"
        << "C-----------------------------------------------\n"
        << "C    INPUT DATA\n"
        << "C-----------------------------------------------\n"
        << "      INTEGER NEL, NUPARAM, NUVAR, NGL(NEL), IDX\n"
        << "      INTEGER NPF(*), NFUNC, IFUNC(NFUNC)\n"
        << "      DOUBLE PRECISION\n"
        << "     .   TIME,TIMESTEP,UPARAM(NUPARAM),\n"
        << "     .   RHO(NEL), VOLUME(NEL), EINT(NEL), TEMP(NEL)\n"
        << "      DOUBLE PRECISION TF(*)\n"
        << "C-----------------------------------------------\n"
        << "C   OUTPUT VARIABLES\n"
        << "C-----------------------------------------------\n"
        << "      DOUBLE PRECISION SOUNDSP(NEL),VISCMAX(NEL)\n"
        << "C-----------------------------------------------\n"
        << "C   INPUT-OUTPUT VARIABLES\n"
        << "C-----------------------------------------------\n"
        << "      TYPE(ULAWINTBUF) :: USERBUF\n"
        << "      DOUBLE PRECISION UVAR(NEL,NUVAR)\n"
        << "      DOUBLE PRECISION OFF(NEL),PLA(NEL), SIGY(NEL)\n"
        << "C-----------------------------------------------\n"
        << "C   TEMPORARY VARIABLES\n"
        << "C-----------------------------------------------\n"
        << "      DOUBLE PRECISION\n"
        << "     .    SOUNDSP0,\n"
         << "     .    RHO0,\n"
         << "     .    EPS_BTS(" << gsize << "),\n"
         << "     .    EPS_ETS(" << gsize << "),\n"
         << "     .    SIG_BTS(6),\n"
         << "     .    SIG_ETS(6),\n"
         << "     .    STATEV_BTS(" << estatev << "),\n"
         << "     .    STATEV_ETS(" << estatev << "),\n"
         << "     .    T,\n"
         << "     .    ACC_EPS(6),\n"
         << "     .    FPREV0,\n"
         << "     .    ALONG,\n"
         << "     .    SQRT2\n"
         << "      INTEGER DEBUG\n"
         << "      INTEGER J\n"
         << "      LOGICAL FPSCHK\n"
        << "C-----------------------------------------------\n"
        << "C   C-interface\n"
        << "C-----------------------------------------------\n"
        << "      interface\n"
        << "         subroutine mfront_luser01_wrapper(\n"
        << "     .                 sig_ets, soundsp, statev_ets,\n"
        << "     .                 eps_bts, eps_ets, sig_bts,\n"
        << "     .                 statev_bts, props, rho, T, dt)\n"
        << "     .         bind(c,name = 'openradioss_luser01_interface')\n"
        << "           use, intrinsic :: iso_c_binding, only: c_int,\n"
        << "     .                                            c_double\n"
        << "           implicit none\n"
        << "           real(kind = c_double), dimension(6), intent(out) :: "
           "sig_ets\n"
        << "           real(kind = c_double), intent(inout) :: soundsp\n"
        << "           real(kind = c_double), dimension(" << estatev
        << "), intent(out) ::\n"
        << "     . statev_ets\n"
        << "           real(kind = c_double), dimension(" << gsize
        << "), intent(in) :: "
        << "eps_bts\n"
        << "           real(kind = c_double), dimension(" << gsize
        << "), intent(out) :: "
        << "eps_ets\n"
        << "           real(kind = c_double), dimension(6), intent(in) :: "
        << "sig_bts\n"
        << "           real(kind = c_double), dimension(" << estatev
        << "), intent(in) ::\n"
        << "     . statev_bts\n"
        << "           real(kind = c_double), dimension(" << nprops
        << "), intent(in) :: props\n"
        << "           real(kind = c_double), intent(in), value :: rho\n"
        << "           real(kind = c_double), intent(in), value :: T\n"
        << "           real(kind = c_double), intent(in), value :: dt\n"
        << "         end subroutine mfront_luser01_wrapper\n"
        << "      end interface\n"
        << "C-----------------------------------------------\n"
        << "C   LOOP OVER INTEGRATION POINTS\n"
        << "C-----------------------------------------------\n"
        << "      DEBUG  = 0\n"
        << "      SQRT2  = SQRT(2.0)\n"
        << "      FPSCHK = .TRUE.\n"
        << "C     Longitudinal elastic stiffness (lambda + 2 mu), giving the\n"
        << "C     elastic wave speed: c = SQRT(ALONG / rho0)\n";
    if (stiffness_expr.empty()) {
      out << "      ALONG  = 0.D0\n";
    } else {
      emit_wrapped("ALONG  = ", stiffness_expr);
    }
    out << "      DO IDX = 1,NEL\n"
        << "        SIG_BTS(1) =  USERBUF%SIGOXX(IDX)\n"
        << "        SIG_BTS(2) =  USERBUF%SIGOYY(IDX)\n"
        << "        SIG_BTS(3) =  USERBUF%SIGOZZ(IDX)\n"
        // We scale the shear stresses to obtain the storage format for MFront
        << "        SIG_BTS(4) =  USERBUF%SIGOXY(IDX)*SQRT2\n"
        << "        SIG_BTS(5) =  USERBUF%SIGOZX(IDX)*SQRT2\n"
         << "        SIG_BTS(6) =  USERBUF%SIGOYZ(IDX)*SQRT2\n"
        << "        RHO0       =  USERBUF%RHO0(IDX)\n"
        << "        T          =  USERBUF%TEMP(IDX)\n"
        << "        SOUNDSP0   =  SOUNDSP(IDX)\n";
    if (nstatev != 0) {
      for (int i = 0; i != nstatev; ++i) {
        out << "        STATEV_BTS(" << i + 1 << ") = UVAR(IDX, " << i + 1
            << ")\n";
      }
    }
    // Only compute elements that have not been deleted. At the initial
    // cycle, Radioss calls the material laws with a zero time step: the
    // behaviour is then not integrated and the state is passed through
    // unchanged (this also protects against uninitialized strain
    // increments in USERBUF at that cycle).
    out << "        IF ((OFF(IDX) .EQ. 1) .AND. (TIMESTEP .GT. 0.D0)) THEN\n";
    if (!is_finite_strain) {
      out <<
         // Build the total strain fed to the behaviour by accumulating the
         // strain increments (DEPS) in dedicated user variable slots. This is
         // required because the total strain (EPS) provided by Radioss is not
         // the measure that its own incremental stress update integrates
         // (SIG_new = SIG_old + C:DEPS): EPS and sum(DEPS) differ, strongly so
         // for the shear components under finite deformation. Accumulating
         // DEPS gives a total strain which is, by construction, consistent
         // with the stress update. The accumulated values are stored in
         // MFront's Kelvin convention (sqrt(2) * shear) so that they can be
         // fed directly to the behaviour.
          "        ACC_EPS(1) = UVAR(IDX, " + std::to_string(nstatev + 1u) + ")\n"
         << "        ACC_EPS(2) = UVAR(IDX, " << nstatev + 2u << ")\n"
         << "        ACC_EPS(3) = UVAR(IDX, " << nstatev + 3u << ")\n"
         << "        ACC_EPS(4) = UVAR(IDX, " << nstatev + 4u << ")\n"
         << "        ACC_EPS(5) = UVAR(IDX, " << nstatev + 5u << ")\n"
         << "        ACC_EPS(6) = UVAR(IDX, " << nstatev + 6u << ")\n"
         // total strain at the beginning of the time step
         << "        EPS_BTS(1) = ACC_EPS(1)\n"
         << "        EPS_BTS(2) = ACC_EPS(2)\n"
         << "        EPS_BTS(3) = ACC_EPS(3)\n"
         << "        EPS_BTS(4) = ACC_EPS(4)\n"
         << "        EPS_BTS(5) = ACC_EPS(5)\n"
         << "        EPS_BTS(6) = ACC_EPS(6)\n"
         // total strain at the end of the time step (MFront Kelvin storage)
         << "        EPS_ETS(1) = ACC_EPS(1) + USERBUF%DEPSXX(IDX)\n"
         << "        EPS_ETS(2) = ACC_EPS(2) + USERBUF%DEPSYY(IDX)\n"
         << "        EPS_ETS(3) = ACC_EPS(3) + USERBUF%DEPSZZ(IDX)\n"
         << "        EPS_ETS(4) = ACC_EPS(4) + USERBUF%DEPSXY(IDX)/SQRT2\n"
         << "        EPS_ETS(5) = ACC_EPS(5) + USERBUF%DEPSZX(IDX)/SQRT2\n"
         << "        EPS_ETS(6) = ACC_EPS(6) + USERBUF%DEPSYZ(IDX)/SQRT2\n"
         // save the updated total strain
         << "        UVAR(IDX, " << nstatev + 1u << ") = EPS_ETS(1)\n"
         << "        UVAR(IDX, " << nstatev + 2u << ") = EPS_ETS(2)\n"
         << "        UVAR(IDX, " << nstatev + 3u << ") = EPS_ETS(3)\n"
         << "        UVAR(IDX, " << nstatev + 4u << ") = EPS_ETS(4)\n"
         << "        UVAR(IDX, " << nstatev + 5u << ") = EPS_ETS(5)\n"
         << "        UVAR(IDX, " << nstatev + 6u << ") = EPS_ETS(6)\n";
    } else {
      out <<
         // Finite strain behaviours are fed with the deformation gradient.
         // Radioss provides the deformation gradient at the end of the time
         // step (FPS) only when the total strain element formulation is used
         // (Ismstr=10). The deformation gradient at the beginning of the time
         // step is stored in dedicated user variables (zeros on the first
         // call, where the identity is used). Values are converted to MFront's
         // tensor storage order: (11,22,33,12,21,13,31,23,32).
         "        FPREV0 = 0.D0\n"
         << "        DO J = 1,9\n"
         << "          EPS_BTS(J) = UVAR(IDX, " << nstatev + 1u << " + J - 1)\n"
         << "          FPREV0 = FPREV0 + ABS(EPS_BTS(J))\n"
         << "        END DO\n"
         << "        IF (FPREV0 .EQ. 0.D0) THEN\n"
         << "          EPS_BTS(1) = 1.D0\n"
         << "          EPS_BTS(2) = 1.D0\n"
         << "          EPS_BTS(3) = 1.D0\n"
         << "          EPS_BTS(4) = 0.D0\n"
         << "          EPS_BTS(5) = 0.D0\n"
         << "          EPS_BTS(6) = 0.D0\n"
         << "          EPS_BTS(7) = 0.D0\n"
         << "          EPS_BTS(8) = 0.D0\n"
         << "          EPS_BTS(9) = 0.D0\n"
         << "        END IF\n"
         << "        EPS_ETS(1) = USERBUF%FPSXX(IDX)\n"
         << "        EPS_ETS(2) = USERBUF%FPSYY(IDX)\n"
         << "        EPS_ETS(3) = USERBUF%FPSZZ(IDX)\n"
         << "        EPS_ETS(4) = USERBUF%FPSXY(IDX)\n"
         << "        EPS_ETS(5) = USERBUF%FPSYX(IDX)\n"
         << "        EPS_ETS(6) = USERBUF%FPSXZ(IDX)\n"
         << "        EPS_ETS(7) = USERBUF%FPSZX(IDX)\n"
         << "        EPS_ETS(8) = USERBUF%FPSYZ(IDX)\n"
         << "        EPS_ETS(9) = USERBUF%FPSZY(IDX)\n"
         << "        IF (FPSCHK .AND. USERBUF%NCYCLE .GT. 0) THEN\n"
         << "          IF ((ABS(EPS_ETS(1))+ABS(EPS_ETS(2))+ABS(EPS_ETS(3))\n"
         << "     .        +ABS(EPS_ETS(4))+ABS(EPS_ETS(5))+ABS(EPS_ETS(6))\n"
         << "     .        +ABS(EPS_ETS(7))+ABS(EPS_ETS(8))+ABS(EPS_ETS(9)))\n"
         << "     .        .LT. 1.E-12) THEN\n"
         << "            PRINT *,'** MFront/OpenRadioss error: the'\n"
         << "            PRINT *,'   deformation gradient (FPS) is empty.'\n"
         << "            PRINT *,'   The total strain element formulation'\n"
         << "            PRINT *,'   is required (Ismstr=10).' \n"
         << "            CALL ARRET(2)\n"
         << "          END IF\n"
         << "          FPSCHK = .FALSE.\n"
         << "        END IF\n"
         << "        DO J = 1,9\n"
         << "          UVAR(IDX, " << nstatev + 1u << " + J - 1) = EPS_ETS(J)\n"
         << "        END DO\n";
    }
    out << "          CALL MFRONT_LUSER01_WRAPPER(SIG_ETS, SOUNDSP0,\n"
        << "     .       STATEV_ETS, EPS_BTS, EPS_ETS, SIG_BTS, STATEV_BTS,\n"
        << "     .       UPARAM, RHO0, T, TIMESTEP)\n"
        << "        ELSE\n"
        // pass-through: the state at the end of the time step is the state
        // at the beginning
        << "          DO J = 1," << gsize << "\n"
        << "            EPS_ETS(J) = UVAR(IDX, " << nstatev + 1u
        << " + J - 1)\n"
        << "          END DO\n"
        << "          DO J = 1,6\n"
        << "            SIG_ETS(J) = SIG_BTS(J)\n"
        << "          END DO\n"
        << "          DO J = 1," << estatev << "\n"
        << "            STATEV_ETS(J) = STATEV_BTS(J)\n"
        << "          END DO\n"
        << "        ENDIF\n"
        << "        USERBUF%SIGNXX(IDX) = SIG_ETS(1)\n"
        << "        USERBUF%SIGNYY(IDX) = SIG_ETS(2)\n"
        << "        USERBUF%SIGNZZ(IDX) = SIG_ETS(3)\n"
        << "        USERBUF%SIGNXY(IDX) = SIG_ETS(4)/SQRT2\n"
        << "        USERBUF%SIGNZX(IDX) = SIG_ETS(5)/SQRT2\n"
        << "        USERBUF%SIGNYZ(IDX) = SIG_ETS(6)/SQRT2\n"
        // Speed of sound: the value computed by the behaviour takes
        // precedence (it is returned through SOUNDSP0 and accounts for the
        // current material state, which matters for finite strain
        // behaviours). Otherwise, fall back on the elastic wave speed
        // computed from the material properties.
        << "        IF (SOUNDSP0 .GT. 0) THEN\n"
        << "          SOUNDSP(IDX) = SOUNDSP0\n"
        << "        ELSE\n"
        << "          SOUNDSP(IDX) = SQRT(ALONG/RHO0)\n"
        << "        END IF\n"
        << "        VISCMAX(IDX) = 0.0\n";
    if (nstatev != 0) {
      for (int i = 0; i != nstatev; ++i) {
        out << "        UVAR(IDX, " << i + 1 << ") = STATEV_ETS(" << i + 1
            << ")\n";
      }
    }
    // gradient component names, following MFront's storage order
    const auto gname = [&is_finite_strain](const unsigned i) -> const char* {
      static const char* fn[9] = {"11", "22", "33", "12",
                                  "21", "13", "31", "23", "32"};
      static const char* sn[6] = {"XX", "YY", "ZZ", "XY", "XZ", "YZ"};
      return is_finite_strain ? fn[i] : sn[i];
    };
    out << "      IF (DEBUG .EQ. 1) THEN\n"
        << "         PRINT *,'DATA FOR ELEMENT: ',IDX\n"
        << "         PRINT *,'  STRESSES RECEIVED: ',SIG_BTS(1),\n"
        << "     .   SIG_BTS(2),SIG_BTS(3),SIG_BTS(4),\n"
        << "     .   SIG_BTS(5),SIG_BTS(6)\n";
    for (unsigned i = 0; i != gsize; ++i) {
      out << "         PRINT *,'  F(" << gname(i) << ")=',EPS_BTS(" << i + 1
          << ")\n";
    }
    for (unsigned i = 0; i != gsize; ++i) {
      out << "         PRINT *,'  F1(" << gname(i) << ")=',EPS_ETS(" << i + 1
          << ")\n";
    }
    out << "         PRINT *,'  STRESSES COMPUTED: ',SIG_ETS(1),\n"
        << "     .   SIG_ETS(2),SIG_ETS(3),SIG_ETS(4),\n"
        << "     .   SIG_ETS(5),SIG_ETS(6)\n"
        << "         PRINT *,'SPEED OF SOUND AFTER: ', SOUNDSP(IDX)\n"
        << "         PRINT *,' '\n"
        << "      ENDIF\n";
    out << "      ENDDO\n"
        << "      RETURN\n"
        << "      END\n";
    out.close();
    //
    const auto name = bd.getLibrary() + bd.getClassName();
    const auto header = name + "-" + this->getInterfaceName() + ".hxx";
    const auto f = this->getFunctionNameForHypothesis(name, h);
    out.open("src/luser01-interface.cxx");
    if (!out) {
      tfel::raise("could not open file 'src/luser01-interface.cxx'");
    }
    out << "#include <cstdlib>\n"
        << "#include <cstdio>\n"
        << "#include <cmath>\n"
        << "#include \"MFront/GenericBehaviour/BehaviourData.hxx\"\n"
        << "#include \"MFront/GenericBehaviour/" << header << "\"\n\n"
        << "#ifdef __cplusplus\n"
        << "extern \"C\" {\n"
        << "#endif /* __cplusplus */\n\n"
        << "void openradioss_luser01_interface(double* const sig_ets,\n"
        << "double *const speed_of_sound,\n"
        << "double *const statev_ets,\n"
        << "double *const eps_bts,\n"
        << "double *const eps_ets,\n"
        << "const double *const sig_bts,\n"
        << "const double *const statev_bts,\n"
        << "const double *const mps,\n"
        << "const double rho,\n"
        << "const double T,\n"
        << "const double dt)\n"
        << "{\n"
        << "static char error_msg[512];\n"
        << "constexpr unsigned GSIZE = " << gsize << "u;\n"
        << "constexpr unsigned ESTATEV = " << estatev << "u;\n"
        // a zero time step (initialisation call) is a no-op: the state is
        // passed through unchanged
        << "if (dt <= 0.0) {\n"
        << "  for (unsigned i = 0; i != 6; ++i) {\n"
        << "    sig_ets[i] = sig_bts[i];\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != ESTATEV; ++i) {\n"
        << "    statev_ets[i] = statev_bts[i];\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "    eps_ets[i] = eps_bts[i];\n"
        << "  }\n"
        << "  return;\n"
        << "}\n"
        // K is greater than 50 in order to force the computation of the speed
        // of sound in mfront_gb_BehaviourData (see BehaviourData.h)
        // Ke is K[0] - 100; For the given value, Ke = 0, which indicates that
        // the behaviour integration is carried out, but the stiffness matrix is not computed
        // K[1] and K[2] are needed for finite strains
        // Parameters selected from the documentation in BehaviourData.h and
        // "Kinetic Description" and "Stress Rates" from the Radioss documentation
        << "double K[3] = {100.0, 0.0, 0.0};\n"
        << "double rdt;\n"
        << "mfront_gb_BehaviourData d;\n"
        << "d.error_message = error_msg;\n"
        << "d.K = K;\n"
        << "d.dt = dt;\n"
        << "d.rdt = &rdt;\n"
        << "d.speed_of_sound = speed_of_sound;\n\n"
        // local working copies: the behaviour data is re-pointed to these
        // buffers to allow sub-stepping the time step
        << "double e0[GSIZE], e1[GSIZE], sig0[6];\n"
        << "double isv0[ESTATEV];\n"
        << "for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "  e0[i] = eps_bts[i];\n"
        << "  e1[i] = eps_ets[i];\n"
        << "}\n"
        << "for (unsigned i = 0; i != 6; ++i) {\n"
        << "  sig0[i] = sig_bts[i];\n"
        << "}\n"
        << "for (unsigned i = 0; i != ESTATEV; ++i) {\n"
        << "  isv0[i] = statev_bts[i];\n"
        << "}\n"
        << "d.s0.gradients = e0;\n"
        << "d.s0.thermodynamic_forces = sig0;\n"
        << "d.s0.mass_density = &rho;\n"
        << "d.s0.material_properties = mps;\n"
        << "d.s0.internal_state_variables = isv0;\n"
        << "d.s0.stored_energy = nullptr;\n"
        << "d.s0.dissipated_energy = nullptr;\n"
        << "d.s0.external_state_variables = &T;\n\n"
        << "d.s1.gradients = e1;\n"
        << "d.s1.thermodynamic_forces = sig_ets;\n"
        << "d.s1.mass_density = &rho;\n"
        << "d.s1.material_properties = mps;\n"
        << "d.s1.internal_state_variables = statev_ets;\n"
        << "d.s1.stored_energy = nullptr;\n"
        << "d.s1.dissipated_energy = nullptr;\n"
        << "d.s1.external_state_variables = &T;\n"
        << "d.dt = dt;\n"
        // optional per-call debugging (inputs, outputs and internal state),
        // activated through the MFRONT_OR_DEBUG environment variable
        << "const bool mfront_or_debug = std::getenv(\"MFRONT_OR_DEBUG\") != "
           "nullptr;\n"
        << "auto mfront_or_dump = [&](const char* const tag, const int rc) {\n"
        << "  if (!mfront_or_debug) {\n"
        << "    return;\n"
        << "  }\n"
        << "  fprintf(stderr, \"MFRONTDBG %s r=%i rdt=%g dt=%g T=%g\\n\", tag, rc, "
           "rdt, d.dt, T);\n"
        << "  for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "    fprintf(stderr, \"MFRONTDBG   e0[%u]=%g e1[%u]=%g\\n\", i, "
           "d.s0.gradients[i], i, d.s1.gradients[i]);\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != 6; ++i) {\n"
        << "    fprintf(stderr, \"MFRONTDBG   sig0[%u]=%g sig1[%u]=%g\\n\", i, "
           "d.s0.thermodynamic_forces[i], i, "
           "d.s1.thermodynamic_forces[i]);\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != ESTATEV; ++i) {\n"
        << "    fprintf(stderr, \"MFRONTDBG   isv0[%u]=%g isv1[%u]=%g\\n\", i, "
           "d.s0.internal_state_variables[i], i, "
           "d.s1.internal_state_variables[i]);\n"
        << "  }\n"
        << "};\n"
        << "d.dt = dt;\n"
        << "rdt = 1.0;\n"
        << "auto r = " << f << "(&d);\n"
        << "mfront_or_dump(\"full_step\", int(r));\n"
        // If the behaviour proposed a time step reduction (return value 0,
        // rdt < 0.99) or failed (return value -1, e.g. non converged
        // implicit resolution), the time step is integrated sequentially
        // in sub-steps, as native Radioss material laws do. This is essential
        // for complex behaviours (rate dependent plasticity,
        // visco-elasticity, etc.) in an explicit code.
        << "unsigned nsub = 1u;\n"
        << "for (unsigned attempt = 0; ((r == 0) || (r < 0)) && (attempt != 7u); ++attempt) {\n"
        << "  nsub = (attempt == 0u)\n"
        << "      ? ((r == 0) ? unsigned(std::ceil(1.0 / rdt)) : 2u)\n"
        << "      : 2u * nsub;\n"
        << "  if (nsub < 2u) {\n"
        << "    nsub = 2u;\n"
        << "  }\n"
        << "  if (nsub > 100u) {\n"
        << "    nsub = 100u;\n"
        << "  }\n"
        // reset the working state to the beginning of the time step
        << "  for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "    e0[i] = eps_bts[i];\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != 6; ++i) {\n"
        << "    sig0[i] = sig_bts[i];\n"
        << "  }\n"
        << "  for (unsigned i = 0; i != ESTATEV; ++i) {\n"
        << "    isv0[i] = statev_bts[i];\n"
        << "  }\n"
        << "  for (unsigned i = 1; i <= nsub; ++i) {\n"
        << "    const double a = double(i) / double(nsub);\n"
        << "    for (unsigned k = 0; k != GSIZE; ++k) {\n"
        << "      e1[k] = eps_bts[k] + a * (eps_ets[k] - eps_bts[k]);\n"
        << "    }\n"
        << "    d.dt = dt / double(nsub);\n"
        << "    rdt = 1.0;\n"
        << "    r = " << f << "(&d);\n"
        << "    mfront_or_dump(\"sub_step\", int(r));\n"
        << "    if (r < 0) {\n"
        << "      break;\n"
        << "    }\n"
        << "    if (r == 0) {\n"
        << "      break;\n"
        << "    }\n"
        // advance: the state at the end of this sub-step becomes the state
        // at the beginning of the next one
        << "    for (unsigned k = 0; k != GSIZE; ++k) {\n"
        << "      e0[k] = e1[k];\n"
        << "    }\n"
        << "    for (unsigned k = 0; k != 6; ++k) {\n"
        << "      sig0[k] = sig_ets[k];\n"
        << "    }\n"
        << "    for (unsigned k = 0; k != ESTATEV; ++k) {\n"
        << "      isv0[k] = statev_ets[k];\n"
        << "    }\n"
        << "  }\n"
        << "}\n"
        // A failing behaviour integration must never be silently ignored:
        // the engine would keep the stress output untouched (i.e. zero),
        // leading to dramatically wrong results without any warning.
        // Return values of the generated function: -1 on failure, 0 when
        // the integration succeeded but a time step reduction was proposed
        // (rdt < 0.99), 1 when the integration succeeded.
        << "if (r < 0) {\n"
        << "  fprintf(stderr, \"MFront/OpenRadioss: behaviour integration "
           "failed\\n\");\n"
        << "  if (error_msg[0] != '\\0') {\n"
        << "    fprintf(stderr, \"MFront/OpenRadioss: %s\\n\", error_msg);\n"
        << "  }\n"
        << "  fprintf(stderr, \"MFront/OpenRadioss: dt=%g rdt=%g\\n\", dt, "
           "*(d.rdt));\n"
        << "  for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "    fprintf(stderr, \"MFront/OpenRadioss: e0[%u]=%g e1[%u]=%g "
           "s0[%u]=%g\\n\", i, d.s0.gradients[i], i, d.s1.gradients[i],\n"
        << "           i, d.s0.thermodynamic_forces[i]);\n"
        << "  }\n"
        << "  std::abort();\n"
        << "}\n"
        // the final state is copied back to the arrays shared with the
        // Fortran routine
        << "for (unsigned i = 0; i != GSIZE; ++i) {\n"
        << "  eps_ets[i] = e1[i];\n"
        << "}\n"
        << "} // end of openradioss_luser01_interface\n\n"
        << "#ifdef __cplusplus\n"
        << "} // end of extern \"C\"\n"
        << "#endif /* __cplusplus */\n";
    out.close();
  }  // end of endTreatment

  OpenRadiossInterface::~OpenRadiossInterface() = default;

}  // end of namespace mfront
