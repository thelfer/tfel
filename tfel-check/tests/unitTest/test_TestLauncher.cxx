/*!
 * \file tfel-check/tests/unitTest/test_TestLauncher.cxx
 * \brief tests the TestLauncher class
 * \date 20/10/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <cstdio>
#include <string>
#include <utility>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

#include "TFEL/Raise.hxx"
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Check/Configuration.hxx"
#include "TFEL/Check/TestLauncher.hxx"

struct test_TestLauncher final : public tfel::tests::TestCase {
  test_TestLauncher() : tfel::tests::TestCase("TFEL/Check", "TestLauncher") {}
  tfel::tests::TestResult execute() override {
    // y = t, sampled differently
    write("test_TestLauncher_A.ref", "# t y\n0 0\n2 2\n4 4\n");
    write("test_TestLauncher_B.res", "# t y\n0 0\n1 1\n2 2\n3 3\n4 4\n");
    write("test_TestLauncher_C.res", "# t y\n0 0\n4 4\n");
    // same files, with legends. With the format used by tfel-check, the
    // legends are given by the first line, which shall not be a comment
    write("test_TestLauncher_A2.ref", "t y\n0 0\n2 2\n4 4\n");
    write("test_TestLauncher_B2.res", "t y\n0 0\n1 1\n2 2\n3 3\n4 4\n");
    // y = t + 1
    write("test_TestLauncher_D.res", "# t y\n0 1\n1 2\n2 3\n3 4\n4 5\n");
    // the results are interpolated at the times of the reference
    TFEL_TESTS_ASSERT(run("test_TestLauncher1",
                          "@Interpolation Linear using 1;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A.ref' "
                          "'test_TestLauncher_B.res' 2;\n"));
    TFEL_TESTS_ASSERT(run("test_TestLauncher2",
                          "@Interpolation Spline using 't';\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A2.ref' "
                          "'test_TestLauncher_B2.res' 'y';\n"));
    TFEL_TESTS_ASSERT(run("test_TestLauncher6",
                          "@Interpolation LocalSpline using 1;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A.ref' "
                          "'test_TestLauncher_B.res' 2;\n"));
    TFEL_TESTS_ASSERT(!run("test_TestLauncher3",
                           "@Interpolation Linear using 1;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_A.ref' "
                           "'test_TestLauncher_D.res' 2;\n"));
    // fewer results than references
    TFEL_TESTS_ASSERT(run("test_TestLauncher5",
                          "@Interpolation Linear using 1 AllowLessResults;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A.ref' "
                          "'test_TestLauncher_C.res' 2;\n"));
    // results stopping before the end of the reference. Extending the
    // results by their last value would hide the difference.
    write("test_TestLauncher_H.ref", "# t y\n0 0\n2 2\n4 2\n");
    write("test_TestLauncher_E.res",
          "# t y\n0 0\n0.5 0.5\n1 1\n1.5 1.5\n2 2\n2.5 2\n");
    TFEL_TESTS_ASSERT(!run("test_TestLauncher7",
                           "@Interpolation Linear using 1;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_H.ref' "
                           "'test_TestLauncher_E.res' 2;\n"));
    // empty files
    write("test_TestLauncher_F.res", "# t y\n");
    TFEL_TESTS_ASSERT(!run("test_TestLauncher8",
                           "@Interpolation Linear using 1 AllowLessResults;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_A.ref' "
                           "'test_TestLauncher_F.res' 2;\n"));
    TFEL_TESTS_ASSERT(!run("test_TestLauncher9",
                           "@Interpolation Linear using 1;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_F.res' "
                           "'test_TestLauncher_A.ref' 2;\n"));
    // duplicated last line
    write("test_TestLauncher_G.res", "# t y\n0 0\n2 2\n4 4\n4 4\n");
    TFEL_TESTS_ASSERT(run("test_TestLauncher10",
                          "@Interpolation Spline using 1;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_G.res' "
                          "'test_TestLauncher_G.res' 2;\n"));
    // local splines on results with two lines
    write("test_TestLauncher_I.ref", "# t y\n1 1\n3 3\n");
    TFEL_TESTS_ASSERT(run("test_TestLauncher11",
                          "@Interpolation LocalSpline using 1;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_I.ref' "
                          "'test_TestLauncher_C.res' 2;\n"));
    // results stopping early, even with the AllowLessResults option
    write("test_TestLauncher_J.res", "# t y\n0 0\n2 2\n");
    TFEL_TESTS_ASSERT(!run("test_TestLauncher14",
                           "@Interpolation Linear using 1 AllowLessResults;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_B.res' "
                           "'test_TestLauncher_J.res' 2;\n"));
    // the number of values is the number of distinct abscissas
    write("test_TestLauncher_K.ref", "# t y\n0 0\n2 2\n2 2\n4 4\n");
    TFEL_TESTS_ASSERT(run("test_TestLauncher15",
                          "@Interpolation Linear using 1;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_K.ref' "
                          "'test_TestLauncher_A.ref' 2;\n"));
    // a new @Interpolation keyword resets the AllowLessResults option
    TFEL_TESTS_ASSERT(!run("test_TestLauncher12",
                           "@Interpolation Linear using 1 AllowLessResults;\n"
                           "@Interpolation Linear using 1;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_A.ref' "
                           "'test_TestLauncher_C.res' 2;\n"));
    // the interpolation of the Area comparison does not depend on the
    // @Interpolation keyword
    TFEL_TESTS_ASSERT(run("test_TestLauncher13",
                          "@TestType Area interpolation Linear using 1;\n"
                          "@Interpolation None;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A.ref' "
                          "'test_TestLauncher_B.res' 2;\n"));
    // Mixed comparison of negative values: the relative tolerance is
    // 1.e-3 * 100 = 0.1
    write("test_TestLauncher_M1.ref", "# t y\n0 -100\n1 -100\n");
    write("test_TestLauncher_M2.res", "# t y\n0 -100.05\n1 -100.05\n");
    for (const auto f :
         {"test_TestLauncher_M1.ref", "test_TestLauncher_M2.res"}) {
      TFEL_TESTS_ASSERT(run("test_TestLauncher_mixed",
                            "@TestType Mixed;\n"
                            "@Precision 1.e-3 1.e-12;\n"
                            "@Test 'test_TestLauncher_M1.ref' '" +
                                std::string{f} + "' 2;\n"));
    }
    // a NaN in the results makes all comparisons fail
    write("test_TestLauncher_N.res", "# t y\n0 0\n2 nan\n4 4\n");
    const char* const types[] = {
        "@TestType Absolute;\n@Precision 1.e-12;\n",
        "@TestType Relative;\n@Precision 1.e-12;\n",
        "@TestType RelativeAndAbsolute;\n@Precision 1.e-12 1.e-12;\n",
        "@TestType Mixed;\n@Precision 1.e-12 1.e-12;\n"};
    auto n = 0;
    for (const auto t : types) {
      TFEL_TESTS_ASSERT(!run("test_TestLauncher_nan" + std::to_string(n),
                             std::string{t} +
                                 "@Test 'test_TestLauncher_A.ref' "
                                 "'test_TestLauncher_N.res' 2;\n"));
      ++n;
    }
    // the NaN is reported in the log
    TFEL_TESTS_ASSERT(contains("test_TestLauncher_nan0.checklog",
                               "Maximum absolute error : nan"));
    // a NaN in a duplicated point makes the comparison fail
    write("test_TestLauncher_N2.res", "# t y\n0 0\n2 2\n2 nan\n4 4\n");
    TFEL_TESTS_ASSERT(!run("test_TestLauncher_nan_duplicated",
                           "@Interpolation Linear using 1;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_A.ref' "
                           "'test_TestLauncher_N2.res' 2;\n"));
    // a NaN between two abscissas of the reference makes the comparison
    // fail
    write("test_TestLauncher_N3.res", "# t y\n0 0\n1 nan\n2 2\n3 3\n4 4\n");
    TFEL_TESTS_ASSERT(!run("test_TestLauncher_nan_between",
                           "@Interpolation Linear using 1;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_A.ref' "
                           "'test_TestLauncher_N3.res' 2;\n"));
    // the location of the maximum error is given by the lines of the
    // files from which the values were read
    write("test_TestLauncher_L1.ref", "# t y\n0 0\n2 2\n4 4\n");
    write("test_TestLauncher_L2.res", "t y\n# comment\n0 0\n2 5\n4 4\n");
    TFEL_TESTS_ASSERT(!run("test_TestLauncher_lines",
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_L1.ref' "
                           "'test_TestLauncher_L2.res' 2;\n"));
    TFEL_TESTS_ASSERT(
        contains("test_TestLauncher_lines.checklog",
                 "at line 3 of file 'test_TestLauncher_L1.ref' "
                 "and line 4 of file 'test_TestLauncher_L2.res'"));
    // after an interpolation, only the line of the reference is known
    TFEL_TESTS_ASSERT(
        contains("test_TestLauncher3.checklog",
                 "at line 2 of file 'test_TestLauncher_A.ref'\n"));
    // without interpolation, the abscissas are checked if a column is
    // given
    write("test_TestLauncher_P.res", "# t y\n0 0\n1 2\n4 4\n");
    TFEL_TESTS_ASSERT(run("test_TestLauncher_none1",
                          "@Interpolation None using 1;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A.ref' "
                          "'test_TestLauncher_L1.ref' 2;\n"));
    TFEL_TESTS_ASSERT(!run("test_TestLauncher_none2",
                           "@Interpolation None using 1;\n"
                           "@Precision 1.e-12;\n"
                           "@Test 'test_TestLauncher_A.ref' "
                           "'test_TestLauncher_P.res' 2;\n"));
    TFEL_TESTS_ASSERT(
        contains("test_TestLauncher_none2.checklog", "the abscissas of files"));
    TFEL_TESTS_ASSERT(run("test_TestLauncher_none3",
                          "@Interpolation None;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A.ref' "
                          "'test_TestLauncher_P.res' 2;\n"));
    // the column of a previous @Interpolation keyword is not used
    TFEL_TESTS_ASSERT(run("test_TestLauncher_none4",
                          "@Interpolation Linear using 1;\n"
                          "@Interpolation None;\n"
                          "@Precision 1.e-12;\n"
                          "@Test 'test_TestLauncher_A.ref' "
                          "'test_TestLauncher_P.res' 2;\n"));
    // L2 comparison: the difference between y = t and y = t + 1 is 1 on
    // [0:4], so the error is sqrt(4) / 4 = 0.5
    for (const auto& [p, b] :
         {std::pair{"0.49", false}, std::pair{"0.51", true}}) {
      TFEL_TESTS_ASSERT(run("test_TestLauncher_l2",
                            "@TestType L2 interpolation Linear using 1;\n"
                            "@Precision " +
                                std::string{p} +
                                ";\n"
                                "@Test 'test_TestLauncher_A.ref' "
                                "'test_TestLauncher_D.res' 2;\n") == b);
    }
    // a command declared with the shall_fail option must fail
    TFEL_TESTS_ASSERT(run("test_TestLauncher_shall_fail1",
                          "@Command \"false\"{shall_fail: true};\n"));
    TFEL_TESTS_ASSERT(!run("test_TestLauncher_shall_fail2",
                           "@Command \"true\"{shall_fail: true};\n"));
    // the output check of a command declared with the shall_fail option is
    // applied to the output of the failed command
    TFEL_TESTS_ASSERT(
        run("test_TestLauncher_shall_fail3",
            "@Command \"false\"{shall_fail: true, empty_output: true};\n"));
    TFEL_TESTS_ASSERT(
        !run("test_TestLauncher_shall_fail4",
             "@Command \"false\"{shall_fail: true, empty_output: false};\n"));
    // a command declared with empty_output: false must print something
    TFEL_TESTS_ASSERT(run("test_TestLauncher_empty_output1",
                          "@Command \"echo hello\"{empty_output: false};\n"));
    TFEL_TESTS_ASSERT(!run("test_TestLauncher_empty_output2",
                           "@Command \"true\"{empty_output: false};\n"));
    // a warning is written when a comparison requiring two precisions uses the
    // second precision of a previous `@Precision` keyword
    const auto warns = [](const std::string& name,
                          const std::string& keywords) {
      tfel::raise_if(!run(name, keywords + "@Test 'test_TestLauncher_B.res' "
                                           "'test_TestLauncher_B.res' 2;\n"),
                     "test_TestLauncher::execute: test '" + name + "' failed");
      return contains(name + ".checklog", "warning: the last '@Precision'");
    };
    TFEL_TESTS_ASSERT(warns("test_TestLauncher_precision1",
                            "@TestType Mixed;\n"
                            "@Precision 1.e-3 1.e-2;\n"
                            "@Precision 1.e-6;\n"));
    TFEL_TESTS_ASSERT(warns("test_TestLauncher_precision2",
                            "@Precision 1.e-3 1.e-2;\n"
                            "@Precision 1.e-6;\n"
                            "@TestType RelativeAndAbsolute;\n"));
    TFEL_TESTS_ASSERT(!warns("test_TestLauncher_precision3",
                             "@TestType Mixed;\n"
                             "@Precision 1.e-6;\n"));
    TFEL_TESTS_ASSERT(!warns("test_TestLauncher_precision4",
                             "@TestType Mixed;\n"
                             "@Precision 1.e-3 1.e-2;\n"
                             "@Precision 1.e-6 1.e-2;\n"));
    TFEL_TESTS_ASSERT(!warns("test_TestLauncher_precision5",
                             "@TestType Absolute;\n"
                             "@Precision 1.e-3 1.e-2;\n"
                             "@Precision 1.e-6;\n"));
    // the @NumberOfProcesses keyword declares the number of processes used
    // by the test
    TFEL_TESTS_ASSERT(run("test_TestLauncher_np1",
                          "@NumberOfProcesses 2;\n"
                          "@Command \"true\";\n"));
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getNumberOfProcesses(
                          "", "test_TestLauncher_np1.check") == 2);
    // the number of processes defaults to 1
    TFEL_TESTS_ASSERT(run("test_TestLauncher_np2", "@Command \"true\";\n"));
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getNumberOfProcesses(
                          "", "test_TestLauncher_np2.check") == 1);
    // invalid declarations of the @NumberOfProcesses keyword
    TFEL_TESTS_ASSERT(
        parseFails("test_TestLauncher_np3", "@NumberOfProcesses;\n"));
    TFEL_TESTS_ASSERT(
        parseFails("test_TestLauncher_np4", "@NumberOfProcesses 0;\n"));
    TFEL_TESTS_ASSERT(
        parseFails("test_TestLauncher_np5", "@NumberOfProcesses 2 3;\n"));
    TFEL_TESTS_ASSERT(
        parseFails("test_TestLauncher_np6", "@NumberOfProcesses abc;\n"));
    TFEL_TESTS_ASSERT(parseFails("test_TestLauncher_np7",
                                 "@NumberOfProcesses 2;\n"
                                 "@NumberOfProcesses 3;\n"));
    // the scan of the number of processes is lenient
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getNumberOfProcesses(
                          "", "test_TestLauncher_does_not_exist.check") == 1);
    // the @Requires keyword declares the requirements of the test
    write("test_TestLauncher_req1.check",
          "@Requires {\"tfel::madnex\", \"mfront::python\"};\n");
    {
      const auto expected =
          std::vector<std::string>{"tfel::madnex", "mfront::python"};
      TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getRequirements(
                            "", "test_TestLauncher_req1.check") == expected);
    }
    // the requirements declared by several @Requires keywords are merged
    write("test_TestLauncher_req2.check",
          "@Requires {\"tfel::madnex\"};\n"
          "@Requires{\"mfront::python\"};\n");
    {
      const auto expected =
          std::vector<std::string>{"tfel::madnex", "mfront::python"};
      TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getRequirements(
                            "", "test_TestLauncher_req2.check") == expected);
    }
    // a test which declares no requirement has no requirement
    write("test_TestLauncher_req3.check", "@Command \"true\";\n");
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getRequirements(
                          "", "test_TestLauncher_req3.check")
                          .empty());
    // the scan of the requirements is lenient
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getRequirements(
                          "", "test_TestLauncher_does_not_exist.check")
                          .empty());
    write("test_TestLauncher_req4.check", "@Requires {\"tfel::madnex\"\n");
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getRequirements(
                          "", "test_TestLauncher_req4.check")
                          .empty());
    // the @Category keyword declares a category of the test
    write("test_TestLauncher_cat1.check", "@Category \"fast\";\n");
    {
      const auto expected = std::vector<std::string>{"fast"};
      TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getCategories(
                            "", "test_TestLauncher_cat1.check") == expected);
    }
    // the categories declared by several @Category keywords are merged
    write("test_TestLauncher_cat2.check",
          "@Category \"fast\";\n"
          "@Category \"nightly\";\n");
    {
      const auto expected = std::vector<std::string>{"fast", "nightly"};
      TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getCategories(
                            "", "test_TestLauncher_cat2.check") == expected);
    }
    // the @Categories keyword declares several categories of the test
    write("test_TestLauncher_cat3.check",
          "@Categories {\"fast\", \"nightly\"};\n");
    {
      const auto expected = std::vector<std::string>{"fast", "nightly"};
      TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getCategories(
                            "", "test_TestLauncher_cat3.check") == expected);
    }
    // the @Category and @Categories keywords are merged
    write("test_TestLauncher_cat4.check",
          "@Category \"fast\";\n"
          "@Categories {\"nightly\", \"slow\"};\n");
    {
      const auto expected = std::vector<std::string>{"fast", "nightly", "slow"};
      TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getCategories(
                            "", "test_TestLauncher_cat4.check") == expected);
    }
    // a test which declares no category has no category
    write("test_TestLauncher_cat5.check", "@Command \"true\";\n");
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getCategories(
                          "", "test_TestLauncher_cat5.check")
                          .empty());
    // the scan of the categories is lenient
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getCategories(
                          "", "test_TestLauncher_does_not_exist.check")
                          .empty());
    write("test_TestLauncher_cat6.check", "@Category\n");
    TFEL_TESTS_ASSERT(tfel::check::TestLauncher::getCategories(
                          "", "test_TestLauncher_cat6.check")
                          .empty());
    // the @Category and @Categories keywords are accepted by the parser
    TFEL_TESTS_ASSERT(run("test_TestLauncher_cat7",
                          "@Category \"fast\";\n"
                          "@Command \"true\";\n"));
    TFEL_TESTS_ASSERT(run("test_TestLauncher_cat8",
                          "@Categories {\"fast\"};\n"
                          "@Command \"true\";\n"));
    // the @Category keyword expects a single string and the @Categories
    // keyword an array of strings
    TFEL_TESTS_ASSERT(
        parseFails("test_TestLauncher_cat9", "@Category {\"fast\"};\n"));
    TFEL_TESTS_ASSERT(
        parseFails("test_TestLauncher_cat10", "@Categories \"fast\";\n"));
    TFEL_TESTS_ASSERT(parseFails("test_TestLauncher_cat11", "@Category;\n"));
    return this->result;
  }

 private:
  //! \return true if the given file contains the given text
  static bool contains(const std::string& f, const std::string& t) {
    std::ifstream file{f};
    const auto content = std::string{std::istreambuf_iterator<char>{file},
                                     std::istreambuf_iterator<char>{}};
    return content.find(t) != std::string::npos;
  }
  static void write(const std::string& f, const std::string& c) {
    std::ofstream file{f};
    tfel::raise_if(!file,
                   "test_TestLauncher::write: "
                   "could not open file '" +
                       f + "'");
    file << c;
  }
  /*!
   * \return true if the tests described by the given content succeed
   * \param[in] n: name of the test
   * \param[in] c: content of the `.check` file
   */
  static bool run(const std::string& n, const std::string& c) {
    write(n + ".check", c);
    auto configuration = tfel::check::Configuration{};
    auto r = false;
    {
      tfel::check::TestLauncher l(configuration, n + ".check");
      r = l.execute(configuration);
    }
    // some tests are expected to fail: their JUnit report, written by the
    // destructor of the launcher, is removed so that the CI does not
    // report them
    std::remove(("TEST-" + n + ".xml").c_str());
    return r;
  }
  /*!
   * \return true if parsing the content of the `.check` file fails
   * \param[in] n: name of the test
   * \param[in] c: content of the `.check` file
   */
  static bool parseFails(const std::string& n, const std::string& c) {
    write(n + ".check", c);
    // the tests are expected to fail: the JUnit report and the log file,
    // written by the launcher, are removed so that the CI does not report
    // them
    auto remove_files = [&n] {
      std::remove(("TEST-" + n + ".xml").c_str());
      std::remove((n + ".checklog").c_str());
    };
    try {
      auto configuration = tfel::check::Configuration{};
      tfel::check::TestLauncher l(configuration, n + ".check");
      remove_files();
      return false;
    } catch (std::exception&) {
      remove_files();
      return true;
    }
  }
};

TFEL_TESTS_GENERATE_PROXY(test_TestLauncher, "TestLauncher");
