// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../base/datetime.hpp"
#include "../../utils.hpp"
#include <time.h>
namespace poseidon {
namespace {

int
do_parse_integer_lz2(const char*& rptr, const char* eptr)
  {
    if(eptr - rptr < 2)
      return -1;

    switch(rptr[0]) {
      case '0' ... '9':
        if((rptr[1] >= '0') && (rptr[1] <= '9')) {
          rptr += 2;
          return (rptr[-2] - '0') * 10 + (rptr[-1] - '0');
        }
        else
          return -1;

      default:
        return -1;
    }
  }

void
do_format_integer_lz2(char*& wptr, int value)
  {
    ASTERIA_ASSERT(value >= 0);
    wptr[0] = static_cast<char>('0' + value / 10 % 10);
    wptr[1] = static_cast<char>('0' + value % 10);
    wptr += 2;
  }

int
do_parse_integer_sp2(const char*& rptr, const char* eptr)
  {
    if(eptr - rptr < 2)
      return -1;

    switch(rptr[0]) {
      case ' ':
        if((rptr[1] >= '0') && (rptr[1] <= '9')) {
          rptr += 2;
          return rptr[-1] - '0';
        }
        else
          return -1;

      case '0' ... '9':
        if((rptr[1] >= '0') && (rptr[1] <= '9')) {
          rptr += 2;
          return (rptr[-2] - '0') * 10 + (rptr[-1] - '0');
        }
        else
          return -1;

      default:
        return -1;
    }
  }

void
do_format_integer_sp2(char*& wptr, int value)
  {
    ASTERIA_ASSERT(value >= 0);
    wptr[0] = (value < 10) ? ' ' : static_cast<char>('0' + value / 10 % 10);
    wptr[1] = static_cast<char>('0' + value % 10);
    wptr += 2;
  }

int
do_parse_weekday_short(const char*& rptr, const char* eptr)
  {
    if(eptr - rptr < 3)
      return -1;

    switch(rptr[0]) {
      case 'S':
        if((rptr[1] == 'u') && (rptr[2] == 'n')) {
          rptr += 3;
          return 0;
        }
        else if((rptr[1] == 'a') && (rptr[2] == 't')) {
          rptr += 3;
          return 6;
        }
        else
          return -1;

      case 'M':
        if((rptr[1] == 'o') && (rptr[2] == 'n')) {
          rptr += 3;
          return 1;
        }
        else
          return -1;

      case 'T':
        if((rptr[1] == 'u') && (rptr[2] == 'e')) {
          rptr += 3;
          return 2;
        }
        else if((rptr[1] == 'h') && (rptr[2] == 'u')) {
          rptr += 3;
          return 4;
        }
        else
          return -1;

      case 'W':
        if((rptr[1] == 'e') && (rptr[2] == 'd')) {
          rptr += 3;
          return 3;
        }
        else
          return -1;

      case 'F':
        if((rptr[1] == 'r') && (rptr[2] == 'i')) {
          rptr += 3;
          return 5;
        }
        else
          return -1;

      default:
        return -1;
    }
  }

void
do_format_weekday_short(char*& wptr, int weekday)
  {
    switch(weekday) {
      case 0:
        ::memcpy(wptr, "Sun", 4);
        wptr += 3;
        return;

      case 1:
        ::memcpy(wptr, "Mon", 4);
        wptr += 3;
        return;

      case 2:
        ::memcpy(wptr, "Tue", 4);
        wptr += 3;
        return;

      case 3:
        ::memcpy(wptr, "Wed", 4);
        wptr += 3;
        return;

      case 4:
        ::memcpy(wptr, "Thu", 4);
        wptr += 3;
        return;

      case 5:
        ::memcpy(wptr, "Fri", 4);
        wptr += 3;
        return;

      case 6:
        ::memcpy(wptr, "Sat", 4);
        wptr += 3;
        return;

      default:
        ASTERIA_ASSERT(false);
    }
  }

int
do_parse_weekday_full(const char*& rptr, const char* eptr)
  {
    if(eptr - rptr < 6)
      return -1;

    switch(rptr[0]) {
      case 'S':
        if((rptr[1] == 'u') && (rptr[2] == 'n') && (rptr[3] == 'd')
            && (rptr[4] == 'a') && (rptr[5] == 'y')) {
          rptr += 6;
          return 0;
        }
        else if((eptr - rptr >= 8) && (rptr[1] == 'a') && (rptr[2] == 't')
            && (rptr[3] == 'u') && (rptr[4] == 'r') && (rptr[5] == 'd')
            && (rptr[6] == 'a') && (rptr[7] == 'y')) {
          rptr += 8;
          return 6;
        }
        else
          return -1;

      case 'M':
        if((rptr[1] == 'o') && (rptr[2] == 'n') && (rptr[3] == 'd')
            && (rptr[4] == 'a') && (rptr[5] == 'y')) {
          rptr += 6;
          return 1;
        }
        else
          return -1;

      case 'T':
        if((eptr - rptr >= 7) && (rptr[1] == 'u') && (rptr[2] == 'e')
            && (rptr[3] == 's') && (rptr[4] == 'd') && (rptr[5] == 'a')
            && (rptr[6] == 'y')) {
          rptr += 7;
          return 2;
        }
        else if((eptr - rptr >= 8) && (rptr[1] == 'h') && (rptr[2] == 'u')
            && (rptr[3] == 'r') && (rptr[4] == 's') && (rptr[5] == 'd')
            && (rptr[6] == 'a') && (rptr[7] == 'y')) {
          rptr += 8;
          return 4;
        }
        else
          return -1;

      case 'W':
        if((eptr - rptr >= 9) && (rptr[1] == 'e') && (rptr[2] == 'd')
            && (rptr[3] == 'n') && (rptr[4] == 'e') && (rptr[5] == 's')
            && (rptr[6] == 'd') && (rptr[7] == 'a') && (rptr[8] == 'y')) {
          rptr += 9;
          return 3;
        }
        else
          return -1;

      case 'F':
        if((eptr - rptr >= 6) && (rptr[1] == 'r') && (rptr[2] == 'i')
            && (rptr[3] == 'd') && (rptr[4] == 'a') && (rptr[5] == 'y')) {
          rptr += 6;
          return 5;
        }
        else
          return -1;

      default:
        return -1;
    }
  }

void
do_format_weekday_full(char*& wptr, int weekday)
  {
    switch(weekday) {
      case 0:
        ::memcpy(wptr, "Sunday\0", 8);
        wptr += 6;
        return;

      case 1:
        ::memcpy(wptr, "Monday\0", 8);
        wptr += 6;
        return;

      case 2:
        ::memcpy(wptr, "Tuesday", 8);
        wptr += 7;
        return;

      case 3:
        ::memcpy(wptr, "Wednesday", 9);
        wptr += 9;
        return;

      case 4:
        ::memcpy(wptr, "Thursday", 8);
        wptr += 8;
        return;

      case 5:
        ::memcpy(wptr, "Friday\0", 8);
        wptr += 6;
        return;

      case 6:
        ::memcpy(wptr, "Saturday", 8);
        wptr += 8;
        return;

      default:
        ASTERIA_ASSERT(false);
    }
  }

int
do_parse_month_short(const char*& rptr, const char* eptr)
  {
    if(eptr - rptr < 3)
      return -1;

    switch(rptr[0]) {
      case 'J':
        if((rptr[1] == 'a') && (rptr[2] == 'n')) {
          rptr += 3;
          return 0;
        }
        else if((rptr[1] == 'u') && (rptr[2] == 'n')) {
          rptr += 3;
          return 5;
        }
        else if((rptr[1] == 'u') && (rptr[2] == 'l')) {
          rptr += 3;
          return 6;
        }
        else
          return -1;

      case 'F':
        if((rptr[1] == 'e') && (rptr[2] == 'b')) {
          rptr += 3;
          return 1;
        }
        else
          return -1;

      case 'M':
        if((rptr[1] == 'a') && (rptr[2] == 'r')) {
          rptr += 3;
          return 2;
        }
        else if((rptr[1] == 'a') && (rptr[2] == 'y')) {
          rptr += 3;
          return 4;
        }
        else
          return -1;

      case 'A':
        if((rptr[1] == 'p') && (rptr[2] == 'r')) {
          rptr += 3;
          return 3;
        }
        else if((rptr[1] == 'u') && (rptr[2] == 'g')) {
          rptr += 3;
          return 7;
        }
        else
          return -1;

      case 'S':
        if((rptr[1] == 'e') && (rptr[2] == 'p')) {
          rptr += 3;
          return 8;
        }
        else
          return -1;

      case 'O':
        if((rptr[1] == 'c') && (rptr[2] == 't')) {
          rptr += 3;
          return 9;
        }
        else
          return -1;

      case 'N':
        if((rptr[1] == 'o') && (rptr[2] == 'v')) {
          rptr += 3;
          return 10;
        }
        else
          return -1;

      case 'D':
        if((rptr[1] == 'e') && (rptr[2] == 'c')) {
          rptr += 3;
          return 11;
        }
        else
          return -1;

      default:
        return -1;
    }
  }

void
do_format_month_short(char*& wptr, int month)
  {
    switch(month) {
      case 0:
        ::memcpy(wptr, "Jan", 4);
        wptr += 3;
        return;

      case 1:
        ::memcpy(wptr, "Feb", 4);
        wptr += 3;
        return;

      case 2:
        ::memcpy(wptr, "Mar", 4);
        wptr += 3;
        return;

      case 3:
        ::memcpy(wptr, "Apr", 4);
        wptr += 3;
        return;

      case 4:
        ::memcpy(wptr, "May", 4);
        wptr += 3;
        return;

      case 5:
        ::memcpy(wptr, "Jun", 4);
        wptr += 3;
        return;

      case 6:
        ::memcpy(wptr, "Jul", 4);
        wptr += 3;
        return;

      case 7:
        ::memcpy(wptr, "Aug", 4);
        wptr += 3;
        return;

      case 8:
        ::memcpy(wptr, "Sep", 4);
        wptr += 3;
        return;

      case 9:
        ::memcpy(wptr, "Oct", 4);
        wptr += 3;
        return;

      case 10:
        ::memcpy(wptr, "Nov", 4);
        wptr += 3;
        return;

      case 11:
        ::memcpy(wptr, "Dec", 4);
        wptr += 3;
        return;

      default:
        ASTERIA_ASSERT(false);
    }
  }

bool
do_parse_char(const char*& rptr, const char* eptr, char c)
  {
    if((rptr != eptr) && (*rptr == c)) {
      rptr ++;
      return true;
    }
    else
      return false;
  }

void
do_format_char(char*& wptr, char c)
  {
    *(wptr ++) = c;
  }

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
    const char* rptr = str;
    const char* eptr = str + 29;
    struct tm tm;
    tm.tm_wday = do_parse_weekday_short(rptr, eptr);
    do_parse_char(rptr, eptr, ',');
    do_parse_char(rptr, eptr, ' ');
    tm.tm_mday = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_mon = do_parse_month_short(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_year = do_parse_integer_lz2(rptr, eptr) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_hour = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_min = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_sec = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    do_parse_char(rptr, eptr, 'G');
    do_parse_char(rptr, eptr, 'M');
    do_parse_char(rptr, eptr, 'T');

    if(rptr != eptr)
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return static_cast<size_t>(rptr - str);
  }

size_t
DateTime::
parse_rfc850_partial(const char* str, size_t n)
  {
    // `Sunday, 06-Nov-94 08:49:37 GMT`
    const char* rptr = str;
    const char* eptr = str + n;
    struct tm tm;
    tm.tm_wday = do_parse_weekday_full(rptr, eptr);
    do_parse_char(rptr, eptr, ',');
    do_parse_char(rptr, eptr, ' ');
    tm.tm_mday = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, '-');
    tm.tm_mon = do_parse_month_short(rptr, eptr);
    do_parse_char(rptr, eptr, '-');
    tm.tm_year = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_hour = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_min = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_sec = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    do_parse_char(rptr, eptr, 'G');
    do_parse_char(rptr, eptr, 'M');
    do_parse_char(rptr, eptr, 'T');

