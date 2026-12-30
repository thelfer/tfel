/*!
 * \file   mfront/src/DSLUtilities.cxx
 * \brief
 * \author Thomas Helfer
 * \date 23/04/2025
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of theses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <cctype>
#include <string>
#include <vector>
#include <utility>
#include <tuple>
#include <iterator>
#include <algorithm>
#include <string_view>
#include <initializer_list>
#include "TFEL/UnicodeSupport/UnicodeSupport.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "MFront/MFrontWarningMode.hxx"
#include "MFront/SupportedTypes.hxx"
#include "MFront/DSLUtilities.hxx"

namespace mfront {

  template <>
  double read(tfel::utilities::CxxTokenizer::const_iterator& p,
              const tfel::utilities::CxxTokenizer::const_iterator pe) {
    auto c = p;
    auto r = tfel::utilities::CxxTokenizer::readDouble(c, pe);
    p = c;
    return r;
  }  // end of read

  template <>
  std::string read(tfel::utilities::CxxTokenizer::const_iterator& p,
                   const tfel::utilities::CxxTokenizer::const_iterator pe) {
    auto c = p;
    const auto r = tfel::utilities::CxxTokenizer::readString(c, pe);
    p = c;
    const auto v = tfel::utilities::replace_all(r, "\\\"", "\"");
    return v;
  }  // end of read

  template <>
  std::vector<std::string> read(
      tfel::utilities::CxxTokenizer::const_iterator& p,
      const tfel::utilities::CxxTokenizer::const_iterator pe) {
    auto c = p;
    auto r = tfel::utilities::CxxTokenizer::readStringArray(c, pe);
    for (auto& s : r) {
      s = tfel::utilities::replace_all(s, "\\\"", "\"");
    }
    p = c;
    return r;
  }  // end of read

  template <>
  tfel::utilities::DataMap read(
      tfel::utilities::CxxTokenizer::const_iterator& p,
      const tfel::utilities::CxxTokenizer::const_iterator pe) {
    auto c = p;
    auto d = tfel::utilities::Data::read(c, pe);
    if (d.empty()) {
      p = c;
      return tfel::utilities::DataMap{};
    }
    if (!d.is<tfel::utilities::DataMap>()) {
      tfel::raise("data read is not a DataMap");
    }
    p = c;
    return d.get<tfel::utilities::DataMap>();
  }  // end of read

  std::pair<std::string, VariableBoundsDescription> readVariableBounds(
      tfel::utilities::CxxTokenizer::const_iterator& p,
      const tfel::utilities::CxxTokenizer::const_iterator pe) {
    using tfel::utilities::CxxTokenizer;
    const std::string m = "mfront::readVariableBounds";
    auto throw_if = [&m](const bool b, const std::string& msg) {
      tfel::raise_if(b, m + ": " + msg);
    };
    VariableBoundsDescription b;
    CxxTokenizer::checkNotEndOfLine(m, p, pe);
    auto n = tfel::unicode::getMangledString(p->value);
    ++p;
    CxxTokenizer::checkNotEndOfLine(m, "Expected '[' or '(' or 'in'.", p, pe);
    if (p->value == "[") {
      CxxTokenizer::readSpecifiedToken(m, "[", p, pe);
      CxxTokenizer::checkNotEndOfLine(m, p, pe);
      // checked conversion: negative and non integer values are rejected
      auto pos = static_cast<unsigned int>(0);
      try {
        pos = CxxTokenizer::readUnsignedInt(p, pe);
      } catch (std::exception&) {
        throw_if(true,
                 "could not read position number for variable '" + n + "'");
      }
      CxxTokenizer::checkNotEndOfLine(m, p, pe);
      CxxTokenizer::readSpecifiedToken(m, "]", p, pe);
      n += '[' + std::to_string(pos) + ']';
    }
    CxxTokenizer::checkNotEndOfLine(m, "Expected '(' or 'in'.", p, pe);
    if (p->value == "(") {
      CxxTokenizer::readSpecifiedToken(m, "(", p, pe);
      CxxTokenizer::checkNotEndOfLine(m, p, pe);
      if (p->value != "*") {
        // checked conversion: negative, non integer and out of range values
        // are rejected (-1 is the value used to designate all the
        // components)
        auto c = p;
        auto component = static_cast<unsigned int>(0);
        try {
          component = CxxTokenizer::readUnsignedInt(c, pe);
        } catch (std::exception&) {
          throw_if(true,
                   "could not read component number for variable '" + n + "'");
        }
        throw_if(!std::in_range<short>(component),
                 "could not read component number for variable '" + n + "'");
        b.component = static_cast<short>(component);
      }
      ++(p);
      CxxTokenizer::checkNotEndOfLine(m, p, pe);
      CxxTokenizer::readSpecifiedToken(m, ")", p, pe);
    }
    CxxTokenizer::readSpecifiedToken(m, "in", p, pe);
    CxxTokenizer::checkNotEndOfLine(
        m, "Expected '\u211D\u208A', '\u211D\u208B', ']' or '['.", p, pe);
    if (p->value == "\u211D\u208A") {
      b.lowerBound = 0.;
      b.boundsType = VariableBoundsDescription::LOWER;
      ++p;
    } else if (p->value == "\u211D\u208B") {
      b.upperBound = 0.;
      b.boundsType = VariableBoundsDescription::UPPER;
      ++p;
    } else {
      if (p->value == "]") {
        ++p;
        CxxTokenizer::checkNotEndOfLine(m, "Expected '*'.", p, pe);
        throw_if(p->value != "*", "Expected '*' (read '" + p->value + "')");
        b.boundsType = VariableBoundsDescription::UPPER;
        ++p;
      } else if (p->value == "[") {
        ++p;
        CxxTokenizer::checkNotEndOfLine(
            m, "Expected lower bound value for variable '" + n + "'", p, pe);
        b.lowerBound = mfront::read<double>(p, pe);
        b.boundsType = VariableBoundsDescription::LOWERANDUPPER;
      } else {
        throw_if(true, "Expected ']' or '[' (read '" + p->value + "')");
      }
      CxxTokenizer::readSpecifiedToken(m, ":", p, pe);
      CxxTokenizer::checkNotEndOfLine(
          m, "expected upper bound value for variable '" + n + "'", p, pe);
      if (p->value == "*") {
        throw_if(b.boundsType == VariableBoundsDescription::UPPER,
                 "Upper and lower values bounds are both infinity. "
                 "This is inconsistent.");
        b.boundsType = VariableBoundsDescription::LOWER;
        ++p;
        CxxTokenizer::readSpecifiedToken(m, "[", p, pe);
      } else {
        b.upperBound = mfront::read<double>(p, pe);
        if (b.boundsType == VariableBoundsDescription::LOWERANDUPPER) {
          throw_if(b.lowerBound > b.upperBound,
                   "Lower bound value is greater than upper "
                   "bound value for variable '" +
                       n + "'");
        }
        CxxTokenizer::readSpecifiedToken(m, "]", p, pe);
      }
    }
    return std::make_pair(n, b);
  }  // end of readVariableBounds

  bool readSafeOptionTypeIfPresent(
      tfel::utilities::CxxTokenizer::const_iterator& p,
      const tfel::utilities::CxxTokenizer::const_iterator pe) {
    using tfel::utilities::CxxTokenizer;
    const auto m = "readSafeOptionTypeIfPresent";
    CxxTokenizer::checkNotEndOfLine(m, p, pe);
    if (p->value != "<") {
      return false;
    }
    CxxTokenizer::readSpecifiedToken(m, "<", p, pe);
    CxxTokenizer::readSpecifiedToken(m, "safe", p, pe);
    CxxTokenizer::readSpecifiedToken(m, ">", p, pe);
    if (ignoreSafeOptionForWarnings()) {
      return false;
    }
    return true;
  }

  namespace internals {

    /*!
     * \brief structure describing the content of a pair of parentheses, or of a
     * pair of braces, while looking for the constants using `double`.
     *
     * This content is made of elements separated by commas, semicolons, etc.
     */
    struct DoublePrecisionConstantsScope {
      //! \brief constants of the current element
      std::vector<tfel::utilities::Token> constants;
      /*!
       * \brief boolean stating if an element only made of numbers is converted,
       * as the arguments of `real(1.5)` or the values of `real a[2] =
       * {1, 2.5}`.
       */
      bool converts = false;
      //! \brief boolean stating if the parentheses only group an expression
      bool grouping = false;
      //! \brief boolean stating if the current element is only made of numbers
      bool constant = true;
      //! \brief boolean stating if the current element is assigned to a
      //! variable, or returned
      bool assigned = false;
      /*!
       * \brief boolean stating if the variable to which the element is assigned
       * uses `double`, or the type of the constant
       */
      bool uses_double = false;
      /*!
       * \brief boolean stating if the scope is, or is in, the body of a
       * function which returns a `double`, or whose return type is deduced
       */
      bool returns_double = false;
      //! \brief boolean stating if the last square brackets opened in this
      //! scope may be the capture of a lambda function
      bool capture = false;
      //! \brief boolean stating if the parentheses may contain the arguments of
      //! a function which returns a `double`, or whose return type is deduced
      bool arguments = false;
      //! \brief same boolean for the last parentheses closed in this scope
      bool last_arguments = false;
      //! \brief boolean stating if the current instruction declares a variable
      //! whose type uses the numeric type, such as `real a(1.5)`
      bool declares = false;
      //! \brief number of `?` tokens met in the current instruction
      std::size_t conditions = 0;
    };  // end of DoublePrecisionConstantsScope

    static bool isOneOf(const tfel::utilities::Token& t,
                        const std::initializer_list<std::string_view> values) {
      return std::find(values.begin(), values.end(), t.value) != values.end();
    }  // end of isOneOf

    /*!
     * \return true for the literals without suffix, or using the `L` suffix.
     * The hexadecimal and the user defined literals are ignored.
     */
    static bool isDoublePrecisionLiteral(const tfel::utilities::Token& t) {
      const auto& v = t.value;
      if ((t.flag != tfel::utilities::Token::Number) || (v.starts_with("0x")) ||
          (v.starts_with("0X")) ||
          (v.find_first_of(".eE") == std::string::npos)) {
        return false;
      }
      const auto c = static_cast<unsigned char>(v.back());
      return (std::isdigit(c) != 0) || (c == '.') || (c == 'l') || (c == 'L');
    }  // end of isDoublePrecisionLiteral

    static bool isTypeUsingNumericType(const tfel::utilities::Token& t) {
      return (t.value != "double") &&
             ((t.value == "float") || (t.value == "NumericType") ||
              (SupportedTypes::getTypeFlags().contains(t.value)));
    }  // end of isTypeUsingNumericType

    /*!
     * \return true if the given token ends a type using the numeric type, such
     * as `real`, `stensor<3u, real>` or `static_cast<real>`
     * \param[in] p: beginning of the code block
     * \param[in] c: token
     */
    static bool endsTypeUsingNumericType(
        const tfel::utilities::CxxTokenizer::const_iterator p,
        tfel::utilities::CxxTokenizer::const_iterator c) {
      if (!isOneOf(*c, {">", ">>"})) {
        return isTypeUsingNumericType(*c);
      }
      // looking for the beginning of the template arguments
      auto depth = c->value.size();
      while (c != p) {
        --c;
        if (isOneOf(*c, {">", ">>"})) {
          depth += c->value.size();
        } else if (c->value == "<") {
          if (--depth == 0) {
            return (c != p) &&
                   ((std::prev(c)->value == "static_cast") ||
                    (tfel::utilities::CxxTokenizer::isValidIdentifier(
                        std::prev(c)->value, false)));
          }
        } else if ((c->value == "double") ||
                   (!((c->flag == tfel::utilities::Token::Number) ||
                      (isOneOf(*c, {",", "::", "*", "&", "+", "-", "const"})) ||
                      (tfel::utilities::CxxTokenizer::isValidIdentifier(
                          c->value, false))))) {
          return false;
        }
      }
      return false;
    }  // end of endsTypeUsingNumericType

  }  // end of namespace internals

  std::vector<tfel::utilities::Token> getDoublePrecisionConstants(
      const tfel::utilities::CxxTokenizer::const_iterator p,
      const tfel::utilities::CxxTokenizer::const_iterator pe) {
    using tfel::utilities::CxxTokenizer;
    using tfel::utilities::Token;
    using namespace internals;
    using Scope = DoublePrecisionConstantsScope;
    auto r = std::vector<Token>{};
    auto scopes = std::vector<Scope>(1);
    // treat the constants of an element, once its end is reached
    auto end_element = [&r](Scope& s) {
      const auto converted =
          s.constant && (!s.uses_double) && (s.assigned || s.converts);
      if (!converted) {
        r.insert(r.end(), s.constants.begin(), s.constants.end());
      }
      s.constants.clear();
      s.constant = true;
    };
    auto end_instruction = [&end_element](Scope& s) {
      end_element(s);
      s.assigned = s.uses_double = s.declares = false;
      s.conditions = 0;
    };
    auto open = [&p, &scopes](const CxxTokenizer::const_iterator c) {
      auto s = Scope{};
      auto& parent = scopes.back();
      if (c != p) {
        const auto previous = std::prev(c);
        const auto is_type = endsTypeUsingNumericType(p, previous);
        const auto follows_capture =
            (previous->value == "]") && (parent.capture);
        if (c->value == "(") {
          s.arguments =
              follows_capture ||
              ((previous != p) &&
               (CxxTokenizer::isValidIdentifier(previous->value, false)) &&
               (isOneOf(*(std::prev(previous)), {"auto", "double"})));
        } else if (!is_type) {
          s.returns_double =
              (parent.returns_double) || (follows_capture) ||
              (previous->value == "double") ||
              ((parent.last_arguments) &&
               (isOneOf(*previous, {")", "const", "mutable", "noexcept"})));
        }
        if (is_type) {
          // `real(1.5)`, `static_cast<real>(1.5)`, `std::max<real>(x, 1.5)`
          s.converts = true;
        } else if (c->value == "{") {
          // `real a[2] = {1.5, 2.5}`, `real a[2]{1.5, 2.5}`, `return {1.5, x}`
          // or nested braces
          s.converts =
              (isOneOf(*previous, {"=", "return"}) ||
               ((previous->value == "]") && (!follows_capture)) ||
               ((isOneOf(*previous, {"{", ","})) && parent.converts)) &&
              (!parent.uses_double);
        }
        if ((!s.converts) && (previous != p) &&
            (CxxTokenizer::isValidIdentifier(previous->value, false))) {
          // `real a(1.5)`, `real a{1.5}`, `real a(1.5), b(2.5)`
          const auto before = std::prev(previous);
          s.converts = (endsTypeUsingNumericType(p, before)) ||
                       ((before->value == ",") && (parent.declares));
          parent.declares = (parent.declares) || (s.converts);
        }
        s.grouping =
            (c->value == "(") && (!s.converts) &&
            ((previous->flag == Token::Number) ||
             (previous->value == "return") ||
             ((!CxxTokenizer::isValidIdentifier(previous->value, false)) &&
              (!isOneOf(*previous, {")", "]", ">"}))));
      }
      scopes.push_back(std::move(s));
    };
    for (auto c = p; c != pe; ++c) {
      auto& s = scopes.back();
      if (isOneOf(*c, {"(", "{"})) {
        open(c);
      } else if ((isOneOf(*c, {")", "}"})) && (scopes.size() > 1)) {
        auto child = std::move(s);
        scopes.pop_back();
        auto& parent = scopes.back();
        parent.last_arguments = child.arguments;
        if ((child.grouping) && (child.constant)) {
          parent.constants.insert(parent.constants.end(),
                                  child.constants.begin(),
                                  child.constants.end());
        } else {
          end_element(child);
          if (c->value == "}") {
            // end of a block, or of a list of values
            if ((std::next(c) != pe) &&
                (!isOneOf(*(std::next(c)), {";", ",", "}", ")", "*", "/", "+",
                                            "-", "[", "."}))) {
              end_instruction(parent);
              continue;
            }
          }
          parent.constant = false;
        }
      } else if (c->value == ";") {
        end_instruction(s);
      } else if (c->value == ",") {
        end_element(s);
      } else if (isOneOf(*c, {"=", "return"})) {
        s.constant = false;
        end_element(s);
        s.assigned = true;
        if ((c->value == "return") && (s.returns_double)) {
          s.uses_double = true;
        }
      } else if ((c->value == "?") &&
                 (s.assigned || s.converts || s.grouping)) {
        end_element(s);
        ++(s.conditions);
      } else if ((c->value == ":") && (s.conditions != 0)) {
        // if the expression is between parentheses, its use is not known yet:
        // both constants are treated once the parentheses are closed
        if (!s.grouping) {
          end_element(s);
        }
        --(s.conditions);
      } else if (c->flag == Token::Number) {
        const auto casted = (c != p) && (std::prev(c)->value == ")") &&
                            (std::distance(p, c) > 2) &&
                            (isTypeUsingNumericType(*(std::prev(c, 2)))) &&
                            (std::prev(c, 3)->value == "(");
        if ((isDoublePrecisionLiteral(*c)) && (!casted)) {
          s.constants.push_back(*c);
        }
      } else if (!isOneOf(*c, {"+", "-", "*", "/"})) {
        s.constant = false;
        if ((!s.assigned) && (isOneOf(*c, {"auto", "double"}))) {
          s.uses_double = true;
        }
        if (c->value == "[") {
          s.capture =
              (c == p) ||
              ((!isOneOf(*(std::prev(c)), {")", "]"})) &&
               (!CxxTokenizer::isValidIdentifier(std::prev(c)->value, false)));
        }
      }
    }
    while (!scopes.empty()) {
      end_element(scopes.back());
      scopes.pop_back();
    }
    std::sort(r.begin(), r.end(), [](const Token& a, const Token& b) {
      return std::tie(a.line, a.offset) < std::tie(b.line, b.offset);
    });
    return r;
  }  // end of getDoublePrecisionConstants

}  // end of namespace mfront
