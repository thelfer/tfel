/*!
 * \file   CxxTokenizerLocaleTest.cxx
 * \brief  This file checks that the tokens of a line and those of the values
 * of the numbers it holds do not depend on the locale of the process. The
 * classification of the characters of a source file is that of the `C` locale,
 * as that of a `C++` compiler: that of the process, which the functions of
 * `<cctype>` use, shall never change it. A process changes its locale when it
 * calls `setlocale`, which is typically the case of an application which
 * embeds `MFront`, as `Abaqus`, or of a `Python` interpreter, see the
 * description of the `CxxTokenizer` class.
 * \author Thomas Helfer
 * \date   04/12/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <array>
#include <clocale>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Utilities/CxxTokenizer.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/Utilities/Token.hxx"

struct CxxTokenizerLocaleTest final : public tfel::tests::TestCase {
  CxxTokenizerLocaleTest()
      : tfel::tests::TestCase("TFEL/Utilities", "CxxTokenizerLocaleTest") {}

  tfel::tests::TestResult execute() override {
    this->testTokenizing();
    this->testIdentifiers();
    return this->result;
  }  // end of execute

 private:
  using CxxTokenizer = tfel::utilities::CxxTokenizer;
  using Token = tfel::utilities::Token;
  //! a string and the boolean stating if it is a valid identifier
  using Identifier = std::pair<std::string, bool>;

  /*!
   * \return the representation of the given `double`
   *
   * The representation is read with `std::memcpy` and not with `std::bit_cast`,
   * which the version 10 of the `MinGW` compilers of `Ubuntu` does not provide,
   * so that this test is built by a cross-compiled build too, see the
   * limitations of such a build
   */
  static std::uint64_t representation(const double x) {
    auto r = std::uint64_t{};
    static_assert(sizeof r == sizeof x,
                  "the representation of a double is not that of an unsigned "
                  "64 bits integer");
    std::memcpy(&r, &x, sizeof r);
    return r;
  }  // end of representation

  /*!
   * \brief changes the locale of the process and restores that which the
   * process used on destruction
   */
  struct ProcessLocale final {
    //! the locale of the process before the first change
    std::string original;
    //! \brief saves the locale of the process
    ProcessLocale()
        : original([]() {
            const auto* const n = std::setlocale(LC_ALL, nullptr);
            return (n != nullptr) ? std::string{n} : std::string{"C"};
          }()) {}
    /*!
     * \param[in] name: name of the locale the process shall use
     * \return true on success, false if the locale is not available
     */
    bool use(const char* const name) const {
      return std::setlocale(LC_ALL, name) != nullptr;
    }  // end of use
    //! \brief restores the locale of the process
    ~ProcessLocale() { std::setlocale(LC_ALL, this->original.c_str()); }
  };  // end of ProcessLocale

  /*!
   * \brief the locales which are likely to be installed on the machine,
   * whatever its operating system is
   *
   * Those of them which require another decimal point than `.` or another
   * classification of the characters of that of the `C` locale are those which
   * may reveal a dependence of the tokenizer on the locale of the process
   */
  static constexpr std::array<const char*, 13u> LocaleNames = {
      "fr_FR.UTF-8", "fr_FR",       "fr_FR.ISO-8859-1", "French_France.1252",
      "de_DE.UTF-8", "de_DE",       "de_DE.ISO-8859-1", "German_Germany.1252",
      "es_ES.UTF-8", "it_IT.UTF-8", "nl_NL.UTF-8",      "pt_BR.UTF-8",
      "cs_CZ.UTF-8"};
  //! the accented letter `e` of the `ISO-8859-1` character set
  static constexpr const char* const EAcuteLatin1 = "\xE9";
  //! the same character of the `UTF-8` encoding of `Unicode`
  static constexpr const char* const EAcuteUTF8 = "\xC3\xA9";
  //! the non breaking space of the `ISO-8859-1` character set
  static constexpr const char* const NoBreakSpaceLatin1 = "\xA0";
  //! the same character of the `UTF-8` encoding of `Unicode`
  static constexpr const char* const NoBreakSpaceUTF8 = "\xC2\xA0";

  /*!
   * \return the lines whose tokens are checked in each locale
   *
   * They hold the numerical literals the tokenizer reads and the characters of
   * the extended character set, which are those of the accented letters in the
   * encodings a source file may use, and which are those of a stray `#`
   * punctuator followed by such a character too.
   */
  static std::vector<std::string> getLines() {
    const auto str = [](const char* const p) { return std::string{p}; };
    return {
        // the decimal literals, whose decimal point is a dot, whereas the
        // French locale requires a comma to read a number
        "a = 1.5;", "a = .5;", "a = 5.;", "a = 1e3;", "a = 1e+3;",
        "a = -2.5e-3;", "a = 1'000.5;",
        // the hexadecimal literals, whose radix point is that of the spelling
        // of a number too
        "a = 0x10;", "a = 0x1.8p3;",
        // the binary literals and the suffixes of the literals
        "a = 0b1010;", "a = 1'000'000u_km;", "a = 2f;",
        // the numbers which are read as a double: the smallest normalized one
        // and that which underflows to a zero
        "a = 4.9e-324;", "a = 1e-400;",
        // an identifier whose first character is an accented letter, and one
        // which ends with such a character, in the two encodings a source file
        // is likely to use
        str(EAcuteLatin1) + "t = 1.5;", "caf" + str(EAcuteLatin1) + " = 2;",
        "caf" + std::string{EAcuteUTF8} + " = 2;",
        // a byte of the extended character set which is not an accented letter
        // in one of these encodings, as that of the non breaking space: it is a
        // character of an identifier for the tokenizer and never one which
        // separates two tokens
        "a" + str(NoBreakSpaceLatin1) + "b = 3;",
        "a" + std::string{NoBreakSpaceUTF8} + "b = 4;",
        // the `#` punctuator which is not that of a preprocessor directive and
        // which is followed by a character of the extended character set:
        // whether such a `#` is a stray one depends on the classification of
        // the characters
        "x = 1; #" + str(EAcuteLatin1),
        // a comment, which is not a part of the tokens of the line
        "a = 1.5; // caf" + std::string{EAcuteUTF8}};
  }  // end of getLines

  /*!
   * \brief describe the tokens of the given line in a way which does not
   * depend on the locale of the process
   *
   * The value of a number is described by the representation of the double
   * which the tokenizer reads from it, since the spelling of a floating point
   * number depends on the locale. A line which cannot be tokenized, or whose
   * numbers cannot be read, is described by the message of the exception which
   * is thrown: the description of a line is thus a well defined image of the
   * way the tokenizer reads it, which two locales must give identically.
   *
   * \param[in] line:        line to be tokenized
   * \param[in] read_values: read the values of the number tokens
   */
  static std::string describe(const std::string& line, const bool read_values) {
    try {
      auto t = CxxTokenizer{};
      t.parseString(line);
      auto out = std::ostringstream{};
      out << std::hex << std::uppercase << std::setfill('0');
      for (const auto& token : t) {
        out << '{' << static_cast<int>(token.flag) << ',' << token.value;
        if ((read_values) && (token.flag == Token::Number)) {
          out << '#' << std::setw(16u)
              << CxxTokenizerLocaleTest::representation(
                     CxxTokenizer::readDouble(token));
        }
        out << '}';
      }
      return out.str();
    } catch (const std::exception& e) {
      return "throws: " + std::string{e.what()};
    }
  }  // end of describe

  /*!
   * \return the given string where the characters which are not printable ones
   * of the 7-bit `ASCII` encoding are replaced by their hexadecimal value, so
   * that the report of a failure depends neither on the encoding of the
   * sources of the test nor on that of the terminal which displays it
   * \param[in] s: string to escape
   */
  static std::string escape(const std::string& s) {
    auto r = std::string{};
    for (const auto c : s) {
      const auto v = static_cast<unsigned char>(c);
      if ((v < 128u) && (c != '\\')) {
        r += c;
      } else {
        auto out = std::ostringstream{};
        out << "\\x" << std::hex << std::uppercase << std::setw(2)
            << std::setfill('0') << static_cast<int>(v);
        r += out.str();
      }
    }
    return r;
  }  // end of escape

  /*!
   * \brief check that the tokens of a line, and the values of the numbers it
   * holds, do not depend on the locale of the process
   *
   * The `C` locale is used as a reference: the tokenizer reads a number in the
   * `C` locale only, so that a locale which requires a comma as the decimal
   * point, as the French one, reads the same values as the `C` one. It uses its
   * own classification of the characters and not that of `<cctype>`, which
   * depends on the locale of the process, see `is_space` and `is_alpha`.
   */
  void testTokenizing() {
    const auto lines = CxxTokenizerLocaleTest::getLines();
    auto locale = ProcessLocale{};
    TFEL_TESTS_ASSERT(locale.use("C"));
    // the descriptions of the lines in the `C` locale, which those obtained in
    // the other locales are compared to
#if defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS)
    // the conversions of a string to a floating point number in a given locale
    // are available: the values which the tokenizer reads are independent of
    // the locale of the process and may be compared in each locale
    constexpr auto read_values = true;
#else  /* defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS) */
    // the values which the tokenizer reads depend on the locale of the process
    // on the platforms which provide no conversion in a given locale: only the
    // tokens themselves are compared
    constexpr auto read_values = false;
#endif /* defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS) */
    auto references = std::vector<std::string>{};
    for (const auto& line : lines) {
      references.push_back(CxxTokenizerLocaleTest::describe(line, read_values));
    }
    auto nb_of_checked_locales = 0;
    for (const auto* const name : LocaleNames) {
      if (!locale.use(name)) {
        // the locale is not installed on the machine
        continue;
      }
      ++nb_of_checked_locales;
      auto i = std::vector<std::string>::size_type{};
      for (const auto& line : lines) {
        const auto description =
            CxxTokenizerLocaleTest::describe(line, read_values);
        if (description != references[i]) {
          std::cout << "line " << CxxTokenizerLocaleTest::escape(line)
                    << " gives " << CxxTokenizerLocaleTest::escape(description)
                    << " in the " << name << " locale and "
                    << CxxTokenizerLocaleTest::escape(references[i])
                    << " in the C one" << std::endl;
        }
        TFEL_TESTS_CHECK(description == references[i]);
        ++i;
      }
    }
    if (nb_of_checked_locales == 0) {
      std::cout
          << "note: no locale but that of the `C` one is available: the check "
             "that the tokenizer does not depend on the locale of the process "
             "has not been performed"
          << std::endl;
    }
  }  // end of testTokenizing

  /*!
   * \brief check that the rule which tells those of the given strings which are
   * valid identifiers does not depend on the locale of the process
   *
   * The characters of the extended character set are letters, as they are for a
   * `C++` compiler, so that an identifier which holds an accented letter is
   * valid whatever the locale of the process is and whatever the encoding of
   * the file it belongs to is, see the description of the `CxxTokenizer` class
   */
  void testIdentifiers() {
    const auto str = [](const char* const p) { return std::string{p}; };
    // the strings which are valid identifiers and those which are not
    const auto identifiers = std::vector<Identifier>{
        {"a", true},
        {"a_1", true},
        {"_a", true},
        // a character of the extended character set does not prevent an
        // identifier from being valid, whether it is the first character of the
        // identifier or another one, and whether its encoding is that of
        // `UTF-8` or that of a single byte encoding of the latin-1 characters
        {"caf" + std::string{EAcuteUTF8}, true},
        {"caf" + str(EAcuteLatin1), true},
        {str(EAcuteLatin1) + "tat", true},
        {std::string{EAcuteUTF8} + "tat", true},
        // a decimal digit is never the first character of an identifier
        {"1a", false},
        {str(EAcuteLatin1) + "1a", true},
        // the characters of the extended character set are never white space
        // characters: the non breaking space of `ISO-8859-1` is a character of
        // an identifier, as that of `UTF-8` is, whereas a white space character
        // of the basic source character set separates two identifiers
        {"a" + str(NoBreakSpaceLatin1) + "b", true},
        {"a" + std::string{NoBreakSpaceUTF8} + "b", true},
        {"a b", false},
        {"a\tb", false},
        {"a\nb", false},
        // the other characters of the basic source character set which are not
        // those of an identifier
        {"a.b", false},
        {"a-b", false},
        {"", false},
    };
    auto locale = ProcessLocale{};
    // the `C` locale, which is that of the reference of `testTokenizing`
    TFEL_TESTS_ASSERT(locale.use("C"));
    this->checkIdentifiers("C", identifiers);
    auto nb_of_checked_locales = 0;
    for (const auto* const name : LocaleNames) {
      if (!locale.use(name)) {
        // the locale is not installed on the machine
        continue;
      }
      ++nb_of_checked_locales;
      this->checkIdentifiers(name, identifiers);
    }
    if (nb_of_checked_locales == 0) {
      std::cout
          << "note: no locale but that of the `C` one is available: the check "
             "that the validity of an identifier does not depend on the locale "
             "of the process has not been performed"
          << std::endl;
    }
  }  // end of testIdentifiers

  /*!
   * \brief check the validity of the given identifiers in the given locale
   * \param[in] name:        name of the locale which the process uses
   * \param[in] identifiers: the strings and those of them which shall be valid
   */
  void checkIdentifiers(const char* const name,
                        const std::vector<Identifier>& identifiers) {
    for (const auto& i : identifiers) {
      const auto valid = CxxTokenizer::isValidIdentifier(i.first);
      if (valid != i.second) {
        std::cout << "'" << CxxTokenizerLocaleTest::escape(i.first) << "' is "
                  << ((valid) ? "" : "not ") << "a valid identifier in the "
                  << name << " locale" << std::endl;
      }
      TFEL_TESTS_CHECK(valid == i.second);
    }
  }  // end of checkIdentifiers
};

TFEL_TESTS_GENERATE_PROXY(CxxTokenizerLocaleTest, "CxxTokenizerLocaleTest");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("CxxTokenizerLocaleTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}
