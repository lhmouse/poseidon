// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/base/mutex.hpp"
#include <time.h>   // ::clock_gettime()
#include <atomic>
#include <thread>
#include <vector>
using namespace ::poseidon;

// Heavy contention on a single mutex. This exercises both the spinning path
// and the sleeping path.
static Mutex s_mtx_a;
static long s_count_a;  // protected by `s_mtx_a`
static ::std::atomic<int> s_inside_a;
static ::std::atomic<int> s_overlap_a;

static
void
thread_increment()
  {
    for(int k = 0;  k < 10000;  ++k) {
      Mutex::unique_lock lock(s_mtx_a);

      // No other thread shall be inside the critical section.
      if(s_inside_a.exchange(1) != 0)
        s_overlap_a += 1;

      s_count_a += 1;
      s_inside_a.store(0);
    }
  }

// Many mutexes at different addresses, so the spinning slots differ.
static Mutex s_mtx_b[16];
static long s_count_b[16];  // protected by `s_mtx_b`

static
void
thread_round_robin()
  {
    for(int k = 0;  k < 4800;  ++k) {
      size_t i = static_cast<size_t>(k) % 16;
      Mutex::unique_lock lock(s_mtx_b[i]);
      s_count_b[i] += 1;
    }
  }

// Threads that block on a held mutex.
static Mutex s_mtx_c;
static long s_count_c;  // protected by `s_mtx_c`
static long s_cpu_ns_c[8];

static
long
get_thread_cpu_ns()
  {
    ::timespec ts;
    ::clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return ts.tv_sec * 1000000000L + ts.tv_nsec;
  }

static
void
thread_block_on_mutex(size_t index)
  {
    long t0 = get_thread_cpu_ns();
    Mutex::unique_lock lock(s_mtx_c);
    s_count_c += 1;
    lock.unlock();
    s_cpu_ns_c[index] = get_thread_cpu_ns() - t0;
  }

int
main()
  {
    // Make sure that a deadlock or a livelock is reported as a failure.
    ::alarm(60);

    // The whole object has to be a single 4-byte aligned word, which is what
    // is passed to the kernel as the futex word.
    POSEIDON_TEST_CHECK(sizeof(Mutex) == 4);
    POSEIDON_TEST_CHECK(alignof(Mutex) == 4);

    // Single-threaded semantics.
    Mutex mtx_0;
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    Mutex::unique_lock lock_0;
    POSEIDON_TEST_CHECK(!lock_0);

    lock_0.lock(mtx_0);
    POSEIDON_TEST_CHECK(lock_0);
    POSEIDON_TEST_CHECK(mtx_0.locked());

    // Locking the same mutex again shall not deadlock.
    lock_0.lock(mtx_0);
    POSEIDON_TEST_CHECK(lock_0);
    POSEIDON_TEST_CHECK(mtx_0.locked());

    lock_0.unlock();
    POSEIDON_TEST_CHECK(!lock_0);
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    lock_0.unlock();  // no-op
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    {
      Mutex::unique_lock lock_1(mtx_0);
      POSEIDON_TEST_CHECK(lock_1);
      POSEIDON_TEST_CHECK(mtx_0.locked());
    }

    // The destructor releases the mutex.
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    // Relaying ownership locks the new mutex before releasing the old one.
    Mutex mtx_1;
    Mutex mtx_2;
    Mutex::unique_lock lock_2(mtx_1);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    lock_2.lock(mtx_2);
    POSEIDON_TEST_CHECK(lock_2);
    POSEIDON_TEST_CHECK(!mtx_1.locked());
    POSEIDON_TEST_CHECK(mtx_2.locked());

    lock_2.unlock();
    POSEIDON_TEST_CHECK(!mtx_2.locked());

    // Moves and swaps.
    Mutex::unique_lock lock_3(mtx_1);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    Mutex::unique_lock lock_4(::std::move(lock_3));
    POSEIDON_TEST_CHECK(!lock_3);
    POSEIDON_TEST_CHECK(lock_4);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    lock_3 = ::std::move(lock_4);
    POSEIDON_TEST_CHECK(lock_3);
    POSEIDON_TEST_CHECK(!lock_4);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    // A self-move shall not release the mutex. Note that the indirection is
    // required in order not to trigger `-Wself-move`.
    Mutex::unique_lock* self = &lock_3;
    lock_3 = ::std::move(*self);
    POSEIDON_TEST_CHECK(lock_3);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    // Move-assigning over a held lock releases the old mutex.
    Mutex::unique_lock lock_5(mtx_2);
    POSEIDON_TEST_CHECK(mtx_2.locked());

    lock_5 = ::std::move(lock_3);
    POSEIDON_TEST_CHECK(!mtx_2.locked());
    POSEIDON_TEST_CHECK(mtx_1.locked());
    POSEIDON_TEST_CHECK(lock_5);
    POSEIDON_TEST_CHECK(!lock_3);

    Mutex::unique_lock lock_6;
    ::poseidon::swap(lock_5, lock_6);
    POSEIDON_TEST_CHECK(!lock_5);
    POSEIDON_TEST_CHECK(lock_6);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    lock_6.unlock();
    POSEIDON_TEST_CHECK(!mtx_1.locked());

    // Let a number of threads contend for the same mutex. Only one of them
    // may be inside the critical section at any time.
    ::std::vector<::std::thread> threads;
    for(int i = 0;  i < 8;  ++i)
      threads.emplace_back(thread_increment);

    for(::std::thread& thread : threads)
      thread.join();

    POSEIDON_TEST_CHECK(s_overlap_a.load() == 0);
    POSEIDON_TEST_CHECK(s_count_a == 8 * 10000);
    POSEIDON_TEST_CHECK(!s_mtx_a.locked());

    // The same, with several mutexes.
    threads.clear();
    for(int i = 0;  i < 8;  ++i)
      threads.emplace_back(thread_round_robin);

    for(::std::thread& thread : threads)
      thread.join();

    for(long count : s_count_b)
      POSEIDON_TEST_CHECK(count == 8 * 300);

    for(Mutex& mtx : s_mtx_b)
      POSEIDON_TEST_CHECK(!mtx.locked());

    // Threads that are blocked by a held mutex shall all be woken up, one
    // after another, once it is released. They shall sleep in the kernel
    // rather than spin, which would show up as their own CPU time.
    {
      Mutex::unique_lock holder(s_mtx_c);
      POSEIDON_TEST_CHECK(holder);

      threads.clear();
      for(size_t i = 0;  i < 8;  ++i)
        threads.emplace_back(thread_block_on_mutex, i);

      ::usleep(300000);  // let the threads block
      POSEIDON_TEST_CHECK(s_count_c == 0);

      holder.unlock();
      for(::std::thread& thread : threads)
        thread.join();
    }

    POSEIDON_TEST_CHECK(s_count_c == 8);
    POSEIDON_TEST_CHECK(!s_mtx_c.locked());

    for(long cpu_ns : s_cpu_ns_c)
      POSEIDON_TEST_CHECK(cpu_ns < 100000000);
  }
