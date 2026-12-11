// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/base/recursive_mutex.hpp"
#include <time.h>   // ::clock_gettime()
#include <atomic>
#include <thread>
#include <vector>
using namespace ::poseidon;

// Heavy contention on a single mutex, with nested locking.
static Recursive_Mutex s_mtx_a;
static long s_count_a;  // protected by `s_mtx_a`
static ::std::atomic<int> s_inside_a;
static ::std::atomic<int> s_overlap_a;

static
void
thread_increment()
  {
    for(int k = 0;  k < 10000;  ++k) {
      // Hold the mutex one to three times.
      Recursive_Mutex::unique_lock locks[3];
      for(int d = 0;  d <= k % 3;  ++d)
        locks[d].lock(s_mtx_a);

      // No other thread shall be inside the critical section.
      if(s_inside_a.exchange(1) != 0)
        s_overlap_a += 1;

      s_count_a += 1;
      s_inside_a.store(0);
    }
  }

// A mutex that is partially unlocked is still owned.
static Recursive_Mutex s_mtx_b;
static ::std::atomic<int> s_stage_b;

static
void
thread_lock_b()
  {
    s_stage_b.store(1);
    Recursive_Mutex::unique_lock lock(s_mtx_b);
    s_stage_b.store(2);
  }

// Threads that block on a held mutex.
static Recursive_Mutex s_mtx_c;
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
    Recursive_Mutex::unique_lock lock(s_mtx_c);
    s_count_c += 1;
    lock.unlock();
    s_cpu_ns_c[index] = get_thread_cpu_ns() - t0;
  }

