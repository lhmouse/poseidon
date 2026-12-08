// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../base/uuid.hpp"
#include "../../utils.hpp"
namespace poseidon {

constexpr UUID uuid_min = POSEIDON_UUID(00000000,0000,0000,0000,000000000000);
constexpr UUID uuid_max = POSEIDON_UUID(ffffffff,ffff,ffff,ffff,ffffffffffff);

UUID::
UUID(chars_view str)
  {
    if(this->parse(str) != str.n)
      POSEIDON_THROW(("Failed to parse UUID string `$1`"), str);
  }

int
UUID::
compare(const UUID& other) const noexcept
  {
    __m128i tv = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&(this->m_bytes)));
    __m128i ov = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&(other.m_bytes)));

    __m128i bswap = _mm_setr_epi8(15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);
    __m128i shift = _mm_set1_epi8(-128);
    tv = _mm_xor_si128(_mm_shuffle_epi8(tv, bswap), shift);
    ov = _mm_xor_si128(_mm_shuffle_epi8(ov, bswap), shift);

    int gbe = _mm_movemask_epi8(_mm_cmpgt_epi8(tv, ov));
    int lbe = _mm_movemask_epi8(_mm_cmpgt_epi8(ov, tv));
    return gbe - lbe;
  }

size_t
UUID::
parse_partial(const char* str) noexcept
  {
    uint64_t high = 0;
    uint64_t low = 0;

    for(uint32_t k = 0;  k != 36;  ++k)
      if(1ULL << k & 0b100001000010000100000000ULL) {
        // dash
        if(str[k] != '-')
          return 0;
      }
      else {
        // hex
        uint64_t val;
        if((str[k] >= '0') && (str[k] <= '9'))
          val = static_cast<unsigned char>(str[k] - '0');
        else if((str[k] >= 'A') && (str[k] <= 'F'))
          val = static_cast<unsigned char>(str[k] - 'A' + 10);
        else if((str[k] >= 'a') && (str[k] <= 'f'))
          val = static_cast<unsigned char>(str[k] - 'a' + 10);
        else
          return 0;

        if(k < 19)
          high = high << 4 | val;
        else
          low = low << 4 | val;
      }

    ::asteria::store_be<uint64_t>(this->m_bytes.data() + 0, high);
    ::asteria::store_be<uint64_t>(this->m_bytes.data() + 8, low);
    return 36;
  }

size_t
UUID::
parse(chars_view str) noexcept
  {
    if(str.n >= 36)
      if(size_t acc_len = this->parse_partial(str.p))
        return acc_len;

    return 0;
  }

size_t
UUID::
print_partial(char* str) const noexcept
  {
    // Split the higher and lower halves into two SSE registers.
    __m128i tv = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&(this->m_bytes)));
    __m128i digits_hi = _mm_and_si128(_mm_srli_epi64(tv, 4), _mm_set1_epi8(15));
    __m128i digits_lo = _mm_and_si128(tv, _mm_set1_epi8(15));

    // Convert digits into their string forms:
    //   xdigit := val + '0' + (-(val > 9) & ('a' - 10 - '0'))
    tv = _mm_and_si128(_mm_cmpgt_epi8(digits_hi, _mm_set1_epi8(9)), _mm_set1_epi8(39));
    digits_hi = _mm_add_epi8(_mm_add_epi8(digits_hi, _mm_set1_epi8('0')), tv);
    tv = _mm_and_si128(_mm_cmpgt_epi8(digits_lo, _mm_set1_epi8(9)), _mm_set1_epi8(39));
    digits_lo = _mm_add_epi8(_mm_add_epi8(digits_lo, _mm_set1_epi8('0')), tv);

    // Rearrange digits in the correct order.
    __m128i str_lo = _mm_unpacklo_epi8(digits_hi, digits_lo);
    __m128i str_hi = _mm_unpackhi_epi8(digits_hi, digits_lo);

    // Write fields backwards.
    str[36] = 0;
    _mm_storeu_si128(reinterpret_cast<__m128i*>(str + 20), str_hi);
    str[23] = '-';
    _mm_storeu_si32(reinterpret_cast<int32_t*>(str + 19), str_hi);
    str[18] = '-';
    _mm_storeu_si32(reinterpret_cast<int32_t*>(str + 14), _mm_bsrli_si128(str_lo, 12));
    str[13] = '-';
    _mm_storeu_si32(reinterpret_cast<int32_t*>(str + 9), _mm_bsrli_si128(str_lo, 8));
    str[8] = '-';
    _mm_storeu_si64(reinterpret_cast<int64_t*>(str), str_lo);
    return 36;
  }

tinyfmt&
UUID::
print_to(tinyfmt& fmt) const
  {
    char str[64];
    size_t len = this->print_partial(str);
    return fmt.putn(str, len);
  }

cow_string
UUID::
to_string() const
  {
    char str[64];
    size_t len = this->print_partial(str);
    return cow_string(str, len);
  }

}  // namespace poseidon
