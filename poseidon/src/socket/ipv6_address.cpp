// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../socket/ipv6_address.hpp"
#include "../../utils.hpp"
#include <arpa/inet.h>
namespace poseidon {
namespace {

inline
IP_Address_Class
do_classify_ipv4_generic(const char* addr) noexcept
  {
    struct
      {
        union {
          uint8_t u[4];
          uint32_t x;
        } addr, mask;
        IP_Address_Class cls;
      }
    static constexpr s_rules[] =
      {
        // 0.0.0.0/32: Unspecified
        { {0,0,0,0}, {255,255,255,255}, ip_address_unspecified },

        // 255.255.255.255/32: Broadcast
        { {255,255,255,255}, {255,255,255,255}, ip_address_ipv4_broadcast },

        // 0.0.0.0/8: Local Identification
        { {0,0,0,0}, {255,0,0,0}, ip_address_reserved },

        // 10.0.0.0/8: Class A Private-Use
        { {10,0,0,0}, {255,0,0,0}, ip_address_private },

        // 172.16.0.0/12: Class B Private-Use
        { {172,16,0,0}, {255,240,0,0}, ip_address_private },

        // 192.168.0.0/16: Class C Private-Use
        { {192,168,0,0}, {255,255,0,0}, ip_address_private },

        // 127.0.0.0/8: Loopback
        { {127,0,0,0}, {255,0,0,0}, ip_address_loopback },

        // 169.254.0.0/16: Link Local
        { {169,254,0,0}, {255,255,0,0}, ip_address_link_local },

        // 224.0.0.0/4: Class D Multicast
        { {224,0,0,0}, {240,0,0,0}, ip_address_multicast },

        // 240.0.0.0/4: Class E
        { {240,0,0,0}, {240,0,0,0}, ip_address_reserved },
      };

    uint32_t value;
    ::memcpy(&value, addr, sizeof(value));

    for(const auto& rule : s_rules)
      if((value & rule.mask.x) == rule.addr.x)
        return rule.cls;

    return ip_address_public;
  }

inline
IP_Address_Class
do_classify_ipv6_generic(const char* addr) noexcept
  {
    struct
      {
        union {
          uint16_t u[8];
          __m128i x;
        } addr, mask;
        int8_t v4_offset;
        IP_Address_Class cls;
      }
    static constexpr s_rules[] =
      {
        // ::ffff:0:0/96: IPv4-mapped
        { {0x0000,0x0000,0x0000,0x0000,0x0000,0xFFFF,0x0000,0x0000},
          {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0x0000,0x0000},
          12, ip_address_unspecified },

        // ::/128: Unspecified
        { {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF},
          -1, ip_address_unspecified },

        // ::1/128: Loopback
        { {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0100},
          {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF},
          -1, ip_address_loopback },

        // 64:ff9b::/96: IPv4 to IPv6
        { {0x6400,0x9BFF,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0x0000,0x0000},
          12, ip_address_unspecified },

        // 100::/64: Discard-Only
        { {0x0001,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0x0000,0x0000,0x0000,0x0000},
          -1, ip_address_reserved },

        // 64:ff9b:1::/48: Local-Use IPv4/IPv6
        { {0x6400,0x9BFF,0x0100,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0xFFFF,0xFFFF,0xFFFF,0x0000,0x0000,0x0000,0x0000,0x0000},
          -1, ip_address_local_translation },

        // 2001:db8::/32: Documentation
        { {0x0120,0xB80D,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0xFFFF,0xFFFF,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          -1, ip_address_reserved },

        // 2002::/16: 6to4
        { {0x0220,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0xFFFF,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          2, ip_address_unspecified },

        // fc00::/7: Unique Local Unicast
        { {0x00FC,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0x00FE,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          -1, ip_address_private },

        // fe80::/10: Link-Scoped Unicast
        { {0x80FE,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0xC0FF,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          -1, ip_address_link_local },

        // ff00::/8: Multicast
        { {0x00FF,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          {0x00FF,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
          -1, ip_address_multicast },
      };

    __m128i value;
    value = _mm_loadu_si128(reinterpret_cast<const __m128i*>(addr));

    for(const auto& rule : s_rules) {
      __m128i cmp = _mm_cmpeq_epi8(_mm_and_si128(value, rule.mask.x), rule.addr.x);
      ptrdiff_t xoff = rule.v4_offset;
      bool match = _mm_movemask_epi8(cmp) == 0xFFFF;
      if(match && (xoff >= 0))
        return do_classify_ipv4_generic(addr + xoff);
      else if(match)
        return rule.cls;
    }

    return ip_address_public;
  }

}  // namespace

constexpr IPv6_Address ipv6_unspecified = POSEIDON_IPV6(0,0,0,0,0,0,0,0000, 0);
constexpr IPv6_Address ipv6_loopback = POSEIDON_IPV6(0,0,0,0,0,0,0,0001, 0);
constexpr IPv6_Address ipv6_invalid = POSEIDON_IPV6(2001,db8,0,0,0,0,e5ac,171d, 0);

constexpr IPv6_Address ipv4_unspecified = POSEIDON_IPV4(0,0,0,0, 0);
constexpr IPv6_Address ipv4_loopback = POSEIDON_IPV4(127,0,0,1, 0);
constexpr IPv6_Address ipv4_broadcast = POSEIDON_IPV4(255,255,255,255, 0);

IPv6_Address::
IPv6_Address(chars_view str)
  {
    if(this->parse(str) != str.n)
      POSEIDON_THROW(("Failed to parse socket address string `$1`"), str);
  }

int
IPv6_Address::
compare(const IPv6_Address& other) const noexcept
  {
    char tdata[18];
    ::memcpy(tdata, &(this->m_addr), 16);
    ::asteria::store_be<uint16_t>(tdata + 16, this->m_port);

    char odata[18];
    ::memcpy(odata, &(other.m_addr), 16);
    ::asteria::store_be<uint16_t>(odata + 16, other.m_port);

    return ::memcmp(tdata, odata, 18);
  }

IP_Address_Class
IPv6_Address::
classify() const noexcept
  {
    return do_classify_ipv6_generic(reinterpret_cast<const char*>(&(this->m_addr)));
  }

size_t
IPv6_Address::
parse(chars_view str) noexcept
  {
    Network_Reference caddr;
    size_t acc_len = parse_network_reference(caddr, str);

    // The URI string shall only contain the host and port parts.
    if((caddr.host.n == 0) || (caddr.host.n > 63))
      return 0;

    if((caddr.port.n == 0) || (caddr.path.n != 0) || (caddr.query.n != 0)
        || (caddr.fragment.n != 0))
      return 0;

    // Null-terminate the host name.
    char sbuf[64];
    ::memcpy(sbuf, caddr.host.p, caddr.host.n);
    sbuf[caddr.host.n] = 0;

    if(caddr.is_ipv6) {
      // IPv6
      if(::inet_pton(AF_INET6, sbuf, &(this->m_addr)) == 0)
        return 0;
    }
    else {
      // IPv4-mapped
      this->m_addr = ipv4_unspecified.m_addr;
      if(::inet_pton(AF_INET, sbuf, reinterpret_cast<char*>(&(this->m_addr)) + 12) == 0)
        return 0;
    }

    // port
    this->m_port = caddr.port_num;
    return acc_len;
  }

size_t
IPv6_Address::
print_partial(char* str) const noexcept
  {
    const char* addr = reinterpret_cast<const char*>(&(this->m_addr));
    ::asteria::ascii_numput nump;
    char* wptr = str;

    if(::memcmp(addr, "\0\0\0\0\0\0\0\0\0\0\xFF\xFF", 12) == 0) {
      // IPv4
      addr += 12;
      ::inet_ntop(AF_INET, addr, wptr, INET_ADDRSTRLEN);
      wptr += ::strlen(wptr);
    }
    else {
      // IPv6
      xstrrpcpy(wptr, "[");
      ::inet_ntop(AF_INET6, addr, wptr, INET6_ADDRSTRLEN);
      wptr += ::strlen(wptr);
      xstrrpcpy(wptr, "]");
    }

    // port
    xstrrpcpy(wptr, ":");
    nump.put_DU(this->m_port);
    xmemrpcpy(wptr, nump.data(), nump.size());

    // Return the number of characters that have been written in total.
    return static_cast<size_t>(wptr - str);
  }

tinyfmt&
IPv6_Address::
print_to(tinyfmt& fmt) const
  {
    char str[64];
    size_t len = this->print_partial(str);
    return fmt.putn(str, len);
  }

cow_string
IPv6_Address::
to_string() const
  {
    char str[64];
    size_t len = this->print_partial(str);
    return cow_string(str, len);
  }

}  // namespace poseidon
