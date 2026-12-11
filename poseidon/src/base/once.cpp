// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../base/once.hpp"
#include "../../utils.hpp"
#include <sys/syscall.h>
#include <linux/futex.h>
namespace poseidon {

bool
Once::
do_try_lock() noexcept
  {
    for(;;) {
      Bits old = this->m_bits.load();
      Bits bits;
      do {
        if(old.done != 0)
          return false;

        bits = old;
        if(old.locked == 0)
          bits.locked = 1;
        else
          bits.contended = 1;
      }
      while(!this->m_bits.cmpxchg_weak(old, bits));

      if(old.locked == 0)
        return true;

      // The once object is being locked by another thread, so wait.
      ::syscall(SYS_futex, &(this->m_bits), FUTEX_WAIT | FUTEX_PRIVATE_FLAG, bits, nullptr);
    }
  }

void
Once::
do_abort() noexcept
  {
    Bits old = this->m_bits.load();
    Bits bits;
    do {
      ASTERIA_ASSERT(old.done == 0);
      ASTERIA_ASSERT(old.locked == 1);
      bits = old;
      bits.locked = 0;  // `contended` is kept until completion
    }
    while(!this->m_bits.cmpxchg_weak(old, bits));

    if(old.contended != 0)
      ::syscall(SYS_futex, &(this->m_bits), FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1);
  }

void
Once::
do_complete() noexcept
  {
    Bits bits = { };
    bits.done = 1;
    Bits old = this->m_bits.xchg(bits);
    ASTERIA_ASSERT(old.done == 0);
    ASTERIA_ASSERT(old.locked == 1);

    if(old.contended != 0)
      ::syscall(SYS_futex, &(this->m_bits), FUTEX_WAKE | FUTEX_PRIVATE_FLAG, INT_MAX);
  }

}  // namespace poseidon
