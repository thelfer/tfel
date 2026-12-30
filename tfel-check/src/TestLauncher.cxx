/*!
 * \file   tfel-check/src/TestLauncher.cxx
 * \brief  Class to manage tfel unit tests.
 * \author Thomas Helfer
 * \date 26/01/2008
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <iterator>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <cassert>
#include <cmath>
#include <limits>
#include <ctime>
#include <regex>
#include <unistd.h>  // sysconf

#include "TFEL/Raise.hxx"
#include "TFEL/System/System.hxx"
#include "TFEL/System/ProcessManager.hxx"
#include "TFEL/Utilities/Data.hxx"
#include "TFEL/Utilities/TerminalColors.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"

#include "TFEL/Check/Configuration.hxx"
#include "TFEL/Check/PCLogger.hxx"
#include "TFEL/Check/PCTextDriver.hxx"
#include "TFEL/Check/PCJUnitDriver.hxx"
#include "TFEL/Check/SplineInterpolation.hxx"
#include "TFEL/Check/SplineLocalInterpolation.hxx"
#include "TFEL/Check/LinearInterpolation.hxx"
#include "TFEL/Check/NoInterpolation.hxx"
#include "TFEL/Check/AbsoluteComparison.hxx"
#include "TFEL/Check/RelativeComparison.hxx"
#include "TFEL/Check/RelativeAndAbsoluteComparison.hxx"
#include "TFEL/Check/MixedComparison.hxx"
#include "TFEL/Check/AreaComparison.hxx"
#include "TFEL/Check/L2Comparison.hxx"
#include "TFEL/Check/TestLauncher.hxx"

namespace tfel::check {

  TestLauncher::Command::Command() = default;
  TestLauncher::Command::Command(Command&&) noexcept = default;
  TestLauncher::Command::Command(const Command&) = default;
  TestLauncher::Command&  //
  TestLauncher::Command::operator=(Command&&) noexcept = default;
  TestLauncher::Command&  //
  TestLauncher::Command::operator=(const Command&) = default;
  TestLauncher::Command::~Command() = default;

  TestLauncher::TestLauncher(const Configuration& c, const std::string& f)
      : directory(c.directory),
        glog(c.log),
        file(f),
        comparison(new AbsoluteComparison()),
        interpolation(new NoInterpolation()),
        integralInterpolation(new NoInterpolation()) {
    this->testname = this->file.substr(0, this->file.rfind("."));
    if (!this->directory.empty()) {
      this->logfile = this->directory + '/' + this->testname + ".checklog";
    } else {
      this->logfile = this->testname + ".checklog";
    }
    this->log = PCLogger(std::make_shared<PCTextDriver>(this->logfile));
    if (!this->directory.empty()) {
      this->log.addDriver(std::make_shared<PCJUnitDriver>(
          this->directory + "/TEST-" + this->testname + ".xml"));
    } else {
      this->log.addDriver(
          std::make_shared<PCJUnitDriver>("TEST-" + this->testname + ".xml"));
    }
    this->ClockAction(START);
    this->ClockAction(STOP);
    this->ClockAction(GET);
    // callbacks
    this->registerCallBack("@Requires", &TestLauncher::treatRequires);
    this->registerCallBack("@Category", &TestLauncher::treatCategory);
    this->registerCallBack("@Categories", &TestLauncher::treatCategories);
    this->registerCallBack("@NumberOfProcesses",
                           &TestLauncher::treatNumberOfProcesses);
    this->registerCallBack("@Environment", &TestLauncher::treatEnvironment);
    this->registerCallBack("@Command", &TestLauncher::treatCommand);
    this->registerCallBack("@Test", &TestLauncher::treatTest);
    this->registerCallBack("@TestType", &TestLauncher::treatTestType);
    this->registerCallBack("@Precision", &TestLauncher::treatPrecision);
    this->registerCallBack("@Interpolation", &TestLauncher::treatInterpolation);
    this->registerCallBack("@CleanFiles", &TestLauncher::treatCleanFiles);
    this->registerCallBack("@CleanDirectories",
                           &TestLauncher::treatCleanDirectories);
    this->analyseInputFile(c);
  }  // end of TestLauncher

  void TestLauncher::registerCallBack(const std::string& name,
                                      const CallBack& f) {
    raise_if(!this->callBacks.insert({name, f}).second,
             "TestLauncher::registerCallBack: "
             "keyword '" +
                 name + "' has already been registred");
  }  // end of registerCallBack

  void TestLauncher::throwRuntimeError(const std::string& m,
                                       const std::string& msg) {
    const auto e = [this, &m, &msg] {
      auto error = this->file;
      if (this->current != this->end()) {
        error += ':' + std::to_string(this->current->line);
        error += ':' + std::to_string(this->current->offset);
      } else if (!this->tokens.empty()) {
        const auto pt = std::prev(this->current);
        error += ':' + std::to_string(pt->line);
        error += ':' + std::to_string(pt->offset);
      }
      error += ": error: " + msg + " (" + m + ")";
      return error;
    }();
    this->log.addMessage(e);
    raise(e);
  }  // end of throwRuntimeError

  void TestLauncher::checkNotEndOfFile(const std::string& m) {
    if (this->current == this->end()) {
      this->throwRuntimeError(m, "unexpected end of file");
    }
  }

  void TestLauncher::readSpecifiedToken(const std::string& m,
                                        const std::string& v) {
    this->checkNotEndOfFile(m);
    if (this->current->value != v) {
      this->throwRuntimeError(m, "unexpected token '" + this->current->value +
                                     "',"
                                     " expected '" +
                                     v + "'");
    }
    ++(this->current);
  }

  std::string TestLauncher::readString(const std::string& m) {
    this->checkNotEndOfFile(m);
    if (((this->current->flag != tfel::utilities::Token::String) &&
         (this->current->flag != tfel::utilities::Token::Char))) {
      this->throwRuntimeError(
          m, "expected a string, read '" + this->current->value + "'");
    }
    const auto v = tfel::utilities::getContents(*this->current);
    ++(this->current);
    return v;
  }

  void TestLauncher::treatEnvironment() {
    this->readSpecifiedToken("TestLauncher::treatEnvironment", "{");
    this->checkNotEndOfFile("TestLauncher::treatEnvironment");
    while (this->current->value != "}") {
      const auto key = this->readString("TestLauncher::treatEnvironment");
      this->readSpecifiedToken("TestLauncher::treatEnvironment", ":");
      const auto value = this->readString("TestLauncher::treatEnvironment");
      this->checkNotEndOfFile("TestLauncher::treatEnvironment");
      if (this->environments.find(key) != this->environments.end()) {
        this->environments[key] = value + ":" + this->environments[key];
      } else {
        if (::getenv(key.c_str()) != nullptr) {
          this->environments[key] = value + ':';
          this->environments[key] += ::getenv(key.c_str());
        } else {
          this->environments[key] = value;
        }
      }
      if (this->current->value != "}") {
        this->readSpecifiedToken("TestLauncher::treatEnvironment", ",");
        this->checkNotEndOfFile("TestLauncher::treatEnvironment");
        if (this->current->value == "}") {
          this->throwRuntimeError(
              "TestLauncher::treatEnvironment",
              "unexpected token '" + this->current->value + "'");
        }
      }
    }
    ++(this->current);
    this->readSpecifiedToken("TestLauncher::treatEnvironment", ";");
  }  // end of treatEnvironment

  void TestLauncher::treatRequires() {
    const auto r = CxxTokenizer::readStringArray(this->current, this->end());
    this->requirements.insert(this->requirements.end(), r.begin(), r.end());
    this->readSpecifiedToken("TestLauncher::treatRequires", ";");
  }  // end of treatRequires

  void TestLauncher::treatCategory() {
    this->categories.push_back(this->readString("TestLauncher::treatCategory"));
    this->readSpecifiedToken("TestLauncher::treatCategory", ";");
  }  // end of treatCategory

  void TestLauncher::treatCategories() {
    const auto c = CxxTokenizer::readStringArray(this->current, this->end());
    this->categories.insert(this->categories.end(), c.begin(), c.end());
    this->readSpecifiedToken("TestLauncher::treatCategories", ";");
  }  // end of treatCategories

  void TestLauncher::treatNumberOfProcesses() {
    if (this->numberOfProcesses.has_value()) {
      this->throwRuntimeError("TestLauncher::treatNumberOfProcesses",
                              "keyword '@NumberOfProcesses' multiply declared");
    }
    const auto n = CxxTokenizer::readUnsignedInt(this->current, this->end());
    if (n == 0) {
      this->throwRuntimeError("TestLauncher::treatNumberOfProcesses",
                              "invalid number of processes (" +
                                  std::to_string(n) +
                                  "), expecting a strictly positive integer");
    }
    this->numberOfProcesses = n;
    this->readSpecifiedToken("TestLauncher::treatNumberOfProcesses", ";");
  }  // end of treatNumberOfProcesses

  unsigned int TestLauncher::getNumberOfProcesses(const std::string& d,
                                                  const std::string& f) {
    // the scan is lenient: any anomaly leads to the default value and the
    // real parsing performed while running the test reports the errors. Note
    // that substitutions are not applied: the number of processes shall be
    // given as an integer literal
    auto processes = 1u;
    try {
      CxxTokenizer tokenizer;
      tokenizer.treatCharAsString(true);
      tokenizer.mergeStrings(false);
      tokenizer.openFile(d.empty() ? f : d + '/' + f);
      tokenizer.stripComments();
      auto p = tokenizer.begin();
      const auto pe = tokenizer.end();
      while (p != pe) {
        if (p->value == "@NumberOfProcesses") {
          ++p;
          processes = CxxTokenizer::readUnsignedInt(p, pe);
          break;
        }
        ++p;
      }
    } catch (std::exception&) {
      processes = 1u;
    } catch (...) {
      processes = 1u;
    }
    return processes;
  }  // end of getNumberOfProcesses

  std::vector<std::string> TestLauncher::getRequirements(const std::string& d,
                                                         const std::string& f) {
    // the scan is lenient: any anomaly leads to the requirements read before
    // the anomaly and the real parsing performed while running the test
    // reports the errors. Note that substitutions are not applied: the
    // requirements shall be given as string literals
    auto requirements = std::vector<std::string>{};
    try {
      CxxTokenizer tokenizer;
      tokenizer.treatCharAsString(true);
      tokenizer.mergeStrings(false);
      tokenizer.openFile(d.empty() ? f : d + '/' + f);
      tokenizer.stripComments();
      auto p = tokenizer.begin();
      const auto pe = tokenizer.end();
      while (p != pe) {
        if (p->value == "@Requires") {
          ++p;
          const auto r = CxxTokenizer::readStringArray(p, pe);
          requirements.insert(requirements.end(), r.begin(), r.end());
        }
        ++p;
      }
    } catch (std::exception&) {
      // the requirements read so far are returned
    } catch (...) {
      // the requirements read so far are returned
    }
    return requirements;
  }  // end of getRequirements

  std::vector<std::string> TestLauncher::getCategories(const std::string& d,
                                                       const std::string& f) {
    // the scan is lenient: any anomaly leads to the categories read before
    // the anomaly and the real parsing performed while running the test
    // reports the errors. Note that substitutions are not applied: the
    // categories shall be given as string literals
    auto categories = std::vector<std::string>{};
    try {
      CxxTokenizer tokenizer;
      tokenizer.treatCharAsString(true);
      tokenizer.mergeStrings(false);
      tokenizer.openFile(d.empty() ? f : d + '/' + f);
      tokenizer.stripComments();
      auto p = tokenizer.begin();
      const auto pe = tokenizer.end();
      while (p != pe) {
        if (p->value == "@Category") {
          ++p;
          categories.push_back(CxxTokenizer::readString(p, pe));
        } else if (p->value == "@Categories") {
          ++p;
          const auto c = CxxTokenizer::readStringArray(p, pe);
          categories.insert(categories.end(), c.begin(), c.end());
        }
        ++p;
      }
    } catch (std::exception&) {
      // the categories read so far are returned
    } catch (...) {
      // the categories read so far are returned
    }
    return categories;
  }  // end of getCategories

  void TestLauncher::treatCleanFiles() {
    const auto files =
        CxxTokenizer::readStringArray(this->current, this->end());
    for (const auto& f : files) {
      if (std::find(this->cleanfiles.begin(), this->cleanfiles.end(), f) !=
          this->cleanfiles.end()) {
        this->throwRuntimeError("TestLauncher::treatCleanFiles",
                                "file '" + f + "' multiply declared");
      }
      if (!this->directory.empty()) {
        this->cleanfiles.push_back(this->directory + '/' + f);
      } else {
        this->cleanfiles.push_back(f);
      }
    }
    this->readSpecifiedToken("TestLauncher::treatCleanFiles", ";");
  }  // end of treatCleanFiles

  void TestLauncher::treatCleanDirectories() {
    const auto directories =
        CxxTokenizer::readStringArray(this->current, this->end());
    for (const auto& d : directories) {
      if (std::find(this->cleandirectories.begin(),
                    this->cleandirectories.end(),
                    d) != this->cleandirectories.end()) {
        this->throwRuntimeError("TestLauncher::treatCleanDirectories",
                                "directory '" + d + "' multiply declared");
      }
      if (!this->directory.empty()) {
        this->cleandirectories.push_back(this->directory + '/' + d);
      } else {
        this->cleandirectories.push_back(d);
      }
    }
    this->readSpecifiedToken("TestLauncher::treatCleanDirectories", ";");
  }  // end of treatCleanDirectories

  static std::function<
      std::tuple<bool, std::string>(const std::vector<std::string>&)>
  generateEmptyOutputCheck(const tfel::utilities::Data& option) {
    if (!option.is<bool>()) {
      tfel::raise(
          "TestLaucher::treatCommand: invalid type "
          "for option 'empty_output'");
    }
    const auto value = option.get<bool>();
    return [value](const std::vector<std::string>& output)
               -> std::tuple<bool, std::string> {
      if (output.empty() == value) {
        return {true, ""};
      }
      auto msg = std::string{"Unexpected command output "};
      if (value) {
        msg += "(empty output expected)\n";
        msg += "# Command output:\n\n";
        for (const auto& l : output) {
          msg += "'" + l + "'\n";
        }
      } else {
        msg += "(non empty output expected)";
      }
      return {false, msg};
    };
  }  // end of generateEmptyOutputCheck

  static std::function<
      std::tuple<bool, std::string>(const std::vector<std::string>&)>
  generateExpectedOutputCheck(const tfel::utilities::Data& option) {
    if (option.is<std::string>()) {
      return [value = option.get<std::string>()](
                 const std::vector<std::string>& output)
                 -> std::tuple<bool, std::string> {
        if ((output.size() == 1u) && (output[0] == value)) {
          return {true, ""};
        }
        auto msg = std::string{"Unexpected command output.\n"};
        msg += "# Expected output:\n\n'" + value + "'\n\n";
        msg += "# Command output:\n\n";
        for (const auto& l : output) {
          msg += "'" + l + "'\n";
        }
        return {false, msg};
      };
    } else if (option.is<std::vector<tfel::utilities::Data>>()) {
      const auto values =
          tfel::utilities::convert<std::vector<std::string>>(option);
      return [values](const std::vector<std::string>& output)
                 -> std::tuple<bool, std::string> {
        if ((output.size() == values.size()) &&
            (std::equal(output.begin(), output.end(), values.begin()))) {
          return {true, ""};
        }
        auto msg = std::string{"Unexpected command output.\n"};
        msg += "# Expected output:\n\n";
        for (const auto& l : values) {
          msg += "'" + l + "'\n";
        }
        msg += "\n# Command output:\n\n";
        for (const auto& l : output) {
          msg += "'" + l + "'\n";
        }
        msg += "\n# Detailled comparison:\n\n";
        const auto n = std::min(output.size(), values.size());
        for (std::size_t i = 0; i != n; ++i) {
          if (output[i] != values[i]) {
            msg += "- '" + output[i] + "' does not match '" + values[i] + "'\n";
          }
        }
        return {false, msg};
      };
    }
    tfel::raise(
        "TestLaucher::treatCommand: invalid type "
        "for option 'expected_output'");
  }  // end of generateExpectedOutputCheck

  static std::function<
      std::tuple<bool, std::string>(const std::vector<std::string>&)>
  generateRegularExpressionOutputCheck(const tfel::utilities::Data& option) {
    if (!option.is<std::string>()) {
      tfel::raise(
          "TestLaucher::treatCommand: invalid type "
          "for option 'output_validation_regex'");
    }
    try {
      const auto value = option.get<std::string>();
      std::regex e(value);
      return [value, e](const std::vector<std::string>& output)
                 -> std::tuple<bool, std::string> {
        auto content = std::string{};
        if (!output.empty()) {
          for (const auto& l : output) {
            content += l + '\n';
          }
          content.pop_back();
        }
        if (std::regex_match(content, e)) {
          return {true, ""};
        }
        return {false,
                "output does not match regular expression '" + value + "'"};
      };
    } catch (std::exception& e) {
      tfel::raise(
          "TestLaucher::treatCommand: "
          "error while building regular expression (" +
          std::string{e.what()} + ")");
    } catch (...) {
      tfel::raise(
          "TestLaucher::treatCommand: "
          "error while building regular expression (unknown exception)");
    }
  }  // end of generateRegularExpressionOutputCheck

  static std::function<
      std::tuple<bool, std::string>(const std::vector<std::string>&)>
  generateExpectedNumericalOutputCheck(const tfel::utilities::Data& option) {
    if (!option.is<tfel::utilities::DataMap>()) {
      tfel::raise(
          "TestLaucher::treatCommand: invalid type "
          "for option 'expected_numerical_output'");
    }
    const auto& m = option.get<tfel::utilities::DataMap>();
    if ((m.size() != 2u) || (m.count("value") == 0) ||
        (m.count("criterion_value") == 0) || (!m.at("value").is<double>()) ||
        (!m.at("criterion_value").is<double>())) {
      tfel::raise(
          "TestLaucher::treatCommand: invalid options passed "
          "to 'expected_numerical_output'. Expected two real "
          "numbers named 'value' and 'criterion_value'");
    }
    const auto value = m.at("value").get<double>();
    const auto eps = m.at("criterion_value").get<double>();
    if (eps < 0) {
      tfel::raise(
          "TestLaucher::treatCommand: "
          "invalid criterion value");
    }
    return [value, eps](const std::vector<std::string>& output)
               -> std::tuple<bool, std::string> {
      if (output.size() != 1) {
        return {false, "unexected multiline output"};
      }
      const auto output_value = tfel::utilities::convert<double>(output[0]);
      return {std::abs(output_value - value) < eps, ""};
    };
  }  // end of generateExpectedNumericalOutputCheck

  void TestLauncher::treatCommand() {
    auto c = Command();
    /*!
     * \brief parse the options associated with the execution of the command
     * \param[in] c: command
     * \param[in] opts: options passed to the command
     *
     * Valid options are:
     *
     * - `empty_output` (boolean): if specified, a test is added which checks if
     *   the command output is empty or not.
     * - `expected_output` (string or array of strings): if specified, a test is
     added to which compares
     *    the command output to the expected value.
     * - `expected_numerical_output`: if specified, a test is added to which
     *   compares the command output to the expected value.
     * - `shall_fail`: if specified and set to true, the command shall return an
     *   invalid exit status. The output check, if any, is then applied to the
     *   output of the failed command.
     * - `timeout`: the maximum duration allowed for a test.
     */
    auto parseCommandOptions = [&c](const tfel::utilities::DataMap& options) {
      auto is_output_check_defined = [&c] {
        if (c.output_check) {
          tfel::raise(
              "TestLaucher::treatCommand: an output check has already been "
              "defined");
        }
      };
      for (const auto& o : options) {
        if (o.first == "expected_output") {
          is_output_check_defined();
          c.output_check = generateExpectedOutputCheck(o.second);
        } else if (o.first == "expected_numerical_output") {
          is_output_check_defined();
          c.output_check = generateExpectedNumericalOutputCheck(o.second);
        } else if (o.first == "empty_output") {
          is_output_check_defined();
          c.output_check = generateEmptyOutputCheck(o.second);
        } else if (o.first == "output_validation_regex") {
          is_output_check_defined();
          c.output_check = generateRegularExpressionOutputCheck(o.second);
        } else if (o.first == "shall_fail") {
          if (!o.second.is<bool>()) {
            tfel::raise(
                "TestLaucher::treatCommand: invalid type "
                "for option 'shall_fail'");
          }
          c.shall_fail = o.second.get<bool>();
        } else if (o.first == "timeout") {
          if (!o.second.is<int>()) {
            tfel::raise(
                "TestLaucher::treatCommand: invalid type "
                "for option 'timeout'");
          }
          const auto d = o.second.get<int>();
          if (d <= 0) {
            tfel::raise(
                "TestLaucher::treatCommand: invalid value for the "
                "'timeout', expecting a strictly positive integer");
          }
          c.timeout = d;
        } else {
          tfel::raise(
              "TestLaucher::treatCommand: "
              "invalid option '" +
              o.first + "'");
        }
      }
    };  // end of parseCommandOptions
    c.command = this->readString("TestLauncher::treatCommand");
    this->checkNotEndOfFile("TestLauncher::treatCommand");
    while ((this->current->value != "{") &&  //
           (this->current->value != ";")) {
      c.command += " " + this->readString("TestLauncher::treatCommand");
      this->checkNotEndOfFile("TestLauncher::treatCommand");
    }
    if (this->current->value == "{") {
      parseCommandOptions(
          tfel::utilities::Data::read_map(this->current, this->end()));
    }
    this->commands.push_back(c);
    this->readSpecifiedToken("TestLauncher::treatCommand", ";");
  }  // end of treatCommand

  void TestLauncher::treatTestType() {
    this->checkNotEndOfFile("TestLauncher::treatTestType");
    if (this->current->value == "Absolute") {
      this->comparison.reset(new AbsoluteComparison());
    } else if (this->current->value == "Relative") {
      this->comparison.reset(new RelativeComparison());
    } else if (this->current->value == "RelativeAndAbsolute") {
      this->comparison.reset(new RelativeAndAbsoluteComparison());
    } else if (this->current->value == "Mixed") {
      this->comparison.reset(new MixedComparison());
    } else if (this->current->value == "Area") {
      this->comparison.reset(new AreaComparison());
    } else if (this->current->value == "L2") {
      this->comparison.reset(new L2Comparison());
    } else {
      this->throwRuntimeError("TestLauncher::treatTestType",
                              "unknown test type "
                              "(read '" +
                                  this->current->value + "').");
    }
    ++(this->current);
    // the Area and L2 comparisons need an interpolation for the
    // integration
    if (dynamic_cast<const AreaComparison*>(this->comparison.get()) ==
        nullptr) {
      this->readSpecifiedToken("TestLauncher::treatTestType", ";");
      return;
    }
    auto check = [this] {
      if (this->current == this->end()) {
        this->throwRuntimeError("TestLauncher::treatTestType",
                                "missing argument after '" +
                                    std::prev(this->current)->value +
                                    "'\n"
                                    "Usage : \"TestType <Area|L2> "
                                    "interpolation "
                                    "<None|Linear|Spline|LocalSpline> "
                                    "using <columnName|columnNumber>\"");
      }
    };
    check();
    this->readSpecifiedToken("TestLauncher::treatTestType", "interpolation");
    check();
    this->integralInterpolation =
        this->readInterpolation("TestLauncher::treatTestType");
    this->readSpecifiedToken("TestLauncher::treatTestType", "using");
    check();
    if ((this->current->flag == tfel::utilities::Token::String) ||
        (this->current->flag == tfel::utilities::Token::Char)) {
      const auto c = this->readString("TestLauncher::treatTestType");
      this->colIntegralInterpolated.reset(new Column(c));
    } else {
      const auto c = CxxTokenizer::readUnsignedInt(this->current, this->end());
      this->colIntegralInterpolated.reset(new Column(c));
    }
    this->readSpecifiedToken("TestLauncher::treatTestType", ";");
  }  // end of treatTestType

  void TestLauncher::treatTest() {
    auto getColumn = [this] {
      this->checkNotEndOfFile("TestLauncher::treatTest");
      // fetching the column's name to compare
      if ((this->current->flag == tfel::utilities::Token::String) ||
          (this->current->flag == tfel::utilities::Token::Char)) {
        const auto c = this->readString("TestLauncher::treatTest");
        return std::make_shared<Column>(c);
      } else {  // or number if it was given by number
        const auto c =
            CxxTokenizer::readUnsignedInt(this->current, this->end());
        return std::make_shared<Column>(c);
      }
    };
    auto add_directory = [this](const std::string& f) {
      if (!this->directory.empty()) {
        return this->directory + '/' + f;
      }
      return f;
    };
    auto make_test = [this] {
      const auto* const c = this->comparison.get();
      if ((this->keepsPreviousPrecision2) &&
          ((dynamic_cast<const RelativeAndAbsoluteComparison*>(c) != nullptr) ||
           (dynamic_cast<const MixedComparison*>(c) != nullptr))) {
        this->log.addMessage(
            this->file +
            ": warning: the last '@Precision' keyword gave one value, the "
            "second precision of a previous one is still in use (" +
            tfel::utilities::convert(this->precision2) + ")");
        this->keepsPreviousPrecision2 = false;
      }
      auto test = std::make_shared<Test>();
      test->setComparison(this->comparison);
      test->setPrec(this->prec);
      test->setPrecision2(this->precision2);
      test->setInterpolation(this->interpolation->clone());
      test->setIntegralInterpolation(this->integralInterpolation);
      // abscissa column, used to interpolate or, without interpolation,
      // to check that the abscissas of both files are the same
      test->setColInterpolated(this->ci);
      // fetch the times for an integration
      test->setColIntegralInterpolated(this->colIntegralInterpolated);
      test->setAllowLessResults(this->allowLessResults);
      return test;
    };
    this->checkNotEndOfFile("TestLauncher::treatTest");
    if (this->current->value == "{") {
      auto getFileAndColumn = [this, &add_directory, &getColumn] {
        this->readSpecifiedToken("TestLauncher::treatTest", "{");
        const auto f =
            add_directory(this->readString("TestLauncher::treatTest"));
        this->readSpecifiedToken("TestLauncher::treatTest", ":");
        const auto c = getColumn();
        this->readSpecifiedToken("TestLauncher::treatTest", "}");
        return std::make_pair(f, c);
      };
      const auto p1 = getFileAndColumn();
      const auto p2 = getFileAndColumn();
      auto test = make_test();
      test->setFileA(p1.first);
      test->setColA(p1.second);
      test->setFileB(p2.first);
      test->setColB(p2.second);
      this->comparisons.push_back(*test);
    } else {
      // standard test
      const auto f1 =
          add_directory(this->readString("TestLauncher::treatTest"));
      const auto f2 =
          add_directory(this->readString("TestLauncher::treatTest"));
      this->checkNotEndOfFile("TestLauncher::treatTest");
      if (this->current->value == ";") {
        this->throwRuntimeError("TestLauncher::treatTest",
                                "unexpected token ';'");
      }
      while (this->current->value != ";") {
        auto first = getColumn();
        --(this->current);
        auto second = getColumn();
        auto test = make_test();
        // setting the columns
        test->setColA(first);
        test->setColB(second);
        // sets the files, and opens them to fetch the values
        test->setFileA(f1);
        test->setFileB(f2);
        this->comparisons.push_back(*test);
        this->checkNotEndOfFile("TestLauncher::treatTest");
      }
    }
    this->readSpecifiedToken("TestLauncher::treatTest", ";");
  }  // end of treatTest

  void TestLauncher::treatPrecision() {
    this->prec = CxxTokenizer::readDouble(this->current, this->end());
    this->checkNotEndOfFile("TestLauncher::treatPrecision");
    if (this->current->value != ";") {
      // Optional second precision
      this->precision2 = CxxTokenizer::readDouble(this->current, this->end());
      this->keepsPreviousPrecision2 = false;
    } else {
      this->keepsPreviousPrecision2 = this->precision2 > 0;
    }
    this->readSpecifiedToken("TestLauncher::treatPrecision", ";");
  }  // end of treatPrecision

  std::shared_ptr<Interpolation> TestLauncher::readInterpolation(
      const std::string& m) {
    this->checkNotEndOfFile(m);
    auto i = std::shared_ptr<Interpolation>{};
    if (this->current->value == "Spline") {
      i = std::make_shared<SplineInterpolation>();
    } else if (this->current->value == "Linear") {
      i = std::make_shared<LinearInterpolation>();
    } else if (this->current->value == "LocalSpline") {
      i = std::make_shared<SplineLocalInterpolation>();
    } else if (this->current->value == "None") {
      i = std::make_shared<NoInterpolation>();
    } else {
      this->throwRuntimeError(m,
                              "unknown interpolation type "
                              "(read '" +
                                  this->current->value + "')");
    }
    ++(this->current);
    return i;
  }

  void TestLauncher::treatInterpolation() {
    this->interpolation =
        this->readInterpolation("TestLauncher::treatInterpolation");
    this->allowLessResults = false;
    this->ci.reset();
    this->checkNotEndOfFile("TestLauncher::treatInterpolation");
    if (this->current->value == ";") {
      if (this->interpolation->isConform()) {
        this->throwRuntimeError(
            "TestLauncher::treatInterpolation",
            "missing argument after '" + std::prev(this->current)->value +
                "'\n"
                "Usage : \"Interpolation <None|Linear|Spline|LocalSpline> "
                "using <columnName|columnNumber> [AllowLessResults]\"");
      }
      this->readSpecifiedToken("TestLauncher::treatInterpolation", ";");
      return;
    }
    this->readSpecifiedToken("TestLauncher::treatInterpolation", "using");
    this->checkNotEndOfFile("TestLauncher::treatInterpolation");
    if ((this->current->flag == tfel::utilities::Token::String) ||
        (this->current->flag == tfel::utilities::Token::Char)) {
      const auto c = this->readString("TestLauncher::treatInterpolation");
      this->ci.reset(new Column(c));
    } else {
      const auto c = CxxTokenizer::readUnsignedInt(this->current, this->end());
      this->ci.reset(new Column(c));
    }
    this->checkNotEndOfFile("TestLauncher::treatInterpolation");
    if (this->current->value != ";") {
      this->readSpecifiedToken("TestLauncher::treatInterpolation",
                               "AllowLessResults");
      this->allowLessResults = true;
    }
    this->readSpecifiedToken("TestLauncher::treatInterpolation", ";");
  }  // end of treatInterpolation

  void TestLauncher::analyseInputFile(const Configuration& c) {
    this->treatCharAsString(true);
    this->mergeStrings(false);
    // open the file
    try {
      if (!this->directory.empty()) {
        this->openFile(this->directory + '/' + this->file);
      } else {
        this->openFile(this->file);
      }
    } catch (std::exception& e) {
      this->throwRuntimeError(
          "TestLauncher::analyseInputFile",
          "error while parsing '" + this->file + "', " + std::string{e.what()});
    }
    // strip any C/C++ comments
    this->stripComments();
    // applying substitutions
    for (auto& t : this->tokens) {
      for (const auto& s : c.substitutions) {
        t.value = tfel::utilities::replace_all(t.value, s.first, s.second);
      }
    }
    // starts parsing the file
    this->current = this->begin();
    while (this->current != this->end()) {
      const auto p = this->callBacks.find(this->current->value);
      if (p == this->callBacks.end()) {
        auto msg = "unknown keyword '" + this->current->value + "'";
        if (!this->callBacks.empty()) {
          msg += ". The following keywords are available:";
          for (const auto& cb : this->callBacks) {
            msg += "\n- " + cb.first;
          }
        }
        this->throwRuntimeError("TestLauncher::analyseInputFile", msg);
      }
      ++(this->current);
      (this->*(p->second))();
    }
    // a bit of clean-up
    this->clear();
  }  // end of analyseInputFile

  static std::vector<std::string> getFileContent(const std::string& f) {
    auto rtrim = [](const std::string& s) {
      auto end = s.find_last_not_of(" \n\r\t\f\v");
      return (end == std::string::npos) ? "" : s.substr(0, end + 1);
    };
    std::ifstream file(f);
    if (!file) {
      tfel::raise("getFileContent: can't open file '" + f + "'");
    }
    auto content = std::vector<std::string>{};
    auto line = std::string{};
    while (std::getline(file, line)) {
      content.push_back(rtrim(line));
    }
    return content;
  }  // end of getSourceFileContent

  double TestLauncher::ClockAction(ClockEventType clockevent) {
    using namespace std;
    if (clockevent == START) {
      const auto r = times(&this->timeStart);
      raise_if(r == static_cast<clock_t>(-1),
               "TestLauncher::ClockAction: 'times' system call failed");
      return r;
    }
    if (clockevent == STOP) {
      const auto r = times(&this->timeStop);
      raise_if(r == static_cast<clock_t>(-1),
               "TestLauncher::ClockAction: 'times' system call failed");
      return r;
    }
    if (clockevent == GET) {
      return (this->timeStop.tms_cutime - this->timeStart.tms_cutime) * 1.0 /
             sysconf(_SC_CLK_TCK);
    }
    tfel::raise("TestLauncher::ClockAction: invalid clockevent");
  }

  bool TestLauncher::execute(const Configuration& configuration,
                             const Command& c,
                             const std::string& output_file,
                             const std::string& step) {
    // treatment of a failed command: the test succeeds if the command was
    // expected to fail and, if an output check is defined, if its output
    // passes this check
    auto on_failure = [this, &c, &output_file, &step](const std::string& m) {
      if ((c.shall_fail) && (c.output_check)) {
        auto success = false;
        auto msg = std::string{};
        try {
          std::tie(success, msg) = c.output_check(getFileContent(output_file));
        } catch (std::exception& e) {
          msg = e.what();
        } catch (...) {
          msg = "unhandled exception thrown";
        }
        this->log.addTestResult(this->testname, step, c.command, 0.0, success,
                                success ? m : msg);
        return success;
      }
      this->log.addTestResult(this->testname, step, c.command, 0.0,
                              c.shall_fail, m);
      return c.shall_fail;
    };
    try {
      tfel::system::ProcessManager manager;
      this->ClockAction(START);
      auto envs = this->environments;
      for (const auto& kv : configuration.environments) {
        if (!envs.insert(kv).second) {
          this->log.addMessage("environment variable '" + kv.first +
                               "' multiply defined: using the value defined in "
                               "the test file");
        }
      }
      if (c.timeout.has_value()) {
        const auto tc =
            "timeout -v -k 1 " + std::to_string(*(c.timeout)) + " " + c.command;
        manager.execute(this->directory, tc, "", output_file, envs);
      } else {
        manager.execute(this->directory, c.command, "", output_file, envs);
      }
      this->ClockAction(STOP);
      if (c.shall_fail) {
        this->log.addTestResult(this->testname, step, c.command,
                                this->ClockAction(GET), false,
                                "the command was expected to fail");
        return false;
      }
      if (c.output_check) {
        const auto output = getFileContent(output_file);
        const auto [success, msg] = c.output_check(output);
        if (success) {
          this->log.addTestResult(this->testname, step, c.command,
                                  this->ClockAction(GET), true);
        } else {
          this->log.addTestResult(this->testname, step, c.command,
                                  this->ClockAction(GET), false, msg);
        }
        return success;
      } else {
        this->log.addTestResult(this->testname, step, c.command,
                                this->ClockAction(GET), true);
      }
    } catch (std::exception& e) {
      return on_failure(e.what());
    } catch (...) {
      return on_failure("unhandled exception thrown");
    }
    return true;
  }  // end of execute

  bool TestLauncher::execute(const Configuration& configuration) {
    using namespace tfel::utilities;
    /* global success indicator:
     * - false if a comparison failed
     * - false if a command failed and no comparison is given
     * - false if a command failed and command failure is not discarded
     */
    bool gsuccess = true;
    // checking that the requirements are met
    const auto& components = configuration.available_components;
    for (const auto& r : this->requirements) {
      if (std::find(components.begin(), components.end(), r) ==
          components.end()) {
        unsigned short i = 1;
        for (const auto& c : this->commands) {
          const auto step = "Exec-" + std::to_string(i);
          this->glog.reportSkippedTest("** " + step + " " + c.command);
          ++i;
        }
        return gsuccess;
      }
    }
    // Execute
    unsigned short i = 1;
    for (const auto& c : this->commands) {
      const auto step = "Exec-" + std::to_string(i);
      const auto output_file = [this, &step] {
        if (this->directory.empty()) {
          return this->testname + "-" + step + ".out";
        }
        return this->directory + '/' + this->testname + "-" + step + ".out";
      }();
      const auto success = this->execute(configuration, c, output_file, step);
      this->glog.addSimpleTestResult("** " + step + " " + c.command, success);
      if (!success) {
        if (!configuration.discard_commands_failure) {
          gsuccess = false;
        } else {
          if (this->comparisons.empty()) {
            gsuccess = false;
          }
        }
      }
      ++i;
    }
    i = 1;
    // Compare
    for (auto& c : this->comparisons) {
      const auto step = "Compare-" + std::to_string(i);
      bool success = true;
      try {
        c.applyInterpolation();
        c.compare();
        success = c.hasSucceed();
        gsuccess = (gsuccess == false ? false : success);
        this->log.addTestResult(
            this->testname, step,
            "Comparing '" + c.getFileA() + "' and '" + c.getFileB() + "'", 0.0,
            success, c.getMsgLog());
        i++;
      } catch (std::exception& e) {
        this->log.addTestResult(
            this->testname, step,
            "Comparing '" + c.getFileA() + "' and '" + c.getFileB() + "'", 0.0,
            false, e.what());
        gsuccess = false;
        success = false;
        i++;
      }
      this->glog.addSimpleTestResult(
          "** " + step + " '" + c.getFileA() + "' and '" + c.getFileB() +
              "', column '" + c.getColA()->getName() + "' ",
          success);
    }
    // files and directories clean-up
    const auto do_clean_up = [&configuration, &gsuccess] {
      if (!gsuccess) {
        return !configuration.discard_clean_up_on_failure;
      }
      return configuration.clean_up;
    }();
    if (do_clean_up) {
      for (const auto& f : this->cleanfiles) {
        try {
          tfel::system::systemCall::unlink(f);
        } catch (std::exception& e) {
          this->glog.addMessage("cleaning file '" + f +
                                "' failed: " + std::string{e.what()});
        } catch (...) {
          this->glog.addMessage("cleaning file '" + f + "' failed");
        }
      }
      for (const auto& d : this->cleandirectories) {
        try {
          tfel::system::systemCall::rmdir(d);
        } catch (std::exception& e) {
          this->glog.addMessage("cleaning directory '" + d +
                                "' failed: " + std::string{e.what()});
        } catch (...) {
          this->glog.addMessage("cleaning directory '" + d + "' failed");
        }
      }
    }
    return gsuccess;
  }  // end of execute

  TestLauncher::~TestLauncher() { this->log.terminate(); }

}  // end of namespace tfel::check