    if(rptr != eptr)
      return 0;

    // RFC 9110 5.6.7: A two-digit year that appears to be more than 50 years
    // in the future refers to the most recent past year with the same last two
    // digits.
    struct timespec ts_now;
    ::clock_gettime(CLOCK_REALTIME, &ts_now);
    struct tm tm_now;
    ::gmtime_r(&(ts_now.tv_sec), &tm_now);
    ASTERIA_ASSERT(tm_now.tm_year >= 0);
    tm.tm_year += tm_now.tm_year / 100 * 100;
    if(tm.tm_year > tm_now.tm_year + 50)  // wrap around
      tm.tm_year -= 100;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return static_cast<size_t>(rptr - str);
  }

size_t
DateTime::
parse_asctime_partial(const char* str)
  {
    // `Sun Nov  6 08:49:37 1994`
    const char* rptr = str;
    const char* eptr = str + 24;
    struct tm tm;
    tm.tm_wday = do_parse_weekday_short(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_mon = do_parse_month_short(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_mday = do_parse_integer_sp2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_hour = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_min = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_sec = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_year = do_parse_integer_lz2(rptr, eptr) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(rptr, eptr);

    if(rptr != eptr)
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return static_cast<size_t>(rptr - str);
  }

size_t
DateTime::
parse_cookie_partial(const char* str)
  {
    // `Sun, 06-Nov-1994 08:49:37 GMT`
    const char* rptr = str;
    const char* eptr = str + 29;
    struct tm tm;
    tm.tm_wday = do_parse_weekday_short(rptr, eptr);
    do_parse_char(rptr, eptr, ',');
    do_parse_char(rptr, eptr, ' ');
    tm.tm_mday = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, '-');
    tm.tm_mon = do_parse_month_short(rptr, eptr);
    do_parse_char(rptr, eptr, '-');
    tm.tm_year = do_parse_integer_lz2(rptr, eptr) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_hour = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_min = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_sec = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    do_parse_char(rptr, eptr, 'G');
    do_parse_char(rptr, eptr, 'M');
    do_parse_char(rptr, eptr, 'T');

    if(rptr != eptr)
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return static_cast<size_t>(rptr - str);
  }

size_t
DateTime::
parse_git_partial(const char* str, size_t n)
  {
    // `1994-11-06 16:49:37 +0800`
    const char* rptr = str;
    const char* eptr = str + n;
    struct tm tm;
    int gmtoff = INT_MAX;
    tm.tm_year = do_parse_integer_lz2(rptr, eptr) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, '-');
    tm.tm_mon = do_parse_integer_lz2(rptr, eptr) - 1;
    do_parse_char(rptr, eptr, '-');
    tm.tm_mday = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ' ');
    tm.tm_hour = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_min = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_sec = do_parse_integer_lz2(rptr, eptr);

