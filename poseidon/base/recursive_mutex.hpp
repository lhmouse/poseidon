// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_BASE_RECURSIVE_MUTEX_
#define POSEIDON_BASE_RECURSIVE_MUTEX_

#include "../fwd.hpp"
#include "mutex.hpp"
namespace poseidon {

class Recursive_Mutex
  {
  private:
    ::asteria::atomic_relaxed<uintptr_t> m_owner = { };
    Mutex mutex;
    int m_depth = 0;

  public:
    constexpr Recursive_Mutex() noexcept = default;

    Recursive_Mutex(const Recursive_Mutex&) = delete;
    Recursive_Mutex& operator=(const Recursive_Mutex&) = delete;

  private:
    void
    do_lock_fast() noexcept
      {
        uintptr_t self;
#if defined __x86_64__ && defined __linux__
        __asm__ ("{ movq %%fs:0, %0 | mov %0, fs:[0] }" : "=r"(self));
#elif defined __x86_64__ && defined _WIN32
        __asm__ ("{ movl %%gs:0x48, %k0 | mov %k0, gs:[0x48] }" : "=r"(self));
#elif defined __aarch64__ && defined __linux__
        __asm__ ("mrs %0, tpidr_el0" : "=r"(self));
#elif defined __aarch64__ && defined _WIN32
        __asm__ ("ldr %w0, [x18, 0x48]" : "=r"(self));
#else
#  error Unsupported platform
#endif
        if(this->m_owner.load() == self) {
          ASTERIA_ASSERT(this->m_depth < INT_MAX);
          this->m_depth ++;
          return;
        }

        this->mutex.do_lock_fast();
        this->m_owner.store(self);
        this->m_depth = 1;
      }

    void
    do_unlock_fast() noexcept
      {
        ASTERIA_ASSERT(this->m_depth > 0);
        this->m_depth --;
        if(this->m_depth != 0)
          return;

        this->m_owner.store(0);
        this->mutex.do_unlock_fast();
      }

  public:
    // Returns whether the mutex is being locked.
    bool
    locked() const noexcept
      {
        return mutex.locked();
      }

    // This isn't quite the same as `std::unique_lock`, but more close to an
    // unlockable `std::lock_guard`. It is possible to reuse the same
    // `unique_lock` to relay ownership of different mutexes.
    class unique_lock
      {
      private:
        Recursive_Mutex* m_mtx = nullptr;

      public:
        constexpr unique_lock() noexcept = default;

        explicit unique_lock(Recursive_Mutex& mtx) noexcept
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
        lock(Recursive_Mutex& mutex) noexcept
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
swap(Recursive_Mutex::unique_lock& lhs, Recursive_Mutex::unique_lock& rhs) noexcept
  {
    lhs.swap(rhs);
  }

}  // namespace poseidon
#endif
