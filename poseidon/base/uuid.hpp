// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_BASE_UUID_
#define POSEIDON_BASE_UUID_

#include "../fwd.hpp"
namespace poseidon {

class UUID
  {
  public:
    struct hash;

    struct fields
      {
        uint32_t xh;
        uint16_t xl;
        uint16_t y;
        uint64_t zh : 16;
        uint64_t zl : 48;
      };

  private:
    union {
      ::std::array<uint8_t, 16> m_bytes = { };
      struct { uint64_t lo, hi; } m_quads;
    };

  public:
    // Constructs an all-zero UUID.
    constexpr UUID() noexcept = default;

    // Constructs a UUID from individual fields.
    constexpr UUID(const fields& f) noexcept
      {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
        this->m_bytes[0] = f.xh >> 24;
        this->m_bytes[1] = f.xh >> 16;
        this->m_bytes[2] = f.xh >> 8;
        this->m_bytes[3] = f.xh;
        this->m_bytes[4] = f.xl >> 8;
        this->m_bytes[5] = f.xl;
        this->m_bytes[6] = f.y >> 8;
        this->m_bytes[7] = f.y;
        this->m_bytes[8] = f.zh >> 8;
        this->m_bytes[9] = f.zh;
        this->m_bytes[10] = f.zl >> 40;
        this->m_bytes[11] = f.zl >> 32;
        this->m_bytes[12] = f.zl >> 24;
        this->m_bytes[13] = f.zl >> 16;
        this->m_bytes[14] = f.zl >> 8;
        this->m_bytes[15] = f.zl;
#pragma GCC diagnostic pop
      }

    // Constructs a UUID from a byte array
    constexpr UUID(const ::std::array<uint8_t, 16>& bytes) noexcept
      :
        m_bytes(bytes)
      {
      }

    // Parses a UUID from a string, like `parse()`.
    // An exception is thrown if the UUID string is not valid.
    explicit UUID(chars_view str);

    // Swaps two UUIDs. This makes the type nothrow-swappable.
    UUID&
    swap(UUID& other) noexcept
      {
        ::std::swap(this->m_quads, other.m_quads);
        return *this;
      }

  public:
    // Returns the raw bytes of this UUID as an array.
    constexpr
    const ::std::array<uint8_t, 16>&
    as_array() const noexcept
      {
        return this->m_bytes;
      }

    // Returns a pointer to the internal storage of this UUID.
    constexpr
    const uint8_t*
    data() const noexcept
      {
        return this->m_bytes.data();
      }

    // Returns the number of bytes in this UUID, which is always `16`.
    constexpr
    size_t
    size() const noexcept
      {
        return 16;
      }

    // Returns an iterator to the first byte of this UUID.
    constexpr
    const uint8_t*
    begin() const noexcept
      {
        return this->m_bytes.begin();
      }

    // Returns an iterator one past the last byte of this UUID.
    constexpr
    const uint8_t*
    end() const noexcept
      {
        return this->m_bytes.end();
      }

    // Returns `true` if all bytes of this UUID are zero.
    ASTERIA_PURE
    bool
    is_nil() const noexcept
      {
        __m128i tv = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&(this->m_bytes)));
        __m128i ov = _mm_setzero_si128();
        return _mm_movemask_epi8(_mm_cmpeq_epi8(tv, ov)) == 0xFFFF;
      }

    // Returns `true` if this UUID has the same bytes as `other`.
    ASTERIA_PURE
    bool
    equals(const UUID& other) const noexcept
      {
        __m128i tv = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&(this->m_bytes)));
        __m128i ov = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&(other.m_bytes)));
        return _mm_movemask_epi8(_mm_cmpeq_epi8(tv, ov)) == 0xFFFF;
      }

    // Compares this UUID with `other`. The return value is negative, zero, or
    // positive as this UUID is less than, equal to, or greater than `other`.
    ASTERIA_PURE
    int
    compare(const UUID& other) const noexcept;

    // Tries parsing a UUID from a string in the RFC 4122 format. An example is
    // `f81d4fae-7dec-11d0-a765-00a0c91e6bf6`. If a UUID has been parsed, the number
    // of characters that have been consumed is returned, which is always 36;
    // otherwise zero is returned, and the contents of this object are unspecified.
    size_t
    parse_partial(const char* str) noexcept;

    // Tries parsing a UUID from a string like `parse_partial()`, but the length of
    // `str` is validated.
    size_t
    parse(chars_view str) noexcept;

    // Converts this UUID to its RFC 4122 form. Hexadecimal digits are written in
    // uppercase. The caller should supply a buffer for 37 characters. A null
    // terminator is always appended. The number of characters that have been written
    // is returned, which is always 36.
    size_t
    print_partial(char* str) const noexcept;

    // Writes the RFC 4122 representation of this UUID to `fmt`.
    tinyfmt&
    print_to(tinyfmt& fmt) const;

    // Returns the RFC 4122 representation of this UUID as a string.
    cow_string
    to_string() const;
  };

struct UUID::hash
  {
    using result_type    = size_t;
    using argument_type  = UUID;

    result_type
    operator()(const UUID& uuid) const noexcept
      {
        __m128i tv = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&(uuid.m_bytes)));
        tv = _mm_hadd_epi32(tv, _mm_bsrli_si128(tv, 8));
        tv = _mm_hadd_epi32(tv, tv);
        return static_cast<size_t>(_mm_cvtsi128_si64(tv));
      }
  };

#define POSEIDON_UUID(a8,b4,c4,d4,e12)  \
    (::poseidon::UUID(::poseidon::UUID::fields{  \
          0x##a8,0x##b4,0x##c4,0x##d4,0x##e12 }))

extern const UUID uuid_min;  // {00000000-0000-0000-0000-000000000000}
extern const UUID uuid_max;  // {ffffffff-ffff-ffff-ffff-ffffffffffff}

inline
void
swap(UUID& lhs, UUID& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, const UUID& value)
  {
    return value.print_to(fmt);
  }

inline
bool
operator==(const UUID& lhs, const UUID& rhs) noexcept
  {
    return lhs.equals(rhs);
  }

inline
bool
operator!=(const UUID& lhs, const UUID& rhs) noexcept
  {
    return !lhs.equals(rhs);
  }

inline
bool
operator<(const UUID& lhs, const UUID& rhs) noexcept
  {
    return lhs.compare(rhs) < 0;
  }

inline
bool
operator>(const UUID& lhs, const UUID& rhs) noexcept
  {
    return lhs.compare(rhs) > 0;
  }

inline
bool
operator<=(const UUID& lhs, const UUID& rhs) noexcept
  {
    return lhs.compare(rhs) <= 0;
  }

inline
bool
operator>=(const UUID& lhs, const UUID& rhs) noexcept
  {
    return lhs.compare(rhs) >= 0;
  }

}  // namespace poseidon
#endif