    // Time zone offset is optional.
    if(do_parse_char(rptr, eptr, ' ')) {
      int mult;
      if(do_parse_char(rptr, eptr, '+'))
        mult = 1;
      else if(do_parse_char(rptr, eptr, '-'))
        mult = -1;
      else
        return 0;

      gmtoff = do_parse_integer_lz2(rptr, eptr) * 3600 * mult;
      gmtoff += do_parse_integer_lz2(rptr, eptr) * 60 * mult;
    }

    if(rptr != eptr)
      return 0;

    if(gmtoff == INT_MAX) {
      // Time is local.
      tm.tm_isdst = -1;
      this->m_tp = system_clock::from_time_t(::mktime(&tm));
    }
    else {
      // GMT is not subject to DST.
      tm.tm_isdst = 0;
      this->m_tp = system_clock::from_time_t(::timegm(&tm) - gmtoff);
    }
    return static_cast<size_t>(rptr - str);
  }

size_t
DateTime::
parse_iso8601_partial(const char* str, size_t n)
  {
    // `1994-11-06T16:49:37+08:00`
    const char* rptr = str;
    const char* eptr = str + n;
    struct tm tm;
    tm.tm_year = do_parse_integer_lz2(rptr, eptr) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, '-');
    tm.tm_mon = do_parse_integer_lz2(rptr, eptr) - 1;
    do_parse_char(rptr, eptr, '-');
    tm.tm_mday = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, 'T');
    tm.tm_hour = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_min = do_parse_integer_lz2(rptr, eptr);
    do_parse_char(rptr, eptr, ':');
    tm.tm_sec = do_parse_integer_lz2(rptr, eptr);

    if(rptr == eptr) {
      // Time is local.
      tm.tm_isdst = -1;
      this->m_tp = system_clock::from_time_t(::mktime(&tm));
      return static_cast<size_t>(rptr - str);
    }

    int gmtoff;
    if(do_parse_char(rptr, eptr, 'Z'))
      gmtoff = 0;
    else {
      int mult;
      if(do_parse_char(rptr, eptr, '+'))
        mult = 1;
      else if(do_parse_char(rptr, eptr, '-'))
        mult = -1;
      else
        return 0;

      gmtoff = do_parse_integer_lz2(rptr, eptr) * 3600 * mult;
      do_parse_char(rptr, eptr, ':');
      gmtoff += do_parse_integer_lz2(rptr, eptr) * 60 * mult;
    }

    if(rptr != eptr)
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm) - gmtoff);
    return static_cast<size_t>(rptr - str);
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

    if(str.n >= 19)
      if(size_t acc_len = this->parse_iso8601_partial(str.p, str.n))
        return acc_len;

    return 0;
  }

