// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_MONGO_MONGO_VALUE_
#define POSEIDON_MONGO_MONGO_VALUE_

#include "../fwd.hpp"
#include "enums.hpp"
#include "../base/datetime.hpp"
#include "../details/mongo_fwd.hpp"
namespace poseidon {

class Mongo_Value
  {
  private:
    friend class Mongo_Connection;

#define POSEIDON_MONGO_VALUE_VARIANT_TYPE_  \
    ::asteria::variant<  \
        ::std::nullptr_t, bool, int64_t, double, ::poseidon::cow_string,  \
        ::poseidon::cow_bstring, ::poseidon::Mongo_Array,  \
        ::poseidon::Mongo_Document, ::bson_oid_t, ::poseidon::DateTime>

    POSEIDON_MONGO_VALUE_VARIANT_TYPE_ m_stor;

  public:
    // Value constructors
    constexpr Mongo_Value(nullptr_t = nullptr) noexcept
      {
      }

    Mongo_Value(bool value) noexcept
      {
        this->m_stor.emplace<bool>(value);
      }

    Mongo_Value&
    operator=(bool value) & noexcept
      {
        this->m_stor = value;
        return *this;
      }

    Mongo_Value(int num) noexcept
      {
        this->m_stor.emplace<int64_t>(num);
      }

    Mongo_Value&
    operator=(int num) & noexcept
      {
        this->m_stor = static_cast<int64_t>(num);
        return *this;
      }

    Mongo_Value(int64_t num) noexcept
      {
        this->m_stor.emplace<int64_t>(num);
      }

    Mongo_Value&
    operator=(int64_t num) & noexcept
      {
        this->m_stor = num;
        return *this;
      }

    Mongo_Value(double num) noexcept
      {
        this->m_stor.emplace<double>(num);
      }

    Mongo_Value&
    operator=(double num) & noexcept
      {
        this->m_stor = num;
        return *this;
      }

    Mongo_Value(const cow_string& utf8) noexcept
      {
        this->m_stor.emplace<cow_string>(utf8);
      }

    Mongo_Value&
    operator=(const cow_string& utf8) & noexcept
      {
        this->m_stor = utf8;
        return *this;
      }

    template<size_t N>
    Mongo_Value(const char (*ps)[N]) noexcept
      {
        this->m_stor.emplace<cow_string>(ps);
      }

    template<size_t N>
    Mongo_Value&
    operator=(const char (*ps)[N]) noexcept
      {
        this->open_utf8() = ps;
        return *this;
      }

    Mongo_Value(const cow_bstring& bin) noexcept
      {
        this->m_stor.emplace<cow_bstring>(bin);
      }

    Mongo_Value&
    operator=(const cow_bstring& bin) & noexcept
      {
        this->m_stor = bin;
        return *this;
      }

    Mongo_Value(const Mongo_Array& arr) noexcept
      {
        this->m_stor.emplace<Mongo_Array>(arr);
      }

    Mongo_Value&
    operator=(const Mongo_Array& arr) & noexcept
      {
        this->m_stor = arr;
        return *this;
      }

    Mongo_Value(const Mongo_Document& doc) noexcept
      {
        this->m_stor.emplace<Mongo_Document>(doc);
      }

    Mongo_Value&
    operator=(const Mongo_Document& doc) & noexcept
      {
        this->m_stor = doc;
        return *this;
      }

    Mongo_Value(const ::bson_oid_t& oid) noexcept
      {
        this->m_stor.emplace<::bson_oid_t>(oid);
      }

    Mongo_Value&
    operator=(const ::bson_oid_t& oid) & noexcept
      {
        this->m_stor = oid;
        return *this;
      }

    Mongo_Value(const DateTime& dt) noexcept
      {
        this->m_stor.emplace<DateTime>(dt);
      }

    Mongo_Value&
    operator=(const DateTime& dt) & noexcept
      {
        this->m_stor = dt;
        return *this;
      }

    Mongo_Value(system_time tm) noexcept
      {
        this->m_stor.emplace<DateTime>(tm);
      }

    Mongo_Value&
    operator=(system_time tm) & noexcept
      {
        this->m_stor.emplace<DateTime>(tm);
        return *this;
      }

    Mongo_Value&
    swap(Mongo_Value& other) noexcept
      {
        this->m_stor.swap(other.m_stor);
        return *this;
      }

  public:
    Mongo_Value(const Mongo_Value&) = default;
    Mongo_Value(Mongo_Value&&) = default;
    Mongo_Value& operator=(const Mongo_Value&) & = default;
    Mongo_Value& operator=(Mongo_Value&&) & = default;
    ~Mongo_Value();

    // Returns the type of this value.
    Mongo_Value_Type
    type() const noexcept
      {
        return static_cast<Mongo_Value_Type>(this->m_stor.index());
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
        return this->m_stor.index() == mongo_value_null;
      }

    // Returns `true` if this value is a boolean.
    bool
    is_boolean() const noexcept
      {
        return this->m_stor.index() == mongo_value_boolean;
      }

