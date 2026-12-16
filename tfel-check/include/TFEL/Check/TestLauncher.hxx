/*!
 * \file   TestLauncher.hxx
 * \brief  This file declares the TestLauncher class
 * \author Thomas Helfer
 * \date 28/01/2008
 *
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFELCHECK_TESTLAUNCHER_HXX
#define LIB_TFELCHECK_TESTLAUNCHER_HXX

#include <map>
#include <set>
#include <tuple>
#include <vector>
#include <string>
#include <memory>
#include <fstream>
#include <fstream>
#include <optional>
#include <functional>
#include <sys/times.h>

#include "TFEL/Utilities/CxxTokenizer.hxx"
#include "TFEL/Utilities/TextData.hxx"
#include "TFEL/Check/TFELCheckConfig.hxx"
#include "TFEL/Check/Interpolation.hxx"
#include "TFEL/Check/PCLogger.hxx"
#include "TFEL/Check/Column.hxx"
#include "TFEL/Check/Comparison.hxx"
#include "TFEL/Check/Test.hxx"

namespace tfel::check {

  //! \brief a simple alias
  struct Configuration;

  /*!
   * \brief structure in charge of lauching the tests described in an
   * input file.
   */
  struct TFELCHECK_VISIBILITY_EXPORT TestLauncher
      : public tfel::utilities::CxxTokenizer {
    //! \brief a simple alias
    using CxxTokenizer = tfel::utilities::CxxTokenizer;
    /*!
     * \brief constructor
     * \param[in] c: global configuration
     * \param[in] f: input file
     */
    TestLauncher(const Configuration&, const std::string&);
    /*!
     * \brief execute the registred tests
     * \param[in] configuration: global configuration
     */
    bool execute(const Configuration&);
    /*!
     * \brief return the number of processes used by the test described in the
     * given file.
     * \param[in] d: directory containing the test file
     * \param[in] f: name of the test file
     * \return the number of processes declared with the
     * `@NumberOfProcesses` keyword or 1 if the keyword is not declared.
     *
     * The scan is lenient: if the file cannot be read or if an anomaly is
     * detected, the default value 1 is returned. The real parsing performed
     * while running the test reports the errors.
     */
    static unsigned int getNumberOfProcesses(const std::string&,
                                             const std::string&);
    /*!
     * \brief return the requirements declared in the given file.
     * \param[in] d: directory containing the test file
     * \param[in] f: name of the test file
     * \return the requirements declared with the `@Requires` keyword
     *
     * The scan is lenient: if the file cannot be read or if an anomaly is
     * detected, the requirements read before the anomaly are returned. The
     * real parsing performed while running the test reports the errors. Note
     * that substitutions are not applied: the requirements shall be given as
     * string literals.
     */
    static std::vector<std::string> getRequirements(const std::string&,
                                                    const std::string&);
    /*!
     * \brief return the categories declared in the given file.
     * \param[in] d: directory containing the test file
     * \param[in] f: name of the test file
     * \return the categories declared with the `@Category` keyword
     *
     * The scan is lenient: if the file cannot be read or if an anomaly is
     * detected, the categories read before the anomaly are returned. The
     * real parsing performed while running the test reports the errors. Note
     * that substitutions are not applied: the categories shall be given as
     * string literals.
     */
    static std::vector<std::string> getCategories(const std::string&,
                                                  const std::string&);
    //! \brief destructor
    ~TestLauncher() override;

   private:
    typedef void (TestLauncher::*CallBack)();
    /*!
     * \brief a simple structure describing a command to be launched
     */
    struct Command {
      //! \brief default constructor
      Command();
      //! \brief move constructor
      Command(Command&&) noexcept;
      //! \brief copy constructor
      Command(const Command&);
      //! \brief move assignement
      Command& operator=(Command&&) noexcept;
      //! \brief default assignement
      Command& operator=(const Command&);
      //! \brief destructor
      ~Command();
      //! \brief command to be executed
      std::string command;
      //! \brief maximum duration in seconds
      std::optional<int> timeout;
      //! \brief function testing the output of the command
      std::function<std::tuple<bool, std::string>(
          const std::vector<std::string>&)>
          output_check;
      //! \brief shall_fail
      bool shall_fail = false;
    };  // end of struct Command
    /*!
     * \brief execute the given comment
     * \param[in] configuration: global configuration
     * \param[in] c: command
     * \param[in] output_file: output file name
     * \param[in] step:
     */
    bool execute(const Configuration&,
                 const Command&,
                 const std::string&,
                 const std::string&);
    /*!
     * \brief register a new callback
     */
    void registerCallBack(const std::string&, const CallBack&);
    //! \brief analyse the input file
    void analyseInputFile(const Configuration&);
    //! \brief treat the `@Test` keyword
    void treatTest();
    //! \brief treat the `@Precision` keyword
    void treatPrecision();
    //! \brief treat the `@Command` keyword
    void treatCommand();
    //! \brief treat the `@Environment` keyword
    void treatEnvironment();
    //! \brief treat the `@TestType` keyword
    void treatTestType();
    //! \brief treat the `@Interpolation` keyword
    void treatInterpolation();
    //! \brief treat the `@Requires` keyword
    void treatRequires();
    //! \brief treat the `@Category` keyword
    void treatCategory();
    //! \brief treat the `@CleanFiles` keyword
    void treatCleanFiles();
    //! \brief treat the `@CleanDirectories` keyword
    void treatCleanDirectories();
    //! \brief treat the `@NumberOfProcesses` keyword
    void treatNumberOfProcesses();
    /*!
     * \brief register the error and throw an runtime_error
     * \param[in] m:   calling method
     * \param[in] msg: error message
     */
    [[noreturn]] void throwRuntimeError(const std::string&, const std::string&);
    /*!
     * \brief check that there is still something to read
     * \param[in] m: calling method
     */
    void checkNotEndOfFile(const std::string&);
    /*!
     * \brief check that the current token has a specified value and
     * go to the next token
     * \param[in] m: calling method
     * \param[in] v: value to be read
     */
    void readSpecifiedToken(const std::string&, const std::string&);
    /*!
     * \brief check that the current token is a string, return its
     * value, and go to the next token
     * \param[in] m: calling method
     */
    std::string readString(const std::string&);
    /*!
     * \return the interpolation method read at the current position
     * \param[in] m: calling method
     */
    std::shared_ptr<Interpolation> readInterpolation(const std::string&);
    /*!
     * \brief return the values of the string arrays declared in the given
     * file after each occurrence of the given keyword
     * \param[in] d: directory containing the test file
     * \param[in] f: name of the test file
     * \param[in] k: keyword
     * \return the values declared after each occurrence of the keyword
     *
     * The scan is lenient: if the file cannot be read or if an anomaly is
     * detected, the values read before the anomaly are returned. The real
     * parsing performed while running the test reports the errors. Note that
     * substitutions are not applied: the values shall be given as string
     * literals.
     */
    static std::vector<std::string> scanStringArrays(const std::string&,
                                                     const std::string&,
                                                     const std::string&);

    enum ClockEventType {
      START,
      STOP,
      GET
    }; /**!< ClockAction supported event. */
    double ClockAction(ClockEventType clockevent);
    //! \brief directory in which the test is executed
    std::string directory;
    //! \brief list of files to be removed after the tests
    std::vector<std::string> cleanfiles;
    //! \brief list of directories to be removed after the tests execution
    std::vector<std::string> cleandirectories;
    //! \brief list of environment variables
    std::map<std::string, std::string> environments;
    //! \brief list of requirements
    std::vector<std::string> requirements;
    //! \brief list of categories
    std::vector<std::string> categories;
    /*!
     * \brief number of processes used by the test, if declared with the
     * `@NumberOfProcesses` keyword
     */
    std::optional<unsigned int> numberOfProcesses;
    //! \brief iterator to the current file token
    const_iterator current;
    //! \brief list of files comparison to be made
    std::vector<Test> comparisons;
    std::map<std::string, CallBack> callBacks;
    std::string logfile;
    PCLogger log;         /**!< logfile output stream */
    PCLogger glog;        /**!< global logfile output stream */
    std::string file;     /**!< file containing tfel-check commands */
    std::string testname; /**!< test name based on file name */
    std::vector<Command> commands;
    std::string XMLResult; /**!< string containing testcase result, Junit
                              formatted. */
    double prec = 1.e-8;
    double precision2 = 0.;
    /*!
     * \brief true if the last `@Precision` keyword gave one value and a value
     * of `precision2` given by a previous one is still in use
     */
    bool keepsPreviousPrecision2 = false;
    //! \brief the type of comparison of the test (absolute, relative...)
    std::shared_ptr<Comparison> comparison;
    tms timeStart, timeStop; /**!< tms struct used by ClockAction */
    //! \brief the interpolation chosen
    std::shared_ptr<Interpolation> interpolation;
    //! \brief the column used for interpolation (abscissa)
    std::shared_ptr<Column> ci;
    //! \brief the interpolation chosen for the integration
    std::shared_ptr<Interpolation> integralInterpolation;
    //! \brief the column used for integration interpolation (abscissa)
    std::shared_ptr<Column> colIntegralInterpolated;
    //! \brief true if user allows to interpolate ref
    bool allowLessResults = false;
  };

  // end of struct TestLauncher

}  // end of namespace tfel::check

#endif /* LIB_TFELCHECK_TESTLAUNCHER_HXX */