size_t
DateTime::
print_rfc1123_partial(char* str) const noexcept
  {
    // Clamp the timestamp so it will not overflow.
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    // `Sun, 06 Nov 1994 08:49:37 GMT`
    char* wptr = str;
    do_format_weekday_short(wptr, tm.tm_wday);
    do_format_char(wptr, ',');
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_mday);
    do_format_char(wptr, ' ');
    do_format_month_short(wptr, tm.tm_mon);
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, 19 + tm.tm_year / 100);
    do_format_integer_lz2(wptr, tm.tm_year % 100);
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_hour);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_min);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_sec);
    do_format_char(wptr, ' ');
    do_format_char(wptr, 'G');
    do_format_char(wptr, 'M');
    do_format_char(wptr, 'T');

    *wptr = 0;
    return static_cast<size_t>(wptr - str);
  }

size_t
DateTime::
print_rfc850_partial(char* str) const noexcept
  {
    // Clamp the timestamp so it will not overflow.
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    // `Sunday, 06-Nov-94 08:49:37 GMT`
    char* wptr = str;
    do_format_weekday_full(wptr, tm.tm_wday);
    do_format_char(wptr, ',');
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_mday);
    do_format_char(wptr, '-');
    do_format_month_short(wptr, tm.tm_mon);
    do_format_char(wptr, '-');
    do_format_integer_lz2(wptr, tm.tm_year % 100);
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_hour);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_min);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_sec);
    do_format_char(wptr, ' ');
    do_format_char(wptr, 'G');
    do_format_char(wptr, 'M');
    do_format_char(wptr, 'T');

    *wptr = 0;
    return static_cast<size_t>(wptr - str);
  }

