// This file is part of Poseidon.
// Copyright (C) 2022-2027 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../http/http_value.hpp"
#include "../../utils.hpp"
#include <asteria/rocket/ascii_numget.hpp>
namespace poseidon {
namespace {

constexpr
bool
do_is_ctl_or_sep(char ch) noexcept
  {
    // https://www.rfc-editor.org/rfc/rfc2616#section-2.2
    return ((ch >= 0x00) && (ch <= 0x20)) || (ch == 0x7F)
           || (ch == '\\') || (ch == '"')
           || (ch == '(') || (ch == ')') || (ch == '<') || (ch == '>')
           || (ch == '@') || (ch == ',') || (ch == ';') || (ch == ':')
           || (ch == '/') || (ch == '[') || (ch == ']') || (ch == '?')
           || (ch == '=') || (ch == '{') || (ch == '}');
  }

constexpr
bool
do_is_ctl_or_unquoted_sep(char ch) noexcept
  {
    return ((ch >= 0x00) && (ch <= 0x20)) || (ch == 0x7F)
           || (ch == '=') || (ch == ',') || (ch == ';');
  }

constexpr
bool
do_is_ctl_or_ws(char ch) noexcept
  {
    return ((ch >= 0x00) && (ch <= 0x20)) || (ch == 0x7F);
  }

}  // namespace

HTTP_Value::
~HTTP_Value()
  {
  }

POSEIDON_VISIBILITY_HIDDEN
void
HTTP_Value::
do_guess_nonstring_values() noexcept
  {
    size_t pos = this->m_str.find_not_of(" \t");
    if(pos == this->m_str.npos)
      return;

    const char* t = this->m_str.data() + pos;
    size_t tlen = this->m_str.rfind_not_of(" \t") - pos + 1;

    // Try parsing the string as a number. If the string does not contain a
    // decimal point, then it is cast to both an integer and a floating-point
    // number.
    ::asteria::ascii_numget numg;
    if(numg.parse_DI(t, tlen) == tlen) {
      numg.cast_I(this->m_int, INT64_MIN, INT64_MAX);
      numg.cast_D(this->m_dbl, -HUGE_VAL, HUGE_VAL);
      this->m_value_mask |= value_mask_int | value_mask_dbl;
    }
    else if(numg.parse_DD(t, tlen) == tlen) {
      numg.cast_D(this->m_dbl, -HUGE_VAL, HUGE_VAL);
      this->m_value_mask |= value_mask_dbl;
    }

    // Try parsing the string as a date-time value.
    // https://www.rfc-editor.org/rfc/rfc1123.html#page-55
    // https://www.rfc-editor.org/rfc/rfc9651.html#section-3.3.7
    if(this->m_dt.parse(chars_view(t, tlen)) == tlen)
      this->m_value_mask |= value_mask_dt;
    else if((tlen >= 2) && (t[0] == '@') && (numg.parse_DU(t + 1, tlen - 1) == tlen - 1)) {
      numg.cast_I(this->m_int, 0, INT64_MAX);
      this->m_dt = system_clock::from_time_t(this->m_int);
      this->m_value_mask |= value_mask_dt;
    }

    // Try parsing the string as a boolean value.
    // https://www.rfc-editor.org/rfc/rfc9651.html#section-3.3.6
    if((tlen == 2) && (t[0] == '?') && (t[1] >= '0') && (t[1] <= '1')) {
      this->m_bool = t[1] & 1;
      this->m_value_mask |= value_mask_bool;
    }
  }

size_t
HTTP_Value::
parse_quoted_string_partial(chars_view str)
  {
    if((str.n < 2) || (str[0] != '"'))
      return 0;

    const char* curp = str.p + 1;
    intptr_t plain = 1;

    while((*curp != '"') || (plain == 0)) {
      // A previous escape character exists if `plain` equals zero.
      if((*curp != '\\') || (plain == 0))
        this->m_str.push_back(*curp);
      else
        plain = -1;

      curp ++;
      plain ++;

      // Fail if there is no closing quote.
      if(curp == str.p + str.n)
        return 0;
    }

    this->m_value_mask = value_mask_str;
    return static_cast<size_t>(curp + 1 - str.p);
  }

size_t
HTTP_Value::
parse_datetime_partial(chars_view str)
  {
    size_t acc_len = this->m_dt.parse(str);
    if(acc_len == 0)
      return 0;

    this->m_str.assign(str.p, acc_len);
    this->m_value_mask = value_mask_raw | value_mask_dt;
    return acc_len;
  }

size_t
HTTP_Value::
parse_token_partial(chars_view str)
  {
    if(str.n == 0)
      return 0;

    auto eptr = ::std::find_if(str.p, str.p + str.n, do_is_ctl_or_sep);
    this->m_str.assign(str.p, eptr);
    this->m_value_mask = value_mask_raw;
    this->do_guess_nonstring_values();
    return static_cast<size_t>(eptr - str.p);
  }

size_t
HTTP_Value::
parse_unquoted_partial(chars_view str)
  {
    if(str.n == 0)
      return 0;

    auto eptr = ::std::find_if(str.p, str.p + str.n, do_is_ctl_or_unquoted_sep);
    this->m_str.assign(str.p, eptr);
    this->m_value_mask = value_mask_raw;
    this->do_guess_nonstring_values();
    return static_cast<size_t>(eptr - str.p);
  }

size_t
HTTP_Value::
parse(chars_view str)
  {
    if((str.n != 0) && (str.p[0] == '"'))
      if(size_t acc_len = this->parse_quoted_string_partial(str))
        return acc_len;

    if(size_t acc_len = this->parse_datetime_partial(str))
      return acc_len;

    if(size_t acc_len = this->parse_unquoted_partial(str))
      return acc_len;

    return 0;
  }

tinyfmt&
HTTP_Value::
print_to(tinyfmt& fmt) const
  {
    if(this->m_value_mask & value_mask_raw)
      return fmt << this->m_str;

    if(this->m_value_mask & value_mask_int)
      return fmt << this->m_int;

    if(this->m_value_mask & value_mask_dbl)
      return fmt << this->m_dbl;

    if(this->m_value_mask & value_mask_dt) {
      char temp[30];
      size_t len = this->m_dt.print_rfc1123_partial(temp);
      return fmt.putn(temp, len);
    }

    if(this->m_value_mask & value_mask_bool)
      return fmt.putn("?0\0?1" + 3U * this->m_bool, 2);

    if(this->m_value_mask & value_mask_str) {
      // Check whether the string has to be quoted.
      const char* eptr = this->m_str.data() + this->m_str.size();
      const char* pos = ::std::find_if(this->m_str.data(), eptr, do_is_ctl_or_sep);
      if(pos == eptr)
        fmt.putn(this->m_str.data(), this->m_str.size());
      else {
        fmt.putc('"');
        fmt.putn(this->m_str.data(), static_cast<size_t>(pos - this->m_str.data()));
        do {
          if((*pos == '\\') || (*pos == '"')) {
            // Escape it.
            char seq[2] = { '\\', *pos };
            ++ pos;
            fmt.putn(seq, 2);
          }
          else if(do_is_ctl_or_ws(*pos)) {
            // Replace this sequence of control and space characters with a
            // single space.
            fmt.putc(' ');
            pos = ::std::find_if_not(pos + 1, eptr, do_is_ctl_or_ws);
          }
          else {
            // Write this sequence verbatim.
            const char* next_pos = ::std::find_if(pos + 1, eptr, do_is_ctl_or_sep);
            fmt.putn(pos, static_cast<size_t>(next_pos - pos));
            pos = next_pos;
          }
        } while(pos != eptr);
        fmt.putc('"');
      }
      return fmt;
    }

    return fmt;
  }

cow_string
HTTP_Value::
to_string() const
  {
    tinyfmt_str fmt;
    this->print_to(fmt);
    return fmt.extract_string();
  }

}  // namespace poseidon
