/*!
 * \file   tfel-check/src/TextualUserInterface.cxx
 * \brief  Implementation of the text user interface of `tfel-check`
 * \author Thomas Helfer
 * \date 15/12/2025
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include "TFEL/Check/TextualUserInterface.hxx"
#include <algorithm>
#include <iomanip>
#include <optional>
#include <sstream>
#include <utility>
#include "TFEL/Check/PCILogDriver.hxx"
#include "TFEL/Utilities/StringAlgorithms.hxx"
#ifdef TFEL_HAVE_NCURSES
#include <ncurses.h>
#endif

namespace tfel::check {

  namespace {

#ifdef TFEL_HAVE_NCURSES
    //! \brief indices of the color pairs used by the interface
    enum ColorPair {
      PENDING_PAIR = 1,
      RUNNING_PAIR = 2,
      SUCCESS_PAIR = 3,
      FAILURE_PAIR = 4,
      SKIPPED_PAIR = 5,
      CURRENT_PAIR = 6,
      PENDING_ON_CURRENT_PAIR = 7,
      RUNNING_ON_CURRENT_PAIR = 8,
      SUCCESS_ON_CURRENT_PAIR = 9,
      FAILURE_ON_CURRENT_PAIR = 10
    };

    /*!
     * \brief \return the ncurses attribute used to display the status of a
     * test
     * \param[in] s: status of the test
     * \param[in] selected: is the test displayed on the selected line? The
     * background of the status is then the one of the selected line
     */
    static int jobAttribute(const JobStatus s, const bool selected) {
      if (!has_colors()) {
        return 0;
      }
      switch (s) {
        case JobStatus::PENDING:
          return COLOR_PAIR((selected) ? PENDING_ON_CURRENT_PAIR
                                       : PENDING_PAIR);
        case JobStatus::RUNNING:
          return COLOR_PAIR((selected) ? RUNNING_ON_CURRENT_PAIR
                                       : RUNNING_PAIR);
        case JobStatus::SUCCESS:
          return COLOR_PAIR((selected) ? SUCCESS_ON_CURRENT_PAIR
                                       : SUCCESS_PAIR);
        case JobStatus::FAILURE:
          return COLOR_PAIR((selected) ? FAILURE_ON_CURRENT_PAIR
                                       : FAILURE_PAIR);
      }
      return 0;
    }  // end of jobAttribute

    /*!
     * \brief \return the ncurses attribute used to display the status of a
     * command
     */
    static int commandAttribute(const CommandStatus s) {
      if (!has_colors()) {
        return 0;
      }
      switch (s) {
        case CommandStatus::SUCCESS:
          return COLOR_PAIR(SUCCESS_PAIR);
        case CommandStatus::FAILURE:
          return COLOR_PAIR(FAILURE_PAIR);
        case CommandStatus::SKIPPED:
          return COLOR_PAIR(SKIPPED_PAIR);
      }
      return 0;
    }  // end of commandAttribute

    //! \brief \return the text used to display the status of a test
    static const char* jobStatusToString(const JobStatus s) {
      switch (s) {
        case JobStatus::PENDING:
          return "PENDING";
        case JobStatus::RUNNING:
          return "RUNNING";
        case JobStatus::SUCCESS:
          return "SUCCESS";
        case JobStatus::FAILURE:
          return "FAILED";
      }
      return "?";
    }  // end of jobStatusToString

    //! \brief \return the text used to display the status of a command
    static const char* commandStatusToString(const CommandStatus s) {
      switch (s) {
        case CommandStatus::SUCCESS:
          return "SUCCESS";
        case CommandStatus::FAILURE:
          return "FAILED";
        case CommandStatus::SKIPPED:
          return "SKIPPED";
      }
      return "?";
    }  // end of commandStatusToString

    /*!
     * \brief format a duration in seconds as a number of hours, minutes and
     * seconds
     * \param[in] s: duration in seconds
     */
    static std::string formatDuration(const double s) {
      auto h = static_cast<unsigned int>(s / 3600);
      auto m = static_cast<unsigned int>((s - h * 3600) / 60);
      auto sec = static_cast<unsigned int>(s - h * 3600 - m * 60);
      std::ostringstream os;
      if (h != 0) {
        os << h << ':';
      }
      os << std::setfill('0') << std::setw(2) << m << ':' << std::setw(2)
         << sec;
      return os.str();
    }  // end of formatDuration

    /*!
     * \brief truncate a string so that its length is not greater than a
     * given width. The end of the string is preserved
     * \param[in] s: string to be truncated
     * \param[in] w: maximum length of the returned string
     */
    static std::string truncate(const std::string& s, const std::size_t w) {
      if (s.size() <= w) {
        return s;
      }
      if (w <= 2) {
        return s.substr(0, w);
      }
      return ".." + s.substr(s.size() - w + 2);
    }  // end of truncate
