// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_BASE_MUTEX_
#define POSEIDON_BASE_MUTEX_

#include "../fwd.hpp"
namespace poseidon {

class Mutex
  {
  private:
    friend class Recursive_Mutex;

    struct alignas(4) Bits
      {
        uint8_t locked;
        uint8_t contended;
        uint8_t sp_mask;  // mask of spinning threads; 1b/thread
        uint8_t sp_nfail;  // number of timeouts after spinning
      };

    static constexpr uint32_t sp_mask_max = 0x0F;  // 4 threads
    static constexpr uint32_t sp_nfail_max = 0x0F;
    static constexpr uint32_t sp_nfail_threshold = 10;  // then stop spinning

    ::asteria::atomic_acq_rel<Bits> m_bits = { };

  public:
    constexpr Mutex() noexcept = default;

    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;

  private:
    void
    do_lock() noexcept;

    void
    do_lock_fast() noexcept
      {
#if defined __OPTIMIZE__ && !defined __OPTIMIZE_SIZE__
        Bits old = this->m_bits.load();
        if(old.locked == 0) {
          Bits bits = old;
          bits.locked = 1;
          bits.sp_nfail = (old.sp_nfail - (old.sp_nfail + sp_nfail_max) / (sp_nfail_max + 1)) & 0xFF;
          if(this->m_bits.cmpxchg_weak(old, bits))
            return;
        }
#endif
        this->do_lock();
      }

    void
    do_unlock() noexcept;

    void
    do_unlock_fast() noexcept
      {
#if defined __OPTIMIZE__ && !defined __OPTIMIZE_SIZE__
        Bits old = this->m_bits.load();
        ASTERIA_ASSERT(old.locked == 1);
        if((old.sp_mask == 0) && (old.contended == 0)) {
          Bits bits = old;
          bits.locked = 0;
          if(this->m_bits.cmpxchg_weak(old, bits))
            return;
        }
#endif
        this->do_unlock();
      }

  public:
    // Returns whether the mutex is being locked.
    bool
    locked() const noexcept
      {
        return m_bits.load().locked;
      }

    // This isn't quite the same as `std::unique_lock`, but more close to an
    // unlockable `std::lock_guard`. It is possible to reuse the same
    // `unique_lock` to relay ownership of different mutexes.
    class unique_lock
      {
      private:
        Mutex* m_mtx = nullptr;

      public:
        constexpr unique_lock() noexcept = default;

        explicit unique_lock(Mutex& mtx) noexcept
          {
            mtx.do_lock_fast();
            this->m_mtx = &mtx;
          }

        unique_lock(unique_lock&& other) noexcept
          {
            this->m_mtx = other.m_mtx;
            other.m_mtx = nullptr;
          }

        unique_lock&
        operator=(unique_lock&& other) & noexcept
          {
            if(this->m_mtx == other.m_mtx)
              return *this;

            this->unlock();
            this->m_mtx = other.m_mtx;
            other.m_mtx = nullptr;
            return *this;
          }

        unique_lock&
        swap(unique_lock& other) noexcept
          {
            ::std::swap(this->m_mtx, other.m_mtx);
            return *this;
          }

        explicit constexpr operator
        bool() const noexcept
          {
            return this->m_mtx != nullptr;
          }

        ~unique_lock()
          {
            this->unlock();
          }

      public:
        void
        lock(Mutex& mutex) noexcept
          {
            if(this->m_mtx == &mutex)
              return;

            mutex.do_lock_fast();  // note lock first
            this->unlock();
            this->m_mtx = &mutex;
          }

        void
        unlock() noexcept
          {
            if(this->m_mtx == nullptr)
              return;

            this->m_mtx->do_unlock_fast();
            this->m_mtx = nullptr;
          }
      };
  };

inline
void
swap(Mutex::unique_lock& lhs, Mutex::unique_lock& rhs) noexcept
  {
    lhs.swap(rhs);
  }

}  // namespace poseidon
#endif
