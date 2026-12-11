// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../base/mutex.hpp"
#include "../../utils.hpp"
#include <sys/syscall.h>
#include <linux/futex.h>
namespace poseidon {
namespace {

// This idea is borrowed from mcfgthread:
// https://github.com/lhmouse/mcfgthread/blob/master/mcfgthread/src/mutex.c
alignas(64) ::asteria::atomic_relaxed<uint8_t> s_spin_field[2048];

inline
atomic_relaxed<uint8_t>&
do_get_spin_byte(const void* mtx, uint32_t sp_mask) noexcept
  {
    // Each spinning thread is assigned a byte in the field. If the thread sees
    // this byte hold a value of zero, it continues spinning; otherwise, it
    // makes an attempt to lock the mutex where it is spinning. As the number
    // of spinning iterations is limited, this mechanism need not be reliable.
    static constexpr uint32_t table_size = ::std::size(s_spin_field);
    static constexpr uint32_t table_size_reciprocal = 0x100000000U / table_size;

    // We use a `uint32_t` as a fixed-point ratio within [0,1). Hence
    // `offset_in_table = ratio / 2^32 * table_size = ratio / (2^32 / table_size)`,
    // where `2^32 / table_size` is a constant.
    uint32_t seed = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(mtx) / sizeof(void*));
    uint32_t base = (seed * 0x9E3779B9) / table_size_reciprocal;
    ASTERIA_ASSERT(base < table_size);
    uint32_t index = static_cast<uint32_t>(__builtin_ctz(sp_mask));
    ASTERIA_ASSERT(index < 4);
    return s_spin_field[(base + index * (table_size / 4)) % table_size];
  }

constexpr
uint8_t
do_adjust_sp_nfail(uint32_t old, int add, uint32_t sp_nfail_max) noexcept
  {
    // Adjust the value using saturation arithmetic.
    ASTERIA_ASSERT((-1 <= add) && (add <= +1));
    uint32_t temp = old + static_cast<uint32_t>(add);
    return static_cast<uint8_t>(temp - (temp / (sp_nfail_max + 1)));
  }

}  // namespace

void
Mutex::
do_lock() noexcept
  {
    uint8_t waited = 0;
    for(;;) {
      uint32_t sp_budget = 0, sp_mask = 0;
      Bits old = this->m_bits.load();
      Bits bits;
      do {
        bits = old;
        if(old.locked == 0) {
          // The mutex is not locked, so lock it. The spinning failure counter
          // should be decremented, as this is the only chance that it could
          // ever be decremented after heavy contention.
          bits.locked = 1;
          bits.sp_nfail = do_adjust_sp_nfail(old.sp_nfail, -1, sp_nfail_max);
          bits.contended |= waited;
        }
        else if((old.sp_mask != sp_mask_max) && (old.sp_nfail < sp_nfail_threshold)) {
          // The mutex is locked, but a spare spinning slot is available, so
          // allocate a slot and try spinning.
          sp_budget = (sp_nfail_threshold - old.sp_nfail) * 12;
          sp_mask = (UINT_MAX ^ old.sp_mask) & (old.sp_mask + 1U);
          bits.sp_mask = (bits.sp_mask | sp_mask) & 0xFF;
        }
        else {
          // The mutex is locked, and no spare spinning slot is available, so
          // mark this operation as a spinning failure.
          sp_budget = 0;
          sp_mask = 0;
          bits.sp_nfail = do_adjust_sp_nfail(old.sp_nfail, +1, sp_nfail_max);
          bits.contended = 1;
        }
      }
      while(!this->m_bits.cmpxchg_weak(old, bits));

      if(old.locked == 0)
        return;

      // Check whether the current thread is allowed to spin. Only one bit in
      // `bits.sp_mask` may have been set.
      if(sp_budget != 0) {
        ASTERIA_ASSERT(sp_mask != 0);
        while((sp_budget != 0) && (sp_mask != 0)) {
          sp_budget --;

          // Wait for my turn.
          auto t0 = ::std::chrono::high_resolution_clock::now();
          auto t1 = t0 + 4us;
          while(t0 < t1) {
            _mm_pause();
            t0 = ::std::chrono::high_resolution_clock::now();
          }

          // Check whether we have been notified. It's the simplest and fastest
          // way to perform just an atomic exchange, on both x86 and ARM.
          if(do_get_spin_byte(this, sp_mask).xchg(0) == 0)
            continue;

          old = this->m_bits.load();
          do {
            bits = old;
            if(old.locked == 0) {
              // The mutex is not locked, so lock and decrement the spinning
              // failure counter. The spinning mask of the current thread has
              // been cleared by the waker, but it may be allocated by another
              // thread before we get our turn.
              bits.locked = 1;
              bits.sp_nfail = do_adjust_sp_nfail(old.sp_nfail, -1, sp_nfail_max);
              bits.contended |= waited;
            }
            else if(old.sp_mask != sp_mask_max) {
              // The mutex is stolen, but a spare spinning slot is available,
              // so relocate to the new slot.
              sp_mask = (UINT_MAX ^ old.sp_mask) & (old.sp_mask + 1U);
              bits.sp_mask = (bits.sp_mask | sp_mask) & 0xFF;
            }
            else {
              // The mutex is stolen, and no spare spinning slot is available,
              // so stop spinning.
              sp_mask = 0;
              break;
            }
          }
          while(!this->m_bits.cmpxchg_weak(old, bits));

          if(old.locked == 0)
            return;
        }

        // We have wasted some time, so return the spinning mask and wait.
        old = this->m_bits.load();
        do {
          bits = old;
          bits.sp_mask = (old.sp_mask & (UINT_MAX ^ sp_mask)) & 0xFF;
          if(old.locked == 0) {
            // The mutex is not locked, so lock and decrement the spinning
            // failure counter.
            bits.locked = 1;
            bits.sp_nfail = do_adjust_sp_nfail(old.sp_nfail, -1, sp_nfail_max);
            bits.contended |= waited;
          }
          else {
            // The mutex is locked, so mark this operation as a spinning failure.
            bits.sp_nfail = do_adjust_sp_nfail(old.sp_nfail, +1, sp_nfail_max);
            bits.contended = 1;
          }
        }
        while(!this->m_bits.cmpxchg_weak(old, bits));

        if(old.locked == 0)
          return;
      }

      // The mutex is being locked by another thread, so wait.
      ::syscall(SYS_futex, &(this->m_bits), FUTEX_WAIT | FUTEX_PRIVATE_FLAG, bits, nullptr);
      waited = 1;
    }
  }

void
Mutex::
do_unlock() noexcept
  {
    Bits old = this->m_bits.load();
    Bits bits;
    do {
      ASTERIA_ASSERT(old.locked == 1);
      bits = old;
      bits.locked = 0;
      bits.sp_mask = (old.sp_mask & (old.sp_mask - 1U)) & 0xFF;
      bits.contended = 0;
    }
    while(!this->m_bits.cmpxchg_weak(old, bits));

    // Notify a spinning thread, if any. If `sp_mask` was non-zero, only its
    // rightmost bit should have been cleared, so we need not calculate the
    // bit difference, unlike `do_lock()`.
    if(old.sp_mask != 0)
      do_get_spin_byte(this, old.sp_mask).store(1);

    if(old.contended != 0)
      ::syscall(SYS_futex, &(this->m_bits), FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1);
  }

}  // namespace poseidon
