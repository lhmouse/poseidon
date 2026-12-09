// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../static/timer_scheduler.hpp"
#include "../../base/abstract_timer.hpp"
#include "../../utils.hpp"
#include <algorithm>
#include <sys/syscall.h>
#include <linux/futex.h>
namespace poseidon {
namespace {

struct Queued_Timer
  {
    wkptr<Abstract_Timer> wtimer;
    steady_time next_time;
    milliseconds period;
  };

struct Timer_Comparator
  {
    bool
    operator()(const Queued_Timer& lhs, const Queued_Timer& rhs) noexcept
      {
        return lhs.next_time > rhs.next_time;
      }

    bool
    operator()(const Queued_Timer& lhs, steady_time next_time) noexcept
      {
        return lhs.next_time > next_time;
      }

    bool
    operator()(steady_time next_time, const Queued_Timer& rhs) noexcept
      {
        return next_time > rhs.next_time;
      }
  };

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(Timer_Scheduler,
    Queued_Timer);

Timer_Scheduler::
Timer_Scheduler() noexcept
  {
  }

Timer_Scheduler::
~Timer_Scheduler()
  {
  }

void
Timer_Scheduler::
thread_loop()
  {
    plain_mutex::unique_lock lock(this->m_pq_mutex);
    const steady_time now = steady_clock::now();
    nanoseconds ns_to_wait = this->m_pq.empty() ? 1min : (this->m_pq.front().next_time - now);
    if(ns_to_wait > 0ns) {
      uint32_t wait_ms = ::asteria::clamp_cast<uint32_t>((ns_to_wait.count() + 999999) / 1000000, 0, INT_MAX);
      this->m_pq_wait_ms = wait_ms;
      if(wait_ms != 0) {
        lock.unlock();

        POSEIDON_LOG_TRACE(("Going to sleep for $1 ms"), wait_ms);
        struct timespec ts;
        ts.tv_sec = static_cast<time_t>(wait_ms / 1000);
        ts.tv_nsec = static_cast<long>(wait_ms % 1000) * 1000000;
        ::syscall(SYS_futex, &(this->m_pq_wait_ms), FUTEX_WAIT | FUTEX_PRIVATE_FLAG, wait_ms, &ts);
        return;
      }
    }

    this->m_pq_wait_ms = 0;
    ::std::pop_heap(this->m_pq.mut_begin(), this->m_pq.mut_end(), Timer_Comparator());
    steady_time next_time = this->m_pq.back().next_time;
    auto timer = this->m_pq.back().wtimer.lock();
    if(!timer || timer->m_abandoned.load()) {
      // If the timer has expired, delete it.
      this->m_pq.pop_back();
      return;
    }
    else if(this->m_pq.back().period != 0s) {
      // Update the next time point and insert the timer back.
      this->m_pq.mut_back().next_time += this->m_pq.back().period;
      ::std::push_heap(this->m_pq.mut_begin(), this->m_pq.mut_end(), Timer_Comparator());
    }
    else
      this->m_pq.pop_back();

    recursive_mutex::unique_lock sched_lock(timer->m_sched_mutex);
    timer->m_scheduler = this;
    lock.unlock();

    // Execute it. Exceptions are ignored.
    POSEIDON_LOG_TRACE(("Executing timer `$1` (class `$2`)"), timer, typeid(*timer));
    POSEIDON_CATCH_EVERYTHING(timer->do_abstract_timer_on_tick(next_time));
    timer->m_scheduler = reinterpret_cast<Timer_Scheduler*>(-5);
  }

void
Timer_Scheduler::
insert_weak(const shptr<Abstract_Timer>& timer, milliseconds delay, milliseconds period)
  {
    if(!timer)
      POSEIDON_THROW(("Null timer pointer not valid"));

    if((delay < 0h) || (delay > 24000h))
      POSEIDON_THROW(("Timer delay out of range: $1"), delay);

    if((period < 0h) || (period > 24000h))
      POSEIDON_THROW(("Timer period out of range: $1"), period);

    // Calculate the end time point.
    X_Queued_Timer elem;
    elem.wtimer = timer;
    elem.next_time = steady_clock::now() + delay;
    elem.period = period;

    // Insert the timer.
    plain_mutex::unique_lock lock(this->m_pq_mutex);
    this->m_pq.emplace_back(move(elem));
    ::std::push_heap(this->m_pq.mut_begin(), this->m_pq.mut_end(), Timer_Comparator());
    uint32_t wait_ms = ::asteria::exchange(this->m_pq_wait_ms);
    lock.unlock();

    if(wait_ms != 0)
      ::syscall(SYS_futex, &(this->m_pq_wait_ms), FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1);
  }

}  // namespace poseidon
