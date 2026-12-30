/*!
 * \file   TaskScheduler.hxx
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

#ifndef TFEL_SYSTEM_TASK_SCHEDULER_HXX
#define TFEL_SYSTEM_TASK_SCHEDULER_HXX

#include <cstddef>
#include <functional>
#include <vector>
#include "TFEL/Config/TFELConfig.hxx"

namespace tfel::system {

  /*!
   * \brief structure in charge of running tasks, with a limited number of
   * simultaneous tasks and a limited number of simultaneous processes.
   *
   * Each task requires a given number of processes and has an a priori
   * duration. A task is run only if the number of processes used by the
   * running tasks plus the number of processes required by the task is not
   * greater than the maximum number of processes, else another task is
   * selected. Among the tasks which fit in the remaining number of
   * processes, the task with the longest a priori duration is run first. If
   * no task is running and that no task fits in the remaining number of
   * processes, the first pending task is run anyway. This can only occur if
   * a task requires more processes than the maximum number of processes.
   */
  struct TFELSYSTEM_VISIBILITY_EXPORT TaskScheduler {
    //! \brief a simple alias
    using size_type = std::size_t;
    /*!
     * \brief constructor
     * \param[in] n: maximum number of simultaneous tasks
     * \param[in] m: maximum number of simultaneous processes
     * \param[in] f: function in charge of running a task. It is called with
     * the index of the task and must return true if the task succeeded.
     * Exceptions thrown by the function are captured.
     */
    TaskScheduler(const size_type,
                  const size_type,
                  std::function<bool(const size_type)>);
    /*!
     * \brief add a new task
     * \param[in] p: number of processes used by the task
     * \param[in] priority: a priori duration of the task, in seconds
     * \return the index of the added task
     */
    size_type addTask(const size_type, const double);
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

   private:
    /*!
     * \brief structure describing a task to be run by the scheduler
     */
    struct Task {
      //! \brief index in the list of tasks
      size_type index = 0;
      //! \brief number of processes used by the task
      size_type processes = 1;
      /*!
       * \brief a priori duration of the task, in seconds
       *
       * The task with the longest a priori duration is run first among the
       * tasks which fit in the remaining number of processes.
       */
      double priority = 0;
    };
    //! \brief maximum number of simultaneous tasks
    const size_type ntasks;
    //! \brief maximum number of simultaneous processes
    const size_type max_processes;
    //! \brief function in charge of running a task
    std::function<bool(const size_type)> func;
    //! \brief list of tasks to be run
    std::vector<Task> tasks;
    /*!
     * \brief measured duration of the tasks, in seconds, indexed by the
     * index of the task
     */
    std::vector<double> durations;
  };  // end of struct TaskScheduler

}  // end of namespace tfel::system

#endif /* TFEL_SYSTEM_TASK_SCHEDULER_HXX */