/*!
 * \file   TaskSchedulerTest.cxx
 * \brief
 * \author Thomas Helfer
 * \date 16/12/2026
 * \copyright Copyright (C) 2006-present CEA/DEN, EDF R&D. All rights
 * reserved.
 * This project is publicly released under either the GNU GPL Licence with
 * linking exception or the CECILL-A licence. A copy of thoses licences are
 * delivered with the sources of TFEL. CEA or EDF may also distribute this
 * project under specific licensing conditions.
 */

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <thread>
#include <vector>
#include <iostream>
#include "TFEL/Tests/TestCase.hxx"
#include "TFEL/Tests/TestProxy.hxx"
#include "TFEL/Tests/TestManager.hxx"
#include "TFEL/System/TaskScheduler.hxx"

struct TaskSchedulerTest final : public tfel::tests::TestCase {
  TaskSchedulerTest()
      : tfel::tests::TestCase("TFEL/System", "TaskSchedulerTest") {
  }  // end of TaskSchedulerTest
  tfel::tests::TestResult execute() override {
    // invalid number of tasks or of processes
    {
      auto thrown = false;
      try {
        const auto s = tfel::system::TaskScheduler(
            0, 1, [](const std::size_t) { return true; });
        (void)s;
      } catch (...) {
        thrown = true;
      }
      TFEL_TESTS_ASSERT(thrown);
    }
    // the tasks with the longest a priori durations are run first and the
    // durations are measured. Only one task is run at a time, hence the
    // execution order is deterministic
    {
      auto order = std::vector<std::size_t>{};
      auto scheduler =
          tfel::system::TaskScheduler(1, 1, [&order](const std::size_t i) {
            order.push_back(i);
            return true;
          });
      TFEL_TESTS_ASSERT(scheduler.addTask(1, 1) == 0);
      TFEL_TESTS_ASSERT(scheduler.addTask(1, 3) == 1);
      TFEL_TESTS_ASSERT(scheduler.addTask(1, 2) == 2);
      TFEL_TESTS_ASSERT(scheduler.execute() == EXIT_SUCCESS);
      TFEL_TESTS_ASSERT((order == std::vector<std::size_t>({1, 2, 0})));
      const auto& durations = scheduler.getDurations();
      TFEL_TESTS_ASSERT(durations.size() == 3);
      for (const auto d : durations) {
        TFEL_TESTS_ASSERT(d >= 0);
      }
    }
    // a task which fails leads to a failure of the whole execution
    {
      auto scheduler = tfel::system::TaskScheduler(
          2, 2, [](const std::size_t i) { return i != 1; });
      scheduler.addTask(1, 0);
      scheduler.addTask(1, 0);
      TFEL_TESTS_ASSERT(scheduler.execute() == EXIT_FAILURE);
    }
    // exceptions thrown by the tasks are captured
    {
      auto scheduler =
          tfel::system::TaskScheduler(1, 1, [](const std::size_t) -> bool {
            throw std::runtime_error("this is an error");
          });
      scheduler.addTask(1, 0);
      TFEL_TESTS_ASSERT(scheduler.execute() == EXIT_FAILURE);
    }
    // the maximum number of processes is never exceeded
    {
      auto running = std::atomic<std::size_t>{0};
      auto peak = std::atomic<std::size_t>{0};
      auto scheduler = tfel::system::TaskScheduler(
          4, 2, [&running, &peak](const std::size_t) {
            const auto r = running.fetch_add(1) + 1;
            auto old = peak.load();
            while ((r > old) && (!peak.compare_exchange_weak(old, r))) {
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            running.fetch_sub(1);
            return true;
          });
      for (auto i = 0; i < 4; ++i) {
        scheduler.addTask(1, 0);
      }
      TFEL_TESTS_ASSERT(scheduler.execute() == EXIT_SUCCESS);
      TFEL_TESTS_ASSERT(peak.load() <= 2);
    }
    // a task which requires more processes than the maximum number of
    // processes is run when no other task is running
    {
      auto count = std::atomic<unsigned>{0};
      auto scheduler =
          tfel::system::TaskScheduler(2, 2, [&count](const std::size_t) {
            ++count;
            return true;
          });
      scheduler.addTask(3, 0);
      scheduler.addTask(1, 0);
      TFEL_TESTS_ASSERT(scheduler.execute() == EXIT_SUCCESS);
      TFEL_TESTS_ASSERT(count == 2);
    }
    return this->result;
  }  // end of execute
};

TFEL_TESTS_GENERATE_PROXY(TaskSchedulerTest, "TaskSchedulerTest");

int main() {
  auto& m = tfel::tests::TestManager::getTestManager();
  m.addTestOutput(std::cout);
  m.addXMLTestOutput("TaskSchedulerTest.xml");
  return m.execute().success() ? EXIT_SUCCESS : EXIT_FAILURE;
}