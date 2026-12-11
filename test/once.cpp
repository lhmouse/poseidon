// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/base/once.hpp"
#include <time.h>   // ::clock_gettime()
#include <atomic>
#include <thread>
#include <vector>
using namespace ::poseidon;

// These are used by the multi-threaded tests below.
static Once s_once_a;
static ::std::atomic<int> s_count_init_a;
static ::std::atomic<int> s_count_done_a;
static ::std::atomic<int> s_payload_a;

static
void
thread_complete_once()
  {
    Once::unique_sentry sentry(s_once_a);
    if(sentry) {
      // Exactly one thread shall be granted the right to initialize.
      s_count_init_a += 1;
      ::usleep(10000);  // let the other threads start waiting
      s_payload_a.store(1234);
      sentry.complete();
    }

    // Every thread shall observe the value that has been written above.
    POSEIDON_TEST_CHECK(s_payload_a.load() == 1234);
    s_count_done_a += 1;
  }

static Once s_once_b;
static ::std::atomic<int> s_stage_b;
static ::std::atomic<int> s_payload_b;

static
void
thread_abort_once()
  {
    Once::unique_sentry sentry(s_once_b);
    if(sentry) {
      // This thread shall be able to retry after the previous attempt failed.
      s_payload_b.store(5678);
      sentry.complete();
    }

    POSEIDON_TEST_CHECK(s_payload_b.load() == 5678);
    s_stage_b += 1;
  }

static Once s_once_c;
static long s_cpu_ns_c[4];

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
thread_measure_cpu(size_t index)
  {
    long t0 = get_thread_cpu_ns();
    Once::unique_sentry sentry(s_once_c);
    sentry.complete();
    s_cpu_ns_c[index] = get_thread_cpu_ns() - t0;
  }

int
main()
  {
    // Make sure that a deadlock or a livelock is reported as a failure.
    ::alarm(30);

    // The whole object has to be a single 4-byte aligned word, which is what
    // is passed to the kernel as the futex word.
    POSEIDON_TEST_CHECK(sizeof(Once) == 4);
    POSEIDON_TEST_CHECK(alignof(Once) == 4);

    // Single-threaded semantics.
    Once once_0;
    Once::unique_sentry sentry_0;
    POSEIDON_TEST_CHECK(!sentry_0);

    sentry_0.lock(once_0);
    POSEIDON_TEST_CHECK(sentry_0);

    sentry_0.complete();
    POSEIDON_TEST_CHECK(!sentry_0);

    // A completed object can't be locked any more.
    Once::unique_sentry sentry_1(once_0);
    POSEIDON_TEST_CHECK(!sentry_1);

    // An aborted attempt leaves the object in its initial state.
    Once once_1;
    Once::unique_sentry sentry_2(once_1);
    POSEIDON_TEST_CHECK(sentry_2);

    sentry_2.abort();
    POSEIDON_TEST_CHECK(!sentry_2);

    Once::unique_sentry sentry_3(once_1);
    POSEIDON_TEST_CHECK(sentry_3);

    sentry_3.complete();
    POSEIDON_TEST_CHECK(!sentry_3);

    Once::unique_sentry sentry_4(once_1);
    POSEIDON_TEST_CHECK(!sentry_4);

    // Locking another object releases the one that has been locked before.
    Once once_2;
    Once once_3;
    Once::unique_sentry sentry_5(once_2);
    POSEIDON_TEST_CHECK(sentry_5);

    sentry_5.lock(once_3);
    POSEIDON_TEST_CHECK(sentry_5);

    Once::unique_sentry sentry_6(once_2);  // `once_2` has been released
    POSEIDON_TEST_CHECK(sentry_6);

    sentry_6.complete();
    sentry_5.complete();
    POSEIDON_TEST_CHECK(!sentry_5);
    POSEIDON_TEST_CHECK(!sentry_6);

    // Moves and swaps.
    Once once_4;
    Once::unique_sentry sentry_7(once_4);
    POSEIDON_TEST_CHECK(sentry_7);

    Once::unique_sentry sentry_8(::std::move(sentry_7));
    POSEIDON_TEST_CHECK(!sentry_7);
    POSEIDON_TEST_CHECK(sentry_8);

    sentry_7 = ::std::move(sentry_8);
    POSEIDON_TEST_CHECK(sentry_7);
    POSEIDON_TEST_CHECK(!sentry_8);

    // A self-move shall not release the lock. Note that the indirection is
    // required in order not to trigger `-Wself-move`.
    Once::unique_sentry* self = &sentry_7;
    sentry_7 = ::std::move(*self);
    POSEIDON_TEST_CHECK(sentry_7);

    Once::unique_sentry sentry_9;
    ::poseidon::swap(sentry_7, sentry_9);
    POSEIDON_TEST_CHECK(!sentry_7);
    POSEIDON_TEST_CHECK(sentry_9);

    sentry_9.abort();
    POSEIDON_TEST_CHECK(!sentry_9);

    // The object is unlocked again after the abort.
    Once::unique_sentry sentry_10(once_4);
    POSEIDON_TEST_CHECK(sentry_10);
    sentry_10.complete();

    // Now let a number of threads contend for the same object. None of them
    // shall be able to proceed before the object has been initialized.
    ::std::vector<::std::thread> threads;
    for(int i = 0;  i < 16;  ++i)
      threads.emplace_back(thread_complete_once);

    for(::std::thread& thread : threads)
      thread.join();

    POSEIDON_TEST_CHECK(s_count_init_a.load() == 1);
    POSEIDON_TEST_CHECK(s_count_done_a.load() == 16);
    POSEIDON_TEST_CHECK(s_payload_a.load() == 1234);

    // A thread that is waiting shall be woken up if the initialization is
    // aborted, and it shall be granted the right to retry.
    {
      Once::unique_sentry holder(s_once_b);
      POSEIDON_TEST_CHECK(holder);

      ::std::thread thread(thread_abort_once);
      ::usleep(100000);  // let the thread block in `Once::unique_sentry`

      // The waiting thread shall not have proceeded, even though the object
      // is locked and `done` is clear. Note that `locked` and `done` must
      // denote different bits.
      POSEIDON_TEST_CHECK(s_stage_b.load() == 0);
      POSEIDON_TEST_CHECK(s_payload_b.load() == 0);

      holder.abort();
      thread.join();

      POSEIDON_TEST_CHECK(s_stage_b.load() == 1);
      POSEIDON_TEST_CHECK(s_payload_b.load() == 5678);
    }

    // Waiting threads shall sleep in the kernel rather than spin, which would
    // show up as their own CPU time.
    {
      Once::unique_sentry holder(s_once_c);
      POSEIDON_TEST_CHECK(holder);

      ::std::vector<::std::thread> waiters;
      for(size_t i = 0;  i < 4;  ++i)
        waiters.emplace_back(thread_measure_cpu, i);

      ::usleep(300000);
      holder.abort();

      for(::std::thread& thread : waiters)
        thread.join();
    }

    for(long cpu_ns : s_cpu_ns_c)
      POSEIDON_TEST_CHECK(cpu_ns < 100000000);
  }
