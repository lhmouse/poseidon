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
do_get_spin_byte(const void* mtx, uint32_t spmsk) noexcept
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
    uint32_t index = static_cast<uint32_t>(__builtin_ctz(spmsk));
    ASTERIA_ASSERT(index < 4);
    return s_spin_field[(base + index * (table_size / 4)) % table_size];
  }

constexpr
uint32_t
do_adjust(uint32_t old, int add, uint32_t spnf_max) noexcept
  {
    // Adjust the value using saturation arithmetic.
    ASTERIA_ASSERT((-1 <= add) && (add <= +1));
    uint32_t temp = old + static_cast<uint32_t>(add);
    return temp - (temp / (spnf_max + 1));
  }

}  // namespace

void
Mutex::
do_lock() noexcept
  {
    uint32_t sp_budget = 0, sp_mask = 0;
    uint32_t waited = 0;
    for(;;) {
      Bits old = this->m_bits.load();
      Bits bits;
      for(;;) {
        bits = old;
        if(old.locked == 0) {
          // The mutex is not locked, so lock it. The spinning failure counter
          // should be decremented, as this is the only chance that it could
          // ever be decremented after heavy contention.
          bits.locked = 1;
          bits.contended |= waited & 1;
          bits.spnf = do_adjust(old.spnf, -1, spnf_max) & spnf_max;
          if(this->m_bits.cmpxchg_weak(old, bits))
            return;
        }
        else if((old.spmsk != spmsk_max) && (old.spnf < spnf_threshold)) {
          // The mutex is locked, but a spare spinning slot is available, so
          // allocate a slot and try spinning.
          sp_budget = (spnf_threshold - old.spnf) * 12;
          sp_mask = (UINT_MAX ^ old.spmsk) & (old.spmsk + 1U);
          bits.spmsk = (bits.spmsk | sp_mask) & spmsk_max;
          if(this->m_bits.cmpxchg_weak(old, bits))
            break;
        }
        else {
          // The mutex is locked, and no spare spinning slot is available, so
          // mark this operation as a spinning failure.
          sp_budget = 0;
          sp_mask = 0;
          bits.contended = 1;
          bits.spnf = do_adjust(old.spnf, +1, spnf_max) & spnf_max;
          if(this->m_bits.cmpxchg_weak(old, bits))
            break;
        }
      }

      // Check whether the current thread is allowed to spin. Only one bit in
      // `bits.spmsk` may have been set.
      if(sp_budget != 0) {
        ASTERIA_ASSERT(sp_mask != 0);
        while((sp_budget != 0) && (sp_mask != 0)) {
          sp_budget --;

          // Wait for my turn.
          steady_clock::time_point t0 = steady_clock::now();
          steady_clock::time_point t1 = t0 + 4us;
          while(t0 < t1) {
#if defined __x86_64__
            __asm__ volatile ("pause" : : : "memory");
#elif defined __aarch64__
            __asm__ volatile ("yield" : : : "memory");
#else
#  error Unsupported platform
#endif
            t0 = steady_clock::now();
          }

          // Check whether we have been notified. It's the simplest and fastest
          // way to perform just an atomic exchange, on both x86 and ARM.
          if(do_get_spin_byte(this, sp_mask).xchg(0) == 0)
            continue;

          old = this->m_bits.load();
          for(;;) {
            bits = old;
            if(old.locked == 0) {
              // The mutex is not locked, so lock and decrement the spinning
              // failure counter. The spinning mask of the current thread has
              // been cleared by the waker, but it may be allocated by another
              // thread before we get our turn.
              bits.locked = 1;
              bits.contended |= waited & 1;
              bits.spnf = do_adjust(old.spnf, -1, spnf_max) & spnf_max;
              if(this->m_bits.cmpxchg_weak(old, bits))
                return;
            }
            else if(old.spmsk != spmsk_max) {
              // The mutex is stolen, but a spare spinning slot is available,
              // so relocate to the new slot.
              sp_mask = (UINT_MAX ^ old.spmsk) & (old.spmsk + 1U);
              bits.spmsk = (bits.spmsk | sp_mask) & spmsk_max;
              if(this->m_bits.cmpxchg_weak(old, bits))
                break;
            }
            else {
              // The mutex is stolen, and no spare spinning slot is available,
              // so stop spinning.
              sp_mask = 0;
              break;
            }
          }
        }

        // We have wasted some time, so return the spinning mask and wait.
        old = this->m_bits.load();
        for(;;) {
          bits = old;
          bits.spmsk = (old.spmsk & (UINT_MAX ^ sp_mask)) & spmsk_max;
          if(old.locked == 0) {
            // The mutex is not locked, so lock and decrement the spinning
            // failure counter.
            bits.locked = 1;
            bits.contended |= waited & 1;
            bits.spnf = do_adjust(old.spnf, -1, spnf_max) & spnf_max;
            if(this->m_bits.cmpxchg_weak(old, bits))
              return;
          }
          else {
            // The mutex is locked, so mark this operation as a spinning failure.
            bits.spnf = do_adjust(old.spnf, +1, spnf_max) & spnf_max;
            bits.contended = 1;
            if(this->m_bits.cmpxchg_weak(old, bits))
              break;
          }
        }
      }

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
    for(;;) {
      ASTERIA_ASSERT(old.locked == 1);
      bits = old;
      bits.locked = 0;
      bits.contended = 0;
      bits.spmsk = (old.spmsk & (old.spmsk - 1U)) & spmsk_max;
      if(this->m_bits.cmpxchg_weak(old, bits))
        break;
    }

    // Notify a spinning thread, if any. If `spmsk` was non-zero, only its
    // rightmost bit should have been cleared, so we need not calculate the
    // bit difference, unlike `do_lock()`.
    if(old.spmsk != 0)
      do_get_spin_byte(this, old.spmsk).store(1);

    if(old.contended != 0)
      ::syscall(SYS_futex, &(this->m_bits), FUTEX_WAKE | FUTEX_PRIVATE_FLAG, 1);
  }

}  // namespace poseidon
