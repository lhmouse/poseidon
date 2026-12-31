// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_HTTP_HTTP_VALUE_
#define POSEIDON_HTTP_HTTP_VALUE_

#include "../fwd.hpp"
#include "../base/datetime.hpp"
namespace poseidon {

class HTTP_Value
  {
  private:
    enum : uint8_t
      {
        value_mask_raw  = 0b00000001,
        value_mask_str  = 0b00000010,  // maybe quoted
        value_mask_int  = 0b00000100,
        value_mask_dbl  = 0b00001000,
        value_mask_dt   = 0b00010000,
        value_mask_bool = 0b00100000,
      };

    uint8_t m_value_mask = 0;
    array<char, 6> m_reserved = { };
    bool m_bool = false;
    cow_string m_str;
    int64_t m_int = 0;
    double m_dbl = 0;
    DateTime m_dt;

  public:
    // Value constructors
    constexpr HTTP_Value(nullptr_t = nullptr) noexcept
      {
      }

    HTTP_Value&
    operator=(nullptr_t) & noexcept
      {
        this->clear();
        return *this;
      }

    HTTP_Value(const cow_string& str) noexcept
      :
        m_value_mask(value_mask_str), m_str(str)
      {
      }

    HTTP_Value&
    operator=(const cow_string& str) & noexcept
      {
        this->m_value_mask = value_mask_str;
        this->m_str = str;
        return *this;
      }

    HTTP_Value&
    operator=(cow_string&& str) & noexcept
      {
        this->m_value_mask = value_mask_str;
        this->m_str = move(str);
        return *this;
      }

    template<size_t N>
    HTTP_Value(const char (*ps)[N]) noexcept
      :
        m_value_mask(value_mask_str), m_str(ps)
      {
      }

    template<size_t N>
    HTTP_Value&
    operator=(const char (*ps)[N]) & noexcept
      {
        this->m_value_mask = value_mask_str;
        this->m_str = ps;
        return *this;
      }

    HTTP_Value(int num) noexcept
      :
        m_value_mask(value_mask_int), m_int(num)
      {
      }

    HTTP_Value&
    operator=(int num) & noexcept
      {
        this->m_value_mask = value_mask_int;
        this->m_int = num;
        return *this;
      }

    HTTP_Value(long num) noexcept
      :
        m_value_mask(value_mask_int), m_int(num)
      {
      }

    HTTP_Value&
    operator=(long num) & noexcept
      {
        this->m_value_mask = value_mask_int;
        this->m_int = num;
        return *this;
      }

    HTTP_Value(long long num) noexcept
      :
        m_value_mask(value_mask_int), m_int(num)
      {
      }

    HTTP_Value&
    operator=(long long num) & noexcept
      {
        this->m_value_mask = value_mask_int;
        this->m_int = num;
        return *this;
      }

    HTTP_Value(double num) noexcept
      :
        m_value_mask(value_mask_dbl), m_dbl(num)
      {
      }

    HTTP_Value&
    operator=(double num) & noexcept
      {
        this->m_value_mask = value_mask_dbl;
        this->m_dbl = num;
        return *this;
      }

    HTTP_Value(const DateTime& dt) noexcept
      :
        m_value_mask(value_mask_dt), m_dt(dt)
      {
      }

    HTTP_Value&
    operator=(const DateTime& dt) & noexcept
      {
        this->m_value_mask = value_mask_dt;
        this->m_dt = dt;
        return *this;
      }

    HTTP_Value(const system_time& dt) noexcept
      :
        m_value_mask(value_mask_dt), m_dt(dt)
      {
      }

    HTTP_Value&
    operator=(const system_time& dt) & noexcept
      {
        this->m_value_mask = value_mask_dt;
        this->m_dt = dt;
        return *this;
      }

    HTTP_Value(bool b) noexcept
      :
        m_value_mask(value_mask_bool), m_bool(b)
      {
      }

    HTTP_Value&
    operator=(bool b) & noexcept
      {
        this->m_value_mask = value_mask_bool;
        this->m_bool = b;
        return *this;
      }

    HTTP_Value&
    swap(HTTP_Value& other) noexcept
      {
        ::std::swap(this->m_value_mask, other.m_value_mask);
        this->m_str.swap(other.m_str);
        ::std::swap(this->m_int, other.m_int);
        ::std::swap(this->m_dbl, other.m_dbl);
        this->m_dt.swap(other.m_dt);
        ::std::swap(this->m_bool, other.m_bool);
        return *this;
      }

  private:
    void
    do_guess_nonstring_values() noexcept;

  public:
    HTTP_Value(const HTTP_Value&) = default;
    HTTP_Value(HTTP_Value&&) = default;
    HTTP_Value& operator=(const HTTP_Value&) & = default;
    HTTP_Value& operator=(HTTP_Value&&) & = default;
    ~HTTP_Value();

    // Sets this value to an empty string.
    void
    clear() noexcept
      {
        this->m_value_mask = 0;
        this->m_bool = false;
        this->m_str.clear();
        this->m_int = 0;
        this->m_dbl = 0;
        this->m_dt = system_time();
      }

    // Returns `true` if no value is set.
    bool
    is_null() const noexcept
      {
        return this->m_value_mask == 0;
      }

    // Returns `true` if this value has a string representation.
    bool
    is_string() const noexcept
      {
        return this->m_value_mask & (value_mask_raw | value_mask_str);
      }