int
main()
  {
    // Make sure that a deadlock or a livelock is reported as a failure.
    ::alarm(60);

    // Single-threaded semantics.
    Recursive_Mutex mtx_0;
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    Recursive_Mutex::unique_lock lock_0;
    POSEIDON_TEST_CHECK(!lock_0);

    lock_0.lock(mtx_0);
    POSEIDON_TEST_CHECK(lock_0);
    POSEIDON_TEST_CHECK(mtx_0.locked());

    // Locking the same mutex through the same lock does nothing, so a single
    // unlock shall release the mutex.
    lock_0.lock(mtx_0);
    lock_0.unlock();
    POSEIDON_TEST_CHECK(!lock_0);
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    lock_0.unlock();  // no-op
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    // The mutex is recursive, so the same thread can lock it again through
    // another lock. It shall be released after the last one is released.
    {
      Recursive_Mutex::unique_lock lock_1(mtx_0);
      POSEIDON_TEST_CHECK(mtx_0.locked());

      Recursive_Mutex::unique_lock lock_2(mtx_0);
      POSEIDON_TEST_CHECK(mtx_0.locked());

      Recursive_Mutex::unique_lock lock_3;
      lock_3.lock(mtx_0);
      POSEIDON_TEST_CHECK(mtx_0.locked());

      lock_2.unlock();
      POSEIDON_TEST_CHECK(mtx_0.locked());

      lock_1.unlock();
      POSEIDON_TEST_CHECK(mtx_0.locked());

      lock_3.unlock();
      POSEIDON_TEST_CHECK(!mtx_0.locked());
    }

    // The destructor releases the mutex only once.
    {
      Recursive_Mutex::unique_lock lock_1(mtx_0);
      {
        Recursive_Mutex::unique_lock lock_2(mtx_0);
        POSEIDON_TEST_CHECK(mtx_0.locked());
      }
      POSEIDON_TEST_CHECK(mtx_0.locked());
    }
    POSEIDON_TEST_CHECK(!mtx_0.locked());

    // Deep nesting.
    {
      ::std::vector<Recursive_Mutex::unique_lock> locks;
      for(int i = 0;  i < 1000;  ++i)
        locks.emplace_back(mtx_0);

      bool still_locked = true;
      while(locks.size() > 1) {
        still_locked = still_locked && mtx_0.locked();
        locks.pop_back();
      }

      POSEIDON_TEST_CHECK(still_locked);
      POSEIDON_TEST_CHECK(mtx_0.locked());
      locks.pop_back();
      POSEIDON_TEST_CHECK(!mtx_0.locked());
    }

    // Relaying ownership locks the new mutex before releasing the old one.
    Recursive_Mutex mtx_1;
    Recursive_Mutex mtx_2;
    Recursive_Mutex::unique_lock lock_4(mtx_1);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    lock_4.lock(mtx_2);
    POSEIDON_TEST_CHECK(lock_4);
    POSEIDON_TEST_CHECK(!mtx_1.locked());
    POSEIDON_TEST_CHECK(mtx_2.locked());

    // If the old mutex is also held by another lock, it stays locked.
    Recursive_Mutex::unique_lock lock_5(mtx_1);
    Recursive_Mutex::unique_lock lock_6(mtx_1);
    lock_5.lock(mtx_2);
    POSEIDON_TEST_CHECK(mtx_1.locked());
    POSEIDON_TEST_CHECK(mtx_2.locked());

    lock_6.unlock();
    POSEIDON_TEST_CHECK(!mtx_1.locked());
    POSEIDON_TEST_CHECK(mtx_2.locked());

    lock_4.unlock();
    POSEIDON_TEST_CHECK(mtx_2.locked());

    lock_5.unlock();
    POSEIDON_TEST_CHECK(!mtx_2.locked());

    // Moves and swaps.
    Recursive_Mutex::unique_lock lock_7(mtx_1);
    Recursive_Mutex::unique_lock lock_8(::std::move(lock_7));
    POSEIDON_TEST_CHECK(!lock_7);
    POSEIDON_TEST_CHECK(lock_8);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    lock_7 = ::std::move(lock_8);
    POSEIDON_TEST_CHECK(lock_7);
    POSEIDON_TEST_CHECK(!lock_8);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    // A self-move shall not release the mutex. Note that the indirection is
    // required in order not to trigger `-Wself-move`.
    Recursive_Mutex::unique_lock* self = &lock_7;
    lock_7 = ::std::move(*self);
    POSEIDON_TEST_CHECK(lock_7);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    // Move-assigning over a held lock releases the old mutex.
    Recursive_Mutex::unique_lock lock_9(mtx_2);
    lock_9 = ::std::move(lock_7);
    POSEIDON_TEST_CHECK(!mtx_2.locked());
    POSEIDON_TEST_CHECK(mtx_1.locked());

    Recursive_Mutex::unique_lock lock_10;
    ::poseidon::swap(lock_9, lock_10);
    POSEIDON_TEST_CHECK(!lock_9);
    POSEIDON_TEST_CHECK(lock_10);
    POSEIDON_TEST_CHECK(mtx_1.locked());

    lock_10.unlock();
    POSEIDON_TEST_CHECK(!mtx_1.locked());

    // Let a number of threads contend for the same mutex, with nested locking.
    // Only one of them may be inside the critical section at any time.
    ::std::vector<::std::thread> threads;
    for(int i = 0;  i < 8;  ++i)
      threads.emplace_back(thread_increment);

    for(::std::thread& thread : threads)
      thread.join();

    POSEIDON_TEST_CHECK(s_overlap_a.load() == 0);
    POSEIDON_TEST_CHECK(s_count_a == 8 * 10000);
    POSEIDON_TEST_CHECK(!s_mtx_a.locked());

    // Another thread shall be kept blocked until the owner has released the
    // mutex as many times as it has locked it.
    {
      Recursive_Mutex::unique_lock owner_1(s_mtx_b);
      Recursive_Mutex::unique_lock owner_2(s_mtx_b);
      Recursive_Mutex::unique_lock owner_3(s_mtx_b);

      ::std::thread thread(thread_lock_b);
      ::usleep(100000);  // let the thread block
      POSEIDON_TEST_CHECK(s_stage_b.load() == 1);

      owner_3.unlock();
      owner_2.unlock();
      ::usleep(100000);
      POSEIDON_TEST_CHECK(s_stage_b.load() == 1);
      POSEIDON_TEST_CHECK(s_mtx_b.locked());

      owner_1.unlock();
      thread.join();
      POSEIDON_TEST_CHECK(s_stage_b.load() == 2);
    }

    POSEIDON_TEST_CHECK(!s_mtx_b.locked());

    // Threads that are blocked by a held mutex shall all be woken up, one
    // after another, once it is released. They shall sleep in the kernel
    // rather than spin, which would show up as their own CPU time.
    {
      Recursive_Mutex::unique_lock holder_1(s_mtx_c);
      Recursive_Mutex::unique_lock holder_2(s_mtx_c);

      threads.clear();
      for(size_t i = 0;  i < 8;  ++i)
        threads.emplace_back(thread_block_on_mutex, i);

      ::usleep(300000);  // let the threads block
      POSEIDON_TEST_CHECK(s_count_c == 0);

      holder_2.unlock();
      ::usleep(50000);
      POSEIDON_TEST_CHECK(s_count_c == 0);

      holder_1.unlock();
      for(::std::thread& thread : threads)
        thread.join();
    }

    POSEIDON_TEST_CHECK(s_count_c == 8);
    POSEIDON_TEST_CHECK(!s_mtx_c.locked());

    for(long cpu_ns : s_cpu_ns_c)
      POSEIDON_TEST_CHECK(cpu_ns < 100000000);
  }
