/*!
 * \file   TaskScheduler.cxx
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

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>
#include "TFEL/Raise.hxx"
#include "TFEL/System/TaskScheduler.hxx"
#include "TFEL/System/ThreadedTaskResult.hxx"

namespace tfel::system {

  TaskScheduler::TaskScheduler(const size_type n,
                               const size_type m,
                               std::function<bool(const size_type)> f)
      : ntasks(n), max_processes(m), func(std::move(f)) {
    raise_if((n == 0) || (m == 0),
             "TaskScheduler::TaskScheduler: invalid number of tasks or "
             "invalid maximum number of processes");
  }  // end of TaskScheduler::TaskScheduler

  TaskScheduler::size_type TaskScheduler::addTask(const size_type p,
                                                  const double priority) {
    this->tasks.push_back(Task{this->tasks.size(), p, priority});
    return this->tasks.size() - 1;
  }  // end of TaskScheduler::addTask

  const std::vector<double>& TaskScheduler::getDurations() const {
    return this->durations;
  }  // end of TaskScheduler::getDurations

  int TaskScheduler::execute() {
    auto pending = this->tasks;
    auto futures = std::vector<std::future<ThreadedTaskResult<bool>>>{};
    auto threads = std::vector<std::thread>{};
    auto used_processes = std::size_t{0};
    auto running_tasks = std::size_t{0};
    auto done_tasks = std::size_t{0};
    auto m = std::mutex{};
    auto c = std::condition_variable{};
    this->durations.resize(this->tasks.size());
    for (;;) {
      // the selection of the tasks and the wait for their termination are
      // performed while holding the mutex, since the counters shared with
      // the worker threads are only updated under this mutex
      std::unique_lock<std::mutex> guard(m);
      if (done_tasks == this->tasks.size()) {
        break;
      }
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
        auto task =
            std::make_shared<std::packaged_task<ThreadedTaskResult<bool>()>>(
                [f = this->func, t] {
                  auto r = ThreadedTaskResult<bool>{};
                  try {
                    r = f(t.index);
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
      const auto r = running_tasks;
      c.wait(guard, [this, &running_tasks, &done_tasks, r] {
        return (running_tasks != r) || (done_tasks == this->tasks.size());
      });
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

}  // end of namespace tfel::system