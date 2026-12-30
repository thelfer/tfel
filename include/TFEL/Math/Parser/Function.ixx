/*!
 * \file   include/TFEL/Math/Parser/Function.ixx
 * \brief
 *
 * \author Thomas Helfer
 * \date   02/11/2007
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFEL_MATH_PARSER_FUNCTION_IXX
#define LIB_TFEL_MATH_PARSER_FUNCTION_IXX

#include <string>
#include <cerrno>
#include <cstring>
#include <cmath>
#include "TFEL/Math/Evaluator.hxx"
#include "TFEL/Math/Parser/Number.hxx"

#ifndef __SUNPRO_CC
#define TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(X) \
  template <>                                                                \
  std::shared_ptr<Expr> differentiateFunction<std::X>(                       \
      const std::shared_ptr<Expr>, const std::vector<double>::size_type,     \
      const std::vector<double>&)
#else /* __SUNPRO_CC */
#define TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(X) \
  template <>                                                                \
  std::shared_ptr<Expr> differentiateFunction<X>(                            \
      const std::shared_ptr<Expr>, const std::vector<double>::size_type,     \
      const std::vector<double>&)
#endif /* __SUNPRO_CC */

namespace tfel::math::parser {

  template <StandardFunctionPtr f>
  StandardFunction<f>::StandardFunction(const char* const n,
                                        const std::shared_ptr<Expr> e) noexcept
      : Function(e), name(n) {}  // end of StandardFunction

  template <StandardFunctionPtr f>
  double StandardFunction<f>::getValue() const {
    using namespace std;
    const auto arg = this->expr->getValue();
    int old = errno;
    errno = 0;
    const auto res = f(arg);
    if (errno != 0) {
      int e = errno;
      errno = old;
      FunctionBase::throwInvalidCallException(arg, e);
    }
    errno = old;
    return res;
  }  // end of getValue

  template <StandardFunctionPtr f>
  std::string StandardFunction<f>::getCxxFormula(
      const std::vector<std::string>& m, const std::string& t) const {
    return FunctionBase::getCxxFormula(this->name,
                                       this->expr->getCxxFormula(m, t));
  }  // end of getCxxFormula

  template <StandardFunctionPtr f>
  std::shared_ptr<Expr> StandardFunction<f>::resolveDependencies(
      const std::vector<double>& v) const {
    return std::make_shared<StandardFunction<f>>(
        this->name, this->expr->resolveDependencies(v));
  }  // end of resolveDependencies

  template <StandardFunctionPtr f>
  std::shared_ptr<Expr> StandardFunction<f>::clone(
      const std::vector<double>& v) const {
    return std::make_shared<StandardFunction<f>>(this->name,
                                                 this->expr->clone(v));
  }  // end of clone

  template <StandardFunctionPtr f>
  std::shared_ptr<Expr>
  StandardFunction<f>::createFunctionByChangingParametersIntoVariables(
      const std::vector<double>& v,
      const std::vector<std::string>& p,
      const std::map<std::string, std::vector<double>::size_type>& pos) const {
    auto nexpr =
        this->expr->createFunctionByChangingParametersIntoVariables(v, p, pos);
    return std::make_shared<StandardFunction<f>>(this->name, nexpr);
  }  // end of createFunctionByChangingParametersIntoVariables

  template <StandardFunctionPtr f>
  std::shared_ptr<Expr> differentiateFunction(
      const std::shared_ptr<Expr> expr,
      const std::vector<double>::size_type pos,
      const std::vector<double>&) {
    if (!expr->dependsOnVariable(pos)) {
      return Number::zero();
    }
    FunctionBase::throwUnimplementedDifferentiateFunctionException();
#ifndef _MSC_VER
    return {};
#endif
  }

  template <StandardFunctionPtr f>
  std::shared_ptr<Expr> StandardFunction<f>::differentiate(
      const std::vector<double>::size_type pos,
      const std::vector<double>& v) const {
    return differentiateFunction<f>(this->expr, pos, v);
  }  // end of differentiate

  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(exp);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(sin);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(cos);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(tan);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(sqrt);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(log);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(log10);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(asin);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(acos);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(atan);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(sinh);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(cosh);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(tanh);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(exp2);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(expm1);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(cbrt);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(fabs);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(log2);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(log1p);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(asinh);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(acosh);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(atanh);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(erf);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(erfc);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(tgamma);
  TFEL_MATH_DIFFERENTIATEFUNCTION_PARTIALSPECIALISATION_DECLARATION(lgamma);

  template <>
  std::shared_ptr<Expr> differentiateFunction<Evaluator::Heavyside>(
      const std::shared_ptr<Expr>,
      const std::vector<double>::size_type,
      const std::vector<double>&);

  /*!
   * \brief the Heaviside function has no C++ counterpart: a conditional
   * expression is used.
   */
  template <>
  std::string StandardFunction<Evaluator::Heavyside>::getCxxFormula(
      const std::vector<std::string>&, const std::string&) const;

  template <StandardFunctionPtr f>
  StandardFunction<f>::~StandardFunction() = default;

}  // end of namespace tfel::math::parser

#endif /* LIB_TFEL_MATH_PARSER_FUNCTION_IXX */
