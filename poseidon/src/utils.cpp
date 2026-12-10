// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "xprecompiled.hpp"
#include "../utils.hpp"
#include "../base/uuid.hpp"
#include <algorithm>
#include <openssl/rand.h>
#include <openssl/err.h>
namespace poseidon {
namespace {

constexpr
bool
do_is_unreserved(char c) noexcept
  {
    return ((c >= '0') && (c <= '9'))
           || ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'))
           || (c == '-') || (c == '.') || (c == '_') || (c == '~');
  }

constexpr
bool
do_is_sub_delim(char c) noexcept
  {
    return (c == '!') || (c == '$') || (c == '&') || (c == '\'')
           || (c == '(') || (c == ')') || (c == '*') || (c == '+')
           || (c == ',') || (c == ';') || (c == '=');
  }

constexpr
bool
do_is_hex_digit(char c) noexcept
  {
    return ((c >= '0') && (c <= '9'))
           || ((c >= 'A') && (c <= 'F')) || ((c >= 'a') && (c <= 'f'));
  }

}  // namespace

void
explode(cow_vector<cow_string>& segments, const cow_string& text, char delim, size_t limit)
  {
    segments.clear();
    if(limit == 0)
      return;

    size_t seg_pos = 0;
    while(seg_pos < text.size())
      if(is_any_of(text[seg_pos], { ' ', '\t' }))
        seg_pos ++;
      else {
        // Find the next delimiter.
        size_t seg_len = 0;
        bool check_delim = segments.size() + 1 < limit;
        size_t delim_pos = seg_pos;
        while((delim_pos < text.size()) && !(check_delim && (text[delim_pos] == delim))) {
          if(is_none_of(text[delim_pos], { ' ', '\t' }))
            seg_len = delim_pos + 1 - seg_pos;
          delim_pos ++;
        }

        // Append a segment, and move `seg_pos` past the next delimiter.
        segments.emplace_back(text.data() + seg_pos, seg_len);
        seg_pos = delim_pos + 1;
      }
  }

cow_vector<cow_string>
explode(const cow_string& text, char delim, size_t limit)
  {
    cow_vector<cow_string> segments;
    explode(segments, text, delim, limit);
    return segments;
  }

void
implode(cow_string& text, const cow_string* segment_ptr, size_t segment_count, char delim)
  {
    text.clear();
    if(segment_count == 0)
      return;

    // Write the first token.
    text << segment_ptr[0];

    // Write the other tokens, each of which is preceded by a delimiter.
    for(size_t k = 1;  k != segment_count;  ++k)
      text << delim << segment_ptr[k];
  }

cow_string
implode(const cow_string* segment_ptr, size_t segment_count, char delim)
  {
    cow_string text;
    implode(text, segment_ptr, segment_count, delim);
    return text;
  }

void
implode(cow_string& text, const cow_vector<cow_string>& segments, char delim)
  {
    implode(text, segments.data(), segments.size(), delim);
  }

cow_string
implode(const cow_vector<cow_string>& segments, char delim)
  {
    cow_string text;
    implode(text, segments, delim);
    return text;
  }

void
quote_json_string(tinyfmt& buf, const cow_string& str)
  {
    buf.putc('"');
    size_t offset = 0;
    while(offset != str.size()) {
      char32_t cp;
      if(!::asteria::utf8_decode(cp, str, offset)) {
        offset ++;
        cp = U'\xFFFD';
      }

      switch(cp) {
        case '\b':
          buf.putn("\\b", 2);
          break;

        case '\f':
          buf.putn("\\f", 2);
          break;

        case '\n':
          buf.putn("\\n", 2);
          break;

        case '\r':
          buf.putn("\\r", 2);
          break;

        case '\t':
          buf.putn("\\t", 2);
          break;

        case '\"':  // 0x22
        case '\\': {  // 0x5C
          char esc_seq[2] = "\\";
          esc_seq[1] = static_cast<char>(cp);
          buf.putn(esc_seq, 2);
          break;
        }

        case 0x20 ... 0x21:
        case 0x23 ... 0x5B:
        case 0x5D ... 0x7E:
          buf.putc(static_cast<char>(cp));
          break;

        default: {
          char16_t ustr[2];
          char16_t* ueptr = ustr;
          ::asteria::utf16_encode(ueptr, cp);

          ::asteria::ascii_numput nump;
          nump.put_XU(ustr[0] * 0x10000UL + ustr[1], 8);

          char esc_seq[16] = "\\uXXXX\\uXXXX";
          ::memcpy(esc_seq + 2, nump.data(), 4);
          ::memcpy(esc_seq + 8, nump.data() + 4, 4);
          buf.putn(esc_seq, static_cast<uint32_t>(ueptr - ustr) * 6);
          break;
        }
      }
    }
    buf.putc('"');
  }

void
random_bytes(void* ptr, size_t size) noexcept
  {
    if(::RAND_bytes_ex(nullptr, static_cast<unsigned char*>(ptr), size, 64) != 1)
      ASTERIA_TERMINATE((
          "Could not generate random bytes: $1",
          "[`RAND_bytes_ex()` failed]"),
          ::ERR_reason_error_string(::ERR_peek_error()));
  }

UUID
random_uuid_v4() noexcept
  {
    ::std::array<uint8_t, 16> bytes;
    if(::RAND_priv_bytes_ex(nullptr, bytes.data(), 16, 128) != 1)
      ASTERIA_TERMINATE((
          "Could not generate random bytes: $1",
          "[`RAND_priv_bytes_ex()` failed]"),
          ::ERR_reason_error_string(::ERR_peek_error()));

    // Set the version to 4.
    bytes[6] &= 0x0F;
    bytes[6] |= 0x40;

    // Set the variant to `8` through `B`.
    bytes[8] &= 0x3F;
    bytes[8] |= 0x80;

    // Copy the byte array into the UUID structure.
    return UUID(bytes);
  }

UUID
random_uuid_v7() noexcept
  {
    ::std::array<uint8_t, 16> bytes;
    if(::RAND_priv_bytes_ex(nullptr, bytes.data() + 10, 6, 128) != 1)
      ASTERIA_TERMINATE((
          "Could not generate random bytes: $1",
          "[`RAND_priv_bytes_ex()` failed]"),
          ::ERR_reason_error_string(::ERR_peek_error()));

    // Get the number of milliseconds since 1970-01-01T00:00:00Z.
    struct timespec ts;
    ::clock_gettime(CLOCK_REALTIME, &ts);
    uint64_t time = static_cast<uint64_t>(ts.tv_sec) * 1000
                    + static_cast<uint32_t>(ts.tv_nsec) / 1000000;

    // If the timestamp is the same between calls, we increment the serial;
    // if it changes, we reset the serial to zero.
    static atomic_relaxed<uint64_t> s_last_time_and_serial;
    uint64_t last_tas = s_last_time_and_serial.load();
    uint64_t tas;
    do
      tas = (last_tas >> 16 == time) ? (last_tas + 1) : (time << 16);
    while(!s_last_time_and_serial.cmpxchg_weak(last_tas, tas));

    // Set the timestamp and serial.
    ::asteria::store_be<uint64_t>(&(bytes[0]), tas);

    // Set the version to 7.
    bytes[6] &= 0x0F;
    bytes[6] |= 0x70;

    // Set the PID.
    ::asteria::store_be<uint16_t>(&(bytes[8]), static_cast<uint16_t>(::getpid()));

    // Set the variant to `8` through `B`.
    bytes[8] &= 0x3F;
    bytes[8] |= 0x80;

    // Copy the byte array into the UUID structure.
    return UUID(bytes);
  }

uint64_t
random_uint64_fast() noexcept
  {
    static volatile unsigned __int128 s_seed;
    static volatile uint64_t s_seed_exp;

    unsigned __int128 current, next, cmp;
    current = s_seed;
    do {
      uint64_t tsc = __rdtsc();
      next = current;
      if((next == 0) || (s_seed_exp <= tsc)) {
        // Reseed with current timestamp.
        next ^= tsc;
        s_seed_exp = tsc + 100000000;
      }

      // https://arxiv.org/pdf/2001.05304
      next = (next * 0xDB36357734E34ABB << 64) + next * 0x0050D0761FCDFC15 + 17;

      // Update seed with atomic compare and swap. We can't use `__atomic_*`
      // since it would result in a call into libatomic.
      cmp = current;
      current = __sync_val_compare_and_swap(&s_seed, cmp, next);
    }
    while(cmp != current);

    // Swap the endian so the least significant part is the most random one.
    // Users may do `static_cast<uint32_t>(random_uint64_fast())` if they
    // need only 32 bits.
    return __builtin_bswap64(static_cast<uint64_t>(next >> 64));
  }

float
random_float_fast() noexcept
  {
    uint32_t bits = static_cast<uint32_t>(random_uint64_fast());
    bits &= 0x7FFFFF;
    bits |= 0x3F800000;
    float value;
    ::asteria::bcopy(value, bits);
    return value - 1;
  }

double
random_double_fast() noexcept
  {
    uint64_t bits = random_uint64_fast();
    bits &= 0xFFFFFFFFFFFFF;
    bits |= 0x3FF0000000000000;
    double value;
    ::asteria::bcopy(value, bits);
    return value - 1;
  }

float
random_float_pn_fast() noexcept
  {
    uint32_t bits = static_cast<uint32_t>(random_uint64_fast());
    bits &= 0x7FFFFF;
    if(bits == 0)
      return -0.0f;
    else {
      bits |= 0x40000000;
      float value;
      ::asteria::bcopy(value, bits);
      return value - 3;
    }
  }

double
random_double_pn_fast() noexcept
  {
    uint64_t bits = random_uint64_fast();
    bits &= 0xFFFFFFFFFFFFF;
    if(bits == 0)
      return -0.0;
    else {
      bits |= 0x4000000000000000;
      double value;
      ::asteria::bcopy(value, bits);
      return value - 3;
    }
  }

size_t
parse_network_reference(Network_Reference& caddr, chars_view str) noexcept
  {
    if(str.n == 0)
      return 0;

    // Parse the source string. Users shall have removed leading and trailing
    // whitespace before calling this function.
    const char* bptr;
    const char* mptr = str.p;
    int port_num = 0;

    if(*mptr == '[') {
      // Get an IPv6 address (or an IPvFuture literal) in brackets. An
      // IPv4-mapped address may contain both colons and dots, and a zone ID
      // may follow the address after `%25` (RFC 6874). The address is not
      // otherwise verified.
      bptr = mptr + 1;
      mptr = bptr;
      while(mptr != str.p + str.n)
        if(do_is_unreserved(*mptr) || do_is_sub_delim(*mptr) || (*mptr == ':'))
          mptr ++;
        else if(*mptr == '%') {
          if(!((str.p + str.n - mptr >= 3)
               && do_is_hex_digit(mptr[1]) && do_is_hex_digit(mptr[2])))
            return 0;
          mptr += 3;
        }
        else
          break;

      if((bptr == mptr) || (mptr == str.p + str.n) || (*mptr != ']'))
        return 0;

      caddr.host.p = bptr;
      caddr.host.n = static_cast<size_t>(mptr - bptr);
      caddr.is_ipv6 = true;

      // Skip it.
      ASTERIA_ASSERT(*mptr == ']');
      mptr ++;

      if(mptr == str.p + str.n)
        return str.n;
    }
    else {
      // Get a registered name or an IPv4 address. RFC 3986:
      //   reg-name = *( unreserved / pct-encoded / sub-delims )
      bptr = mptr;
      mptr = bptr;
      while(mptr != str.p + str.n)
        if(do_is_unreserved(*mptr) || do_is_sub_delim(*mptr))
          mptr ++;
        else if(*mptr == '%') {
          if(!((str.p + str.n - mptr >= 3)
               && do_is_hex_digit(mptr[1]) && do_is_hex_digit(mptr[2])))
            return 0;
          mptr += 3;
        }
        else
          break;

      if(bptr == mptr)
        return 0;

      caddr.host.p = bptr;
      caddr.host.n = static_cast<size_t>(mptr - bptr);

      if(mptr == str.p + str.n)
        return str.n;
    }

    if(*mptr == ':') {
      // Get a port number.
      bptr = mptr + 1;
      mptr = ::std::find_if_not(bptr, str.p + str.n,
        [](char c) {
          return ((c >= '0') && (c <= '9'));
        });

      if(bptr == mptr)
        return 0;

      if(!::std::all_of(bptr, mptr,
           [&](char c) {
             port_num = port_num * 10 + static_cast<uint8_t>(c) - '0';
             return port_num <= UINT16_MAX;
           }))
        return 0;

      caddr.port.p = bptr;
      caddr.port.n = static_cast<size_t>(mptr - bptr);
      caddr.port_num = static_cast<uint16_t>(port_num);

      if(mptr == str.p + str.n)
        return str.n;
    }

    if(*mptr == '/') {
      // Get a path. The leading slash is part of the path.
      bptr = mptr;
      mptr = ::std::find_if_not(bptr, str.p + str.n,
        [](char c) {
          return ((c >= '0') && (c <= '9'))
                 || ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'))
                 || (c == '-') || (c == '.') || (c == '_') || (c == '~')  // ^^ unreserved
                 || (c == '!') || (c == '$') || (c == '&') || (c == '\'')
                 || (c == '(') || (c == ')') || (c == '*') || (c == '+')
                 || (c == ',') || (c == ';') || (c == '=')  // ^^ sub-delims
                 || (c == '%') || (c == ':') || (c == '@')  // ^^ pchar
                 || (c == '/');
        });

      caddr.path.p = bptr;
      caddr.path.n = static_cast<size_t>(mptr - bptr);

      if(mptr == str.p + str.n)
        return str.n;
    }

    if(*mptr == '?') {
      // Get a query string.
      bptr = mptr + 1;
      mptr = ::std::find_if_not(bptr, str.p + str.n,
        [](char c) {
          return ((c >= '0') && (c <= '9'))
                 || ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'))
                 || (c == '-') || (c == '.') || (c == '_') || (c == '~')  // ^^ unreserved
                 || (c == '!') || (c == '$') || (c == '&') || (c == '\'')
                 || (c == '(') || (c == ')') || (c == '*') || (c == '+')
                 || (c == ',') || (c == ';') || (c == '=')  // ^^ sub-delims
                 || (c == '%') || (c == ':') || (c == '@')  // ^^ pchar
                 || (c == '/') || (c == '?');
        });

      caddr.query.p = bptr;
      caddr.query.n = static_cast<size_t>(mptr - bptr);

      if(mptr == str.p + str.n)
        return str.n;
    }

    if(*mptr == '#') {
      // Get a fragment string.
      bptr = mptr + 1;
      mptr = ::std::find_if_not(bptr, str.p + str.n,
        [](char c) {
          return ((c >= '0') && (c <= '9'))
                 || ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'))
                 || (c == '-') || (c == '.') || (c == '_') || (c == '~')  // ^^ unreserved
                 || (c == '!') || (c == '$') || (c == '&') || (c == '\'')
                 || (c == '(') || (c == ')') || (c == '*') || (c == '+')
                 || (c == ',') || (c == ';') || (c == '=')  // ^^ sub-delims
                 || (c == '%') || (c == ':') || (c == '@')  // ^^ pchar
                 || (c == '/') || (c == '?') || (c == '#');
        });

      caddr.fragment.p = bptr;
      caddr.fragment.n = static_cast<size_t>(mptr - bptr);

      if(mptr == str.p + str.n)
        return str.n;
    }

    // Return the number of characters that have been consumed.
    return static_cast<size_t>(mptr - str.p);
  }

cow_string
decode_and_canonicalize_uri_path(chars_view path)
  {
    cow_string result = &"/";
    const char* bptr = path.p;
    const char* eptr = path.p + path.n;

    auto do_pop_dot_dot = [&](size_t npop)
      {
        result.pop_back(npop);
        ASTERIA_ASSERT(result.back() == '/');

        if(result.size() > 1)
          do
            result.pop_back();
          while(result.back() != '/');
      };

    while(bptr != eptr) {
      // Canonicalize once.
      if(result.ends_with("//"))
        result.pop_back(1);
      else if(result.ends_with("/./"))
        result.pop_back(2);
      else if(result.ends_with("/../"))
        do_pop_dot_dot(3);

      uint32_t ch = static_cast<uint8_t>(*bptr);
      if(ch == '%') {
        // Expect two hexadecimal digits.
        if(eptr - bptr < 3)
          POSEIDON_THROW((
              "Incomplete percent-encoded sequence in URI path `$1`"),
              path);

        if((bptr[1] >= '0') && (bptr[1] <= '9'))
          ch = static_cast<uint32_t>(bptr[1] - '0') << 4;
        else if((bptr[1] >= 'A') && (bptr[1] <= 'F'))
          ch = static_cast<uint32_t>(bptr[1] - 'A' + 10) << 4;
        else if((bptr[1] >= 'a') && (bptr[1] <= 'f'))
          ch = static_cast<uint32_t>(bptr[1] - 'a' + 10) << 4;
        else
          POSEIDON_THROW((
              "Invalid percent-encoded sequence in URI path `$1`"),
              path);

        if((bptr[2] >= '0') && (bptr[2] <= '9'))
          ch |= static_cast<uint32_t>(bptr[2] - '0');
        else if((bptr[2] >= 'A') && (bptr[2] <= 'F'))
          ch |= static_cast<uint32_t>(bptr[2] - 'A' + 10);
        else if((bptr[2] >= 'a') && (bptr[2] <= 'f'))
          ch |= static_cast<uint32_t>(bptr[2] - 'a' + 10);
        else
          POSEIDON_THROW((
              "Invalid percent-encoded sequence in URI path `$1`"),
              path);

        // Decoded octets that would change the structure of the path are not
        // allowed, as they would bypass canonicalization.
        if(ch == 0)
          POSEIDON_THROW((
              "Percent-encoded NUL octet in URI path `$1`"),
              path);

        if(ch == '/')
          POSEIDON_THROW((
              "Percent-encoded slash in URI path `$1`"),
              path);

        // Accept this sequence.
        result += static_cast<char>(ch);
        bptr += 3;
        continue;
      }

      // Accept this character verbatim.
      result += static_cast<char>(ch);
      bptr ++;
    }

    // Canonicalize final segment.
    if(result.ends_with("//"))
      result.pop_back(1);
    else if(result.ends_with("/."))
      result.pop_back(1);
    else if(result.ends_with("/./"))
      result.pop_back(2);
    else if(result.ends_with("/.."))
      do_pop_dot_dot(2);
    else if(result.ends_with("/../"))
      do_pop_dot_dot(3);

    ASTERIA_ASSERT(result.size() >= 1);
    ASTERIA_ASSERT(result[0] == '/');
    return result;
  }

}  // namespace poseidon