    // Returns the string contained in this value.
    const cow_string&
    as_string() const
      {
        if(!(this->m_value_mask & (value_mask_raw | value_mask_str)))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no string representation");
        return this->m_str;
      }

    // Returns a pointer to the null-terminated string contained in this value.
    const char*
    as_string_c_str() const
      {
        if(!(this->m_value_mask & (value_mask_raw | value_mask_str)))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no string representation");
        return this->m_str.c_str();
      }

    // Returns the length of the string contained in this value.
    size_t
    as_string_length() const
      {
        if(!(this->m_value_mask & (value_mask_raw | value_mask_str)))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no string representation");
        return this->m_str.length();
      }

    // Returns `true` if this value has an integer representation.
    bool
    is_integer() const noexcept
      {
        return this->m_value_mask & value_mask_int;
      }

    // Returns the integer representation of this value.
    int64_t
    as_integer() const
      {
        if(!(this->m_value_mask & value_mask_int))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no integer representation");
        return this->m_int;
      }

    // Returns `true` if this value has a floating-point representation.
    bool
    is_double() const noexcept
      {
        return this->m_value_mask & value_mask_dbl;
      }

    // Returns the floating-point representation of this value.
    double
    as_double() const
      {
        if(!(this->m_value_mask & value_mask_dbl))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no floating-point representation");
        return this->m_dbl;
      }

    // Returns `true` if this value has a date/time representation.
    bool
    is_datetime() const noexcept
      {
        return this->m_value_mask & value_mask_dt;
      }

    // Returns the date/time representation of this value.
    const DateTime&
    as_datetime() const
      {
        if(!(this->m_value_mask & value_mask_dt))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no date/time representation");
        return this->m_dt;
      }

    // Returns the date/time representation of this value as a `system_time`.
    system_time
    as_system_time() const
      {
        if(!(this->m_value_mask & value_mask_dt))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no date/time representation");
        return this->m_dt.as_system_time();
      }

    // Returns the date/time contained in this value as a duration.
    system_time::duration
    as_time_since_epoch() const
      {
        if(!(this->m_value_mask & value_mask_dt))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no date/time representation");
        return this->m_dt.as_system_time().time_since_epoch();
      }

    // Returns `true` if this value has a boolean representation.
    bool
    is_boolean() const noexcept
      {
        return this->m_value_mask & value_mask_bool;
      }

    // Returns the boolean representation of this value.
    bool
    as_boolean() const
      {
        if(!(this->m_value_mask & value_mask_bool))
          ::asteria::sprintf_and_throw<::std::invalid_argument>(
                "HTTP_Value has no boolean representation");
        return this->m_bool;
      }

    // Tries parsing a quoted string. Upon success, the number of characters that
    // have been accepted is returned. Otherwise zero is returned, and the contents
    // of this object is indeterminate.
    size_t
    parse_quoted_string_partial(chars_view str);

    // Tries parsing an HTTP date/time partially from a string. Upon success, the
    // number of characters that have been accepted is returned. Otherwise zero is
    // returned, and the contents of this object are indeterminate.
    size_t
    parse_datetime_partial(chars_view str);

    // Tries parsing an HTTP token and store it as a string. Upon success, the
    // number of characters that have been accepted is returned. Otherwise zero is
    // returned, and the contents of this object are indeterminate.
    size_t
    parse_token_partial(chars_view str);

    // Tries parsing an HTTP unquoted string and store it. This is a more permissive
    // variant of a token. All characters other than whitespace, control characters,
    // `=`, `,` and `;` are accepted. Upon success, the number of characters that
    // have been accepted is returned. Otherwise zero is returned, and the contents
    // of this object are indeterminate.
    size_t
    parse_unquoted_partial(chars_view str);

    // Tries parsing an HTTP value, possibly from an HTTP header. The string is
    // matched against these rules (in this order):
    //
    // * a quoted string, enclosed in a pair of double quotes
    // * an HTTP date/time, starting with a weekday
    // * an HTTP unquoted string
    //
    // Numeric and boolean representations are derived from the parsed string
    // afterwards (see `do_guess_nonstring_values()`), so a numeric string is
    // accepted as an unquoted string and remains readable as an integer or
    // floating-point number, and `?0` or `?1` remains readable as a boolean.
    //
    // The original text of a date/time or unquoted string is retained as a
    // string, which is printable verbatim, preserving its original form.
    //
    // If a match is found and parsed accordingly, the number of characters that have
    // been consumed is returned. Otherwise zero is  returned, and the contents of
    // this object are indeterminate.
    size_t
    parse(chars_view str);

    // Converts this value to its string form. The result will be suitable for
    // immediate use in an HTTP header. A string parsed from an unquoted token is
    // written verbatim, preserving its original form. A string assigned by the
    // caller, or parsed from a quoted string, is enclosed in double quotes if it
    // contains any whitespace, control characters or separators. An HTTP
    // date/time which has no string representation is written in RFC 1123 form,
    // which contains a comma itself and is not enclosed in double quotes.
    tinyfmt&
    print_to(tinyfmt& fmt) const;

    cow_string
    to_string() const;
  };

inline
void
swap(HTTP_Value& lhs, HTTP_Value& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, const HTTP_Value& value)
  {
    return value.print_to(fmt);
  }

}  // namespace poseidon
#endif
