/*!
 * \file   tests/Math/WitnessNumericType.hxx
 * \brief  This file defines a class used as numeric type in the tests.
 * \author Tristan Chenaille
 * \date   30/12/2026
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_TESTS_MATH_WITNESSNUMERICTYPE_HXX
#define LIB_TFEL_TESTS_MATH_WITNESSNUMERICTYPE_HXX

#include <cmath>
#include <limits>
#include <string>
#include <numbers>
#include <ostream>
#include <type_traits>
#include "TFEL/Math/General/FloatingPointClass.hxx"

namespace tfel::tests {

  /*!
   * \brief a class storing a `double`, which can't be converted back to
   * `double`.
   *
   * A generic code compiled with this class shall give exactly the same
   * results as with `double`. A computation made in `double` whatever the
   * numeric type does not compile.
   */
  struct Witness {
    constexpr Witness() = default;
    template <typename T>
    requires(std::is_arithmetic_v<T>)  // NOLINTNEXTLINE
        constexpr Witness(const T v)
        : value(static_cast<double>(v)) {}
    constexpr Witness& operator+=(const Witness& b) {
      this->value += b.value;
      return *this;
    }
    constexpr Witness& operator-=(const Witness& b) {
      this->value -= b.value;
      return *this;
    }
    constexpr Witness& operator*=(const Witness& b) {
      this->value *= b.value;
      return *this;
    }
    constexpr Witness& operator/=(const Witness& b) {
      this->value /= b.value;
      return *this;
    }
    friend constexpr Witness operator+(const Witness& a) { return a; }
    friend constexpr Witness operator-(const Witness& a) { return -a.value; }
    friend constexpr Witness operator+(const Witness& a, const Witness& b) {
      return a.value + b.value;
    }
    friend constexpr Witness operator-(const Witness& a, const Witness& b) {
      return a.value - b.value;
    }
    friend constexpr Witness operator*(const Witness& a, const Witness& b) {
      return a.value * b.value;
    }
    friend constexpr Witness operator/(const Witness& a, const Witness& b) {
      return a.value / b.value;
    }
    friend constexpr bool operator==(const Witness& a, const Witness& b) {
      return a.value == b.value;
    }
    friend constexpr auto operator<=>(const Witness& a, const Witness& b) {
      return a.value <=> b.value;
    }
    // mathematical functions, which are only found by argument-dependent lookup
    friend constexpr Witness abs(const Witness& x) {
      return x.value < 0 ? -x.value : x.value;
    }
    friend constexpr Witness fabs(const Witness& x) { return abs(x); }
    friend Witness sqrt(const Witness& x) { return std::sqrt(x.value); }
    friend Witness cbrt(const Witness& x) { return std::cbrt(x.value); }
    friend Witness exp(const Witness& x) { return std::exp(x.value); }
    friend Witness expm1(const Witness& x) { return std::expm1(x.value); }
    friend Witness log(const Witness& x) { return std::log(x.value); }
    friend Witness log1p(const Witness& x) { return std::log1p(x.value); }
    friend Witness log10(const Witness& x) { return std::log10(x.value); }
    friend Witness cos(const Witness& x) { return std::cos(x.value); }
    friend Witness sin(const Witness& x) { return std::sin(x.value); }
    friend Witness tan(const Witness& x) { return std::tan(x.value); }
    friend Witness acos(const Witness& x) { return std::acos(x.value); }
    friend Witness asin(const Witness& x) { return std::asin(x.value); }
    friend Witness atan(const Witness& x) { return std::atan(x.value); }
    friend Witness cosh(const Witness& x) { return std::cosh(x.value); }
    friend Witness sinh(const Witness& x) { return std::sinh(x.value); }
    friend Witness tanh(const Witness& x) { return std::tanh(x.value); }
    friend Witness acosh(const Witness& x) { return std::acosh(x.value); }
    friend Witness asinh(const Witness& x) { return std::asinh(x.value); }
    friend Witness atanh(const Witness& x) { return std::atanh(x.value); }
    friend Witness erf(const Witness& x) { return std::erf(x.value); }
    friend Witness pow(const Witness& x, const Witness& y) {
      return std::pow(x.value, y.value);
    }
    friend Witness atan2(const Witness& y, const Witness& x) {
      return std::atan2(y.value, x.value);
    }
    friend Witness hypot(const Witness& x, const Witness& y) {
      return std::hypot(x.value, y.value);
    }
#ifndef _LIBCPP_VERSION
    friend Witness ellint_1(const Witness& k, const Witness& phi) {
      return std::ellint_1(k.value, phi.value);
    }
    friend Witness ellint_2(const Witness& k, const Witness& phi) {
      return std::ellint_2(k.value, phi.value);
    }
#endif /* _LIBCPP_VERSION */
    friend constexpr int fpclassify(const Witness& x) noexcept {
      return tfel::math::ieee754::fpclassify(x.value);
    }
    friend constexpr bool isnan(const Witness& x) noexcept {
      return tfel::math::ieee754::isnan(x.value);
    }
    friend constexpr bool isfinite(const Witness& x) noexcept {
      return tfel::math::ieee754::isfinite(x.value);
    }
    friend std::string to_string(const Witness& x) {
      return std::to_string(x.value);
    }
    friend std::ostream& operator<<(std::ostream& os, const Witness& x) {
      return os << x.value;
    }
    //! \brief value
    double value = 0;
  };

}  // end of namespace tfel::tests

template <>
struct tfel::typetraits::IsFloatingPointType<tfel::tests::Witness> {
  static constexpr bool cond = true;
};

namespace std {

  template <>
  struct numeric_limits<tfel::tests::Witness> : numeric_limits<double> {
   private:
    using Base = numeric_limits<double>;
    using Witness = tfel::tests::Witness;

   public:
    static constexpr Witness min() noexcept { return Base::min(); }
    static constexpr Witness max() noexcept { return Base::max(); }
    static constexpr Witness lowest() noexcept { return Base::lowest(); }
    static constexpr Witness epsilon() noexcept { return Base::epsilon(); }
    static constexpr Witness infinity() noexcept { return Base::infinity(); }
    static constexpr Witness quiet_NaN() noexcept { return Base::quiet_NaN(); }
    static constexpr Witness denorm_min() noexcept {
      return Base::denorm_min();
    }
  };

}  // end of namespace std

namespace std::numbers {

  template <>
  inline constexpr tfel::tests::Witness pi_v<tfel::tests::Witness> = pi;
  template <>
  inline constexpr tfel::tests::Witness sqrt2_v<tfel::tests::Witness> = sqrt2;
  template <>
  inline constexpr tfel::tests::Witness sqrt3_v<tfel::tests::Witness> = sqrt3;
  template <>
  inline constexpr tfel::tests::Witness inv_sqrt3_v<tfel::tests::Witness> =
      inv_sqrt3;

}  // end of namespace std::numbers

#endif /* LIB_TFEL_TESTS_MATH_WITNESSNUMERICTYPE_HXX */