#endif /* TFEL_HAVE_NCURSES */

    /*!
     * \brief remove the prefix prepended to the titles of the steps by
     * `TestLauncher`
     * \param[in] s: title
     */
    static std::string stripTestPrefix(const std::string& s) {
      if (tfel::utilities::starts_with(s, "** ")) {
        return s.substr(3);
      }
      return s;
    }  // end of stripTestPrefix

    /*!
     * \brief log driver which forwards the results of the commands of a test
     * to the interface
     */
    struct CommandDriver : public PCILogDriver {
      /*!
       * \brief constructor
       * \param[in] t: interface
       * \param[in] j: index of the test
       */
      CommandDriver(TextualUserInterface* t, const std::size_t j)
          : tui(t), job(j) {}
      //! \brief messages are ignored (the status of the test is managed by the
      //! scheduler)
      void addMessage(const std::string&) override {}
      //! \brief report that a command has been skipped
      void reportSkippedTest(const std::string& d) override {
        // only the results reported by `TestLauncher` are forwarded
        if (tfel::utilities::starts_with(d, "** ")) {
          this->tui->addCommandResult(this->job, stripTestPrefix(d),
                                      CommandStatus::SKIPPED);
        }
      }
      //! \brief forward the result of a command
      void addTestResult(const std::string& testname,
                         const std::string& step,
                         const std::string&,
                         float,
                         const bool success,
                         const std::string&) override {
        // only the simple results whose title is prefixed by "** " are
        // forwarded; other messages are ignored
        if (step.empty() && tfel::utilities::starts_with(testname, "** ")) {
          this->tui->addCommandResult(
              this->job, stripTestPrefix(testname),
              success ? CommandStatus::SUCCESS : CommandStatus::FAILURE);
        }
      }
      //! \brief pointer to the interface
      TextualUserInterface* const tui;
      //! \brief index of the test
      const std::size_t job;
    };  // end of struct CommandDriver

  }  // end of anonymous namespace

  TextualUserInterface::TextualUserInterface(const size_type m, const bool p)
      : max_processes(m), has_priorities(p) {}  // end of TextualUserInterface

  TextualUserInterface::~TextualUserInterface() {
    this->quit = true;
    this->model_cv.notify_all();
    if (this->ui_thread.joinable()) {
      this->ui_thread.join();
    }
  }  // end of TextualUserInterface

  bool TextualUserInterface::isAvailable() {
#ifdef TFEL_HAVE_NCURSES
    return true;
#else
    return false;
#endif
  }  // end of TextualUserInterface::isAvailable

  bool TextualUserInterface::init() {
#ifdef TFEL_HAVE_NCURSES
    if (initscr() == nullptr) {
      return false;
    }
    this->start_time = std::chrono::steady_clock::now();
    if (has_colors()) {
      start_color();
      init_pair(PENDING_PAIR, COLOR_WHITE, COLOR_BLACK);
      init_pair(RUNNING_PAIR, COLOR_CYAN, COLOR_BLACK);
      init_pair(SUCCESS_PAIR, COLOR_GREEN, COLOR_BLACK);
      init_pair(FAILURE_PAIR, COLOR_RED, COLOR_BLACK);
      init_pair(SKIPPED_PAIR, COLOR_YELLOW, COLOR_BLACK);
      // background of the selected test: dark grey on the terminals which
      // support 256 colors, dark blue otherwise. The colors of the status
      // are preserved on this background
      const auto background = (COLORS >= 256) ? 238 : COLOR_BLUE;
      init_pair(CURRENT_PAIR, COLOR_WHITE, background);
      init_pair(PENDING_ON_CURRENT_PAIR, COLOR_WHITE, background);
      init_pair(RUNNING_ON_CURRENT_PAIR, COLOR_CYAN, background);
      init_pair(SUCCESS_ON_CURRENT_PAIR, COLOR_GREEN, background);
      init_pair(FAILURE_ON_CURRENT_PAIR, COLOR_RED, background);
    }
    curs_set(0);
    cbreak();
    noecho();
    keypad(stdscr, true);
    nodelay(stdscr, true);
    return true;
#else
    return false;
#endif
  }  // end of TextualUserInterface::init

  void TextualUserInterface::start() {
#ifdef TFEL_HAVE_NCURSES
    this->ui_thread = std::thread([this] { this->loop(); });
#endif
  }  // end of TextualUserInterface::start

  void TextualUserInterface::addJob(const std::string& p,
                                    const size_type n,
                                    const double d) {
    {
      std::lock_guard<std::mutex> guard(this->model_mutex);
      auto j = Job{};
      j.path = p;
      j.processes = n;
      j.priority = d;
      this->jobs.push_back(std::move(j));
    }
    this->model_cv.notify_all();
  }  // end of TextualUserInterface::addJob

  void TextualUserInterface::jobStarted(const size_type i) {
    {
      std::lock_guard<std::mutex> guard(this->model_mutex);
      if (i < this->jobs.size()) {
        this->jobs[i].status = JobStatus::RUNNING;
        this->jobs[i].started_at = std::chrono::steady_clock::now();
      }
    }
    this->model_cv.notify_all();
  }  // end of TextualUserInterface::jobStarted

  void TextualUserInterface::jobFinished(const size_type i, const bool s) {
    {
      std::lock_guard<std::mutex> guard(this->model_mutex);
      if (i < this->jobs.size()) {
        auto& j = this->jobs[i];
        j.status = s ? JobStatus::SUCCESS : JobStatus::FAILURE;
        j.duration = std::chrono::duration<double>(
                         std::chrono::steady_clock::now() - j.started_at)
                         .count();
        if (!s) {
          ++this->number_of_failed_jobs;
        }
      }
    }
    this->model_cv.notify_all();
  }  // end of TextualUserInterface::jobFinished

  void TextualUserInterface::addCommandResult(const size_type i,
                                              const std::string& title,
                                              const CommandStatus s) {
    {
      std::lock_guard<std::mutex> guard(this->model_mutex);
      if (i < this->jobs.size()) {
        this->jobs[i].commands.push_back(Command{title, s});
      }
    }
    this->model_cv.notify_all();
  }  // end of TextualUserInterface::addCommandResult

  PCLogger::Driver TextualUserInterface::makeCommandDriver(const size_type i) {
    return std::make_shared<CommandDriver>(this, i);
  }  // end of TextualUserInterface::makeCommandDriver

  void TextualUserInterface::executionTerminated() {
    {
      std::lock_guard<std::mutex> guard(this->model_mutex);
      this->execution_terminated = true;
    }
    this->model_cv.notify_all();
  }  // end of TextualUserInterface::executionTerminated

  void TextualUserInterface::wait() {
    if (!this->ui_thread.joinable()) {
      return;
    }
    std::unique_lock<std::mutex> guard(this->ui_done_mutex);
    this->ui_done_cv.wait(guard, [this] { return this->ui_done; });
  }  // end of TextualUserInterface::wait

  TextualUserInterface::size_type TextualUserInterface::getNumberOfJobs()
      const {
    std::lock_guard<std::mutex> guard(this->model_mutex);
    return this->jobs.size();
  }  // end of TextualUserInterface::getNumberOfJobs

  TextualUserInterface::size_type TextualUserInterface::getNumberOfFailedJobs()
      const {
    std::lock_guard<std::mutex> guard(this->model_mutex);
    return this->number_of_failed_jobs;
  }  // end of TextualUserInterface::getNumberOfFailedJobs

  void TextualUserInterface::loop() {
#ifdef TFEL_HAVE_NCURSES
    while (!this->quit) {
      this->treatInput();
      this->redraw();
      {
        std::unique_lock<std::mutex> guard(this->model_mutex);
        this->model_cv.wait_for(guard, std::chrono::milliseconds(200));
      }
    }
    endwin();
#endif /* TFEL_HAVE_NCURSES */
    {
      std::lock_guard<std::mutex> guard(this->ui_done_mutex);
      this->ui_done = true;
    }
    this->ui_done_cv.notify_all();
  }  // end of TextualUserInterface::loop

  void TextualUserInterface::treatInput() {
#ifdef TFEL_HAVE_NCURSES
    for (;;) {
      const auto c = getch();
      if (c == ERR) {
        break;
      }
      switch (c) {
        case 'q':
        case 'Q':
        case 27:  // escape
          this->quit = true;
          return;
        case KEY_UP:
        case 'k':
          if (this->selection > 0) {
            --this->selection;
          }
          break;
        case KEY_DOWN:
        case 'j':
          if ((this->selection + 1) < this->jobs.size()) {
            ++this->selection;
          }
          break;
        case KEY_PPAGE: {
          const auto page = static_cast<std::size_t>(LINES - 3);
          this->selection =
              (this->selection > page) ? this->selection - page : 0;
          break;
        }
        case KEY_NPAGE: {
          const auto page = static_cast<std::size_t>(LINES - 3);
          const auto last = this->jobs.empty() ? 0 : this->jobs.size() - 1;
          this->selection = std::min(this->selection + page, last);
          break;
        }
        case '\r':
        case '\n':
        case ' ':
        case '\t':
        case KEY_RIGHT: {
          std::lock_guard<std::mutex> guard(this->model_mutex);
          if (this->selection < this->jobs.size()) {
            auto& j = this->jobs[this->selection];
            j.expanded = !j.expanded;
          }
          break;
        }
        case KEY_RESIZE:
          break;
        default:
          break;
      }
    }
#endif /* TFEL_HAVE_NCURSES */
  }    // end of TextualUserInterface::treatInput

  void TextualUserInterface::redraw() {
#ifdef TFEL_HAVE_NCURSES
    if (LINES < 3) {
      return;
    }
    std::lock_guard<std::mutex> guard(this->model_mutex);
    auto terminated = std::size_t{0};
    auto running = std::size_t{0};
    auto used_processes = std::size_t{0};
    for (const auto& j : this->jobs) {
      if (j.status == JobStatus::RUNNING) {
        ++running;
        used_processes += j.processes;
      } else if ((j.status != JobStatus::PENDING)) {
        ++terminated;
      }
    }
    const auto elapsed =
        std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                      this->start_time)
            .count();
    // estimation of the remaining time, based on the a priori durations of
    // the tests read from the priority file. The ratio between the measured
    // durations and the a priori durations of the terminated tests is
    // applied to the sum of the a priori durations of the remaining tests
    std::optional<double> remaining_time;
    if (this->has_priorities) {
      auto measured = 0.0;
      auto expected_terminated = 0.0;
      auto expected_remaining = 0.0;
      for (const auto& j : this->jobs) {
        if ((j.status == JobStatus::SUCCESS) ||
            (j.status == JobStatus::FAILURE)) {
          measured += j.duration;
          expected_terminated += j.priority;
        } else {
          expected_remaining += j.priority;
        }
      }
      if (expected_terminated > 0) {
        const auto alpha = measured / expected_terminated;
        remaining_time = alpha * expected_remaining;
      }
    }
    // progress bar based on the number of terminated tasks
    const auto percentage =
        (this->jobs.empty())
            ? 0
            : static_cast<int>((100 * terminated) / this->jobs.size());
    auto counts = std::ostringstream{};
    counts << terminated << '/' << this->jobs.size() << " terminated, "
           << running << " running, " << this->number_of_failed_jobs
           << " failed";
    const auto prefix = std::string("tfel-check: [");
    const auto pct = std::to_string(percentage);
    // length of the first line without the progress bar
    const auto without_bar = prefix.size() + std::string("] ").size() +
                             pct.size() + std::string("% | ").size() +
                             counts.str().size();
    auto details = std::ostringstream{};
    details << "processes: " << used_processes << '/' << this->max_processes
            << " | elapsed " << formatDuration(elapsed);
    if (remaining_time.has_value()) {
      details << " | remaining " << formatDuration(*remaining_time);
    }
    erase();
    if (static_cast<std::size_t>(COLS) >= (without_bar + 5)) {
      // the progress bar is drawn if the terminal is wide enough
      const auto bar_width = static_cast<std::size_t>(COLS) - without_bar;
      const auto filled = (this->jobs.empty())
                              ? 0
                              : (bar_width * terminated) / this->jobs.size();
      std::ostringstream header;
      header << prefix;
      for (std::size_t k = 0; k < bar_width; ++k) {
        header << ((k < filled) ? '#' : '-');
      }
      header << "] " << pct << "% | " << counts.str();
      mvprintw(0, 0, "%s", truncate(header.str(), COLS).c_str());
    } else {
      mvprintw(0, 0, "tfel-check: %s%% | %s", pct.c_str(),
               counts.str().c_str());
    }
    mvprintw(1, 0, "%s", truncate(details.str(), COLS).c_str());
    if (this->execution_terminated) {
      mvprintw(LINES - 1, 0, "execution terminated - press 'q' to quit");
    } else {
      mvprintw(LINES - 1, 0,
               "[up/down] move - [enter/space] expand/collapse - [q] quit");
    }
    // number of available lines
    const auto capacity = static_cast<std::size_t>(LINES) - 3;
    // make sure that the selected test is visible
    if (this->selection < this->offset) {
      this->offset = this->selection;
    }
    for (;;) {
      auto rel = std::size_t{0};
      auto i = this->offset;
      auto visible = false;
      while (i < this->jobs.size()) {
        if (i == this->selection) {
          visible = (rel < capacity);
          break;
        }
        rel +=
            1 + ((this->jobs[i].expanded) ? this->jobs[i].commands.size() : 0);
        if (rel >= capacity) {
          break;
        }
        ++i;
      }
      if (visible || (this->offset >= this->selection)) {
        break;
      }
      ++this->offset;
    }
    // the status and the duration of the tests are only displayed if the
    // terminal is wide enough
    const auto with_status = (COLS >= 40);
    const auto path_width =
        std::max<std::size_t>(1, static_cast<std::size_t>(COLS) - 21);
    // the commands are indented and prefixed by a tree-like connector; the
    // title starts at the column 8 and ends before the status column
    const auto cmd_width =
        with_status
            ? std::max<std::size_t>(1, static_cast<std::size_t>(COLS) - 26)
            : std::max<std::size_t>(1, static_cast<std::size_t>(COLS) - 9);
    auto row = std::size_t{2};
    auto i = this->offset;
    while ((i < this->jobs.size()) &&
           (row < static_cast<std::size_t>(LINES) - 1)) {
      const auto& j = this->jobs[i];
      const auto selected = (i == this->selection);
      // the background of the selected test is changed to make it stand
      // out
      if (selected) {
        attron(COLOR_PAIR(CURRENT_PAIR));
      }
      const auto path = truncate(j.path, path_width);
      mvprintw(row, 0, "%c %s", (selected) ? '>' : ' ', path.c_str());
      if (selected) {
        // the background of the selected test spans the whole line
        const auto pos = 2 + path.size();
        if (static_cast<std::size_t>(COLS) > pos) {
          mvhline(row, pos, ' ', COLS - pos);
        }
      }
      if (with_status) {
        // only the status of the test is colored
        const auto attr = jobAttribute(j.status, selected);
        attron(attr);
        mvprintw(row, COLS - 18, "%-8s", jobStatusToString(j.status));
        attroff(attr);
        if (selected) {
          // the background of the selected test is restored after the
          // status
          attron(COLOR_PAIR(CURRENT_PAIR));
        }
        const auto d =
            (j.status == JobStatus::RUNNING)
                ? formatDuration(
                      std::chrono::duration<double>(
                          std::chrono::steady_clock::now() - j.started_at)
                          .count())
                : ((j.status == JobStatus::PENDING)
                       ? std::string{"-"}
                       : formatDuration(j.duration));
        mvprintw(row, COLS - 9, "%8s", d.c_str());
      }
      if (selected) {
        attroff(COLOR_PAIR(CURRENT_PAIR));
      }
      ++row;
      if (j.expanded) {
        // the commands are displayed like the output of the `tree` command:
        // '|--' is used for each command but the last one and '`--' for the
        // last command
        for (std::size_t k = 0; k < j.commands.size(); ++k) {
          const auto& c = j.commands[k];
          if (row >= static_cast<std::size_t>(LINES) - 1) {
            break;
          }
          const auto last = ((k + 1) == j.commands.size());
          mvprintw(row, 4, "%s %s", (last) ? "`--" : "|--",
                   truncate(c.title, cmd_width).c_str());
          if (with_status) {
            // only the status of the command is colored
            const auto cattr = commandAttribute(c.status);
            attron(cattr);
            mvprintw(row, COLS - 18, "%-8s", commandStatusToString(c.status));
            attroff(cattr);
          }
          ++row;
        }
      }
      ++i;
    }
    refresh();
#endif /* TFEL_HAVE_NCURSES */
  }    // end of TextualUserInterface::redraw

}  // end of namespace tfel::check
