/*!
 * \file   tfel-check/src/tfel-check.cxx
 * \brief
 * \author Thomas Helfer
 * \date 28/01/2008
 * \copyright Copyright (C) 2006-2025 CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <map>
#include <mutex>
#include <thread>
#include <vector>
#include <string>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <fstream>
#include <sstream>
#include <cstring>
#include <cstdlib>
#include <climits>
#include <stdexcept>
#include <iterator>
#include <algorithm>
#include <iostream>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <optional>
#include <utility>
#include <unistd.h>
#include <libgen.h>
#include <sys/stat.h>

#include "TFEL/Raise.hxx"
#include "TFEL/Config/GetInstallPath.hxx"
#include "TFEL/Config/Substitutions.hxx"
#include "TFEL/Utilities/ArgumentParserBase.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "TFEL/System/System.hxx"
#include "TFEL/System/RecursiveFind.hxx"
#include "TFEL/System/ThreadPool.hxx"
#include "TFEL/Utilities/TerminalColors.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#include "MFront/InitDSLs.hxx"
#include "MFront/InitInterfaces.hxx"
#include "MFront/MaterialPropertyInterfaceFactory.hxx"
#include "MFront/BehaviourInterfaceFactory.hxx"
#include "MFront/ModelInterfaceFactory.hxx"
#include "TFEL/Check/ConfigurationManager.hxx"
#include "TFEL/Check/TestLauncher.hxx"
#include "TFEL/Check/PCLogger.hxx"
#include "TFEL/Check/PCTextDriver.hxx"
#include "TFEL/Check/PCJUnitDriver.hxx"
#include "TFEL/Check/TextualUserInterface.hxx"

std::mutex log_synchronization;

namespace tfel::check {

  /*!
   * \brief parse a user defined configuration file
   * \param[out] c: configuration manager
   * \param[in] f: configuration files given by the user
   */
  static void parseConfigFiles(ConfigurationManager& c) {
    const auto s = tfel::system::dirSeparator();
    std::regex re("tfel-check.config", std::regex_constants::extended);
    const auto& files = tfel::system::recursiveFind(re, ".", false);
    for (const auto& d : files) {
      for (const auto& f : d.second) {
        parse(c.getConfigurationManager(d.first), d.first + s + f);
      }
    }  // end of parseConfigFile
  }

  static void declareTFELComponents(ConfigurationManager& c) {
    const auto& mpf = mfront::MaterialPropertyInterfaceFactory::
        getMaterialPropertyInterfaceFactory();
    const auto& bf =
        mfront::BehaviourInterfaceFactory::getBehaviourInterfaceFactory();
    const auto& mf = mfront::ModelInterfaceFactory::getModelInterfaceFactory();
#ifdef TFEL_PYTHON_BINDINGS
    c.addComponent("tfel::python");
    c.addComponent("mfront::python");
#endif
#ifdef TFEL_HAVE_MADNEX
    c.addComponent("tfel::madnex");
#endif
    // operating system
#if defined(__linux__)
    c.addComponent("tfel::operating_system::linux");
#elif defined(__APPLE__)
    c.addComponent("tfel::operating_system::macos");
#elif defined(_WIN32) || defined(_WIN64)
    c.addComponent("tfel::operating_system::windows");
#elif defined(__FreeBSD__)
    c.addComponent("tfel::operating_system::freebsd");
#endif
    // registring mfront interface
    for (const auto& i : mpf.getRegistredInterfaces()) {
      c.addComponent("mfront::material_property::" + i + "_interface");
    }
    for (const auto& i : bf.getRegistredInterfaces()) {
      c.addComponent("mfront::behaviour::" + i + "_interface");
    }
    for (const auto& i : mf.getRegistredInterfaces()) {
      c.addComponent("mfront::model::" + i + "_interface");
    }
#ifdef TFEL_CHECK_COMPONENTS
    for (const auto& co :
         tfel::utilities::tokenize(TFEL_CHECK_COMPONENTS, '@')) {
      c.addComponent(co);
    }
#endif /* TFEL_CHECK_COMPONENTS */
  }    // end of declareTFELComponents

  static void declareTFELSubstitutions(ConfigurationManager& c) {
    const auto s = tfel::system::dirSeparator();
    c.addSubstitution("@TFEL_INCLUDE_DIR@", getInstallPath() + s + "include",
                      false);
#ifdef _WIN32
    c.addSubstitution("@TFEL_LIBRARY_DIR@", getInstallPath() + s + "bin",
                      false);
#else
    c.addSubstitution("@TFEL_LIBRARY_DIR@", getInstallPath() + s + "lib",
                      false);
#endif
    for (const auto& [s1, s2] : tfel::config::getTFELDefaultSubstitutions()) {
      c.addSubstitution(s1, s2, false);
    }
  }  // end of declareTFELSubstitutions

  static void declareTFELExecutables(ConfigurationManager& c) {
    for (const std::string e : {"mfront", "mtest", "mfront-doc",
                                "mfm-test-generator", "mfront-query"}) {
      c.addSubstitution('@' + e + '@', tfel::getTFELExecutableName(e), false);
    }
#ifdef TFEL_PYTHON_EXECUTABLE
    c.addSubstitution("@python@", TFEL_PYTHON_EXECUTABLE, false);
#endif /* */
  }    // end of declareTFELExecutables

  namespace {

    /*!
     * \brief normalize a path so that paths pointing to the same file are
     * equal.
     * \param[in] p: path to be normalized
     * \return the normalized path
     *
     * The directory separators are replaced by slashes, the empty and the
     * current directory components are removed and the trailing separators
     * are dropped.
     */
    static std::string normalizePath(const std::string& p) {
      const auto s = tfel::system::dirSeparator();
      auto result = std::string{};
      auto component = std::string{};
      const auto flush = [&result, &component] {
        if ((component.empty()) || (component == ".")) {
          component.clear();
          return;
        }
        if (!result.empty()) {
          result += '/';
        }
        result += component;
        component.clear();
      };
      for (const auto c : p) {
        if ((c == '/') || (c == s)) {
          flush();
        } else {
          component += c;
        }
      }
      flush();
      return result;
    }  // end of normalizePath

    /*!
     * \brief structure describing a task to be run by the scheduler
     */
    struct Task {
      //! \brief index in the list of tasks, used to store the measured duration
      std::size_t index = 0;
      //! \brief directory containing the test file
      std::string directory;
      //! \brief name of the test file
      std::string file;
      //! \brief number of processes used by the task
      std::size_t processes = 1;
      /*!
       * \brief a priori duration of the task, in seconds.
       *
       * The task with the longest a priori duration is run first among the
       * tasks which fit in the remaining number of processes.
       */
      double priority = 0;
    };

    /*!
     * \brief return the path of the `.check` file associated to a task
     * \param[in] t: task
     * \return the path of the `.check` file, relative to the current
     * directory
     */
    static std::string getTaskPath(const Task& t) {
      if (t.directory.empty()) {
        return t.file;
      }
      return t.directory + '/' + t.file;
    }  // end of getTaskPath

    /*!
     * \brief parse a priority file
     * \param[in] f: path to the priority file
     * \return the map which stores the a priori duration of the tests,
     * indexed by the normalized path of the `.check` files
     *
     * Each line of the file must contain the path of a `.check` file,
     * relative to the current directory, followed by the a priori duration
     * of the test, in seconds. The lines which can't be parsed and the
     * lines declaring files which do not exist are ignored and a warning
     * is emitted.
     */
    static std::map<std::string, double> parsePriorityFile(
        const std::string& f) {
      auto file = std::ifstream(f);
      if (!file.good()) {
        tfel::raise("parsePriorityFile: can't open priority file '" + f + "'");
      }
      auto result = std::map<std::string, double>{};
      auto line = std::string{};
      auto line_number = 0;
      const auto warn = [&f, &line_number](const std::string& m) {
        std::cerr << f << ':' << line_number << ": warning: " << m << '\n';
      };
      const auto trim = [](std::string& s) {
        const auto rtrim = s.find_last_not_of(" \t\r\f\v");
        if (rtrim == std::string::npos) {
          s.clear();
        } else {
          s.erase(rtrim + 1);
        }
        const auto ltrim = s.find_first_not_of(" \t\r\f\v");
        if (ltrim != std::string::npos) {
          s.erase(0, ltrim);
        }
      };
      while (std::getline(file, line)) {
        ++line_number;
        trim(line);
        if (line.empty()) {
          continue;
        }
        const auto pos = line.find_first_of(" \t");
        if (pos == std::string::npos) {
          warn("expected a duration after the path of the `.check` file");
          continue;
        }
        const auto path = line.substr(0, pos);
        auto duration = std::string(line, pos);
        trim(duration);
        auto value = 0.0;
        auto parsed = std::size_t{};
        try {
          value = std::stod(duration, &parsed);
        } catch (std::exception&) {
          value = -1;
        }
        if ((parsed != duration.size()) || !(value >= 0) ||
            (!std::isfinite(value))) {
          warn("invalid duration '" + duration + "'");
          continue;
        }
        struct stat file_info;
        if (::stat(path.c_str(), &file_info) == -1) {
          warn("'" + path + "' does not exist");
          continue;
        }
        const auto key = normalizePath(path);
        if (!result.insert({key, value}).second) {
          warn("'" + path + "' is multiply declared");
        }
      }
      return result;
    }  // end of parsePriorityFile

    /*!
     * \brief structure in charge of running tasks, with a limited number of
     * simultaneous tasks and a limited number of simultaneous processes.
     *
     * A task is run only if the number of processes used by the running tasks
     * plus the number of processes required by the task is not greater than
     * the maximum number of processes, else another task is selected. Among
     * the tasks which fit in the remaining number of processes, the task
     * with the longest a priori duration is run first. If no task is running
     * and that no task fits in the remaining number of processes, the first
     * pending task is run anyway. This can only occur if a task requires more
     * processes than the maximum number of processes.
     */
    struct TaskScheduler {
      //! \brief a simple alias
      using size_type = std::size_t;
      /*!
       * \brief constructor
       * \param[in] n: maximum number of simultaneous tasks
       * \param[in] m: maximum number of simultaneous processes
       * \param[in] f: function in charge of running a task
       */
      TaskScheduler(const size_type,
                    const size_type,
                    std::function<bool(const Task&)>);
      /*!
       * \brief add a new task
       * \param[in] d: directory containing the test file
       * \param[in] f: name of the test file
       * \param[in] p: number of processes used by the task
       * \param[in] priority: a priori duration of the task, in seconds
       */
      void addTask(const std::string&,
                   const std::string&,
                   const size_type,
                   const double);
      /*!
       * \brief run all the tasks and wait for their termination
       * \return the exit status (EXIT_SUCCESS or EXIT_FAILURE)
       */
      int execute();
      /*!
       * \brief \return the measured duration of the tasks, in seconds, in the
       * order the tasks have been added
       */
      [[nodiscard]] const std::vector<double>& getDurations() const;
      //! \brief destructor
      ~TaskScheduler();

     public:
      /*!
       * \brief measured duration of the tasks, in seconds, indexed by the
       * index of the task
       */
      std::vector<double> durations;

     private:
      //! \brief maximum number of simultaneous tasks
      const size_type ntasks;
      //! \brief maximum number of simultaneous processes
      const size_type max_processes;
      //! \brief function in charge of running a task
      std::function<bool(const Task&)> func;
      //! \brief list of tasks to be run
      std::vector<Task> tasks;
    };

    TaskScheduler::TaskScheduler(const size_type n,
                                 const size_type m,
                                 std::function<bool(const Task&)> f)
        : ntasks(n), max_processes(m), func(std::move(f)) {
      raise_if((n == 0) || (m == 0),
               "TaskScheduler::TaskScheduler: invalid number of tasks or "
               "invalid maximum number of processes");
    }  // end of TaskScheduler::TaskScheduler

    void TaskScheduler::addTask(const std::string& d,
                                const std::string& f,
                                const size_type p,
                                const double priority) {
      this->tasks.push_back(Task{this->tasks.size(), d, f, p, priority});
    }  // end of TaskScheduler::addTask

    const std::vector<double>& TaskScheduler::getDurations() const {
      return this->durations;
    }  // end of TaskScheduler::getDurations

    int TaskScheduler::execute() {
      auto pending = this->tasks;
      auto futures =
          std::vector<std::future<tfel::system::ThreadedTaskResult<bool>>>{};
      auto threads = std::vector<std::thread>{};
      auto used_processes = std::size_t{0};
      auto running_tasks = std::size_t{0};
      auto done_tasks = std::size_t{0};
      auto m = std::mutex{};
      auto c = std::condition_variable{};
      this->durations.resize(this->tasks.size());
      while (done_tasks < this->tasks.size()) {
        // starting the tasks that fit in the remaining number of processes
        for (;;) {
          if (running_tasks == this->ntasks) {
            break;
          }
          // selecting the task with the longest a priori duration among the
          // tasks which fit in the remaining number of processes. The first
          // task is selected if several tasks have the same a priori duration
          auto it = pending.end();
          auto priority = 0.0;
          for (auto q = pending.begin(); q != pending.end(); ++q) {
            if ((*q).processes + used_processes <= this->max_processes) {
              if ((it == pending.end()) || ((*q).priority > priority)) {
                it = q;
                priority = (*q).priority;
              }
            }
          }
          if (it == pending.end()) {
            // no task fits in the remaining number of processes: if no task
            // is running, the first pending task is run anyway to avoid a
            // deadlock
            if ((running_tasks == 0) && (!pending.empty())) {
              it = pending.begin();
            } else {
              break;
            }
          }
          const auto t = *it;
          pending.erase(it);
          used_processes += t.processes;
          ++running_tasks;
          auto task = std::make_shared<
              std::packaged_task<tfel::system::ThreadedTaskResult<bool>()>>(
              [f = this->func, t] {
                auto r = tfel::system::ThreadedTaskResult<bool>{};
                try {
                  r = f(t);
                } catch (...) {
                  r.setException(std::current_exception());
                }
                return r;
              });
          futures.push_back(task->get_future());
          threads.emplace_back([task, t, &used_processes, &running_tasks,
                                &done_tasks, &m, &c,
                                &durations = this->durations] {
            const auto start = std::chrono::steady_clock::now();
            (*task)();
            const auto stop = std::chrono::steady_clock::now();
            {
              std::lock_guard<std::mutex> guard(m);
              used_processes -= t.processes;
              --running_tasks;
              ++done_tasks;
            }
            durations[t.index] =
                std::chrono::duration<double>(stop - start).count();
            c.notify_one();
          });
        }
        // waiting for a task to terminate
        {
          std::unique_lock<std::mutex> guard(m);
          const auto r = running_tasks;
          c.wait(guard, [this, &running_tasks, &done_tasks, r] {
            return (running_tasks != r) || (done_tasks == this->tasks.size());
          });
        }
      }
      // joining the threads
      for (auto& t : threads) {
        t.join();
      }
      // checking the output values of all tasks
      auto status = EXIT_SUCCESS;
      for (auto& f : futures) {
        auto r = f.get();
        if (!r) {
          status = EXIT_FAILURE;
        } else {
          if (!(*r)) {
            status = EXIT_FAILURE;
          }
        }
      }
      return status;
    }  // end of TaskScheduler::execute

    TaskScheduler::~TaskScheduler() = default;

  }  // end of anonymous namespace

  /*!
   * \brief main entry point
   */
  struct TFELCheck : tfel::utilities::ArgumentParserBase<TFELCheck> {
    /*!
     * \param[in] argc: number of command line arguments
     * \param[in] argv: command line arguments
     */
    TFELCheck(const int, const char* const* const);
    /*!
     * \brief loop over the *.check files
     */
    int execute();
    //! desctructor
    ~TFELCheck() override;

   protected:
    /*!
     * \brief method called while parsing unregistred command line
     * arguments.
     */
    void treatUnknownArgument() override;
    //! \return the current version of `tfel-check`
    [[nodiscard]] std::string getVersionDescription() const override;
    //! \return the description of the usage of `tfel-check`
    [[nodiscard]] std::string getUsageDescription() const override;
    //! \brief treat a substituion pattern
    bool treatSubstitution();
    //! \brief register call backs associated to command line arguments
    void registerArgumentCallBacks();
    //! \brief configuration manager
    ConfigurationManager configurations;
    //! \brief list of configuration files
    std::vector<std::string> configFiles;
    //! list of input files
    std::vector<std::string> inputs;
    //! \brief number of parallel jobs
    tfel::system::ThreadPool::size_type njobs = 1;
    /*!
     * \brief maximum number of processes that can be used simultaneously
     * (number of jobs by default)
     */
    std::optional<tfel::system::ThreadPool::size_type>
        maximum_number_of_processes;
    /*!
     * \brief boolean stating if the maximum number of processes can be
     * exceeded
     */
    bool allow_over_subscription = false;
    /*!
     * \brief path to the priority file, which stores the a priori duration
     * of the tests (if given by the user)
     */
    std::optional<std::string> priority_file;
    /*!
     * \brief path of the priority file to be generated from the current
     * execution (if requested by the user)
     */
    std::optional<std::string> generated_priority_file;
    /*!
     * \brief boolean stating if a text user interface (ncurses) shall be
     * used to display the execution of the tests
     */
    bool use_tui = false;
    /*!
     * \brief boolean stating if the number of jobs allowed shall be lesser
     * than the number of cores
     */
    bool discard_jobs_limit = false;
    /*!
     * \brief boolean stating that terminal colors shall be used for the
     * terminal output (std::cout)
     */
    bool use_terminal_colors = true;
    /*!
     * \brief boolean stating that the terminal output (std::cout) shall be
     * synchronized
     */
    bool synchronize_terminal_output = false;
  };  // end of struct TFELCheck

  bool TFELCheck::treatSubstitution() {
    const auto& an = this->currentArgument->as_string();
    if (an.back() != '@') {
      return false;
    }
    const auto& o = this->currentArgument->getOption();
    if (o.empty()) {
      return false;
    }
#ifdef _WIN32
    const auto s1 = starts_with(an, "/@") ? an.substr(1) : an.substr(2);
#else  /* _WIN32 */
    const auto s1 = an.substr(2);
#endif /* _WIN32 */
    if (std::count(s1.begin(), s1.end(), '@') != 2) {
      tfel::raise("bad substitution pattern '" + s1 + "'");
    }
    if (s1.empty()) {
      return false;
    }
    this->configurations.addSubstitution(s1, o);
    return true;
  }  // end of TFELCheck::treatSubstitution

  void TFELCheck::treatUnknownArgument() {
    using tfel::utilities::starts_with;
    const auto& an = this->currentArgument->as_string();
#ifdef _WIN32
    if (starts_with(an, "--@") || starts_with(an, "/@")) {
#else  /* _WIN32 */
    if (starts_with(an, "--@")) {
#endif /* _WIN32 */
      if (this->treatSubstitution()) {
        return;
      }
    }
    if (an[0] == '-') {
      ArgumentParserBase<TFELCheck>::treatUnknownArgument();
      return;
    }
    this->inputs.push_back(an);
  }  // end of TFELCheck::treatUnknownArgument

  void TFELCheck::registerArgumentCallBacks() {
    auto declare2 = [this](const char* const n, const char* const a,
                           const CallBack& c) {
      this->registerCallBack(n, a, c);
    };
    auto read_boolean_value = [this](const char* const m) {
      const auto& opt = this->currentArgument->getOption();
      if (opt == "true") {
        return true;
      } else if (opt != "false") {
        std::cerr << "invalid option '" << opt << "' passed to '" << m << "', "
                  << "expected 'true' or 'false'.\n";
        std::exit(EXIT_FAILURE);
      }
      return false;
    };
    declare2(
        "--jobs", "-j",
        CallBack(
            "specifies the number of jobs (commands) to run simultaneously",
            [this] {
              const auto& o = this->currentArgument->getOption();
              if (o.empty()) {
                const auto processor_count =
                    std::thread::hardware_concurrency();
                if (processor_count == 0) {
                  std::cerr << "unable to determine the number of cores and no "
                            << "value passed to '--jobs'\n";
                  std::exit(EXIT_FAILURE);
                }
                this->njobs = processor_count;
                return;
              }
              auto pos = std::size_t{};
              try {
                this->njobs = std::stoul(o, &pos);
              } catch (std::exception&) {
                std::cerr << "invalid value '" << o << "' passed to '--jobs'\n";
                std::exit(EXIT_FAILURE);
              }
              // std::stoul accepts negative values
              if ((o[0] == '-') || (pos != o.size()) || (this->njobs == 0)) {
                std::cerr << "invalid value '" << o << "' passed to '--jobs'\n";
                std::exit(EXIT_FAILURE);
              }
            },
            true));
    declare2("--maximum-number-of-processes", "-m",
             CallBack(
                 "specifies the maximum number of processes that can be used "
                 "simultaneously (number of jobs by default)",
                 [this] {
                   const auto& o = this->currentArgument->getOption();
                   auto pos = std::size_t{};
                   auto v = std::size_t{};
                   try {
                     v = std::stoul(o, &pos);
                   } catch (std::exception&) {
                     std::cerr << "invalid value '" << o << "' passed to "
                               << "'--maximum-number-of-processes'\n";
                     std::exit(EXIT_FAILURE);
                   }
                   // std::stoul accepts negative values
                   if ((o[0] == '-') || (pos != o.size()) || (v == 0)) {
                     std::cerr << "invalid value '" << o << "' passed to "
                               << "'--maximum-number-of-processes'\n";
                     std::exit(EXIT_FAILURE);
                   }
                   this->maximum_number_of_processes = v;
                 },
                 true));
    declare2("--config", "-c",
             CallBack(
                 "add a configuration file",
                 [this] {
                   const auto f = this->currentArgument->getOption();
                   parse(this->configurations, f);
                 },
                 true));
    this->registerCallBack(
        "--no-terminate-handler",
        CallBack(
            "don't set a terminate handler", []() noexcept {}, false));
    this->registerCallBack(
        "--clean-up", CallBack(
                          "clean generated files and directories listed by "
                          "the @CleanFiles and @CleanDirectories keywords in "
                          "case of success (true by default).",
                          [this, read_boolean_value] {
                            const auto b = read_boolean_value("--clean-up");
                            this->configurations.setCleanUp(b);
                          },
                          true));
    this->registerCallBack(
        "--discard-clean-up-on-failure",
        CallBack(
            "don't clean generated files and directories listed by "
            "the @CleanFiles and @CleanDirectories keywords in case of "
            "failure (true by default).",
            [this, read_boolean_value] {
              const auto b =
                  read_boolean_value("--discard-clean-up-on-failure");
              this->configurations.discardCleanUpOnFailure(b);
            },
            true));
    this->registerCallBack(
        "--synchronize-terminal-output",
        CallBack(
            "synchronize the terminal output in parallel (false by default). "
            "If synchronized, the results of each `.check` file is diplayed "
            "after its full completion.",
            [this, read_boolean_value] {
              this->synchronize_terminal_output =
                  read_boolean_value("--synchronize-terminal-output");
            },
            true));
    this->registerCallBack(
        "--use-terminal-colors",
        CallBack(
            "use terminal colors for terminal output (std::cout).",
            [this, read_boolean_value] {
              this->use_terminal_colors =
                  read_boolean_value("--use-terminal-colors");
            },
            true));
    this->registerCallBack(
        "--discard-commands-failure",
        CallBack(
            "discard command's failure if comparisons are ok (default "
            "behaviour). If no comparisons is declared, command's failure is "
            "never ignored.",
            [this, read_boolean_value] {
              const auto b = read_boolean_value("--discard-commands-failure");
              this->configurations.setDiscardCommandsFailure(b);
            },
            true));
    this->registerCallBack(
        "--discard-jobs-limit",
        CallBack(
            "disable test on the number of jobs allowed to run simultaneously.",
            [this, read_boolean_value] {
              this->discard_jobs_limit =
                  read_boolean_value("--discard-jobs-limit");
            },
            true));
    this->registerCallBack(
        "--allow-over-subscription",
        CallBack(
            "allow the maximum number of processes to be exceeded. Tests "
            "requiring more processes than the maximum number of processes "
            "are rejected by default (false by default).",
            [this, read_boolean_value] {
              const auto b = read_boolean_value("--allow-over-subscription");
              this->allow_over_subscription = b;
            },
            true));
    this->registerCallBack(
        "--priority-file",
        CallBack(
            "read the a priori duration of the tests from the given file. "
            "Each line of the file must contain the path of a `.check` file, "
            "relative to the current directory, followed by the a priori "
            "duration of the test, in seconds. Among the tests which fit in "
            "the remaining number of processes, the test with the longest "
            "a priori duration is run first.",
            [this] {
              this->priority_file = this->currentArgument->getOption();
            },
            true));
    this->registerCallBack(
        "--generate-priority-file",
        CallBack(
            "generate a priority file from the current execution. Each line "
            "of the generated file contains the path of a `.check` file, "
            "relative to the current directory, followed by the measured "
            "duration of the test, in seconds.",
            [this] {
              this->generated_priority_file =
                  this->currentArgument->getOption();
            },
            true));
    this->registerCallBack(
        "--tui",
        CallBack(
            "use a text user interface (ncurses) to display the execution of "
            "the tests (false by default). The status of the tests and of "
            "their commands is displayed with the standard colors of the "
            "terminal. The commands of a test are hidden and can be displayed "
            "with the 'enter' or 'space' keys. This option is discarded if "
            "ncurses is not available or if the standard output is not a "
            "terminal.",
            [this, read_boolean_value] {
              const auto b = read_boolean_value("--tui");
              this->use_tui = b;
            },
            true));
    this->registerCallBack(
        "--list-default-components",
        CallBack(
            "list all default components",
            [this] {
              auto global_configuration =
                  this->configurations.getConfiguration("");
              for (const auto& c : global_configuration.available_components) {
                std::cout << "- " << c << '\n';
              }
              std::exit(EXIT_SUCCESS);
            },
            false));
    this->registerCallBack(
        "--list-default-substitutions",
        CallBack(
            "list all default substitutions",
            [this] {
              auto global_configuration =
                  this->configurations.getConfiguration("");
              for (const auto& [k, v] : global_configuration.substitutions) {
                std::cout << "- '" << k << "': '" << v << "'\n";
              }
              std::exit(EXIT_SUCCESS);
            },
            false));
  }  // end of TFELCheck::registerArgumentCallBacks

  std::string TFELCheck::getVersionDescription() const { return VERSION; }

  std::string TFELCheck::getUsageDescription() const {
    return "Usage: " + this->programName + " [options] [files]";
  }

  TFELCheck::TFELCheck(const int argc, const char* const* const argv) {
    parseConfigFiles(this->configurations);
    declareTFELComponents(this->configurations);
    declareTFELSubstitutions(this->configurations);
    this->setArguments(argc, argv);
    // '-j' without value is treated as '--jobs' without value, since the
    // argument parser requires a value after an alias
    for (auto p = this->args.begin(); p != this->args.end(); ++p) {
      const auto next = std::next(p);
      if ((p->as_string() == "-j") &&
          ((next == this->args.end()) || (next->as_string()[0] == '-'))) {
        p->as_string() = "--jobs";
      }
    }
    this->registerArgumentCallBacks();
    this->parseArguments();
    //
    if (!this->maximum_number_of_processes.has_value()) {
      this->maximum_number_of_processes = this->njobs;
    }
    if (!this->discard_jobs_limit) {
      const auto processor_count = std::thread::hardware_concurrency();
      if (processor_count != 0) {
        if (this->njobs > processor_count) {
          std::cerr
              << "the number of jobs is greater than the number of "
              << "available cores. This is not supported by default. Use "
              << "the '--discard-jobs-limit' option to discard this check\n";
          std::exit(EXIT_FAILURE);
        }
        if ((*this->maximum_number_of_processes) > processor_count) {
          std::cerr
              << "the maximum number of processes is greater than the number "
              << "of available cores. This is not supported by default. Use "
              << "the '--discard-jobs-limit' option to discard this check\n";
          std::exit(EXIT_FAILURE);
        }
      }
    }
    // this is done after argument parsing to allow the user to modify default
    // executables' names
    declareTFELExecutables(this->configurations);
  }  // end of TFELCheck::TFELCheck

  int TFELCheck::execute() {
    using namespace std;
    // reading the a priori durations of the tests
    auto priorities = std::map<std::string, double>{};
    if (this->priority_file.has_value()) {
      priorities = parsePriorityFile(*this->priority_file);
    }
    // collecting the tasks
    auto tasks = std::vector<Task>{};
    if (this->inputs.empty()) {
      std::regex re(".+\\.check", std::regex_constants::extended);
      const auto& files = tfel::system::recursiveFind(re, ".", false);
      for (const auto& d : files) {
        for (const auto& f : d.second) {
          tasks.push_back(Task{0, d.first, f,
                               TestLauncher::getNumberOfProcesses(d.first, f)});
        }
      }
    } else {
      // some tests on the input files
      for (const auto& i : this->inputs) {
        struct stat file_info;
        if (::stat(i.c_str(), &file_info) == -1) {
          std::cerr << "can't get information on input  '" + i + "'\n";
          std::cerr << "Aborting\n";
          std::exit(EXIT_FAILURE);
        }
        if (!S_ISREG(file_info.st_mode)) {
          std::cerr << "input  '" + i + "' is not a regular file\n";
          std::cerr << "Aborting\n";
          std::exit(EXIT_FAILURE);
        }
      }
      // collecting the input files
      for (const auto& i : this->inputs) {
        const auto path = strdup(i.c_str());
        const auto path2 = strdup(path);
        const auto d = std::string(::dirname(path));
        const auto f = std::string(::basename(path2));
        ::free(path);
        ::free(path2);
        tasks.push_back(
            Task{0, d, f, TestLauncher::getNumberOfProcesses(d, f)});
      }
    }
    // fetching the a priori durations of the tasks
    if (this->priority_file.has_value()) {
      for (auto& t : tasks) {
        const auto p = priorities.find(normalizePath(getTaskPath(t)));
        if (p == priorities.end()) {
          std::cerr << "warning: '" << getTaskPath(t)
                    << "' is not listed in the priority file '"
                    << (*this->priority_file) << "'\n";
        } else {
          t.priority = p->second;
        }
      }
    }
    // checking that all tasks can be run within the maximum number of
    // processes
    if (!this->allow_over_subscription) {
      auto offenders = std::vector<std::pair<std::string, std::size_t>>{};
      for (const auto& t : tasks) {
        if (t.processes > (*this->maximum_number_of_processes)) {
          offenders.push_back({t.directory + '/' + t.file, t.processes});
        }
      }
      if (!offenders.empty()) {
        std::cerr << "the following tests require more processes than the "
                  << "maximum number of processes ("
                  << (*this->maximum_number_of_processes) << "):\n";
        for (const auto& o : offenders) {
          std::cerr << "- '" << o.first << "' requires " << o.second
                    << " processes\n";
        }
        std::cerr << "Use '--allow-over-subscription=true' to run them "
                  << "anyway\n";
        std::exit(EXIT_FAILURE);
      }
    }
    // text user interface
    std::unique_ptr<TextualUserInterface> tui;
    if (this->use_tui) {
      if (!TextualUserInterface::isAvailable()) {
        std::cerr << "warning: the text user interface requires ncurses, "
                  << "which is not available\n";
      } else if (!::isatty(::fileno(stdout))) {
        std::cerr << "warning: the text user interface requires a terminal\n";
      } else {
        auto t = std::make_unique<TextualUserInterface>(*this->maximum_number_of_processes);
        if (t->init()) {
          tui = std::move(t);
        } else {
          std::cerr << "warning: unable to initialize the text user "
                    << "interface\n";
        }
      }
    }
    if (tui != nullptr) {
      for (const auto& t : tasks) {
        tui->addJob(getTaskPath(t), t.processes);
      }
      tui->start();
    }
    auto log_file = std::ofstream("tfel-check.log");
    if (!log_file.good()) {
      std::cerr << "can't open file 'tfel-check.log'\n";
      std::exit(EXIT_FAILURE);
    }
    auto exe = [this, &log_file, tui = tui.get()](const Task& task) {
      using namespace tfel::system;
      const auto& d = task.directory;
      const auto& f = task.file;
      const auto cpath = systemCall::getCurrentWorkingDirectory();
      const auto path = systemCall::getAbsolutePath(d);
      // store the output of the given process that will be saved in
      // tfel-check.log, without terminal colors
      std::ostringstream output;
      // store the synchronized terminal output
      std::ostringstream terminal_output;
      auto log = PCLogger(std::make_shared<PCTextDriver>(output, false));
      if (tui != nullptr) {
        // the terminal output is replaced by the text user interface, which
        // displays the results of the commands
        log.addDriver(tui->makeCommandDriver(task.index));
      } else if (this->synchronize_terminal_output) {
        log.addDriver(std::make_shared<PCTextDriver>(
            terminal_output, this->use_terminal_colors));
      } else {
        // this adds unsynchronized output to std::cout
        log.addDriver(
            std::make_shared<PCTextDriver>(this->use_terminal_colors));
      }
      log.addMessage("entering directory '" + path + "'");
      log.addMessage("* beginning of test '" + d + '/' + f + "'");
      const auto name = d + '/' + f;
      auto success = true;
      try {
        auto c = this->configurations.getConfiguration(d);
        c.log = log;
        c.directory = d;
        TestLauncher t(c, f);
        success = t.execute(c);
      } catch (std::exception& e) {
        log.addMessage("test failed : '" + f + "', reason:\n" + e.what());
        success = false;
      }
      log.addSimpleTestResult("* end of test '" + d + '/' + f + "'", success);
      log.addMessage("======");
      log.terminate();
      {
        std::lock_guard<std::mutex> guard(log_synchronization);
        log_file << output.str();
        if (this->synchronize_terminal_output) {
          std::cout << terminal_output.str();
        }
      }
      return success;
    };
    // running the tasks
    TaskScheduler scheduler(this->njobs, (*this->maximum_number_of_processes),
                            [exe, tui = tui.get()](const Task& t) {
                              if (tui != nullptr) {
                                tui->jobStarted(t.index);
                              }
                              const auto r = exe(t);
                              if (tui != nullptr) {
                                tui->jobFinished(t.index, r);
                              }
                              return r;
                            });
    for (const auto& t : tasks) {
      scheduler.addTask(t.directory, t.file, t.processes, t.priority);
    }
    const auto status = scheduler.execute();
    // generating the priority file
    if (this->generated_priority_file.has_value()) {
      auto file = std::ofstream(*this->generated_priority_file);
      if (!file.good()) {
        std::cerr << "can't open file '" << (*this->generated_priority_file)
                  << "'\n";
        std::exit(EXIT_FAILURE);
      }
      // the tasks are sorted by decreasing duration
      auto entries = std::vector<std::pair<std::string, double>>{};
      const auto& durations = scheduler.getDurations();
      for (std::size_t i = 0; i < tasks.size(); ++i) {
        entries.push_back({getTaskPath(tasks[i]), durations[i]});
      }
      std::stable_sort(
          entries.begin(), entries.end(),
          [](const auto& a, const auto& b) { return a.second > b.second; });
      for (const auto& e : entries) {
        file << e.first << ' ' << e.second << '\n';
      }
    }
    // shutting down the text user interface
    if (tui != nullptr) {
      tui->executionTerminated();
      tui->wait();
      std::cout << "tfel-check: " << tui->getNumberOfJobs() << " tests, "
                << tui->getNumberOfFailedJobs()
                << " failed. See 'tfel-check.log' and the '*.checklog' files "
                << "for details.\n";
    }
    return status;
  }

  TFELCheck::~TFELCheck() = default;

}  // end of namespace tfel::check

