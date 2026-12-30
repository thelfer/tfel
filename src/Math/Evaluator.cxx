/*!
 * \file   src/Math/Evaluator.cxx
 * \brief
 *
 * \author Thomas Helfer
 * \date 02/10/2007
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <cmath>
#include <cassert>
#include <stdexcept>
#include <algorithm>
#include <iterator>
#include <sstream>
#include <cctype>
#include "TFEL/Raise.hxx"
#include "TFEL/PhysicalConstants.hxx"
#include "TFEL/UnicodeSupport/UnicodeSupport.hxx"
#include "TFEL/Math/power.hxx"
#include "TFEL/Math/Evaluator.hxx"
#include "TFEL/Math/Parser/Function.hxx"
#include "TFEL/Math/Parser/PowerFunction.hxx"
#include "TFEL/Math/Parser/BinaryFunction.hxx"

namespace tfel::math {

  // the functions of <cctype> require values representable as unsigned char
  static bool is_digit(const char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
  }  // end of is_digit

  static bool is_alpha(const char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0;
  }  // end of is_alpha

  static bool is_space(const char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
  }  // end of is_space

  struct Evaluator::FunctionGeneratorManager {
    void insert(const std::string&, const Evaluator::FunctionGenerator);
    void insert(const std::string&, const Evaluator::BinaryFunctionGenerator);
    void insert(const std::string&, const Evaluator::ExternalFunctionGenerator);

   private:
    friend struct Evaluator;
    FunctionGeneratorManager();
    TFEL_VISIBILITY_LOCAL void checkName(const std::string&) const;
    std::map<std::string, double> constants;
    std::map<std::string, Evaluator::FunctionGenerator> fctGenerators;
    std::map<std::string, Evaluator::BinaryFunctionGenerator> bFctGenerators;
    std::map<std::string, Evaluator::ExternalFunctionGenerator> extOpGenerators;
  };  // end of struct FunctionManager

  void Evaluator::checkNotEndOfExpression(
      const std::string& method,
      const std::string& error,
      const std::vector<std::string>::const_iterator p,
      const std::vector<std::string>::const_iterator pe) {
    raise_if(p == pe, method + ": unexpected end of line" +
                          ((!error.empty()) ? " (" + error + ")" : ""));
  }  // end of checkNotEndOfExpression

  void Evaluator::checkNotEndOfExpression(
      const std::string& method,
      const std::vector<std::string>::const_iterator p,
      const std::vector<std::string>::const_iterator pe) {
    Evaluator::checkNotEndOfExpression(method, "", p, pe);
  }  // end of checkNotEndOfExpression

  void Evaluator::readSpecifiedToken(
      const std::string& method,
      const std::string& value,
      std::vector<std::string>::const_iterator& p,
      const std::vector<std::string>::const_iterator pe) {
    Evaluator::checkNotEndOfExpression(method, "expected '" + value + "'", p,
                                       pe);
    raise_if(*p != value, method + ": unexpected token '" + *p +
                              "'"
                              " (expected '" +
                              value + "')");
    ++p;
  }  // end of readSpecifiedToken

  unsigned short Evaluator::convertToUnsignedShort(const std::string& method,
                                                   const std::string& value) {
    for (const auto c : value) {
      if (!is_digit(c)) {
        tfel::raise(method + " : invalid entry");
      }
    }
    std::istringstream converter(value);
    unsigned short u;
    converter >> u;
    if ((!converter) || (!converter.eof())) {
      tfel::raise(method + ": not read value from token '" + value + "'");
    }
    return u;
  }  // end of convertToUnsignedShort

  unsigned int Evaluator::convertToUnsignedInt(const std::string& method,
                                               const std::string& value) {
    for (const auto c : value) {
      if (!is_digit(c)) {
        tfel::raise(method + ": invalid entry");
      }
    }
    std::istringstream converter(value);
    unsigned int u;
    converter >> u;
    if (!converter || (!converter.eof())) {
      tfel::raise(method + ": not read value from token '" + value + "'");
    }
    return u;
  }  // end of convertToUnsignedInt

  bool Evaluator::isInteger(const std::string& value) {
    if (value.empty()) {
      return false;
    }
    auto p = value.begin();
    const auto pe = value.end();
    if ((p != pe) && (*p == '-')) {
      ++p;
    }
    for (; p != pe; ++p) {
      if (!is_digit(*p)) {
        return false;
      }
    }
    return true;
  }  // end of isInteger

  int Evaluator::convertToInt(const std::string& method,
                              const std::string& value) {
    if (!Evaluator::isInteger(value)) {
      tfel::raise(method + ": invalid entry '" + value + "'");
    }
    std::istringstream converter(value);
    auto u = int{};
    converter >> u;
    if (!converter || (!converter.eof())) {
      tfel::raise(method + ": not read value from token '" + value + "'");
    }
    return u;
  }  // end of convertToInt

  unsigned short Evaluator::readUnsignedShortValue(
      const std::string& method,
      std::vector<std::string>::const_iterator& p,
      const std::vector<std::string>::const_iterator pe) {
    Evaluator::checkNotEndOfExpression(method, "expected unsigned short value",
                                       p, pe);
    const auto nbr = convertToUnsignedShort(method, *p);
    ++p;
    return nbr;
  }  // end of readUnsignedShortValue

  void Evaluator::checkParameterNumber(const std::vector<double>::size_type n,
                                       const std::vector<double>::size_type p) {
    if (p != n) {
      std::string msg("Evaluator::checkParameterNumber: ");
      if (p == 0) {
        msg += "no parameter given";
      } else if (p < n) {
        msg += "too few parameters given";
      } else {
        msg += "too many parameters given";
      }
      raise(msg);
    }
  }  // end of checkParameterNubmer

  void Evaluator::checkVariableNumber(const std::vector<double>::size_type n,
                                      const std::vector<double>::size_type p) {
    if (p != n) {
      std::string msg("Evaluator::checkVariableNumber: ");
      if (p == 0) {
        msg += "no argument given";
      } else if (p < n) {
        msg += "too few arguments given";
      } else {
        msg += "too many arguments given";
      }
      raise(msg);
    }
  }  // end of checkVariableNubmer

  struct TFEL_VISIBILITY_LOCAL Evaluator::ExternalFunctionRegister {
    ExternalFunctionRegister() = default;
  };  // end of struct Evaluator::ExternalFunctionRegister

  Evaluator::ExternalFunctionRegister Evaluator::externalFunctionRegister;

  std::shared_ptr<tfel::math::parser::Expr>
  Evaluator::makePowerFunctionExpression(
      std::shared_ptr<tfel::math::parser::Expr> e, const int n) {
    using namespace tfel::math::parser;
    switch (n) {
      case -1:
        return std::make_shared<PowerFunction<-1>>(e);
      case -2:
        return std::make_shared<PowerFunction<-2>>(e);
      case -3:
        return std::make_shared<PowerFunction<-3>>(e);
      case -4:
        return std::make_shared<PowerFunction<-4>>(e);
      case -5:
        return std::make_shared<PowerFunction<-5>>(e);
      case -6:
        return std::make_shared<PowerFunction<-6>>(e);
      case -7:
        return std::make_shared<PowerFunction<-7>>(e);
      case -8:
        return std::make_shared<PowerFunction<-8>>(e);
      case -9:
        return std::make_shared<PowerFunction<-9>>(e);
      case -10:
        return std::make_shared<PowerFunction<-10>>(e);
      case -11:
        return std::make_shared<PowerFunction<-11>>(e);
      case -12:
        return std::make_shared<PowerFunction<-12>>(e);
      case -13:
        return std::make_shared<PowerFunction<-13>>(e);
      case -14:
        return std::make_shared<PowerFunction<-14>>(e);
      case -15:
        return std::make_shared<PowerFunction<-15>>(e);
      case -16:
        return std::make_shared<PowerFunction<-16>>(e);
      case 0:
        return Number::one();
      case 1:
        return std::make_shared<PowerFunction<1>>(e);
      case 2:
        return std::make_shared<PowerFunction<2>>(e);
      case 3:
        return std::make_shared<PowerFunction<3>>(e);
      case 4:
        return std::make_shared<PowerFunction<4>>(e);
      case 5:
        return std::make_shared<PowerFunction<5>>(e);
      case 6:
        return std::make_shared<PowerFunction<6>>(e);
      case 7:
        return std::make_shared<PowerFunction<7>>(e);
      case 8:
        return std::make_shared<PowerFunction<8>>(e);
      case 9:
        return std::make_shared<PowerFunction<9>>(e);
      case 10:
        return std::make_shared<PowerFunction<10>>(e);
      case 11:
        return std::make_shared<PowerFunction<11>>(e);
      case 12:
        return std::make_shared<PowerFunction<12>>(e);
      case 13:
        return std::make_shared<PowerFunction<13>>(e);
      case 14:
        return std::make_shared<PowerFunction<14>>(e);
      case 15:
        return std::make_shared<PowerFunction<15>>(e);
      case 16:
        return std::make_shared<PowerFunction<16>>(e);
      default:
        break;
    }
    return std::make_shared<GeneralPowerFunction>(e, n);
  }  // end of makePowerFunctionExpression

  static std::shared_ptr<tfel::math::parser::Expr> EvaluatorTreatPower(
      const std::vector<std::string>& params,
      std::vector<std::shared_ptr<tfel::math::parser::Expr>>& args) {
    Evaluator::checkParameterNumber(1, params.size());
    Evaluator::checkVariableNumber(1, args.size());
    auto nbr = Evaluator::convertToInt("EvaluatorTreatPower", params[0]);
    return Evaluator::makePowerFunctionExpression(args[0], nbr);
  }  // end of EvaluatorTreatPower

  void Evaluator::treatDiff(std::vector<std::string>::const_iterator& p,
                            const std::vector<std::string>::const_iterator pe,
                            Evaluator::TGroup* const g,
                            const bool b) {
    using namespace tfel::math::parser;
    using size_type = std::vector<double>::size_type;
    auto throw_if = [](const bool c, const std::string& m) {
      raise_if(c, "Evaluator::treatDiff: " + m);
    };
    unsigned short openedParenthesis = 0u;
    int diffNumber = -1;
    Evaluator::checkNotEndOfExpression("Evaluator::treatDiff", "(", p, pe);
    if (*p == "<") {
      ++p;
      Evaluator::checkNotEndOfExpression("Evaluator::treatDiff",
                                         "expected number", p, pe);
      auto ps = p->begin();
      const auto pse = p->end();
      while (ps != pse) {
        throw_if(!is_digit(*ps), "expected a number");
        ++ps;
      }
      std::istringstream converter(*p);
      converter >> diffNumber;
      throw_if(diffNumber < 1,
               "order of differentiation must be greater or equal than 1");
      ++p;
      Evaluator::readSpecifiedToken("Evaluator::treatDiff", ">", p, pe);
      Evaluator::checkNotEndOfExpression("Evaluator::treatDiff", "expected ')'",
                                         p, pe);
    }
    Evaluator::readSpecifiedToken("Evaluator::treatDiff", "(", p, pe);
    Evaluator::checkNotEndOfExpression("Evaluator::treatDiff", p, pe);
    auto f = std::string{};
    while (!((*p == ",") && (openedParenthesis == 0u))) {
      if (*p == "(") {
        ++openedParenthesis;
      }
      if (*p == ")") {
        throw_if(openedParenthesis == 0, "unbalanced parenthesis");
        --openedParenthesis;
      }
      f += *p;
      ++p;
      Evaluator::checkNotEndOfExpression("Evaluator::treatDiff", p, pe);
    }
    throw_if(f.empty(), "function definition is empty");
    ++p;
    Evaluator::checkNotEndOfExpression("Evaluator::treatDiff",
                                       "expected variable name", p, pe);
    // now reading var list
    auto var = std::vector<std::string>{};
    while (*p != ")") {
      var.push_back(*p);
      ++p;
      Evaluator::checkNotEndOfExpression("Evaluator::treatDiff",
                                         "expected  ',' or ')'", p, pe);
      if (*p != ")") {
        throw_if(*p != ",",
                 "unexpected token '" + *p + "' (expected ',' or ')')");
        ++p;
        Evaluator::checkNotEndOfExpression("Evaluator::treatDiff",
                                           "expected variable name", p, pe);
        throw_if(*p == ")", "expected variable name after ','");
      }
    }
    throw_if(var.empty(), "empty var list");
    throw_if((var.size() > 1) && (diffNumber != -1),
             "only one variable name allowed when degree of differentiation "
             "specified");
    auto pev = [this, b, &f] {
      if (this->manager == nullptr) {
        if (b) {
          // variable names are fixed
          return std::make_shared<Evaluator>(this->getVariablesNames(), f);
        } else {
          return std::make_shared<Evaluator>(f);
        }
      }
      if (b) {
        // variable names are fixed
        return std::make_shared<Evaluator>(this->getVariablesNames(), f,
                                           this->manager);
      }
      return std::make_shared<Evaluator>(f, this->manager);
    }();
    // names of the variables of the differentiated function, ordered by
    // position
    const auto fvars = pev->getVariablesNames();
    for (const auto& v : var) {
      throw_if(find(fvars.begin(), fvars.end(), v) == fvars.end(),
               "expression '" + f + "'can't be differentiated by variable '" +
                   v + "'");
    }
    if (diffNumber != -1) {
      var.resize(static_cast<size_type>(diffNumber), var[0]);
    }
    auto args = std::vector<std::shared_ptr<Evaluator::TExpr>>{};
    for (const auto& v : fvars) {
      if (!b) {
        this->registerVariable(v);
      }
      const auto pos = this->getVariablePosition(v);
      args.push_back(
          std::make_shared<Evaluator::TVariable>(pos, this->variables));
    }
    auto pvar = std::vector<size_type>{};
    for (const auto& v : var) {
      pvar.push_back(static_cast<size_type>(
          std::find(fvars.begin(), fvars.end(), v) - fvars.begin()));
    }
    g->add(std::make_shared<Evaluator::TDifferentiatedFunctionExpr>(pev, args,
                                                                    pvar));
  }  // end of treatDiff

  void Evaluator::FunctionGeneratorManager::checkName(
      const std::string& name) const {
    auto throw_if = [](const bool b, const std::string& m) {
      raise_if(b, "Evaluator::FunctionGeneratorManager::checkName: " + m);
    };
    throw_if(this->constants.find(name) != this->constants.end(),
             "a constant named '" + name + "' has already been declared");
    throw_if(this->fctGenerators.find(name) != this->fctGenerators.end(),
             "a function named '" + name + "' has already been declared");
    throw_if(
        this->bFctGenerators.find(name) != this->bFctGenerators.end(),
        "a binary function named '" + name + "' has already been declared");
    throw_if(
        this->extOpGenerators.find(name) != this->extOpGenerators.end(),
        "an external operator named '" + name + "' has already been declared.");
  }  // end of FunctionGeneratorManager::checkName

  void Evaluator::FunctionGeneratorManager::insert(
      const std::string& name, const Evaluator::FunctionGenerator f) {
    this->checkName(name);
    this->fctGenerators.insert({name, f});
  }  // end of FunctionGeneratorManager::insert

  void Evaluator::FunctionGeneratorManager::insert(
      const std::string& name, const Evaluator::BinaryFunctionGenerator f) {
    this->checkName(name);
    this->bFctGenerators.insert({name, f});
  }  // end of FunctionGeneratorManager::insert

  void Evaluator::FunctionGeneratorManager::insert(
      const std::string& name, const Evaluator::ExternalFunctionGenerator f) {
    this->checkName(name);
    this->extOpGenerators.insert({name, f});
  }  // end of FunctionGeneratorManager::insert

  /*!
   * \param[in] n: name of the function in the formulas
   * \param[in] cn: name of the function in the generated C++ code
   */
  template <double (*f)(const double)>
  static std::pair<std::string,
                   std::function<Evaluator::ExprPtr(const Evaluator::ExprPtr)>>
  makeStandardFunctionGenerator(const char* const n, const char* const cn) {
    return {n, [cn](const Evaluator::ExprPtr e) {
              return std::shared_ptr<parser::Expr>(
                  new parser::StandardFunction<f>(cn, e));
            }};
  }  // end of makeStandardFunctionGenerator

  template <double (*f)(const double)>
  static std::pair<std::string,
                   std::function<Evaluator::ExprPtr(const Evaluator::ExprPtr)>>
  makeStandardFunctionGenerator(const char* const n) {
    return makeStandardFunctionGenerator<f>(n, n);
  }  // end of makeStandardFunctionGenerator

  template <double (*f)(const double, const double)>
  static std::pair<std::string,
                   std::function<Evaluator::ExprPtr(const Evaluator::ExprPtr,
                                                    const Evaluator::ExprPtr)>>
  makeBinaryFunctionGenerator(const char* const n) {
    return {n, [n](const Evaluator::ExprPtr e1, const Evaluator::ExprPtr e2) {
              return std::shared_ptr<parser::Expr>(
                  new parser::StandardBinaryFunction<f>(n, e1, e2));
            }};
  }  // end of makeStandardFunctionGenerator

  /*!
   * \brief declare the physical constants of a compatibility mode
   * \tparam Constants: class giving the values of the constants
   * \param[in,out] constants: constants usable in a formula
   * \param[in] n: prefix of the names of the constants
   */
  template <typename Constants>
  static void insertPhysicalConstants(std::map<std::string, double>& constants,
                                      const std::string& n) {
    constants.insert({n + "AtomicMassConstant", Constants::AtomicMassConstant});
    constants.insert({n + "mu", Constants::mu});
    constants.insert({n + "AvogadroConstant", Constants::AvogadroConstant});
    constants.insert({n + "Na", Constants::Na});
    constants.insert({n + "BoltzmannConstant", Constants::BoltzmannConstant});
    constants.insert({n + "kb", Constants::kb});
    constants.insert({n + "ConductanceQuantum", Constants::ConductanceQuantum});
    constants.insert({n + "G0", Constants::G0});
    constants.insert({n + "ElectricConstant", Constants::ElectricConstant});
    constants.insert({n + "e0", Constants::e0});
    constants.insert({n + "ElectronMass", Constants::ElectronMass});
    constants.insert({n + "me", Constants::me});
    constants.insert({n + "ElectronVolt", Constants::ElectronVolt});
    constants.insert({n + "eV", Constants::eV});
    constants.insert({n + "ElementaryCharge", Constants::ElementaryCharge});
    constants.insert({n + "e", Constants::e});
    constants.insert({n + "FaradayConstant", Constants::FaradayConstant});
    constants.insert({n + "F", Constants::F});
    constants.insert(
        {n + "FineStructureConstant", Constants::FineStructureConstant});
    constants.insert({n + "a", Constants::a});
    constants.insert({n + "MolarGasConstant", Constants::MolarGasConstant});
    constants.insert({n + "R", Constants::R});
    constants.insert(
        {n + "StefanBoltzmannConstant", Constants::StefanBoltzmannConstant});
    constants.insert({n + "s", Constants::s});
  }  // end of insertPhysicalConstants

  Evaluator::FunctionGeneratorManager::FunctionGeneratorManager() {
    insertPhysicalConstants<tfel::PhysicalConstants<double>>(this->constants,
                                                             "Cste::");
    insertPhysicalConstants<tfel::v5_2_0::PhysicalConstants<double>>(
        this->constants, "Cste::v5_2_0::");
    insertPhysicalConstants<tfel::v6_0_0::PhysicalConstants<double>>(
        this->constants, "Cste::v6_0_0::");
    insertPhysicalConstants<tfel::future::PhysicalConstants<double>>(
        this->constants, "Cste::future::");
    this->fctGenerators.insert(
        {makeStandardFunctionGenerator<exp>("exp"),
         makeStandardFunctionGenerator<exp2>("exp2"),
         makeStandardFunctionGenerator<expm1>("expm1"),
         makeStandardFunctionGenerator<cbrt>("cbrt"),
         makeStandardFunctionGenerator<fabs>("abs"),
         makeStandardFunctionGenerator<sqrt>("sqrt"),
         makeStandardFunctionGenerator<log>("ln", "log"),
         makeStandardFunctionGenerator<log>("log"),
         makeStandardFunctionGenerator<log10>("log10"),
         makeStandardFunctionGenerator<log2>("log2"),
         makeStandardFunctionGenerator<log1p>("log1p"),
         makeStandardFunctionGenerator<cosh>("cosh"),
         makeStandardFunctionGenerator<sinh>("sinh"),
         makeStandardFunctionGenerator<tanh>("tanh"),
         makeStandardFunctionGenerator<acosh>("acosh"),
         makeStandardFunctionGenerator<asinh>("asinh"),
         makeStandardFunctionGenerator<atanh>("atanh"),
         makeStandardFunctionGenerator<sin>("sin"),
         makeStandardFunctionGenerator<cos>("cos"),
         makeStandardFunctionGenerator<tan>("tan"),
         makeStandardFunctionGenerator<acos>("acos"),
         makeStandardFunctionGenerator<asin>("asin"),
         makeStandardFunctionGenerator<atan>("atan"),
         makeStandardFunctionGenerator<erf>("erf"),
         makeStandardFunctionGenerator<erfc>("erfc"),
         makeStandardFunctionGenerator<tgamma>("tgamma"),
         makeStandardFunctionGenerator<lgamma>("lgamma"),
         makeStandardFunctionGenerator<Evaluator::Heavyside>("H")});
    this->bFctGenerators.insert({
        makeBinaryFunctionGenerator<Evaluator::max>("max"),
        makeBinaryFunctionGenerator<Evaluator::min>("min"),
        makeBinaryFunctionGenerator<hypot>("hypot"),
        makeBinaryFunctionGenerator<atan2>("atan2"),
    });
    this->extOpGenerators.insert({"power", EvaluatorTreatPower});
  }  // end of FunctionGeneratorManager::FunctionGeneratorManager

  Evaluator::FunctionGeneratorManager&
  Evaluator::getFunctionGeneratorManager() {
    static FunctionGeneratorManager m;
    return m;
  }  // end of getFunctionGeneratorManager()

  bool Evaluator::isValidIdentifier(const std::string& s) {
    const auto& f = Evaluator::getFunctionGeneratorManager();
    const auto n = tfel::unicode::getMangledString(s);
    if (n == "diff") {
      return false;
    }
    if (f.extOpGenerators.count(n) != 0) {
      return false;
    }
    if (f.constants.count(n) != 0) {
      return false;
    }
    if (f.fctGenerators.count(n) != 0) {
      return false;
    }
    if (f.bFctGenerators.count(n) != 0) {
      return false;
    }
    return true;
  }  // end of isValidIdentifier

  double Evaluator::Heavyside(const double x) {
    return x < 0 ? 0 : 1;
  }  // end of Heavyside

  double Evaluator::max(const double a, const double b) {
    return std::max(a, b);
  }  // end of max

  double Evaluator::min(const double a, const double b) {
    return std::min(a, b);
  }  // end of min

  void Evaluator::checkCyclicDependency(std::vector<std::string>& names) const {
    raise_if(this->expr == nullptr,
             "Evaluator::checkCyclicDependency: "
             "uninitialized evaluator");
    this->expr->checkCyclicDependency(names);
  }  // end of checkCyclicDependency

  void Evaluator::checkCyclicDependency(const std::string& name) const {
    std::vector<std::string> names(1, name);
    raise_if(this->expr == nullptr,
             "Evaluator::checkCyclicDependency: "
             "uninitialized evaluator");
    this->expr->checkCyclicDependency(names);
  }  // end of checkCyclicDependency

  void Evaluator::checkCyclicDependency() const {
    std::vector<std::string> names;
    raise_if(this->expr == nullptr,
             "Evaluator::checkCyclicDependency: "
             "uninitialized evaluator");
    this->expr->checkCyclicDependency(names);
  }  // end of checkCyclicDependency

  template <typename T>
  bool Evaluator::convert(const std::string& value) {
    std::istringstream is(value);
    T res;
    is >> res;
    return !(!is || (!is.eof()));
  }  // end of convert

  bool Evaluator::isNumber(const std::string& value) {
    return convert<double>(value);
  }  // end of isNumber

  std::vector<std::string> Evaluator::analyseParameters(
      std::vector<std::string>::const_iterator& p,
      const std::vector<std::string>::const_iterator pe) {
    const std::string m = "Evaluator::analyseParameters";
    auto params = std::vector<std::string>{};
    checkNotEndOfExpression(m, p, pe);
    while (*p != ">") {
      raise_if(*p == ",", m + ": unexpected token ','");
      // check parameter validity
      if (*p == "-") {
        auto n = *p;
        ++p;
        Evaluator::checkNotEndOfExpression(m, p, pe);
        for (const auto c : *p) {
          raise_if(!is_digit(c), m + ": invalid parameter '" + *p + "'");
        }
        n += *p;
        params.push_back(n);
        ++p;
      } else {
        for (const auto c : tfel::unicode::getMangledString(*p)) {
          raise_if(!(is_alpha(c) || is_digit(c) || (c == '-')) || (c == '_'),
                   m + ": invalid parameter '" + *p + "'");
        }
        params.push_back(*p);
        ++p;
      }
      Evaluator::checkNotEndOfExpression(m, p, pe);
      if (*p != ">") {
        raise_if(*p != ",",
                 m + ": unexpected token '" + *p + "' (expected ',' or '>')");

        ++p;
        Evaluator::checkNotEndOfExpression(m, p, pe);
      }
    }
    ++p;
    return params;
  }  // end of analyseParameters

  std::vector<std::shared_ptr<Evaluator::TExpr>> Evaluator::analyseArguments(
      const unsigned short nbr,
      std::vector<std::string>::const_iterator& p,
      const std::vector<std::string>::const_iterator pe,
      const bool b) {
    auto res = std::vector<std::shared_ptr<Evaluator::TExpr>>{};
    if (nbr > 0) {
      unsigned short i;
      for (i = 0; i != nbr - 1u; ++i) {
        res.push_back(this->treatGroup(p, pe, b, ","));
        ++p;
      }
      res.push_back(this->treatGroup(p, pe, b, ")"));
    }
    return res;
  }  // end of analyseArguments

  std::vector<std::shared_ptr<Evaluator::TExpr>> Evaluator::analyseArguments(
      std::vector<std::string>::const_iterator& p,
      const std::vector<std::string>::const_iterator pe,
      const bool b) {
    auto res = std::vector<std::shared_ptr<Evaluator::TExpr>>{};
    const auto nbr = this->countNumberOfArguments(p, pe);
    if (nbr > 0) {
      for (unsigned short i = 0; i != nbr - 1u; ++i) {
        res.push_back(this->treatGroup(p, pe, b, ","));
        ++p;
      }
      res.push_back(this->treatGroup(p, pe, b, ")"));
    }
    return res;
  }  // end of analyseArguments

  unsigned short Evaluator::countNumberOfArguments(
      std::vector<std::string>::const_iterator p,
      const std::vector<std::string>::const_iterator pe) {
    unsigned short opened = 1;
    unsigned short nbr = 1;
    Evaluator::checkNotEndOfExpression("Evaluator::countNumberOfArguments", p,
                                       pe);
    if (*p == ")") {
      return 0;
    }
    while (p != pe) {
      if (*p == "(") {
        ++opened;
      } else if (*p == ")") {
        --opened;
        if (opened == 0) {
          return nbr;
        }
      } else if (*p == ",") {
        if (opened == 1) {
          ++nbr;
        }
      }
      ++p;
    }
    std::ostringstream msg;
    if (opened == 1) {
      msg << "Evaluator::countNumberOfArguments : group ended while "
          << "a parenthesis was still opened";
    } else {
      msg << "Evaluator::countNumberOfArguments : group ended while " << opened
          << " parenthesis were still opened";
    }
    raise(msg.str());
  }  // end of analyseArguments

  std::pair<bool, std::vector<std::string>::const_iterator> Evaluator::search(
      std::vector<std::string>::const_iterator p,
      std::vector<std::string>::const_iterator pe,
      const std::string& m,
      const std::string& s) {
    unsigned short openedParenthesis = 0;
    bool test;
    if (s.empty()) {
      test = (p != pe);
    } else {
      test = (p != pe) && (*p != s);
    }
    while (test) {
      if (*p == "(") {
        ++openedParenthesis;
      }
      if (*p == ")") {
        raise_if(openedParenthesis == 0,
                 "Evaluator::search: "
                 "unbalanced parenthesis");
        --openedParenthesis;
      }
      if ((*p == m) && (openedParenthesis == 0)) {
        return make_pair(true, p);
      }
      ++p;
      if (s.empty()) {
        test = (p != pe);
      } else {
        test = (p != pe) && (*p != s);
      }
    }
    return {false, p};
  }  // end of search

  std::shared_ptr<Evaluator::TLogicalExpr> Evaluator::treatLogicalExpression(
      const std::vector<std::string>::const_iterator p,
      const std::vector<std::string>::const_iterator pe,
      const bool b) {
    using namespace tfel::math::parser;
    auto throw_if = [](const bool c, const std::string& m) {
      raise_if(c, "Evaluator::treatLogicalExpression: " + m);
    };
    auto pb = p;
    auto pbe = pe;
    checkNotEndOfExpression("Evaluator::treatLogicalExpression", pb, pbe);
    const auto po = this->search(pb, pbe, "||", "");
    const auto pa = this->search(pb, pbe, "&&", "");
    if (po.first || pa.first) {
      auto pt = po.first ? po.second : pa.second;
      throw_if(pt == pb, "no left logical expression");
      throw_if(pt + 1 == pbe, "no right logical expression");
      auto lo = this->treatLogicalExpression(pb, pt, b);
      auto ro = this->treatLogicalExpression(pt + 1, pbe, b);
      if (*pt == "&&") {
        return std::make_shared<TLogicalBinaryOperation<OpAnd>>(lo, ro);
      } else if (*pt == "||") {
        return std::make_shared<TLogicalBinaryOperation<OpOr>>(lo, ro);
      } else {
        throw_if(true, "unkwown operator '" + *pt + "'");
      }
    }
    if (*pb == "(") {
      auto pc = pb;
      unsigned short opened = 0;
      for (; pc != pbe; ++pc) {
        if (*pc == "(") {
          ++opened;
        } else if (*pc == ")") {
          if (--opened == 0) {
            break;
          }
        }
      }
      throw_if(pc == pbe, "unmatched parenthesis");
      if (pc + 1 == pbe) {
        return this->treatLogicalExpression(pb + 1, pc, b);
      }
    }
    if (*pb == "!") {
      ++pb;
      return std::make_shared<TNegLogicalExpr>(
          this->treatLogicalExpression(pb, pbe, b));
    }
    return this->treatLogicalExpression2(pb, pbe, b);
  }  // end of treatLogicalExpression

  std::vector<std::string>::const_iterator Evaluator::searchComparisonOperator(
      const std::vector<std::string>::const_iterator pb,
      const std::vector<std::string>::const_iterator pe) {
    unsigned short openedParenthesis = 0;
    bool found = false;
    bool test;
    auto p = pb;
    std::vector<std::string>::const_iterator po;
    while (p != pe) {
      if (*p == "(") {
        ++openedParenthesis;
      }
      if (*p == ")") {
        raise_if(openedParenthesis == 0,
                 "Evaluator::searchComparisonOperator: "
                 "unbalanced parenthesis");
        --openedParenthesis;
      }
      if (openedParenthesis == 0) {
        if ((*p == "==") || (*p == "<=") || (*p == ">") || (*p == ">=")) {
          if (found) {
            std::ostringstream msg;
            msg << "Evaluator::treatLogicalExpression : "
                << "more than one logical operator found (error while "
                   "parsing '";
            std::copy(pb, pe, std::ostream_iterator<std::string>(msg, " "));
            msg << "')";
            raise(msg.str());
          }
          po = p;
          found = true;
        }
        if (*p == "<") {
          if (p == pb) {
            std::ostringstream msg;
            msg << "Evaluator::treatLogicalExpression : "
                << "no left part to logical operator (error while parsing '";
            std::copy(p, pe, std::ostream_iterator<std::string>(msg, " "));
            msg << "')";
            raise(msg.str());
          }
          auto prev = p - 1;
          auto peo =
              Evaluator::getFunctionGeneratorManager().extOpGenerators.find(
                  *prev);
          if (peo !=
              Evaluator::getFunctionGeneratorManager().extOpGenerators.end()) {
            ++p;
            Evaluator::checkNotEndOfExpression(
                "Evaluator::searchComparisonOperator", p, pe);
            test = true;
            while (test) {
              if (*p == ">") {
                test = false;
              }
              ++p;
              Evaluator::checkNotEndOfExpression(
                  "Evaluator::searchComparisonOperator", p, pe);
            }
            raise_if(*p != "(",
                     "Evaluator::searchComparisonOperator: "
                     "expected '(', read '" +
                         *p + "'");
            ++openedParenthesis;
          } else {
            if (found) {
              std::ostringstream msg;
              msg << "Evaluator::treatLogicalExpression : "
                  << "more than one logical operator found "
                  << "(error while parsing '";
              std::copy(pb, pe, std::ostream_iterator<std::string>(msg, " "));
              msg << "')";
              raise(msg.str());
            }
            po = p;
            found = true;
          }
        }
      }
      ++p;
    }
    if (!found) {
      std::ostringstream msg;
      msg << "Evaluator::treatLogicalExpression : "
          << "no logical operator found (error while parsing '";
      std::copy(pb, pe, std::ostream_iterator<std::string>(msg, " "));
      msg << "')";
      raise(msg.str());
    }
    if (po == pb) {
      std::ostringstream msg;
      msg << "Evaluator::treatLogicalExpression : "
          << "no left part to logical operator (error while parsing '";
      std::copy(pb, pe, std::ostream_iterator<std::string>(msg, " "));
      msg << "')";
      raise(msg.str());
    }
    if (po + 1 == pe) {
      std::ostringstream msg;
      msg << "Evaluator::treatLogicalExpression : "
          << "no right part to logical operator (error while parsing '";
      std::copy(pb, pe, std::ostream_iterator<std::string>(msg, " "));
      msg << "')";
      raise(msg.str());
    }
    return po;
  }  // end of searchComparisonOperator

  std::shared_ptr<Evaluator::TLogicalExpr> Evaluator::treatLogicalExpression2(
      const std::vector<std::string>::const_iterator p,
      const std::vector<std::string>::const_iterator pe,
      const bool b) {
    using namespace tfel::math::parser;
    auto plo = this->searchComparisonOperator(p, pe);
    auto tmp2 = p;
    auto loexpr = this->treatGroup(tmp2, plo, b, "");
    auto tmp3 = plo + 1;
    auto roexpr = this->treatGroup(tmp3, pe, b, "");
    if (*plo == "==") {
      return std::make_shared<TLogicalOperation<OpEqual>>(loexpr, roexpr);
    } else if (*plo == ">") {
      return std::make_shared<TLogicalOperation<OpGreater>>(loexpr, roexpr);
    } else if (*plo == ">=") {
      return std::make_shared<TLogicalOperation<OpGreaterOrEqual>>(loexpr,
                                                                   roexpr);
    } else if (*plo == "<") {
      return std::make_shared<TLogicalOperation<OpLesser>>(loexpr, roexpr);
    } else if (*plo == "<=") {
      return std::make_shared<TLogicalOperation<OpLesserOrEqual>>(loexpr,
                                                                  roexpr);
    }
    raise(
        "Evaluator::treatLogicalExpression2 : "
        "unsupported logical operator '" +
        *plo + "'");
  }  // end of treatLogicalExpression2

  std::shared_ptr<Evaluator::TExpr> Evaluator::treatGroup(
      std::vector<std::string>::const_iterator& p,
      const std::vector<std::string>::const_iterator pe,
      const bool b,
      const std::string& s) {
    using namespace tfel::math::parser;
    auto throw_if = [](const bool c, const std::string& m) {
      raise_if(c, "Evaluator::treatGroup: " + m);
    };
    Evaluator::checkNotEndOfExpression("Evaluator::treatGroup", p, pe);
    throw_if(*p == s, "empty group");
    auto res = this->search(p, pe, "?", s);
    if (res.first) {
      throw_if(p == res.second,
               "no conditional expression preceeding '?' character");
      throw_if(res.second + 1 == pe,
               "nothing expression following '?' character");
      throw_if(this->search(res.second + 1, pe, "?", s).first,
               "imbricated conditional expression are not supported "
               "(use parenthesis as as workaround)");
      const auto res2 = this->search(res.second + 1, pe, ":", s);
      throw_if(!res2.first, "no matching ':' character to '?' character");
      throw_if(res.second + 1 == res2.second,
               "empty left conditional expression");
      throw_if(res2.second + 1 == pe, "empty right conditional expression");
      auto l = this->treatLogicalExpression(p, res.second, b);
      auto tmp2 = res.second + 1;
      auto lexpr = this->treatGroup(tmp2, res2.second, b, "");
      p = res2.second + 1;
      auto rexpr = this->treatGroup(p, pe, b, s);
      return std::make_shared<TConditionalExpr>(l, lexpr, rexpr);
    }
    return this->treatGroup2(p, pe, b, s);
  }  // end of treatGroup

  std::shared_ptr<Evaluator::TExpr> Evaluator::treatGroup2(
      std::vector<std::string>::const_iterator& p,
      std::vector<std::string>::const_iterator pe,
      const bool b,
      const std::string& s) {
    auto checkIdentifier = [](const std::string& variable) {
      auto throw_if = [&variable](const bool c) {
        if (c) {
          tfel::raise(
              "Evaluator::treatGroup2: "
              "invalid variable name '" +
              variable + "'");
        }
      };
      throw_if(variable.empty());
      const auto v = tfel::unicode::getMangledString(variable);
      auto ps = v.begin();
      const auto pse = v.end();
      throw_if(is_digit(*ps));
      throw_if((!is_alpha(*ps)) && (!(is_digit(*ps))) && (*ps != '_') &&
               (*ps != '$'));
      ++ps;
      while (ps != pse) {
        throw_if((!is_alpha(*ps)) && (!(is_digit(*ps))) && (*ps != '_') &&
                 (*ps != '['));
        throw_if(is_space(*ps));
        if (*ps == '[') {
          ++ps;
          throw_if(ps == pse);
          throw_if(!is_digit(*ps));
          while (*ps != ']') {
            throw_if(!is_digit(*ps));
            ++ps;
            throw_if(ps == pse);
          }
        }
        ++ps;
      }
    };  // end of checkIdentifier
    auto readVariableOrFunctionName =
        [&p, pe, checkIdentifier]() -> std::pair<unsigned int, std::string> {
      Evaluator::checkNotEndOfExpression("Evaluator::treatGroup2", p, pe);
      checkIdentifier(*p);
      auto vn = *p;
      auto vs = 1u;
      ++p;
      while ((p != pe) && (*p == ":")) {
        ++p;
        Evaluator::checkNotEndOfExpression("Evaluator::treatGroup2", p, pe);
        Evaluator::readSpecifiedToken("Evaluator::treatGroup2", ":", p, pe);
        Evaluator::checkNotEndOfExpression("Evaluator::treatGroup2", p, pe);
        checkIdentifier(*p);
        vn += "::" + *p;
        ++vs;
        ++p;
      }
      return {vs, vn};
    };  // end of readVariableOfFunctionName
    assert(p != pe);
    auto g = std::make_shared<TGroup>();
    bool test;
    if (s.empty()) {
      test = (p != pe);
    } else {
      test = (p != pe) && (*p != s);
    }
    while (test) {
      if (*p == "diff") {
        ++p;
        this->treatDiff(p, pe, g.get(), b);
        ++p;
      } else if (isNumber(*p)) {
        // number
        std::istringstream converter(*p);
        converter.precision(16);
        double value;
        converter >> value;
        g->add(std::make_shared<TNumber>(*p, value));
        ++p;
      } else if (*p == "(") {
        ++p;
        // begin group
        g->add(this->treatGroup(p, pe, b));
        ++p;
      } else if (*p == "+") {
        g->add(std::make_shared<TOperator>("+"));
        ++p;
      } else if (*p == "-") {
        g->add(std::make_shared<TOperator>("-"));
        ++p;
      } else if ((*p == "*") || (*p == "\u22C5")) {
        g->add(std::make_shared<TOperator>("*"));
        ++p;
      } else if (*p == "/") {
        g->add(std::make_shared<TOperator>("/"));
        ++p;
      } else if (*p == "**") {
        g->add(std::make_shared<TOperator>("**"));
        ++p;
      } else {
        const auto vn = readVariableOrFunctionName();
        const auto& fgm = Evaluator::getFunctionGeneratorManager();
        const auto pc = fgm.constants.find(vn.second);
        const auto p2 = fgm.fctGenerators.find(vn.second);
        const auto p3 = fgm.bFctGenerators.find(vn.second);
        const auto p4 = fgm.extOpGenerators.find(vn.second);
        if (p4 != fgm.extOpGenerators.end()) {
          Evaluator::checkNotEndOfExpression("Evaluator::treatGroup2", p, pe);
          if (*p == "<") {
            ++p;
            const auto& params = this->analyseParameters(p, pe);
            Evaluator::readSpecifiedToken("Evaluator::treatGroup2", "(", p, pe);
            auto args = this->analyseArguments(p, pe, b);
            g->add(
                std::make_shared<TExternalOperator>(p4->second, params, args));
          } else {
            Evaluator::readSpecifiedToken("Evaluator::treatGroup2", "(", p, pe);
            auto params = std::vector<std::string>{};
            auto args = this->analyseArguments(p, pe, b);
            g->add(
                std::make_shared<TExternalOperator>(p4->second, params, args));
          }
          ++p;
        } else if (p3 != fgm.bFctGenerators.end()) {
          // call to binary function
          Evaluator::readSpecifiedToken("Evaluator::treatGroup2", "(", p, pe);
          const auto args = this->analyseArguments(2, p, pe, b);
          g->add(
              std::make_shared<TBinaryFunction>(p3->second, args[0], args[1]));
          ++p;
        } else if (p2 != fgm.fctGenerators.end()) {
          // call to function
          Evaluator::readSpecifiedToken("Evaluator::treatGroup2", "(", p, pe);
          g->add(std::make_shared<TFunction>(p2->second,
                                             this->treatGroup(p, pe, b)));
          ++p;
        } else if (pc != fgm.constants.end()) {
          std::ostringstream converter;
          converter.precision(15);
          converter << pc->second;
          g->add(std::make_shared<TNumber>(converter.str(), pc->second));
        } else {
          if ((p != pe) && (*p == "(")) {
            if (this->manager != nullptr) {
              this->addExternalFunctionToGroup(g.get(), p, pe, vn.second, b);
              ++p;
            } else {
              raise("Evaluator::treatGroup2 : unknown function '" + vn.second +
                    "'");
            }
          } else {
            auto args = std::vector<std::shared_ptr<Evaluator::TExpr>>{};
            if (b) {
              // variable name is fixed
              if (this->positions.find(vn.second) == this->positions.end()) {
                if (vn.first != 1) {
                  raise_if(this->manager == nullptr,
                           "Evaluator::treatGroup2: "
                           "unknown function '" +
                               vn.second + "'");
                } else {
                  raise_if(this->manager == nullptr,
                           "Evaluator::treatGroup2: "
                           "unknown variable '" +
                               vn.second + "'");
                }
                g->add(std::make_shared<TExternalFunctionExpr>(vn.second, args,
                                                               this->manager));
              } else {
                raise_if(vn.first != 1u,
                         "Evaluator::treatGroup2: "
                         "invalid variable name '" +
                             vn.second + "'");
                g->add(std::make_shared<TVariable>(vn.second, *this));
              }
            } else {
              if (vn.first == 1u) {
                g->add(std::make_shared<TVariable>(vn.second, *this));
              } else {
                raise_if(this->manager == nullptr,
                         "Evaluator::treatGroup2: "
                         "unknown function '" +
                             vn.second + "'");
                g->add(std::make_shared<TExternalFunctionExpr>(vn.second, args,
                                                               this->manager));
              }
            }
          }
        }
      }
      if (s.empty()) {
        test = (p != pe);
      } else {
        test = (p != pe) && (*p != s);
      }
    }
    raise_if((!s.empty()) && (p == pe),
             "Evaluator::treatGroup2: "
             "unterminated group (group began with '" +
                 s + "').");
    return g;
  }  // end of treatGroup2

  std::vector<double>::size_type Evaluator::registerVariable(
      const std::string& vname) {
    const auto p = this->positions.find(vname);
    const auto pe = this->positions.end();
    if (p != pe) {
      return p->second;
    }
    const auto pos = this->variables.size();
    this->positions.insert({vname, pos});
    this->variables.resize(pos + 1u);
    return pos;
  }  // end of registerVariable

  void Evaluator::setVariableValue(const std::string& vname,
                                   const double value) {
    auto p = this->positions.find(vname);
    raise_if(p == this->positions.end(),
             "Evaluator::setVariableValue: "
             "variable '" +
                 vname + "' does not exist");
    this->variables[p->second] = value;
  }  // end of setVariableValue

  void Evaluator::setVariableValue(const char* const vname,
                                   const double value) {
    auto p = this->positions.find(vname);
    raise_if(p == this->positions.end(),
             "Evaluator::setVariableValue: "
             "variable '" +
                 std::string(vname) + "' does not exist");
    this->variables[p->second] = value;
  }  // end of setVariableValue

  void Evaluator::setVariableValue(const std::vector<double>::size_type pos,
                                   const double value) {
    if (pos >= this->variables.size()) {
      std::ostringstream msg;
      msg << "Evaluator::setVariableValue : position '" << pos
          << "' is invalid ";
      if (this->variables.empty()) {
        msg << "(function has no variable).";
      } else if (this->variables.size() == 1) {
        msg << "(function has one variable).";
      } else {
        msg << "(function has only '" << this->variables.size()
            << "' variable(s)).";
      }
      raise(msg.str());
    }
    this->variables[pos] = value;
  }  // end of setVariableValue

  std::string Evaluator::getCxxFormula(
      const std::map<std::string, std::string>& m, const std::string& t) const {
    raise_if(this->expr == nullptr,
             "Evaluator::getCxxFormula: "
             "uninitialized expression.");
    for (const auto& mv : m) {
      raise_if(this->positions.count(mv.first) == 0,
               "Evaluator::getCxxFormula: "
               "invalid substitution '" +
                   mv.first + "'");
    }
    auto vn = std::vector<std::string>{};
    vn.resize(this->positions.size());
    for (const auto& mv : this->positions) {
      const auto p = m.find(mv.first);
      if (p != m.end()) {
        vn[mv.second] = p->second;
      } else {
        vn[mv.second] = mv.first;
      }
    }
    return this->expr->getCxxFormula(vn, t);
  }  // end of getCxxFormula

  double Evaluator::operator()(const std::map<std::string, double>& vs) {
    return this->getValue(vs);
  }  // end of operator()

  double Evaluator::getValue(const std::map<std::string, double>& vs) {
    for (const auto& v : vs) {
      this->setVariableValue(v.first, v.second);
    }
    return this->getValue();
  }  // end of getValue

  double Evaluator::getValue() const {
    raise_if(this->expr == nullptr,
             "Evaluator::getValue: "
             "uninitialized expression.");
    return this->expr->getValue();
  }  // end of getValue

  double Evaluator::operator()() const {
    return this->getValue();
  }  // end of operator()

  std::vector<std::string> Evaluator::getVariablesNames() const {
    auto res = std::vector<std::string>(this->positions.size());
    for (const auto& [n, pos] : this->positions) {
      res[pos] = n;
    }
    return res;
  }  // end of getVariablesNames

  std::vector<double>::size_type Evaluator::getNumberOfVariables() const {
    return this->variables.size();
  }  // end of getNumberOfVariables() const;

  void Evaluator::analyse(const std::string& f, const bool b) {
    try {
      tfel::math::parser::EvaluatorBase::analyse(f);
      auto p = this->tokens.cbegin();
      const auto pe = this->tokens.cend();
      auto g = this->treatGroup(p, pe, b, "");
      g->reduce();
      this->expr = g->analyse();
    } catch (std::exception& e) {
      tfel::raise(
          "Evaluator::analyse: "
          "analysis of formula '" +
          f +
          "' failed "
          "(" +
          std::string(e.what()) + ")");
    }
  }

  void Evaluator::addExternalFunctionToGroup(
      TGroup* const g,
      std::vector<std::string>::const_iterator& p,
      const std::vector<std::string>::const_iterator pe,
      const std::string& fn,
      const bool b) {
    Evaluator::readSpecifiedToken("Evaluator::addExternalFunctionToGroup", "(",
                                  p, pe);
    auto args = this->analyseArguments(p, pe, b);
    g->add(std::make_shared<TExternalFunctionExpr>(fn, args, this->manager));
  }  // end of addExternalFunctionToGroup

  Evaluator::Evaluator() = default;

  Evaluator::Evaluator(const Evaluator& src)
      : EvaluatorBase(src), variables(src.variables), positions(src.positions) {
    this->manager = src.manager;
    if (src.expr != nullptr) {
      this->expr = src.expr->clone(this->variables);
    }
  }  // end of Evaluator

  Evaluator& Evaluator::operator=(const Evaluator& src) {
    if (this != &src) {
      this->variables = src.variables;
      this->positions = src.positions;
      this->manager = src.manager;
      if (src.expr != nullptr) {
        this->expr = src.expr->clone(this->variables);
      } else {
        this->expr.reset();
      }
    }
    return *this;
  }  // end of Evaluator

  Evaluator::Evaluator(const std::string& f) {
    this->setFunction(f);
  }  // end of Evaluator

  Evaluator::Evaluator(const std::vector<std::string>& vars,
                       const std::string& f) {
    this->setFunction(vars, f);
  }  // end of Evaluator

  Evaluator::Evaluator(
      const std::string& f,
      std::shared_ptr<tfel::math::parser::ExternalFunctionManager> m) {
    this->setFunction(f, m);
  }  // end of Evaluator

  Evaluator::Evaluator(
      const std::vector<std::string>& vars,
      const std::string& f,
      std::shared_ptr<tfel::math::parser::ExternalFunctionManager> m) {
    this->setFunction(vars, f, m);
  }  // end of Evaluator

  Evaluator::Evaluator(const double v) {
    std::ostringstream str;
    str.precision(15);
    str << v;
    this->expr = std::make_shared<parser::Number>(str.str(), v);
  }  // end of Evaluator

  void Evaluator::clear() {
    this->variables.clear();
    this->positions.clear();
    this->expr.reset();
    this->manager.reset();
  }

  void Evaluator::setFunction(const std::string& f) {
    this->clear();
    this->analyse(f, false);
  }  // end of setFunction

  void Evaluator::setFunction(const std::vector<std::string>& vars,
                              const std::string& f) {
    this->clear();
    this->variables.resize(vars.size());
    auto pos = std::vector<double>::size_type{0u};
    for (const auto& v : vars) {
      raise_if(!Evaluator::isValidIdentifier(v),
               "Evaluator::setFunction: "
               "variable '" +
                   v + "' is not valid.");
      raise_if(this->positions.find(v) != this->positions.end(),
               "Evaluator::setFunction: "
               "variable '" +
                   v + "' multiply defined.");
      this->positions[v] = pos;
      ++pos;
    }
    this->analyse(f, true);
  }  // end of setFunction

  void Evaluator::setFunction(
      const std::string& f,
      std::shared_ptr<tfel::math::parser::ExternalFunctionManager>& m) {
    this->clear();
    this->manager = m;
    this->analyse(f, false);
  }  // end of setFunction

  void Evaluator::setFunction(
      const std::vector<std::string>& vars,
      const std::string& f,
      std::shared_ptr<tfel::math::parser::ExternalFunctionManager>& m) {
    auto throw_if = [](const bool c, const std::string& msg) {
      raise_if(c, "Evaluator::setFunction: " + msg);
    };
    this->clear();
    this->manager = m;
    this->variables.resize(vars.size());
    auto pos = std::vector<double>::size_type{};
    for (const auto& v : vars) {
      throw_if(!Evaluator::isValidIdentifier(v),
               "variable '" + v + "' is not valid.");
      throw_if(this->positions.find(v) != this->positions.end(),
               "variable '" + v + "' multiply defined");
      this->positions[v] = pos;
      ++pos;
    }
    this->analyse(f, true);
  }  // end of setFunction

  std::shared_ptr<tfel::math::parser::ExternalFunction>
  Evaluator::differentiate(const std::vector<double>::size_type pos) const {
    auto pev = std::make_shared<Evaluator>();
    raise_if(this->expr == nullptr,
             "Evaluator::differentiate: "
             "uninitialized expression.");
    pev->variables.resize(this->variables.size());
    pev->positions = this->positions;
    if (this->variables.empty()) {
      // no variable
      pev->expr = tfel::math::parser::Number::zero();
    } else {
      if (pos >= this->variables.size()) {
        std::ostringstream msg;
        msg << "Evaluator::differentiate : position '" << pos
            << "' is invalid ";
        if (this->variables.empty()) {
          msg << "(function has no variable).";
        } else if (this->variables.size() == 1) {
          msg << "(function has one variable).";
        } else {
          msg << "(function has only '" << this->variables.size()
              << "' variable(s)).";
        }
        raise(msg.str());
      }
      pev->expr = this->expr->differentiate(pos, pev->variables);
    }
    return pev;
  }  // end of differentiate

  std::shared_ptr<tfel::math::parser::ExternalFunction>
  Evaluator::differentiate(const std::string& v) const {
    return this->differentiate(this->getVariablePosition(v));
  }  // end of differentiate

  std::shared_ptr<tfel::math::parser::ExternalFunction>
  Evaluator::resolveDependencies() const {
    this->checkCyclicDependency();
    auto f = std::make_shared<Evaluator>(*this);
    f->expr = f->expr->resolveDependencies(f->variables);
    return f;
  }  // end of resolveDependencies() const

  void Evaluator::removeDependencies() {
    this->checkCyclicDependency();
    this->expr = this->expr->resolveDependencies(this->variables);
  }  // end of removeDependencies() const

  std::shared_ptr<tfel::math::parser::ExternalFunctionManager>
  Evaluator::getExternalFunctionManager() {
    return this->manager;
  }  // end of getExternalFunctionManager

  std::vector<double>::size_type Evaluator::getVariablePosition(
      const std::string& name) const {
    const auto p = this->positions.find(name);
    raise_if(p == this->positions.end(),
             "Evaluator::getVariablePosition: "
             "unknown variable '" +
                 name + "'");
    return p->second;
  }  // end of getVariablePosition(const std::string&)

  std::shared_ptr<tfel::math::parser::ExternalFunction>
  Evaluator::createFunctionByChangingParametersIntoVariables(
      std::vector<std::string>& nparams,
      const std::vector<double>&,
      const std::vector<std::string>& params,
      const std::map<std::string, std::vector<double>::size_type>&) const {
    std::set<std::string> ev_params;
    nparams.clear();
    this->getParametersNames(ev_params);
    for (const auto& p : params) {
      if (ev_params.find(p) != ev_params.end()) {
        if (std::find(nparams.begin(), nparams.end(), p) == nparams.end()) {
          nparams.push_back(p);
        }
      }
    }
    return this->createFunctionByChangingParametersIntoVariables(nparams);
  }  // end of createFunctionByChangingParametersIntoVariables

  std::shared_ptr<tfel::math::parser::ExternalFunction>
  Evaluator::createFunctionByChangingParametersIntoVariables(
      const std::vector<std::string>& params) const {
    using namespace tfel::math::parser;
    auto throw_if = [](const bool b, const std::string& m) {
      raise_if(b,
               "Evaluator::createFunctionByChanging"
               "ParametersIntoVariables: " +
                   m);
    };
    std::set<std::string> ev_params;
    throw_if(
        this->variables.size() != this->positions.size(),
        "internal error: variables size is not equal to the positions size");
    this->getParametersNames(ev_params);
    for (const auto& p : params) {
      throw_if(ev_params.find(p) == ev_params.end(),
               "no parameter '" + p + "'");
      throw_if(this->positions.find(p) != this->positions.end(),
               "'" + p + "' is alredy a variable of this function");
    }
    auto pev = std::make_shared<Evaluator>();
    pev->variables.resize(this->variables.size() + params.size());
    pev->positions = this->positions;
    auto i = this->variables.size();
    for (const auto& p : params) {
      throw_if(!(pev->positions.insert({p, i}).second),
               "internal error (variable '" + p + "' alredy declared)");
      ++i;
    }
    pev->manager = this->manager;
    pev->expr = this->expr->createFunctionByChangingParametersIntoVariables(
        pev->variables, params, pev->positions);
    return pev;
  }  // end of createFunctionByChangingParametersIntoVariables

  void Evaluator::getParametersNames(std::set<std::string>& n) const {
    raise_if(this->expr == nullptr,
             "Evaluator::getParametersNames: "
             "uninitialized evaluator");
    return this->expr->getParametersNames(n);
  }  // end of getParametersNames

  Evaluator::~Evaluator() = default;

}  // end of namespace tfel::math
