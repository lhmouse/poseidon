// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_REDIS_REDIS_VALUE_
#define POSEIDON_REDIS_REDIS_VALUE_

#include "../fwd.hpp"
#include "enums.hpp"
namespace poseidon {

class Redis_Value
  {
  private:
    friend class Redis_Connection;

#define POSEIDON_REDIS_VALUE_VARIANT_TYPE_  \
    ::asteria::variant<  \
        ::std::nullptr_t, int64_t, ::poseidon::cow_string,  \
        ::poseidon::Redis_Array>

    POSEIDON_REDIS_VALUE_VARIANT_TYPE_ m_stor;

  public:
    // Value constructors
    constexpr Redis_Value(nullptr_t = nullptr) noexcept
      {
      }

    Redis_Value(int num) noexcept
      {
        this->m_stor.emplace<int64_t>(num);
      }

    Redis_Value&
    operator=(int num) & noexcept
      {
        this->m_stor = static_cast<int64_t>(num);
        return *this;
      }

    Redis_Value(int64_t num) noexcept
      {
        this->m_stor.emplace<int64_t>(num);
      }

    Redis_Value&
    operator=(int64_t num) & noexcept
      {
        this->m_stor = num;
        return *this;
      }

    Redis_Value(const cow_string& str) noexcept
      {
        this->m_stor.emplace<cow_string>(str);
      }

    Redis_Value&
    operator=(const cow_string& str) & noexcept
      {
        this->m_stor = str;
        return *this;
      }

    template<size_t N>
    Redis_Value(const char (*ps)[N]) noexcept
      {
        this->m_stor.emplace<cow_string>(ps);
      }

    template<size_t N>
    Redis_Value&
    operator=(const char (*ps)[N]) & noexcept
      {
        this->open_string() = ps;
        return *this;
      }

    Redis_Value(const Redis_Array& arr) noexcept
      {
        this->m_stor.emplace<Redis_Array>(arr);
      }

    Redis_Value&
    operator=(const Redis_Array& arr) & noexcept
      {
        this->m_stor = arr;
        return *this;
      }

    Redis_Value&
    swap(Redis_Value& other) noexcept
      {
        this->m_stor.swap(other.m_stor);
        return *this;
      }

  public:
    Redis_Value(const Redis_Value&) = default;
    Redis_Value(Redis_Value&&) = default;
    Redis_Value& operator=(const Redis_Value&) & = default;
    Redis_Value& operator=(Redis_Value&&) & = default;
    ~Redis_Value();

    // Returns the type of this value.
    Redis_Value_Type
    type() const noexcept
      {
        return static_cast<Redis_Value_Type>(this->m_stor.index());
      }

    // Resets this value to nil.
    void
    clear() noexcept
      {
        this->m_stor.emplace<nullptr_t>();
      }

    // Returns `true` if this value is nil.
    bool
    is_nil() const noexcept
      {
        return this->m_stor.index() == redis_value_nil;
      }

    // Returns `true` if this value is an integer.
    bool
    is_integer() const noexcept
      {
        return this->m_stor.index() == redis_value_integer;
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

    // Returns `true` if this value is a string.
    bool
    is_string() const noexcept
      {
        return this->m_stor.index() == redis_value_string;
      }

    // Returns the string contained in this value.
    const cow_string&
    as_string() const
      {
        return this->m_stor.as<cow_string>();
      }

    // Returns a pointer to the null-terminated string contained in this value.
    const char*
    as_string_c_str() const
      {
        return this->m_stor.as<cow_string>().c_str();
      }

    // Returns the length of the string contained in this value.
    size_t
    as_string_length() const
      {
        return this->m_stor.as<cow_string>().length();
      }

    // Returns a mutable reference to the string contained in this value,
    // converting this value to a string if it is not one.
    cow_string&
    open_string() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<cow_string>())
          return *ptr;
        else
          return this->m_stor.emplace<cow_string>();
      }

    // Returns `true` if this value is an array.
    bool
    is_array() const noexcept
      {
        return this->m_stor.index() == redis_value_array;
      }

    // Returns the array contained in this value.
    const Redis_Array&
    as_array() const
      {
        return this->m_stor.as<Redis_Array>();
      }

    // Returns a mutable reference to the array contained in this value,
    // converting this value to an array if it is not one.
    Redis_Array&
    open_array() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<Redis_Array>())
          return *ptr;
        else
          return this->m_stor.emplace<Redis_Array>();
      }

    // Converts this value to its string form. Strings are enclosed in double
    // quotation marks.
    tinyfmt&
    print_to(tinyfmt& fmt) const;

    // Returns the string form of this value.
    cow_string
    to_string() const;
  };

inline
void
swap(Redis_Value& lhs, Redis_Value& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, const Redis_Value& value)
  {
    return value.print_to(fmt);
  }

}  // namespace poseidon
extern template class POSEIDON_REDIS_VALUE_VARIANT_TYPE_;
#endif
