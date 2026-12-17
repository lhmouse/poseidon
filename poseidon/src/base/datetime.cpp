// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../base/datetime.hpp"
#include "../../utils.hpp"
#include <time.h>
namespace poseidon {
namespace {

struct Parser_Context
  {
    const char* rptr;
    const char* eptr;
    bool locked = false;
  };

int
do_parse_integer_lz2(Parser_Context& c)
  {
    if(::std::exchange(c.locked, true) == true)
      return -1;

    if(c.eptr - c.rptr < 2)
      return -1;

    switch(c.rptr[0]) {
      case '0' ... '9':
        if((c.rptr[1] >= '0') && (c.rptr[1] <= '9')) {
          c.rptr += 2;
          c.locked = false;
          return (c.rptr[-2] - '0') * 10 + (c.rptr[-1] - '0');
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
do_parse_integer_sp2(Parser_Context& c)
  {
    if(::std::exchange(c.locked, true) == true)
      return -1;

    if(c.eptr - c.rptr < 2)
      return -1;

    switch(c.rptr[0]) {
      case ' ':
        if((c.rptr[1] >= '0') && (c.rptr[1] <= '9')) {
          c.rptr += 2;
          c.locked = false;
          return c.rptr[-1] - '0';
        }
        else
          return -1;

      case '0' ... '9':
        if((c.rptr[1] >= '0') && (c.rptr[1] <= '9')) {
          c.rptr += 2;
          c.locked = false;
          return (c.rptr[-2] - '0') * 10 + (c.rptr[-1] - '0');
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
do_parse_weekday_short(Parser_Context& c)
  {
    if(::std::exchange(c.locked, true) == true)
      return -1;

    if(c.eptr - c.rptr < 3)
      return -1;

    switch(c.rptr[0]) {
      case 'S':
        if((c.rptr[1] == 'u') && (c.rptr[2] == 'n')) {
          c.rptr += 3;
          c.locked = false;
          return 0;
        }
        else if((c.rptr[1] == 'a') && (c.rptr[2] == 't')) {
          c.rptr += 3;
          c.locked = false;
          return 6;
        }
        else
          return -1;

      case 'M':
        if((c.rptr[1] == 'o') && (c.rptr[2] == 'n')) {
          c.rptr += 3;
          c.locked = false;
          return 1;
        }
        else
          return -1;

      case 'T':
        if((c.rptr[1] == 'u') && (c.rptr[2] == 'e')) {
          c.rptr += 3;
          c.locked = false;
          return 2;
        }
        else if((c.rptr[1] == 'h') && (c.rptr[2] == 'u')) {
          c.rptr += 3;
          c.locked = false;
          return 4;
        }
        else
          return -1;

      case 'W':
        if((c.rptr[1] == 'e') && (c.rptr[2] == 'd')) {
          c.rptr += 3;
          c.locked = false;
          return 3;
        }
        else
          return -1;

      case 'F':
        if((c.rptr[1] == 'r') && (c.rptr[2] == 'i')) {
          c.rptr += 3;
          c.locked = false;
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
do_parse_weekday_full(Parser_Context& c)
  {
    if(::std::exchange(c.locked, true) == true)
      return -1;

    if(c.eptr - c.rptr < 6)
      return -1;

    switch(c.rptr[0]) {
      case 'S':
        if((c.rptr[1] == 'u') && (c.rptr[2] == 'n') && (c.rptr[3] == 'd')
            && (c.rptr[4] == 'a') && (c.rptr[5] == 'y')) {
          c.rptr += 6;
          c.locked = false;
          return 0;
        }
        else if((c.eptr - c.rptr >= 8) && (c.rptr[1] == 'a') && (c.rptr[2] == 't')
            && (c.rptr[3] == 'u') && (c.rptr[4] == 'r') && (c.rptr[5] == 'd')
            && (c.rptr[6] == 'a') && (c.rptr[7] == 'y')) {
          c.rptr += 8;
          c.locked = false;
          return 6;
        }
        else
          return -1;

      case 'M':
        if((c.rptr[1] == 'o') && (c.rptr[2] == 'n') && (c.rptr[3] == 'd')
            && (c.rptr[4] == 'a') && (c.rptr[5] == 'y')) {
          c.rptr += 6;
          c.locked = false;
          return 1;
        }
        else
          return -1;

      case 'T':
        if((c.eptr - c.rptr >= 7) && (c.rptr[1] == 'u') && (c.rptr[2] == 'e')
            && (c.rptr[3] == 's') && (c.rptr[4] == 'd') && (c.rptr[5] == 'a')
            && (c.rptr[6] == 'y')) {
          c.rptr += 7;
          c.locked = false;
          return 2;
        }
        else if((c.eptr - c.rptr >= 8) && (c.rptr[1] == 'h') && (c.rptr[2] == 'u')
            && (c.rptr[3] == 'r') && (c.rptr[4] == 's') && (c.rptr[5] == 'd')
            && (c.rptr[6] == 'a') && (c.rptr[7] == 'y')) {
          c.rptr += 8;
          c.locked = false;
          return 4;
        }
        else
          return -1;

      case 'W':
        if((c.eptr - c.rptr >= 9) && (c.rptr[1] == 'e') && (c.rptr[2] == 'd')
            && (c.rptr[3] == 'n') && (c.rptr[4] == 'e') && (c.rptr[5] == 's')
            && (c.rptr[6] == 'd') && (c.rptr[7] == 'a') && (c.rptr[8] == 'y')) {
          c.rptr += 9;
          c.locked = false;
          return 3;
        }
        else
          return -1;

      case 'F':
        if((c.eptr - c.rptr >= 6) && (c.rptr[1] == 'r') && (c.rptr[2] == 'i')
            && (c.rptr[3] == 'd') && (c.rptr[4] == 'a') && (c.rptr[5] == 'y')) {
          c.rptr += 6;
          c.locked = false;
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
do_parse_month_short(Parser_Context& c)
  {
    if(::std::exchange(c.locked, true) == true)
      return -1;

    if(c.eptr - c.rptr < 3)
      return -1;

    switch(c.rptr[0]) {
      case 'J':
        if((c.rptr[1] == 'a') && (c.rptr[2] == 'n')) {
          c.rptr += 3;
          c.locked = false;
          return 0;
        }
        else if((c.rptr[1] == 'u') && (c.rptr[2] == 'n')) {
          c.rptr += 3;
          c.locked = false;
          return 5;
        }
        else if((c.rptr[1] == 'u') && (c.rptr[2] == 'l')) {
          c.rptr += 3;
          c.locked = false;
          return 6;
        }
        else
          return -1;

      case 'F':
        if((c.rptr[1] == 'e') && (c.rptr[2] == 'b')) {
          c.rptr += 3;
          c.locked = false;
          return 1;
        }
        else
          return -1;

      case 'M':
        if((c.rptr[1] == 'a') && (c.rptr[2] == 'r')) {
          c.rptr += 3;
          c.locked = false;
          return 2;
        }
        else if((c.rptr[1] == 'a') && (c.rptr[2] == 'y')) {
          c.rptr += 3;
          c.locked = false;
          return 4;
        }
        else
          return -1;

      case 'A':
        if((c.rptr[1] == 'p') && (c.rptr[2] == 'r')) {
          c.rptr += 3;
          c.locked = false;
          return 3;
        }
        else if((c.rptr[1] == 'u') && (c.rptr[2] == 'g')) {
          c.rptr += 3;
          c.locked = false;
          return 7;
        }
        else
          return -1;

      case 'S':
        if((c.rptr[1] == 'e') && (c.rptr[2] == 'p')) {
          c.rptr += 3;
          c.locked = false;
          return 8;
        }
        else
          return -1;

      case 'O':
        if((c.rptr[1] == 'c') && (c.rptr[2] == 't')) {
          c.rptr += 3;
          c.locked = false;
          return 9;
        }
        else
          return -1;

      case 'N':
        if((c.rptr[1] == 'o') && (c.rptr[2] == 'v')) {
          c.rptr += 3;
          c.locked = false;
          return 10;
        }
        else
          return -1;

      case 'D':
        if((c.rptr[1] == 'e') && (c.rptr[2] == 'c')) {
          c.rptr += 3;
          c.locked = false;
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

int
do_parse_char(Parser_Context& c, char ch)
  {
    if(::std::exchange(c.locked, true) == true)
      return -1;

    if((c.rptr != c.eptr) && (c.rptr[0] == ch)) {
      c.rptr ++;
      c.locked = false;
      return static_cast<unsigned char>(ch);
    }
    else
      return -1;
  }

void
do_format_char(char*& wptr, char c)
  {
    *(wptr ++) = c;
  }

bool
do_validate_datetime(const struct tm& tm)
  {
    return (tm.tm_mon >= 0) && (tm.tm_mon <= 11)
        && (tm.tm_mday >= 1) && (tm.tm_mday <= 31)
        && (tm.tm_hour >= 0) && (tm.tm_hour <= 23)
        && (tm.tm_min >= 0) && (tm.tm_min <= 59)
        && (tm.tm_sec >= 0) && (tm.tm_sec <= 60);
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
    // Set the source string. The length is fixed.
    Parser_Context c = { };
    c.rptr = str;
    c.eptr = str + 29;

    // `Sun, 06 Nov 1994 08:49:37 GMT`
    struct tm tm;
    tm.tm_wday = do_parse_weekday_short(c);
    do_parse_char(c, ',');
    do_parse_char(c, ' ');
    tm.tm_mday = do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    tm.tm_mon = do_parse_month_short(c);
    do_parse_char(c, ' ');
    tm.tm_year = do_parse_integer_lz2(c) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    tm.tm_hour = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_min = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_sec = do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    do_parse_char(c, 'G');
    do_parse_char(c, 'M');
    do_parse_char(c, 'T');

    if(c.locked || (c.rptr != c.eptr) || !do_validate_datetime(tm))
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return static_cast<size_t>(c.rptr - str);
  }

size_t
DateTime::
parse_rfc850_partial(const char* str, size_t n)
  {
    // Set the source string. The length shall be within [30,33].
    Parser_Context c = { };
    c.rptr = str;
    c.eptr = str + n;

    // `Sunday, 06-Nov-94 08:49:37 GMT`
    struct tm tm;
    tm.tm_wday = do_parse_weekday_full(c);
    do_parse_char(c, ',');
    do_parse_char(c, ' ');
    tm.tm_mday = do_parse_integer_lz2(c);
    do_parse_char(c, '-');
    tm.tm_mon = do_parse_month_short(c);
    do_parse_char(c, '-');
    tm.tm_year = do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    tm.tm_hour = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_min = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_sec = do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    do_parse_char(c, 'G');
    do_parse_char(c, 'M');
    do_parse_char(c, 'T');

    if(c.locked || (c.rptr != c.eptr) || !do_validate_datetime(tm))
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
    return static_cast<size_t>(c.rptr - str);
  }

size_t
DateTime::
parse_asctime_partial(const char* str)
  {
    // Set the source string. The length shall be 24.
    Parser_Context c = { };
    c.rptr = str;
    c.eptr = str + 24;

    // `Sun Nov  6 08:49:37 1994`
    struct tm tm;
    tm.tm_wday = do_parse_weekday_short(c);
    do_parse_char(c, ' ');
    tm.tm_mon = do_parse_month_short(c);
    do_parse_char(c, ' ');
    tm.tm_mday = do_parse_integer_sp2(c);
    do_parse_char(c, ' ');
    tm.tm_hour = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_min = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_sec = do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    tm.tm_year = do_parse_integer_lz2(c) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(c);

    if(c.locked || (c.rptr != c.eptr) || !do_validate_datetime(tm))
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return static_cast<size_t>(c.rptr - str);
  }

size_t
DateTime::
parse_cookie_partial(const char* str)
  {
    // Set the source string. The length shall be 29.
    Parser_Context c = { };
    c.rptr = str;
    c.eptr = str + 29;

    // `Sun, 06-Nov-1994 08:49:37 GMT`
    struct tm tm;
    tm.tm_wday = do_parse_weekday_short(c);
    do_parse_char(c, ',');
    do_parse_char(c, ' ');
    tm.tm_mday = do_parse_integer_lz2(c);
    do_parse_char(c, '-');
    tm.tm_mon = do_parse_month_short(c);
    do_parse_char(c, '-');
    tm.tm_year = do_parse_integer_lz2(c) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    tm.tm_hour = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_min = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_sec = do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    do_parse_char(c, 'G');
    do_parse_char(c, 'M');
    do_parse_char(c, 'T');

    if(c.locked || (c.rptr != c.eptr) || !do_validate_datetime(tm))
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    this->m_tp = system_clock::from_time_t(::timegm(&tm));
    return static_cast<size_t>(c.rptr - str);
  }

size_t
DateTime::
parse_git_partial(const char* str, size_t n)
  {
    // Set the source string. The length shall be within [19, 25].
    Parser_Context c = { };
    c.rptr = str;
    c.eptr = str + n;

    // `1994-11-06 16:49:37 +0800`
    struct tm tm;
    tm.tm_year = do_parse_integer_lz2(c) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(c);
    do_parse_char(c, '-');
    tm.tm_mon = do_parse_integer_lz2(c) - 1;
    do_parse_char(c, '-');
    tm.tm_mday = do_parse_integer_lz2(c);
    do_parse_char(c, ' ');
    tm.tm_hour = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_min = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_sec = do_parse_integer_lz2(c);

    if(c.locked || !do_validate_datetime(tm))
      return 0;

    if(c.rptr == c.eptr) {
      // Time is local.
      tm.tm_isdst = -1;
      this->m_tp = system_clock::from_time_t(::mktime(&tm));
      return static_cast<size_t>(c.rptr - str);
    }

    int gmtoff_mult = 0, gmtoff_hh = 0, gmtoff_mm = 0;
    c.locked = true;
    if((c.eptr - c.rptr >= 6) && (c.rptr[0] == ' ') && (c.rptr[1] == '+')) {
      c.rptr += 2;
      c.locked = false;
      gmtoff_mult = 1;
      gmtoff_hh = do_parse_integer_lz2(c);
      gmtoff_mm = do_parse_integer_lz2(c);
    }
    else if((c.eptr - c.rptr >= 6) && (c.rptr[0] == ' ') && (c.rptr[1] == '-')) {
      c.rptr += 2;
      c.locked = false;
      gmtoff_mult = -1;
      gmtoff_hh = do_parse_integer_lz2(c);
      gmtoff_mm = do_parse_integer_lz2(c);
    }

    if(c.locked || (c.rptr != c.eptr) || (gmtoff_hh > 23) || (gmtoff_mm > 59))
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    time_t gmtoff = gmtoff_mult * (gmtoff_hh * 3600 + gmtoff_mm * 60);
    this->m_tp = system_clock::from_time_t(::timegm(&tm) - gmtoff);
    return static_cast<size_t>(c.rptr - str);
  }

size_t
DateTime::
parse_iso8601_partial(const char* str, size_t n)
  {
    // Set the source string. The length shall be within [19, 25].
    Parser_Context c = { };
    c.rptr = str;
    c.eptr = str + n;

    // `1994-11-06T16:49:37+08:00`
    struct tm tm;
    tm.tm_year = do_parse_integer_lz2(c) * 100 - 1900;
    tm.tm_year += do_parse_integer_lz2(c);
    do_parse_char(c, '-');
    tm.tm_mon = do_parse_integer_lz2(c) - 1;
    do_parse_char(c, '-');
    tm.tm_mday = do_parse_integer_lz2(c);
    do_parse_char(c, 'T');
    tm.tm_hour = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_min = do_parse_integer_lz2(c);
    do_parse_char(c, ':');
    tm.tm_sec = do_parse_integer_lz2(c);

    if(c.locked || !do_validate_datetime(tm))
      return 0;

    if(c.rptr == c.eptr) {
      // Time is local.
      tm.tm_isdst = -1;
      this->m_tp = system_clock::from_time_t(::mktime(&tm));
      return static_cast<size_t>(c.rptr - str);
    }

    int gmtoff_mult = 0, gmtoff_hh = 0, gmtoff_mm = 0;
    c.locked = true;
    if((c.eptr - c.rptr >= 1) && (c.rptr[0] == 'Z')) {
      c.rptr += 1;
      c.locked = false;
    }
    else if((c.eptr - c.rptr >= 6) && (c.rptr[0] == '+')) {
      c.rptr += 1;
      c.locked = false;
      gmtoff_mult = 1;
      gmtoff_hh = do_parse_integer_lz2(c);
      do_parse_char(c, ':');
      gmtoff_mm = do_parse_integer_lz2(c);
    }
    else if((c.eptr - c.rptr >= 6) && (c.rptr[0] == '-')) {
      c.rptr += 1;
      c.locked = false;
      gmtoff_mult = -1;
      gmtoff_hh = do_parse_integer_lz2(c);
      do_parse_char(c, ':');
      gmtoff_mm = do_parse_integer_lz2(c);
    }

    if(c.locked || (c.rptr != c.eptr) || (gmtoff_hh > 23) || (gmtoff_mm > 59))
      return 0;

    // GMT is not subject to DST.
    tm.tm_isdst = 0;
    time_t gmtoff = gmtoff_mult * (gmtoff_hh * 3600 + gmtoff_mm * 60);
    this->m_tp = system_clock::from_time_t(::timegm(&tm) - gmtoff);
    return static_cast<size_t>(c.rptr - str);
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

    // Terminate the string and return its length.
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

    // Terminate the string and return its length.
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

    // Terminate the string and return its length.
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

    // Terminate the string and return its length.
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

    // Terminate the string and return its length.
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

    // Terminate the string and return its length.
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
