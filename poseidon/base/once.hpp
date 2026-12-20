// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_BASE_ONCE_
#define POSEIDON_BASE_ONCE_

#include "../fwd.hpp"
namespace poseidon {

class Once
  {
  private:
    struct Bits
      {
        uint32_t done : 1;
        uint32_t locked : 1;
        uint32_t contended : 1;
        uint32_t reserved : 29;
      };

    ::asteria::atomic_acq_rel<Bits> m_bits = { };

  public:
    constexpr Once() noexcept = default;

    Once(const Once&) = delete;
    Once& operator=(const Once&) = delete;

  private:
    bool
    do_try_lock() noexcept;

    Once*
    do_try_lock_opt() noexcept
      {
        return (!this->m_bits.load().done && this->do_try_lock()) ? this : nullptr;
      }

    void
    do_abort() noexcept;

    void
    do_complete() noexcept;

  public:
    // Returns whether the once object has been completed.
    // This function is thread-safe and has acquire semantics.
    bool
    completed() const noexcept
      {
        return this->m_bits.load().done;
      }

    // User code should construct a sentry from a once object to check whether
    // one-time initialization has completed. If the sentry converts to true,
    // it means one-time initialization has not yet been completed and the
    // caller should do it, and after it completes, `.complete()` shall be
    // called to mark the once object as completed. If the sentry is destroyed
    // without calling `.complete()`, or if `.abort()` is called, the once
    // object remains uncompleted and the next thread which constructs a sentry
    // will see a value of true and should attempt initialization.
    class unique_sentry
      {
      private:
        Once* m_once = nullptr;

      public:
        constexpr unique_sentry() noexcept = default;

        explicit unique_sentry(Once& once) noexcept
          {
            Once* locked = once.do_try_lock_opt();
            this->m_once = locked;
          }

        unique_sentry(unique_sentry&& other) noexcept
          {
            this->m_once = other.m_once;
            other.m_once = nullptr;
          }

        unique_sentry&
        operator=(unique_sentry&& other) & noexcept
          {
            if(this->m_once == other.m_once)
              return *this;

            this->abort();
            this->m_once = other.m_once;
            other.m_once = nullptr;
            return *this;
          }

        unique_sentry&
        swap(unique_sentry& other) noexcept
          {
            ::std::swap(this->m_once, other.m_once);
            return *this;
          }

        explicit constexpr operator
        bool() const noexcept
          {
            return this->m_once != nullptr;
          }

        ~unique_sentry()
          {
            this->abort();
          }

      public:
        void
        lock(Once& once) noexcept
          {
            if(this->m_once == &once)
              return;

            Once* locked = once.do_try_lock_opt();  // note lock first
            this->abort();
            this->m_once = locked;
          }

        void
        abort() noexcept
          {
            if(this->m_once == nullptr)
              return;

            this->m_once->do_abort();
            this->m_once = nullptr;
          }

        void
        complete() noexcept
          {
            if(this->m_once == nullptr)
              return;

            this->m_once->do_complete();
            this->m_once = nullptr;
          }
      };
  };

inline
void
swap(Once::unique_sentry& lhs, Once::unique_sentry& rhs) noexcept
  {
    lhs.swap(rhs);
  }

}  // namespace poseidon
#endif
