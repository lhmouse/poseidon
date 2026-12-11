// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../base/abstract_timer.hpp"
namespace poseidon {

Abstract_Timer::
Abstract_Timer() noexcept
  {
  }

Abstract_Timer::
~Abstract_Timer()
  {
  }

Timer_Scheduler&
Abstract_Timer::
do_abstract_timer_lock_scheduler(Recursive_Mutex::unique_lock& lock) const noexcept
  {
    lock.lock(this->m_sched_mutex);
    ASTERIA_ASSERT(this->m_scheduler);
    return *(this->m_scheduler);
  }

}  // namespace poseidon