size_t
DateTime::
print_asctime_partial(char* str) const noexcept
  {
    // Clamp the timestamp so it will not overflow.
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    // `Sun Nov  6 08:49:37 1994`
    char* wptr = str;
    do_format_weekday_short(wptr, tm.tm_wday);
    do_format_char(wptr, ' ');
    do_format_month_short(wptr, tm.tm_mon);
    do_format_char(wptr, ' ');
    do_format_integer_sp2(wptr, tm.tm_mday);
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_hour);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_min);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_sec);
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, 19 + tm.tm_year / 100);
    do_format_integer_lz2(wptr, tm.tm_year % 100);

    *wptr = 0;
    return static_cast<size_t>(wptr - str);
  }

size_t
DateTime::
print_cookie_partial(char* str) const noexcept
  {
    // Clamp the timestamp so it will not overflow.
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::gmtime_r(&(ts.tv_sec), &tm);

    // `Sun, 06-Nov-1994 08:49:37 GMT`
    char* wptr = str;
    do_format_weekday_short(wptr, tm.tm_wday);
    do_format_char(wptr, ',');
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_mday);
    do_format_char(wptr, '-');
    do_format_month_short(wptr, tm.tm_mon);
    do_format_char(wptr, '-');
    do_format_integer_lz2(wptr, 19 + tm.tm_year / 100);
    do_format_integer_lz2(wptr, tm.tm_year % 100);
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_hour);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_min);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_sec);
    do_format_char(wptr, ' ');
    do_format_char(wptr, 'G');
    do_format_char(wptr, 'M');
    do_format_char(wptr, 'T');

    *wptr = 0;
    return static_cast<size_t>(wptr - str);
  }

