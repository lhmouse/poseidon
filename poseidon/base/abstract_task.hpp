// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_BASE_ABSTRACT_TASK_
#define POSEIDON_BASE_ABSTRACT_TASK_

#include "../fwd.hpp"
#include "../base/recursive_mutex.hpp"
namespace poseidon {

class Abstract_Task
  {
  private:
    friend class Task_Scheduler;

    atomic_relaxed<bool> m_abandoned;
    mutable Recursive_Mutex m_sched_mutex;
    Task_Scheduler* m_scheduler = reinterpret_cast<Task_Scheduler*>(-1);

  protected:
    // Constructs an asynchronous task.
    Abstract_Task() noexcept;

  protected:
    // Returns the task scheduler instance. This function shall be called only
    // inside the callbacks hereafter; if it is called elsewhere, the behavior is
    // undefined.
    Task_Scheduler&
    do_abstract_task_lock_scheduler(Recursive_Mutex::unique_lock& lock) const noexcept;

    // This callback is invoked by the task scheduler thread and is intended to
    // be overriden by derived classes.
    virtual
    void
    do_on_abstract_task_execute() = 0;

  public:
    virtual ~Abstract_Task();

    // Marks this task as abandoned so that it will not be scheduled. This
    // operation cannot be undone.
    void
    abandon() noexcept
      {
        this->m_abandoned.store(true);
      }
  };

}  // namespace poseidon
#endif
