// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../base/datetime.hpp"
#include "../../utils.hpp"
#include <time.h>
namespace poseidon {
namespace {


// TODO remove this
::locale_t
do_create_c_locale()
  {
    ::locale_t loc = ::newlocale(0, "C.UTF-8", nullptr);
    if(!loc)
      loc = ::newlocale(0, "C", nullptr);
    if(!loc)
      ASTERIA_TERMINATE(("Could not initialize C locale: ${errno:full}"));
    return loc;
  }

// TODO remove this
const ::locale_t c_locale = do_create_c_locale();

constexpr char s_weekdays_short[][4] =
  {
    "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
  };

constexpr char s_weekdays_full[][12] =
  {
    "Sunday", "Monday", "Tuesday", "Wednesday",
    "Thursday", "Friday", "Saturday"
  };

constexpr char s_months_short[][4] =
  {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
  };

}  // namespace

DateTime::
DateTime(chars_view str)
  {
    if(this->parse(str) != str.n)
      POSEIDON_THROW(("Failed to parse date/time string `$1`"), str);
  }

size_t
DateTime::
parse_rfc1123_partial(const char* str)
  {
    // `Sun, 06 Nov 1994 08:49:37 GMT`
    char temp[32];
    size_t len = ::strnlen(str, 29);
    ::memcpy(temp, str, len);
    temp[len] = 0;

    struct tm tm;
    char* eptr = ::strptime_l(temp, "%a, %d %b %Y %T GMT", &tm, c_locale);
    if(eptr != temp + len)
      return 0;

    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return len;
  }

size_t
DateTime::
parse_rfc850_partial(const char* str, size_t n)
  {
    // `Sunday, 06-Nov-94 08:49:37 GMT`
    char temp[40];
    size_t len = ::strnlen(str, ::std::min<size_t>(n, 33));
    ::memcpy(temp, str, len);
    temp[len] = 0;

    struct tm tm;
    char* eptr = ::strptime_l(temp, "%A, %d-%b-%y %T GMT", &tm, c_locale);
    if(eptr != temp + len)
      return 0;

    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return len;
  }

size_t
DateTime::
parse_asctime_partial(const char* str)
  {
    // `Sun Nov  6 08:49:37 1994`
    char temp[32];
    size_t len = ::strnlen(str, 24);
    ::memcpy(temp, str, len);
    temp[len] = 0;

    struct tm tm;
    char* eptr = ::strptime_l(temp, "%a %b %e %T %Y", &tm, c_locale);
    if(eptr != temp + len)
      return 0;

    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return len;
  }

size_t
DateTime::
parse_cookie_partial(const char* str)
  {
    // `Sun, 06-Nov-1994 08:49:37 GMT`
    char temp[32];
    size_t len = ::strnlen(str, 29);
    ::memcpy(temp, str, len);
    temp[len] = 0;

    struct tm tm;
    char* eptr = ::strptime_l(temp, "%a, %d-%b-%Y %T GMT", &tm, c_locale);
    if(eptr != temp + len)
      return 0;

    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return len;
  }

size_t
DateTime::
parse_git_partial(const char* str, size_t n)
  {
    // `1994-11-06 16:49:37 +0800`
    char temp[32];
    size_t len = ::strnlen(str, ::std::min<size_t>(n, 25));
    ::memcpy(temp, str, len);
    temp[len] = 0;

    struct tm tm;
    char* eptr = ::strptime_l(temp, "%Y-%m-%d %T", &tm, c_locale);
    if(!eptr)
      return 0;

    if(eptr == temp + len) {
      // Time is local.
      tm.tm_isdst = -1;
      this->m_tp = system_clock::from_time_t(::mktime(&tm));
      return len;
    }

    eptr = ::strptime_l(eptr, "%z", &tm, c_locale);
    if(eptr != temp + len)
      return 0;

    tm.tm_isdst = 0;
    time_t saved_gmtoff = tm.tm_gmtoff;
    this->m_tp = system_clock::from_time_t(::timegm(&tm) - saved_gmtoff);
    return len;
  }

size_t
DateTime::
parse(chars_view str)
  {
    // A string with an erroneous length will not be accepted, so we just need to
    // check for possibilities by `str.n`.
    if(str.n >= 29)
      if(size_t acc_len = this->parse_rfc1123_partial(str.p))
        return acc_len;

    if(str.n >= 30)
      if(size_t acc_len = this->parse_rfc850_partial(str.p, str.n))
        return acc_len;

    if(str.n >= 24)
      if(size_t acc_len = this->parse_asctime_partial(str.p))
        return acc_len;

    if(str.n >= 29)
      if(size_t acc_len = this->parse_cookie_partial(str.p))
        return acc_len;

    if(str.n >= 19)
      if(size_t acc_len = this->parse_git_partial(str.p, str.n))
        return acc_len;

    return 0;
  }

size_t
DateTime::
print_rfc1123_partial(char* str) const noexcept
  {
    // `Sun, 06 Nov 1994 08:49:37 GMT`
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_nsec = 0;
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    size_t len = ::strftime_l(str, 30, "%a, %d %b %Y %T GMT", &tm, c_locale);
    ASTERIA_ASSERT(len == 29);
    return len;
  }

size_t
DateTime::
print_rfc850_partial(char* str) const noexcept
  {
    // `Sunday, 06-Nov-94 08:49:37 GMT`
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_nsec = 0;
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    size_t len = ::strftime_l(str, 34, "%A, %d-%b-%y %T GMT", &tm, c_locale);
    ASTERIA_ASSERT((len >= 30) && (len <= 33));
    return len;
  }

size_t
DateTime::
print_asctime_partial(char* str) const noexcept
  {
    // `Sun Nov  6 08:49:37 1994`
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_nsec = 0;
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    size_t len = ::strftime_l(str, 25, "%a %b %e %T %Y", &tm, c_locale);
    ASTERIA_ASSERT(len == 24);
    return len;
  }

size_t
DateTime::
print_cookie_partial(char* str) const noexcept
  {
    // `Sun, 06-Nov-1994 08:49:37 GMT`
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_nsec = 0;
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    size_t len = ::strftime_l(str, 30, "%a, %d-%b-%Y %T GMT", &tm, c_locale);
    ASTERIA_ASSERT(len == 29);
    return len;
  }

size_t
DateTime::
print_git_partial(char* str) const noexcept
  {
    // `1994-11-06 16:49:37 +0800`
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_nsec = 0;
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::localtime_r(&(ts.tv_sec), &tm);

    size_t len = ::strftime_l(str, 26, "%Y-%m-%d %T %z", &tm, c_locale);
    ASTERIA_ASSERT(len == 25);
    return len;
  }

tinyfmt&
DateTime::
print_to(tinyfmt& fmt) const
  {
    char str[64];
    size_t len = this->print_git_partial(str);
    return fmt.putn(str, len);
  }

cow_string
DateTime::
to_string() const
  {
    char str[64];
    size_t len = this->print_git_partial(str);
    return cow_string(str, len);
  }

}  // namespace poseidon
