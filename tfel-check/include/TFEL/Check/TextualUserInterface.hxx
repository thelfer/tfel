/*!
 * \file   tfel-check/include/TFEL/Check/TextualUserInterface.hxx
 * \brief  This file declares the TextualUserInterface structure
 * \author Thomas Helfer
 * \date 15/12/2025
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#ifndef LIB_TFELCHECK_TEXTUALUSERINTERFACE_HXX
#define LIB_TFELCHECK_TEXTUALUSERINTERFACE_HXX

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "TFEL/Check/PCLogger.hxx"

namespace tfel::check {

  //! \brief status of a test (`.check` file)
  enum class JobStatus { PENDING, RUNNING, SUCCESS, FAILURE };

  //! \brief status of a command of a test
  enum class CommandStatus { SUCCESS, FAILURE, SKIPPED };

  /*!
   * \brief text user interface (ncurses) used to display the execution of
   * the tests.
   *
   * The tests (tasks) are displayed as a list. Every task can be expanded
   * to display the results of its commands. The commands are hidden by
   * default. The status of the tasks and of the commands is displayed with
   * the standard colors of the terminal:
   *
   * - pending: white;
   * - running: cyan;
   * - success: green;
   * - failure: red;
   * - skipped: yellow.
   *
   * The interface is driven by a dedicated thread. If ncurses is not
   * available, every method is a no-op and `isAvailable` returns false.
   */
  struct TextualUserInterface {
    //! \brief a simple alias
    using size_type = std::size_t;
    /*!
     * \brief constructor
     * \param[in] m: maximum number of processes
     */
    explicit TextualUserInterface(const size_type);
    //! \brief destructor
    ~TextualUserInterface();
    /*!
     * \brief \return true if the text user interface is available, i.e. if
     * tfel-check has been compiled with the support of ncurses
     */
    [[nodiscard]] static bool isAvailable();
    /*!
     * \brief initialize the ncurses screen
     * \return true if the screen has been successfully initialized
     */
    bool init();
    //! \brief start the thread which draws the interface
    void start();
    /*!
     * \brief add a new test (pending)
     * \param[in] p: path of the `.check` file
     * \param[in] n: number of processes used by the test
     */
    void addJob(const std::string&, const size_type);
    /*!
     * \brief notify that a test has started
     * \param[in] i: index of the test
     */
    void jobStarted(const size_type);
    /*!
     * \brief notify that a test has terminated
     * \param[in] i: index of the test
     * \param[in] s: true if the test succeeded
     */
    void jobFinished(const size_type, const bool);
    /*!
     * \brief return a log driver which forwards the results of the commands
     * to the interface
     * \param[in] i: index of the test
     */
    PCLogger::Driver makeCommandDriver(const size_type);
    /*!
     * \brief notify that a command of a test has been terminated
     * \param[in] i: index of the test
     * \param[in] t: title of the command
     * \param[in] s: status of the command
     */
    void addCommandResult(const size_type,
                          const std::string&,
                          const CommandStatus);
    //! \brief notify that the execution of the tests has terminated
    void executionTerminated();
    /*!
     * \brief wait until the user quits the interface
     */
    void wait();
    //! \return the number of tests
    [[nodiscard]] size_type getNumberOfJobs() const;
    //! \return the number of tests which failed
    [[nodiscard]] size_type getNumberOfFailedJobs() const;

   private:
    //! \brief description of a command of a test
    struct Command {
      //! \brief title of the command
      std::string title;
      //! \brief status of the command
      CommandStatus status = CommandStatus::SUCCESS;
    };
    //! \brief description of a test
    struct Job {
      //! \brief path of the `.check` file
      std::string path;
      //! \brief number of processes used by the test
      size_type processes = 1;
      //! \brief status of the test
      JobStatus status = JobStatus::PENDING;
      //! \brief start time of the test
      std::chrono::steady_clock::time_point started_at;
      //! \brief measured duration of the test, in seconds
      double duration = 0;
      //! \brief are the commands displayed?
      bool expanded = false;
      //! \brief list of commands
      std::vector<Command> commands;
    };
    //! \brief main loop of the interface thread
    void loop();
    //! \brief treat the pending input keys
    void treatInput();
    //! \brief draw the interface
    void redraw();

    //! \brief maximum number of processes
    const size_type max_processes;
    //! \brief start time of the execution
    std::chrono::steady_clock::time_point start_time;
    //! \brief list of tests
    std::vector<Job> jobs;
    //! \brief index of the selected test
    size_type selection = 0;
    //! \brief index of the first displayed test
    size_type offset = 0;
    //! \brief has the user quit the interface?
    std::atomic<bool> quit = false;
    //! \brief number of tests which failed
    size_type number_of_failed_jobs = 0;
    //! \brief has the execution terminated?
    bool execution_terminated = false;
    //! \brief synchronization of the model
    mutable std::mutex model_mutex;
    //! \brief notification of the model changes
    std::condition_variable model_cv;
    //! \brief thread which draws the interface
    std::thread ui_thread;
    //! \brief synchronization of the end of the interface thread
    std::mutex ui_done_mutex;
    //! \brief notification of the end of the interface thread
    std::condition_variable ui_done_cv;
    //! \brief has the interface thread terminated?
    bool ui_done = false;
  };  // end of struct TextualUserInterface

}  // end of namespace tfel::check

#endif /* LIB_TFELCHECK_TEXTUALUSERINTERFACE_HXX */
