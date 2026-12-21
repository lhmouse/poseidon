// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_MYSQL_MYSQL_VALUE_
#define POSEIDON_MYSQL_MYSQL_VALUE_

#include "../fwd.hpp"
#include "enums.hpp"
#include "../base/datetime.hpp"
#include "../details/mysql_fwd.hpp"
namespace poseidon {

class MySQL_Value
  {
  private:
    friend class MySQL_Connection;

#define POSEIDON_MYSQL_VALUE_VARIANT_TYPE_  \
    ::asteria::variant<  \
        ::std::nullptr_t, int64_t, double, ::poseidon::cow_string,  \
        ::poseidon::DateTime>

    POSEIDON_MYSQL_VALUE_VARIANT_TYPE_ m_stor;

  public:
    // Value constructors
    constexpr MySQL_Value(nullptr_t = nullptr) noexcept
      {
      }

    MySQL_Value&
    operator=(nullptr_t) & noexcept
      {
        this->clear();
        return *this;
      }

    MySQL_Value(bool value) noexcept
      {
        this->m_stor.emplace<int64_t>(value);
      }

    MySQL_Value&
    operator=(bool value) & noexcept
      {
        this->m_stor = static_cast<int64_t>(value);
        return *this;
      }

    MySQL_Value(int num) noexcept
      {
        this->m_stor.emplace<int64_t>(num);
      }

    MySQL_Value&
    operator=(int num) & noexcept
      {
        this->m_stor = static_cast<int64_t>(num);
        return *this;
      }

    MySQL_Value(int64_t num) noexcept
      {
        this->m_stor.emplace<int64_t>(num);
      }

    MySQL_Value&
    operator=(int64_t num) & noexcept
      {
        this->m_stor = num;
        return *this;
      }

    MySQL_Value(double num) noexcept
      {
        this->m_stor.emplace<double>(num);
      }

    MySQL_Value&
    operator=(double num) & noexcept
      {
        this->m_stor = num;
        return *this;
      }

    MySQL_Value(const cow_string& str) noexcept
      {
        this->m_stor.emplace<cow_string>(str);
      }

    MySQL_Value&
    operator=(const cow_string& str) & noexcept
      {
        this->m_stor = str;
        return *this;
      }

    template<size_t N>
    MySQL_Value(const char (*ps)[N]) noexcept
      {
        this->m_stor.emplace<cow_string>(ps);
      }

    template<size_t N>
    MySQL_Value&
    operator=(const char (*ps)[N]) & noexcept
      {
        this->open_blob() = ps;
        return *this;
      }

    MySQL_Value(const DateTime& dt) noexcept
      {
        this->m_stor.emplace<DateTime>(dt);
      }

    MySQL_Value&
    operator=(const DateTime& dt) & noexcept
      {
        this->open_datetime() = dt;
        return *this;
      }

    MySQL_Value(system_time tm) noexcept
      {
        this->m_stor.emplace<DateTime>(tm);
      }

    MySQL_Value&
    operator=(system_time tm) & noexcept
      {
        this->open_datetime() = tm;
        return *this;
      }

    MySQL_Value&
    swap(MySQL_Value& other) noexcept
      {
        this->m_stor.swap(other.m_stor);
        return *this;
      }

  public:
    MySQL_Value(const MySQL_Value&) = default;
    MySQL_Value(MySQL_Value&&) = default;
    MySQL_Value& operator=(const MySQL_Value&) & = default;
    MySQL_Value& operator=(MySQL_Value&&) & = default;
    ~MySQL_Value();

    // Returns the type of this value.
    MySQL_Value_Type
    type() const noexcept
      {
        return static_cast<MySQL_Value_Type>(this->m_stor.index());
      }

    // Resets this value to null.
    void
    clear() noexcept
      {
        this->m_stor.emplace<nullptr_t>();
      }

    // Returns `true` if this value is null.
    bool
    is_null() const noexcept
      {
        return this->m_stor.index() == mysql_value_null;
      }

    // Returns `true` if this value is an integer.
    bool
    is_integer() const noexcept
      {
        return this->m_stor.index() == mysql_value_integer;
      }

    // Returns the integer contained in this value.
    const int64_t&
    as_integer() const
      {
        return this->m_stor.as<int64_t>();
      }

    // Returns a mutable reference to the integer contained in this value,
    // converting this value to an integer if it is not one.
    int64_t&
    open_integer() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<int64_t>())
          return *ptr;
        else
          return this->m_stor.emplace<int64_t>();
      }

    // Returns `true` if this value is a floating-point number.
    bool
    is_double() const noexcept
      {
        return this->m_stor.index() == mysql_value_double;
      }

    // Returns the floating-point number contained in this value.
    const double&
    as_double() const
      {
        return this->m_stor.as<double>();
      }

    // Returns a mutable reference to the floating-point number contained in this
    // value, converting this value to a floating-point number if it is not one.
    double&
    open_double() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<double>())
          return *ptr;
        else
          return this->m_stor.emplace<double>();
      }

    // Returns `true` if this value is a binary string.
    bool
    is_blob() const noexcept
      {
        return this->m_stor.index() == mysql_value_blob;
      }

    // Returns the binary string contained in this value.
    const cow_string&
    as_blob() const
      {
        return this->m_stor.as<cow_string>();
      }

    // Returns a pointer to the first byte of the binary string contained in this
    // value.
    const char*
    as_blob_data() const
      {
        return this->m_stor.as<cow_string>().data();
      }

    // Returns the number of bytes in the binary string contained in this value.
    size_t
    as_blob_size() const
      {
        return this->m_stor.as<cow_string>().size();
      }

    // Returns a mutable reference to the binary string contained in this value,
    // converting this value to a binary string if it is not one.
    cow_string&
    open_blob() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<cow_string>())
          return *ptr;
        else
          return this->m_stor.emplace<cow_string>();
      }

    // Returns `true` if this value is a date/time.
    bool
    is_datetime() const noexcept
      {
        return this->m_stor.index() == mysql_value_datetime;
      }

    // Returns the date/time contained in this value.
    const DateTime&
    as_datetime() const
      {
        return this->m_stor.as<DateTime>();
      }

    // Returns the date/time contained in this value as a `system_time`.
    system_time
    as_system_time() const
      {
        return this->m_stor.as<DateTime>().as_system_time();
      }

    // Returns the date/time contained in this value as a duration.
    system_time::duration
    as_time_since_epoch() const
      {
        return this->m_stor.as<DateTime>().as_system_time().time_since_epoch();
      }

    // Returns a mutable reference to the date/time contained in this value,
    // converting this value to a date/time if it is not one.
    DateTime&
    open_datetime() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<DateTime>())
          return *ptr;
        else
          return this->m_stor.emplace<DateTime>();
      }

    // Converts this value to its string form. The result will be suitable
    // for immediate use in an SQL statement. Strings are quoted as necessary.
    tinyfmt&
    print_to(tinyfmt& fmt) const;

    // Returns the string form of this value.
    cow_string
    to_string() const;
  };

inline
void
swap(MySQL_Value& lhs, MySQL_Value& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, const MySQL_Value& value)
  {
    return value.print_to(fmt);
  }

}  // namespace poseidon
extern template class POSEIDON_MYSQL_VALUE_VARIANT_TYPE_;
#endif
