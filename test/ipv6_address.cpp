// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/socket/ipv6_address.hpp"
using namespace ::poseidon;

int
main()
  {
    IPv6_Address addr;
    void* const data = &(addr.mut_addr());
    constexpr size_t size = sizeof(addr.mut_addr());

    ::memset(data, 0x66, size);
    POSEIDON_TEST_CHECK(addr.parse("1.2.128.255:12345") == 17);
    POSEIDON_TEST_CHECK(::memcmp(data,
        "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\xFF\xFF\x01\x02\x80\xFF", 16) == 0);
    POSEIDON_TEST_CHECK(addr.port() == 12345);

    ::memset(data, 0x66, size);
    POSEIDON_TEST_CHECK(addr.parse("3.2.128.255:") == 0);

    ::memset(data, 0x66, size);
    POSEIDON_TEST_CHECK(addr.parse("3.2.128.255") == 0);

    ::memset(data, 0x66, size);
    POSEIDON_TEST_CHECK(addr.parse("") == 0);

    ::memset(data, 0x66, size);
    POSEIDON_TEST_CHECK(addr.parse("[fe80:1234:5678::90ab:cdef]:54321") == 33);
    POSEIDON_TEST_CHECK(::memcmp(data,
        "\xfe\x80\x12\x34\x56\x78\x00\x00\x00\x00\x00\x00\x90\xAB\xCD\xEF", 16) == 0);
    POSEIDON_TEST_CHECK(addr.port() == 54321);

    ::memset(data, 0x66, size);
    POSEIDON_TEST_CHECK(addr.parse("[::]:7890") == 9);
    POSEIDON_TEST_CHECK(::memcmp(data,
        "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00", 16) == 0);
    POSEIDON_TEST_CHECK(addr.port() == 7890);

    ::memset(data, 0x66, size);
    POSEIDON_TEST_CHECK(addr.parse("[fe80:1254:5678::90ab:cdef]:0") == 29);
    POSEIDON_TEST_CHECK(::memcmp(data,
        "\xfe\x80\x12\x54\x56\x78\x00\x00\x00\x00\x00\x00\x90\xAB\xCD\xEF", 16) == 0);
    POSEIDON_TEST_CHECK(addr.port() == 0);

    IPv6_Address cmp;
    cmp.parse("[fe80:1254:5678::90ab:cdef]:0");
    POSEIDON_TEST_CHECK(addr.compare(cmp) == 0);
    POSEIDON_TEST_CHECK(cmp.compare(addr) == 0);
    POSEIDON_TEST_CHECK(addr == cmp);

    addr.parse("[fe80:1254:5678::90ab:cdef]:1");
    POSEIDON_TEST_CHECK(addr.compare(cmp) > 0);
    POSEIDON_TEST_CHECK(cmp.compare(addr) < 0);
    POSEIDON_TEST_CHECK(addr > cmp);

    addr.parse("[fe80:1254:5678::90ab:cdee]:1");
    POSEIDON_TEST_CHECK(addr.compare(cmp) < 0);
    POSEIDON_TEST_CHECK(cmp.compare(addr) > 0);
    POSEIDON_TEST_CHECK(addr < cmp);

    addr.parse("[fe80:1254:5678::90ab:ceee]:1");
    POSEIDON_TEST_CHECK(addr.compare(cmp) > 0);
    POSEIDON_TEST_CHECK(cmp.compare(addr) < 0);
    POSEIDON_TEST_CHECK(addr > cmp);

    addr.parse("[fe70:1254:5678::90ab:cdee]:1");
    POSEIDON_TEST_CHECK(addr.compare(cmp) < 0);
    POSEIDON_TEST_CHECK(cmp.compare(addr) > 0);
    POSEIDON_TEST_CHECK(addr < cmp);

    // IPv4 classification rules and their boundaries

    // 0.0.0.0/32: Unspecified
    POSEIDON_TEST_CHECK(addr.parse("0.0.0.0:42") == 10);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_unspecified);

    // 0.0.0.0/8: Local Identification
    POSEIDON_TEST_CHECK(addr.parse("0.0.0.1:42") == 10);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_reserved);

    // 10.0.0.0/8: Class A Private-Use
    POSEIDON_TEST_CHECK(addr.parse("10.0.0.0:42") == 11);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("10.255.255.255:42") == 17);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("11.0.0.0:42") == 11);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 127.0.0.0/8: Loopback
    POSEIDON_TEST_CHECK(addr.parse("127.0.0.0:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_loopback);
    POSEIDON_TEST_CHECK(addr.parse("127.255.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_loopback);
    POSEIDON_TEST_CHECK(addr.parse("126.255.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);
    POSEIDON_TEST_CHECK(addr.parse("128.0.0.0:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 172.16.0.0/12: Class B Private-Use
    POSEIDON_TEST_CHECK(addr.parse("172.15.255.255:42") == 17);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);
    POSEIDON_TEST_CHECK(addr.parse("172.16.0.0:42") == 13);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("172.17.0.1:42") == 13);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("172.31.255.255:42") == 17);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("172.32.0.0:42") == 13);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 192.168.0.0/16: Class C Private-Use
    POSEIDON_TEST_CHECK(addr.parse("192.167.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);
    POSEIDON_TEST_CHECK(addr.parse("192.168.0.0:42") == 14);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("192.168.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("192.169.0.0:42") == 14);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 169.254.0.0/16: Link Local
    POSEIDON_TEST_CHECK(addr.parse("169.253.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);
    POSEIDON_TEST_CHECK(addr.parse("169.254.0.0:42") == 14);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_link_local);
    POSEIDON_TEST_CHECK(addr.parse("169.254.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_link_local);
    POSEIDON_TEST_CHECK(addr.parse("169.255.0.0:42") == 14);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 224.0.0.0/4: Class D Multicast
    POSEIDON_TEST_CHECK(addr.parse("223.255.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);
    POSEIDON_TEST_CHECK(addr.parse("224.0.0.0:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_multicast);
    POSEIDON_TEST_CHECK(addr.parse("239.255.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_multicast);

    // 240.0.0.0/4: Class E
    POSEIDON_TEST_CHECK(addr.parse("240.0.0.0:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_reserved);
    POSEIDON_TEST_CHECK(addr.parse("255.255.255.254:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_reserved);

    // 255.255.255.255/32: Broadcast
    POSEIDON_TEST_CHECK(addr.parse("255.255.255.255:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_ipv4_broadcast);

    // IPv6 classification rules and their boundaries

    // ::/128: Unspecified
    POSEIDON_TEST_CHECK(addr.parse("[::]:42") == 7);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_unspecified);

    // ::1/128: Loopback
    POSEIDON_TEST_CHECK(addr.parse("[::1]:42") == 8);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_loopback);

    // ::ffff:0:0/96: IPv4-mapped
    POSEIDON_TEST_CHECK(addr.parse("[::ffff:10.0.0.1]:42") == 20);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("[::ffff:8.8.8.8]:42") == 19);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 64:ff9b::/96: IPv4 to IPv6
    POSEIDON_TEST_CHECK(addr.parse("[64:ff9b::10.0.0.1]:42") == 22);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("[64:ff9b::8.8.8.8]:42") == 21);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 64:ff9b:1::/48 is local-use, but RFC 8215 forbids assuming an embedded
    // IPv4 address here, so it must not be classified by its last 32 bits.
    POSEIDON_TEST_CHECK(addr.parse("[64:ff9b:1::10.0.0.1]:42") == 24);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_local_translation);
    POSEIDON_TEST_CHECK(addr.parse("[64:ff9b:1::8.8.8.8]:42") == 23);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_local_translation);
    POSEIDON_TEST_CHECK(addr.parse("[64:ff9b:2::1]:42") == 17);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 100::/64: Discard-Only
    POSEIDON_TEST_CHECK(addr.parse("[100::1]:42") == 11);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_reserved);
    POSEIDON_TEST_CHECK(addr.parse("[100::ffff:ffff:ffff:ffff]:42") == 29);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_reserved);
    POSEIDON_TEST_CHECK(addr.parse("[100:0:1::1]:42") == 15);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 2001:db8::/32: Documentation
    POSEIDON_TEST_CHECK(addr.parse("[2001:db8::1]:42") == 16);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_reserved);
    POSEIDON_TEST_CHECK(addr.parse("[2001:db9::1]:42") == 16);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // 2002::/16: 6to4
    POSEIDON_TEST_CHECK(addr.parse("[2002:a00:1::1]:42") == 18);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("[2002:808:808::1]:42") == 20);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // fc00::/7: Unique Local Unicast
    POSEIDON_TEST_CHECK(addr.parse("[fc00::1]:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("[fdff:ffff::1]:42") == 17);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_private);
    POSEIDON_TEST_CHECK(addr.parse("[fe00::1]:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // fe80::/10: Link-Scoped Unicast
    POSEIDON_TEST_CHECK(addr.parse("[fe80::1]:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_link_local);
    POSEIDON_TEST_CHECK(addr.parse("[febf:ffff::1]:42") == 17);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_link_local);
    POSEIDON_TEST_CHECK(addr.parse("[fec0::1]:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);

    // ff00::/8: Multicast
    POSEIDON_TEST_CHECK(addr.parse("[ff02::1]:42") == 12);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_multicast);

    // Global unicast
    POSEIDON_TEST_CHECK(addr.parse("[2001:4860:4860::8888]:42") == 25);
    POSEIDON_TEST_CHECK(addr.classify() == ip_address_public);
  }
