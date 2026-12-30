/*!
 * \file
 * include/TFEL/Material/GeneralisedGursonTvergaardNeedlemanStressCriterion.ixx
 * \brief  This file implements the generalised Gurson-Tvergaard-Needleman
 * stress criterion.
 * \author Tristan Chenaille
 * \date   14/11/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATERIAL_GENERALISED_GURSON_TVERGAARD_NEEDLEMAN_STRESS_CRITERION_IXX
#define LIB_TFEL_MATERIAL_GENERALISED_GURSON_TVERGAARD_NEEDLEMAN_STRESS_CRITERION_IXX

#include <cmath>
#include <tuple>
#include <limits>
#include <algorithm>
#include "TFEL/Math/power.hxx"
#include "TFEL/Math/General/Abs.hxx"
#include "TFEL/Math/General/IEEE754.hxx"
#include "TFEL/Math/ScalarNewtonRaphson.hxx"
#include "TFEL/Material/MaterialException.hxx"

namespace tfel::material {

  template <typename StressStensor>
  GursonTvergaardNeedleman1982StressType<StressStensor>
  computeGeneralisedGursonTvergaardNeedlemanStress(
      const StressStensor& sig,
      const GursonTvergaardNeedleman1982StressType<StressStensor> seq,
      const GursonTvergaardNeedleman1982PorosityType<StressStensor> f,
      const GeneralisedGursonTvergaardNeedlemanStressCriterionParameters<
          StressStensor>& p,
      const GursonTvergaardNeedleman1982StressType<StressStensor> seps) {
    using std::abs;
    using std::acosh;
    using std::exp;
    using std::sqrt;
    using stress = GursonTvergaardNeedleman1982StressType<StressStensor>;
    using real = GursonTvergaardNeedleman1982BaseType<StressStensor>;
    using size_type = unsigned short;
    using namespace tfel::math;
    /*
     * The generalised GTN equivalent $\sigma^{\star}$ stress satisfies:
     *
     * \[
     * S\left(\sigma^{\star}\right) = 0
     * \]
     *
     * with:
     *
     * \[
     * S\left(\sigma^{\star}\right) =
     *     \left(\frac{\sigma_{eq}}{\sigma^{\star}} \right)^2
     *     + 2 q1 f_{*} \cosh\left( \frac{3\, q2\,
     * \sigma_m}{2\,\sigma^{\star}}\right)
     *     - 1 - q3 (f_{*})^2
     * \]
     *
     * where $\sigma_{eq}$ is the equivalent stress given by the caller.
     *
     * Here we use a Newton-Raphson algorithm to find the value of
     * $1/\sigma^{\star}$.
     */
    const auto pr = trace(sig) / 3;
    const auto fult = (p.q_1 - sqrt(p.q_1 * p.q_1 - p.q_3)) / p.q_3;
    const auto delta = (fult - p.f_c) / (p.f_r - p.f_c);
    const auto fstar = (f < p.f_c) ? f : (p.f_c + delta * (f - p.f_c));
    // square of the positive value
    const auto seq2 = seq * seq;
    const auto pr2 = pr * pr;
    // special cases
    // when q1 f* vanishes (no porosity), the equivalent stress does not
    // depend on the mean stress
    if ((tfel::math::abs(pr) < seps) ||
        (tfel::math::ieee754::fpclassify(p.q_1 * fstar) == FP_ZERO)) {
      const auto iomf =
          1 /
          std::max(1 - 2 * p.q_1 * fstar + p.q_3 * fstar * fstar, real(1.e-12));
      return seq * sqrt(iomf);
    }
    if (seq < seps) {
      const auto argach = (1 + p.q_3 * fstar * fstar) /
                          std::max(2 * p.q_1 * fstar, real(1.e-12));
      const auto den = 2 * acosh(argach);
      return (3 * p.q_2 * tfel::math::abs(pr)) / den;
    }
    // Second order approximation (development of the hyperbolic cosine to the
    // second order), bounded by the solution for a vanishing equivalent stress
    // so that the Newton-Raphson algorithm does not start far in the
    // exponential branch of the hyperbolic cosine
    auto x0 = tfel::math::power<1, 2>(
        (4 * (1 + p.q_3 * fstar * fstar - 2 * p.q_1 * fstar)) /
        (4 * seq2 + 9 * p.q_1 * p.q_2 * p.q_2 * fstar * pr2));
    if (p.q_1 * fstar > 0) {
      x0 = std::min(
          x0, 2 * acosh((1 + p.q_3 * fstar * fstar) / (2 * p.q_1 * fstar)) /
                  (3 * p.q_2 * tfel::math::abs(pr)));
    }
    // The Newton-Raphson algorithm works on the base numeric type, since the
    // unknown and S do not have the same unit
    const auto bseq2 = base_type_cast(seq2);
    const auto bpr = base_type_cast(pr);
    const auto bseps = base_type_cast(seps);
    const auto SdS = [bseq2, bpr, fstar, p](const real x) {
      const auto fstar2 = fstar * fstar;
      const auto e = exp(3 * p.q_2 * bpr * (x / 2));
      const auto ch = (e + 1 / e) / 2;
      const auto sh = (e - 1 / e) / 2;
      const auto S =
          bseq2 * x * x + 2 * p.q_1 * fstar * ch - 1 - p.q_3 * fstar2;
      const auto dS = 2 * bseq2 * x + 3 * p.q_1 * p.q_2 * fstar * bpr * sh;
      return std::make_tuple(S, dS);
    };
    const auto c = [&p, bseps](const real S, const real dx, const real x,
                               const size_type) {
      // First criterion based on the value of the yield surface
      if (abs(S) < p.eps) {
        return true;
      }
      // Second criterion based on the stationnarity of the solution
      // This criterion may become much more restrictive than the first one when
      // the equivalent stress tends to zero.
      //
      // d(1/y) = -dy/(y*y) => y*y*d(1/y) = -dy
      // so if I want |dy|<eps, |y*y*d(1/y)| must be lower than eps
      // Here, x is the inverse of the equivalent stress, so
      if (10 * tfel::math::abs(dx) < bseps * tfel::math::abs(x * x)) {
        return true;
      }
      // Third criterion based on the relative stationnarity of the solution,
      // which can be reached in single precision, contrary to the previous
      // ones
      return tfel::math::abs(dx) <
             10 * std::numeric_limits<real>::epsilon() * tfel::math::abs(x);
    };
    const auto r = tfel::math::scalarNewtonRaphson(SdS, c, base_type_cast(x0),
                                                   size_type{100});
    if (!std::get<0>(r)) {
      throw(DivergenceException());
    }
    return stress(1 / std::get<1>(r));
  }  // end of computeGeneralisedGursonTvergaardNeedlemanStress

  template <typename StressStensor>
  std::tuple<
      GursonTvergaardNeedleman1982StressType<StressStensor>,
      GursonTvergaardNeedleman1982StressNormalType<StressStensor>,
      GursonTvergaardNeedleman1982StressDerivativeWithRespectToPorosityType<
          StressStensor>>
  computeGeneralisedGursonTvergaardNeedlemanStressNormal(
      const StressStensor& sig,
      const GursonTvergaardNeedleman1982StressType<StressStensor> seq,
      const GursonTvergaardNeedleman1982StressNormalType<StressStensor>& dseq,
      const GursonTvergaardNeedleman1982PorosityType<StressStensor> f,
      const GeneralisedGursonTvergaardNeedlemanStressCriterionParameters<
          StressStensor>& p,
      const GursonTvergaardNeedleman1982StressType<StressStensor> seps) {
    using std::exp;
    using std::sqrt;
    using stress = GursonTvergaardNeedleman1982StressType<StressStensor>;
    using istress = GursonTvergaardNeedleman1982InvertStressType<StressStensor>;
    using real = GursonTvergaardNeedleman1982BaseType<StressStensor>;
    using normal = GursonTvergaardNeedleman1982StressNormalType<StressStensor>;
    using result = std::tuple<
        GursonTvergaardNeedleman1982StressType<StressStensor>,
        GursonTvergaardNeedleman1982StressNormalType<StressStensor>,
        GursonTvergaardNeedleman1982StressDerivativeWithRespectToPorosityType<
            StressStensor>>;
    using namespace tfel::math;
    const auto id = normal::Id();
    const auto ss =
        computeGeneralisedGursonTvergaardNeedlemanStress(sig, seq, f, p, seps);
    const auto iss = 1 / std::max(ss, seps);
    const auto pr = trace(sig) / 3;
    const auto fult = (p.q_1 - sqrt(p.q_1 * p.q_1 - p.q_3)) / p.q_3;
    const auto delta = (fult - p.f_c) / (p.f_r - p.f_c);
    const auto fstar = (f < p.f_c) ? f : (p.f_c + delta * (f - p.f_c));
    const auto dfstar = (f < p.f_c) ? real(1) : delta;
    // when q1 f* vanishes, the hyperbolic functions only appear in the
    // derivative with respect to the porosity, which is unbounded for a
    // nearly hydrostatic stress: their argument is bounded, as in the
    // Rousselier criterion, to avoid an overflow
    const real a = 3 * p.q_2 * pr * iss / 2;
    const auto e =
        exp((tfel::math::ieee754::fpclassify(p.q_1 * fstar) == FP_ZERO)
                ? std::clamp(a, real(-40), real(40))
                : a);
    const auto ch = (e + 1 / e) / 2;
    const auto sh = (e - 1 / e) / 2;
    const auto q1q2 = p.q_1 * p.q_2;
    // normal
    const auto dS_dss =
        (-2 * power<2>(seq) * iss - 3 * q1q2 * fstar * pr * sh) * power<2>(iss);
    const auto sgn = (dS_dss < istress(0)) ? -1 : 1;
    const auto idS_dss =
        sgn *
        ((tfel::math::ieee754::fpclassify(base_type_cast(dS_dss)) == FP_ZERO)
             ? stress(1 / base_type_cast(seps))
             : 1 / tfel::math::abs(dS_dss));
    const auto dS_dsig = 2 * seq * power<2>(iss) * dseq +  //
                         q1q2 * fstar * iss * sh * id;
    const auto n = eval(-dS_dsig * idS_dss);

    // derivative of \(\sigma^{\star}\) with respect to \(f\)
    const auto dS_df = (2 * p.q_1 * ch - 2 * p.q_3 * fstar) * dfstar;
    const auto dss_df = -dS_df * idS_dss;
    // result
    return result{ss, n, dss_df};
  }  // end of computeGeneralisedGursonTvergaardNeedlemanStressNormal

  template <typename StressStensor>
  std::tuple<
      GursonTvergaardNeedleman1982StressType<StressStensor>,
      GursonTvergaardNeedleman1982StressNormalType<StressStensor>,
      GursonTvergaardNeedleman1982StressDerivativeWithRespectToPorosityType<
          StressStensor>,
      GursonTvergaardNeedleman1982StressSecondDerivativeType<StressStensor>,
      GursonTvergaardNeedleman1982NormalDerivativeWithRespectToPorosityType<
          StressStensor>>
  computeGeneralisedGursonTvergaardNeedlemanStressSecondDerivative(
      const StressStensor& sig,
      const GursonTvergaardNeedleman1982StressType<StressStensor> seq,
      const GursonTvergaardNeedleman1982StressNormalType<StressStensor>& dseq,
      const GursonTvergaardNeedleman1982StressSecondDerivativeType<
          StressStensor>& d2seq,
      const GursonTvergaardNeedleman1982PorosityType<StressStensor> f,
      const GeneralisedGursonTvergaardNeedlemanStressCriterionParameters<
          StressStensor>& p,
      const GursonTvergaardNeedleman1982StressType<StressStensor> seps) {
    using std::exp;
    using std::sqrt;
    using namespace tfel::math;
    using stress = GursonTvergaardNeedleman1982StressType<StressStensor>;
    using istress = GursonTvergaardNeedleman1982InvertStressType<StressStensor>;
    using real = GursonTvergaardNeedleman1982BaseType<StressStensor>;
    using normal = GursonTvergaardNeedleman1982StressNormalType<StressStensor>;
    using result = std::tuple<
        GursonTvergaardNeedleman1982StressType<StressStensor>,
        GursonTvergaardNeedleman1982StressNormalType<StressStensor>,
        GursonTvergaardNeedleman1982StressDerivativeWithRespectToPorosityType<
            StressStensor>,
        GursonTvergaardNeedleman1982StressSecondDerivativeType<StressStensor>,
        GursonTvergaardNeedleman1982NormalDerivativeWithRespectToPorosityType<
            StressStensor>>;
    const auto id = normal::Id();
    const auto ss =
        computeGeneralisedGursonTvergaardNeedlemanStress(sig, seq, f, p, seps);
    const auto iss = 1 / std::max(ss, seps);
    const auto seq2 = seq * seq;
    const auto pr = trace(sig) / 3;
    const auto fult = (p.q_1 - sqrt(p.q_1 * p.q_1 - p.q_3)) / p.q_3;
    const auto delta = (fult - p.f_c) / (p.f_r - p.f_c);
    const auto fstar = (f < p.f_c) ? f : (p.f_c + delta * (f - p.f_c));
    const auto dfstar = (f < p.f_c) ? real(1) : delta;
    // when q1 f* vanishes, the hyperbolic functions only appear in the
    // derivative with respect to the porosity, which is unbounded for a
    // nearly hydrostatic stress: their argument is bounded, as in the
    // Rousselier criterion, to avoid an overflow
    const real a = 3 * p.q_2 * pr * iss / 2;
    const auto e =
        exp((tfel::math::ieee754::fpclassify(p.q_1 * fstar) == FP_ZERO)
                ? std::clamp(a, real(-40), real(40))
                : a);
    const auto ch = (e + 1 / e) / 2;
    const auto sh = (e - 1 / e) / 2;
    const auto q1q2 = p.q_1 * p.q_2;
    // normal
    const auto dS_dss =
        (-2 * power<2>(seq) * iss - 3 * q1q2 * fstar * pr * sh) * power<2>(iss);
    const auto sgn = (dS_dss < istress(0)) ? -1 : 1;
    const auto idS_dss =
        sgn *
        ((tfel::math::ieee754::fpclassify(base_type_cast(dS_dss)) == FP_ZERO)
             ? stress(1 / base_type_cast(seps))
             : 1 / tfel::math::abs(dS_dss));
    const auto dS_dsig = 2 * seq * power<2>(iss) * dseq +  //
                         q1q2 * fstar * iss * sh * id;
    const auto n = eval(-dS_dsig * idS_dss);

    // second derivative of the normal
    const auto d2S_dsig2 = (2 * ((dseq ^ dseq) + seq * d2seq) +
                            (q1q2 * p.q_2 * (fstar / 2) * ch * (id ^ id))) *
                           power<2>(iss);
    const auto d2S_dsigdss =
        (-4 * seq * iss * dseq - q1q2 * fstar * sh * id -  //
         3 * q1q2 * p.q_2 * (fstar / 2) * pr * iss * ch * id) *
        power<2>(iss);
    const auto d2S_dss2 =
        ((6 * seq2 * iss) + (3 * q1q2 * fstar * pr) *  //
                                (2 * sh + 3 * p.q_2 * pr * (iss / 2) * ch)) *
        power<3>(iss);
    const auto dn_dsig =
        -idS_dss * (d2S_dsig2 + (d2S_dsigdss ^ n)) +  //
        power<2>(idS_dss) * (dS_dsig ^ (d2S_dsigdss + (d2S_dss2 * n)));

    // derivatives with respect to \(f\)
    const auto dS_df = (2 * p.q_1 * ch - 2 * p.q_3 * fstar) * dfstar;
    const auto dss_df = -dS_df * idS_dss;
    const auto d2S_dssdf = (-3 * q1q2 * pr * power<2>(iss) * sh) * dfstar;
    const auto d2S_dsigdf = (q1q2 * iss * sh * id) * dfstar;
    const auto dn_df =
        -idS_dss * (d2S_dsigdf + (d2S_dssdf * n)) +  //
        power<2>(idS_dss) * ((d2S_dsigdss + (d2S_dss2 * n)) * dS_df);

    return result{ss, n, dss_df, dn_dsig, dn_df};
  }  // end of computeGeneralisedGursonTvergaardNeedlemanStressSecondDerivative

}  // end of namespace tfel::material

#endif /* LIB_TFEL_MATERIAL_GENERALISED_GURSON_TVERGAARD_NEEDLEMAN_STRESS_CRITERION_IXX \
        */
