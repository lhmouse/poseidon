// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_BASE_ABSTRACT_TIMER_
#define POSEIDON_BASE_ABSTRACT_TIMER_

#include "../fwd.hpp"
#include "../base/recursive_mutex.hpp"
namespace poseidon {

class Abstract_Timer
  {
  private:
    friend class Timer_Scheduler;

    atomic_relaxed<bool> m_abandoned;
    mutable Recursive_Mutex m_sched_mutex;
    Timer_Scheduler* m_scheduler = reinterpret_cast<Timer_Scheduler*>(-1);

  protected:
    // Constructs an inactive timer.
    Abstract_Timer() noexcept;

  protected:
    // Returns the timer scheduler instance. This function shall be called only
    // inside the callbacks hereafter; if it is called elsewhere, the behavior is
    // undefined.
    Timer_Scheduler&
    do_abstract_timer_lock_scheduler(Recursive_Mutex::unique_lock& lock) const noexcept;

    // This callback is invoked by the timer thread and is intended to be
    // overriden by derived classes.
    virtual
    void
    do_abstract_timer_on_tick(steady_time now) = 0;

  public:
    virtual ~Abstract_Timer();

    // Marks this timer as abandoned so that it will cease to be scheduled. This
    // operation cannot be undone.
    void
    abandon() noexcept
      {
        this->m_abandoned.store(true);
      }
  };

}  // namespace poseidon
#endif