#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
[[noreturn]] static void tfel_check_terminate_handler() {
  if (auto pe = std::current_exception()) {
    // we have an exception
    try {
      std::rethrow_exception(pe);
    } catch (const std::exception& e) {
      // additional action
      std::cerr << e.what() << std::endl;
    } catch (...) {
      std::cerr << "unknown exception thrown" << std::endl;
    }
  }
  ::exit(EXIT_FAILURE);
}
#endif /* ! (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__) */

int main(const int argc, const char* const* const argv) {
#if !(defined _WIN32 || defined _WIN64 || defined __CYGWIN__)
  auto find = [argv, argc](const char* v) {
    for (const auto* a = argv; a != argv + argc; ++a) {
      if (::strcmp(*a, v) == 0) {
        return true;
      }
    }
    return false;
  };
  if (!find("--no-terminate-handler")) {
    std::set_terminate(tfel_check_terminate_handler);
  }
#endif /* ! (defined _WIN32 || defined _WIN64 ||defined __CYGWIN__)  */
  int r = EXIT_FAILURE;
#if not defined(__GLIBCXX__)
  try {
#endif /* not defined(__GLIBCXX__) */
    mfront::initDSLs();
    mfront::initInterfaces();
    tfel::check::TFELCheck check(argc, argv);
    r = check.execute();
#if not defined(__GLIBCXX__)
  } catch (std::exception& e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
  }
#endif /* not defined(__GLIBCXX__) */
  return r;
}  // end of main
