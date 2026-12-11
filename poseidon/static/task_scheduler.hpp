// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_STATIC_TASK_SCHEDULER_
#define POSEIDON_STATIC_TASK_SCHEDULER_

#include "../fwd.hpp"
#include "../base/mutex.hpp"
namespace poseidon {

class Task_Scheduler
  {
  private:
    mutable Mutex m_pq_mutex;
    uint32_t m_pq_waiting = 0;
    struct X_Queued_Task;
    cow_vector<X_Queued_Task> m_pq;

  public:
    // Creates an empty task scheduler.
    Task_Scheduler() noexcept;

  public:
    Task_Scheduler(const Task_Scheduler&) = delete;
    Task_Scheduler& operator=(const Task_Scheduler&) & = delete;
    ~Task_Scheduler();

    // Pops and executes a task.
    // This function should be called by the task thread repeatedly.
    void
    thread_loop();

    // Takes ownership of a task, and schedules it for execution. A lower
    // `nice` value indicates a higher priority. The task will be deleted
    // after it finishes execution.
    // This function is thread-safe.
    void
    launch(const shptr<Abstract_Task>& task, int nice = 0);
  };

}  // namespace poseidon
#endif