size_t
DateTime::
print_git_partial(char* str) const noexcept
  {
    // Clamp the timestamp so it will not overflow.
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::localtime_r(&(ts.tv_sec), &tm);

    // `1994-11-06 16:49:37 +0800`
    char* wptr = str;
    do_format_integer_lz2(wptr, 19 + tm.tm_year / 100);
    do_format_integer_lz2(wptr, tm.tm_year % 100);
    do_format_char(wptr, '-');
    do_format_integer_lz2(wptr, tm.tm_mon + 1);
    do_format_char(wptr, '-');
    do_format_integer_lz2(wptr, tm.tm_mday);
    do_format_char(wptr, ' ');
    do_format_integer_lz2(wptr, tm.tm_hour);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_min);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_sec);
    do_format_char(wptr, ' ');
    do_format_char(wptr, (tm.tm_gmtoff >= 0) ? '+' : '-');
    do_format_integer_lz2(wptr, ::std::abs(static_cast<int>(tm.tm_gmtoff)) / 3600);
    do_format_integer_lz2(wptr, ::std::abs(static_cast<int>(tm.tm_gmtoff)) / 60 % 60);

    *wptr = 0;
    return static_cast<size_t>(wptr - str);
  }

size_t
DateTime::
print_iso8601_partial(char* str) const noexcept
  {
    // Clamp the timestamp so it will not overflow.
    struct timespec ts;
    timespec_from_system_time(ts, this->m_tp);
    ts.tv_sec = clamp_cast<::time_t>(ts.tv_sec, -2208988800, 253402300799);
    struct tm tm;
    ::localtime_r(&(ts.tv_sec), &tm);

    // `1994-11-06T16:49:37+08:00`
    char* wptr = str;
    do_format_integer_lz2(wptr, 19 + tm.tm_year / 100);
    do_format_integer_lz2(wptr, tm.tm_year % 100);
    do_format_char(wptr, '-');
    do_format_integer_lz2(wptr, tm.tm_mon + 1);
    do_format_char(wptr, '-');
    do_format_integer_lz2(wptr, tm.tm_mday);
    do_format_char(wptr, 'T');
    do_format_integer_lz2(wptr, tm.tm_hour);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_min);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, tm.tm_sec);
    do_format_char(wptr, (tm.tm_gmtoff >= 0) ? '+' : '-');
    do_format_integer_lz2(wptr, ::std::abs(static_cast<int>(tm.tm_gmtoff)) / 3600);
    do_format_char(wptr, ':');
    do_format_integer_lz2(wptr, ::std::abs(static_cast<int>(tm.tm_gmtoff)) / 60 % 60);

    *wptr = 0;
    return static_cast<size_t>(wptr - str);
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
