// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../static/task_scheduler.hpp"
#include "../../base/abstract_task.hpp"
#include "../../utils.hpp"
#include <algorithm>
#include <sys/syscall.h>
#include <linux/futex.h>
namespace poseidon {
namespace {

struct Queued_Task
  {
    shptr<Abstract_Task> task;
    int nice;
  };

struct Task_Comparator
  {
    bool
    operator()(const Queued_Task& lhs, const Queued_Task& rhs) noexcept
      {
        return lhs.nice > rhs.nice;
      }

    bool
    operator()(const Queued_Task& lhs, int nice) noexcept
      {
        return lhs.nice > nice;
      }

    bool
    operator()(int nice, const Queued_Task& rhs) noexcept
      {
        return nice > rhs.nice;
      }
  };

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(Task_Scheduler,
    Queued_Task);

Task_Scheduler::
Task_Scheduler() noexcept
  {
  }

Task_Scheduler::
~Task_Scheduler()
  {
  }

void
Task_Scheduler::
thread_loop()
  {
    plain_mutex::unique_lock lock(this->m_pq_mutex);
    if(this->m_pq.empty()) {
      this->m_pq_waiting = 1;
      lock.unlock();

      ::syscall(SYS_futex, &(this->m_pq_waiting), FUTEX_WAIT | FUTEX_PRIVATE_FLAG, 1, nullptr);
      return;
    }

    this->m_pq_waiting = 0;
    ::std::pop_heap(this->m_pq.mut_begin(), this->m_pq.mut_end(), Task_Comparator());
    auto task = move(this->m_pq.back().task);
    this->m_pq.pop_back();

    if(!task || task->m_abandoned.load())
      return;

    recursive_mutex::unique_lock sched_lock(task->m_sched_mutex);
    task->m_scheduler = this;
    lock.unlock();

    // Execute it. Exceptions are ignored.
    POSEIDON_LOG_TRACE(("Executing task `$1` (class `$2`)"), task, typeid(*task));
    POSEIDON_CATCH_EVERYTHING(task->do_on_abstract_task_execute());
    task->m_scheduler = reinterpret_cast<Task_Scheduler*>(-5);
  }

void
Task_Scheduler::
launch(const shptr<Abstract_Task>& task, int nice)
  {
    if(!task)
      POSEIDON_THROW(("Null task pointer not valid"));

    // Create an element for the priority queue.
    X_Queued_Task elem;
    elem.task = task;
    elem.nice = nice;

    // Insert the task.
    plain_mutex::unique_lock lock(this->m_pq_mutex);
    this->m_pq.emplace_back(move(elem));
    ::std::push_heap(this->m_pq.mut_begin(), this->m_pq.mut_end(), Task_Comparator());
    uint32_t pq_waiting = ::asteria::exchange(this->m_pq_waiting);
    lock.unlock();

    if(pq_waiting != 0)
      ::syscall(SYS_futex, &(this->m_pq_waiting), FUTEX_WAKE | FUTEX_PRIVATE_FLAG, INT_MAX);
  }

}  // namespace poseidon