    // Returns the boolean contained in this value.
    const bool&
    as_boolean() const
      {
        return this->m_stor.as<bool>();
      }

    // Returns a mutable reference to the boolean contained in this value,
    // converting this value to a boolean if it is not one.
    bool&
    open_boolean() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<bool>())
          return *ptr;
        else
          return this->m_stor.emplace<bool>();
      }

    // Returns `true` if this value is an integer.
    bool
    is_integer() const noexcept
      {
        return this->m_stor.index() == mongo_value_integer;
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
        return this->m_stor.index() == mongo_value_double;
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

    // Returns `true` if this value is a UTF-8 string.
    bool
    is_utf8() const noexcept
      {
        return this->m_stor.index() == mongo_value_utf8;
      }

    // Returns the UTF-8 string contained in this value.
    const cow_string&
    as_utf8() const
      {
        return this->m_stor.as<cow_string>();
      }

    // Returns a pointer to the null-terminated UTF-8 string contained in this
    // value.
    const char*
    as_utf8_c_str() const
      {
        return this->m_stor.as<cow_string>().c_str();
      }

    // Returns the number of bytes in the UTF-8 string contained in this value.
    size_t
    as_utf8_length() const
      {
        return this->m_stor.as<cow_string>().length();
      }

    // Returns a mutable reference to the UTF-8 string contained in this value,
    // converting this value to a UTF-8 string if it is not one.
    cow_string&
    open_utf8() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<cow_string>())
          return *ptr;
        else
          return this->m_stor.emplace<cow_string>();
      }

    // Returns `true` if this value is a binary string.
    bool
    is_binary() const noexcept
      {
        return this->m_stor.index() == mongo_value_binary;
      }

    // Returns the binary string contained in this value.
    const cow_bstring&
    as_binary() const
      {
        return this->m_stor.as<cow_bstring>();
      }

    // Returns a pointer to the first byte of the binary string contained in this
    // value.
    const uint8_t*
    as_binary_data() const
      {
        return this->m_stor.as<cow_bstring>().data();
      }

    // Returns the number of bytes in the binary string contained in this value.
    size_t
    as_binary_size() const
      {
        return this->m_stor.as<cow_bstring>().size();
      }

    // Returns a mutable reference to the binary string contained in this value,
    // converting this value to a binary string if it is not one.
    cow_bstring&
    open_binary() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<cow_bstring>())
          return *ptr;
        else
          return this->m_stor.emplace<cow_bstring>();
      }

    // Returns `true` if this value is an array.
    bool
    is_array() const noexcept
      {
        return this->m_stor.index() == mongo_value_array;
      }

    // Returns the array contained in this value.
    const Mongo_Array&
    as_array() const
      {
        return this->m_stor.as<Mongo_Array>();
      }

    // Returns a mutable reference to the array contained in this value,
    // converting this value to an array if it is not one.
    Mongo_Array&
    open_array() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<Mongo_Array>())
          return *ptr;
        else
          return this->m_stor.emplace<Mongo_Array>();
      }

    // Returns `true` if this value is a document.
    bool
    is_document() const noexcept
      {
        return this->m_stor.index() == mongo_value_document;
      }

    // Returns the document contained in this value.
    const Mongo_Document&
    as_document() const
      {
        return this->m_stor.as<Mongo_Document>();
      }

    // Returns a mutable reference to the document contained in this value,
    // converting this value to a document if it is not one.
    Mongo_Document&
    open_document() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<Mongo_Document>())
          return *ptr;
        else
          return this->m_stor.emplace<Mongo_Document>();
      }

    // Returns `true` if this value is an object ID.
    bool
    is_oid() const noexcept
      {
        return this->m_stor.index() == mongo_value_oid;
      }

    // Returns the object ID contained in this value.
    const ::bson_oid_t&
    as_oid() const
      {
        return this->m_stor.as<::bson_oid_t>();
      }

    // Returns a mutable reference to the object ID contained in this value,
    // converting this value to an object ID if it is not one.
    ::bson_oid_t&
    open_oid() noexcept
      {
        if(auto ptr = this->m_stor.mut_ptr<::bson_oid_t>())
          return *ptr;
        else
          return this->m_stor.emplace<::bson_oid_t>();
      }

    // Returns `true` if this value is a date/time.
    bool
    is_datetime() const noexcept
      {
        return this->m_stor.index() == mongo_value_datetime;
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

    // Converts this value to its string form, as an extended JSON string. This
    // notation does not distinguish 64-bit integers from floating-point values.
    tinyfmt&
    print_to(tinyfmt& fmt) const;

    // Returns the string form of this value.
    cow_string
    to_string() const;
  };

inline
void
swap(Mongo_Value& lhs, Mongo_Value& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, const Mongo_Value& value)
  {
    return value.print_to(fmt);
  }

}  // namespace poseidon
extern template class POSEIDON_MONGO_VALUE_VARIANT_TYPE_;
#endif
