/*!
 * \file  tests/Utilities/StringAlgorithms.cxx
 * \brief
 * \author Thomas Helfer
 * \brief 03 mar 2011
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <bit>
#include <cmath>
#include <cerrno>
#include <clocale>
#include <cstdint>
#include <iostream>
#include <cassert>
#include <cstdlib>
#include <string>

#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"

struct StringAlgorithmsTest final : public tfel::tests::TestCase {
  StringAlgorithmsTest()
      : tfel::tests::TestCase("TFEL/Utilities", "StringAlgorithmsTest") {
  }  // end of MyTest
  tfel::tests::TestResult execute() override {
    this->test1();
    this->test2();
    this->test3();
    this->test4();
    return this->result;
  }  // end of execute
 private:
  void test1() {
    using namespace tfel::utilities;
    TFEL_TESTS_CHECK_EQUAL(replace_all("foo bar", "o", "a"), "faa bar");
    TFEL_TESTS_CHECK_EQUAL(replace_all("foo bar", "u", "a"), "foo bar");
    TFEL_TESTS_CHECK_EQUAL(replace_all("foo bar", "fo", "a"), "ao bar");
    TFEL_TESTS_CHECK_EQUAL(replace_all("foo bar", "ar", "u"), "foo bu");
    TFEL_TESTS_CHECK_EQUAL(replace_all("foo bar", "foo ", ""), "bar");
    TFEL_TESTS_CHECK_EQUAL(replace_all("foo bar", "", "test"), "foo bar");
    TFEL_TESTS_CHECK_EQUAL(replace_all("foo bar", "o", "a", 2), "foa bar");
    TFEL_TESTS_ASSERT(starts_with("foobar", "foo"));
    TFEL_TESTS_ASSERT(!starts_with("foobar", "bar"));
    TFEL_TESTS_ASSERT(ends_with("foobar", "bar"));
    TFEL_TESTS_ASSERT(!ends_with("foobar", "foo"));
  }  // end of execute()
  void test2() {
    const auto s = "a:bbc::d";
    const auto tokens1 = tfel::utilities::tokenize(s, ':');
    const auto tokens2 = tfel::utilities::tokenize(s, ':', true);
    TFEL_TESTS_ASSERT(tfel::utilities::tokenize(":a", ':').size() == 1);
    TFEL_TESTS_ASSERT(tfel::utilities::tokenize("a:b", "").size() == 1);
    TFEL_TESTS_ASSERT(tokens1.size() == 3);
    if (tokens1.size() == 3) {
      TFEL_TESTS_ASSERT(tokens1[0] == "a");
      TFEL_TESTS_ASSERT(tokens1[1] == "bbc");
      TFEL_TESTS_ASSERT(tokens1[2] == "d");
    }
    TFEL_TESTS_ASSERT(tokens2.size() == 4);
    if (tokens2.size() == 4) {
      TFEL_TESTS_ASSERT(tokens2[0] == "a");
      TFEL_TESTS_ASSERT(tokens2[1] == "bbc");
      TFEL_TESTS_ASSERT(tokens2[2] == "");
      TFEL_TESTS_ASSERT(tokens2[3] == "d");
    }
  }  // end of test2
  //! \brief underflows are accepted, overflows rejected
  void test3() {
    using namespace tfel::utilities;
    // the results are checked through their representations, so that those
    // checks also hold when the subnormal numbers are treated as zeros by the
    // processor, which is the case with -ffast-math
    const auto bits = [](const double x) {
      return std::bit_cast<std::uint64_t>(x);
    };
    TFEL_TESTS_ASSERT(bits(convert<double>("1.5")) == 0x3ff8000000000000ULL);
    // 1e-310 and 4.9e-324 are subnormal numbers
    TFEL_TESTS_ASSERT(bits(convert<double>("1e-310")) == 0x000012688b70e62bULL);
    TFEL_TESTS_ASSERT(bits(convert<double>("4.9e-324")) == 0x1ULL);
    TFEL_TESTS_ASSERT(bits(convert<double>("1e-400")) == 0x0ULL);
    TFEL_TESTS_CHECK_THROW(convert<double>("1e400"), std::exception);
    TFEL_TESTS_CHECK_THROW(convert<double>("1.5x"), std::exception);
    TFEL_TESTS_CHECK_THROW(convert<long double>("1e5000"), std::exception);
    // errno is preserved
    errno = EDOM;
    static_cast<void>(convert<double>("1e-400"));
    TFEL_TESTS_ASSERT(errno == EDOM);
  }  // end of test3
  /*!
   * \brief check the conversions of a string to a floating point number in the
   * locale which the process uses
   *
   * The results shall be those of the `C` locale, whatever the locale of the
   * process is, see `test4`. They are checked through the representation of the
   * numbers, as in `test3`, so that they also hold when the subnormal numbers
   * are treated as zeros by the processor
   */
  void checkFloatingPointConversions() {
    using tfel::utilities::convert;
    const auto bits = [](const double x) {
      return std::bit_cast<std::uint64_t>(x);
    };
    // the decimal point of the spelling of a number is a dot, whatever the
    // locale of the process is: the French locale, whose decimal point is a
    // comma, reads `1.5` as the French spelling of `1` followed by an invalid
    // character
    TFEL_TESTS_CHECK(bits(convert<double>("1.5")) == bits(1.5));
    TFEL_TESTS_CHECK(bits(convert<double>(".5")) == bits(0.5));
    TFEL_TESTS_CHECK(bits(convert<double>("1e3")) == bits(1000.));
    TFEL_TESTS_CHECK(bits(convert<double>("1e+3")) == bits(1000.));
    TFEL_TESTS_CHECK(bits(convert<double>("-2.5e3")) == bits(-2500.));
    // the hexadecimal floating point literals, whose radix point is that of the
    // spelling of a number too
    TFEL_TESTS_CHECK(bits(convert<double>("0x1.8p3")) == bits(12.));
    // the underflows are accepted, as in test3
    TFEL_TESTS_CHECK(bits(convert<double>("1e-310")) == 0x000012688b70e62bULL);
    TFEL_TESTS_CHECK(bits(convert<double>("4.9e-324")) == 0x1ULL);
    TFEL_TESTS_CHECK(bits(convert<double>("1e-400")) == 0x0ULL);
    // the overflows are rejected, as are the strings whose spelling is not that
    // of a number: the decimal point of the locale of the process, as the comma
    // of the French locale, is never that of a number
    TFEL_TESTS_CHECK_THROW(convert<double>("1e400"), std::exception);
    TFEL_TESTS_CHECK_THROW(convert<double>("1,5"), std::exception);
    TFEL_TESTS_CHECK_THROW(convert<double>("1.5x"), std::exception);
    TFEL_TESTS_CHECK_THROW(convert<double>("1'000"), std::exception);
    TFEL_TESTS_CHECK_THROW(convert<double>(""), std::exception);
    // the same checks for the long double numbers, whose representations are
    // compared to those of the same values read as doubles, so that no floating
    // point number is compared with `==`
    const auto long_double_bits = [](const long double x) {
      return std::bit_cast<std::uint64_t>(static_cast<double>(x));
    };
    TFEL_TESTS_CHECK(long_double_bits(convert<long double>("1.5")) ==
                     bits(1.5));
    TFEL_TESTS_CHECK(long_double_bits(convert<long double>("-2.5e3")) ==
                     bits(-2500.));
    TFEL_TESTS_CHECK(long_double_bits(convert<long double>("0x1.8p3")) ==
                     bits(12.));
    TFEL_TESTS_CHECK_THROW(convert<long double>("1,5"), std::exception);
    TFEL_TESTS_CHECK_THROW(convert<long double>("1e5000"), std::exception);
    // a number which is too small for a double is that of a long double number
    // when the two types differ, which shows that the `long double` conversion
    // is not that of a `double`, and that its decimal point is a dot too
    if (sizeof(long double) > sizeof(double)) {
      TFEL_TESTS_CHECK(convert<long double>("1e-400") > 0.L);
    }
    // errno is preserved
    errno = EDOM;
    static_cast<void>(convert<double>("1e-400"));
    TFEL_TESTS_CHECK(errno == EDOM);
  }  // end of checkFloatingPointConversions
  /*!
   * \brief check that the conversions of a string to a floating point number do
   * not depend on the locale of the process
   *
   * `strtod` and `strtold` use the decimal point of the locale of the process,
   * which is a comma in many locales, as the French one, whereas the decimal
   * point of the spelling of a number is always a dot: the conversions of
   * `tfel::utilities::convert` rely on those which take the locale to use as an
   * argument so that the locale of the process is never used. The check is
   * performed in the `C` locale and in each locale of the machine whose decimal
   * point is not a dot; it is skipped when the machine holds none
   */
  void test4() {
    // the checks are performed in the locale of the process, which is that of
    // the `C` locale here, and in each locale whose decimal point is not a dot;
    // those ones need the conversions of a string to a floating point number in
    // a given locale, which only some platforms provide, see
    // `TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS`
    this->checkFloatingPointConversions();
#if !defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS)
    // the platform provides no conversion of a string to a floating point
    // number in a given locale: the locale of the process cannot be changed
    // without changing the results of the conversions and the check cannot be
    // performed
    static_cast<void>(0);
#else  /* !defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS) */
    // the locale of the process, which is restored before returning
    const auto* original_name = std::setlocale(LC_NUMERIC, nullptr);
    if (original_name == nullptr) {
      // the locale of the process cannot be known: the check cannot be
      // performed without restoring it afterwards
      return;
    }
    const auto original = std::string{original_name};
    // the locales whose decimal point is a comma: the list is that of the
    // locales which are likely to be installed on the machine, whatever its
    // operating system is
    static const char* const locales[] = {
        "fr_FR.UTF-8",         "fr_FR",       "fr_FR.ISO-8859-1",
        "French_France.1252",  "de_DE.UTF-8", "de_DE",
        "German_Germany.1252", "es_ES.UTF-8", "it_IT.UTF-8",
        "nl_NL.UTF-8",         "pt_BR.UTF-8", "cs_CZ.UTF-8",
        "pl_PL.UTF-8",         "tr_TR.UTF-8"};
    auto nb_of_checked_locales = 0;
    for (const auto* locale : locales) {
      if (std::setlocale(LC_NUMERIC, locale) == nullptr) {
        // the locale is not installed on the machine
        continue;
      }
      const auto* categories = std::localeconv();
      if ((categories == nullptr) || (categories->decimal_point == nullptr) ||
          (categories->decimal_point[0] == '.') ||
          (categories->decimal_point[0] == '\0')) {
        // the locale uses the same decimal point as the `C` one: it cannot
        // reveal a conversion which depends on the locale
        std::setlocale(LC_NUMERIC, original.c_str());
        continue;
      }
      this->checkFloatingPointConversions();
      if (!this->result.success()) {
        // the conversions of a string to a floating point number depend on the
        // locale of the process: the checks of the other locales are skipped
        // since they give the same failure
        std::cout << "note: the conversions of a string to a floating point "
                     "number depend on the locale of the process, which is the "
                  << locale << " one here" << std::endl;
        std::setlocale(LC_NUMERIC, original.c_str());
        return;
      }
      ++nb_of_checked_locales;
      std::setlocale(LC_NUMERIC, original.c_str());
    }
    if (nb_of_checked_locales == 0) {
      std::cout << "note: no locale with a decimal point which is not a dot is "
                   "available: the check of the locale independence of the "
                   "conversions has not been performed"
                << std::endl;
    }
#endif /* !defined(TFEL_UTILITIES_HAS_LOCALE_INVARIANT_CONVERSIONS) */
  }    // end of test4
};

TFEL_TESTS_GENERATE_PROXY(StringAlgorithmsTest, "StringAlgorithms");

/* coverity [UNCAUGHT_EXCEPT]*/
int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("StringAlgorithms.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}
