// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/utils.hpp"
using namespace ::poseidon;

int
main()
  {
    try {
      POSEIDON_THROW((
          "test $1 $2 $$/end"),
          "exception:", 42);
    }
    catch(exception& e) {
      POSEIDON_TEST_CHECK(::std::strstr(e.what(),
          "test exception: 42 $/end") != nullptr);
    }

    POSEIDON_CHECK(1 + 1);
    POSEIDON_CHECK(true);

    auto leading_delimiter = explode(&",a");
    POSEIDON_TEST_CHECK(leading_delimiter.size() == 2);
    POSEIDON_TEST_CHECK(leading_delimiter[0].empty());
    POSEIDON_TEST_CHECK(leading_delimiter[1] == "a");

    auto whitespace_before_delimiter = explode(&" \t,a");
    POSEIDON_TEST_CHECK(whitespace_before_delimiter.size() == 2);
    POSEIDON_TEST_CHECK(whitespace_before_delimiter[0].empty());
    POSEIDON_TEST_CHECK(whitespace_before_delimiter[1] == "a");

    auto consecutive_delimiters = explode(&"a,,b");
    POSEIDON_TEST_CHECK(consecutive_delimiters.size() == 3);
    POSEIDON_TEST_CHECK(consecutive_delimiters[0] == "a");
    POSEIDON_TEST_CHECK(consecutive_delimiters[1].empty());
    POSEIDON_TEST_CHECK(consecutive_delimiters[2] == "b");

    try {
      POSEIDON_CHECK(0+0);
    }
    catch(exception& e) {
      POSEIDON_TEST_CHECK(::std::strstr(e.what(),
          "POSEIDON_CHECK: 0+0") != nullptr);
    }

    POSEIDON_CHECK(decode_and_canonicalize_uri_path("") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb") == "/aa/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa///bb") == "/aa/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa//bb/") == "/aa/bb/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/./bb") == "/aa/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/../bb") == "/bb");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/.") == "/aa/bb/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/..") == "/aa/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../..") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../../") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../../..") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/bb/../../../") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/%41") == "/aa/A");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/%41%2E%2E") == "/aa/A..");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/%7E%41") == "/aa/~A");

    auto path_throws = [](chars_view path) -> bool
      {
        try {
          decode_and_canonicalize_uri_path(path);
        }
        catch(exception&) {
          return true;
        }
        return false;
      };

    // Incomplete or malformed percent-encoded sequences.
    POSEIDON_CHECK(path_throws(&"/aa/%"));
    POSEIDON_CHECK(path_throws(&"/aa/%4"));
    POSEIDON_CHECK(path_throws(&"/aa/%4G"));
    POSEIDON_CHECK(path_throws(&"/aa/%zz"));
    POSEIDON_CHECK(path_throws(&"/aa/%41%"));

    // Decoded octets that would change the structure of the path.
    POSEIDON_CHECK(path_throws(&"/aa/%00"));
    POSEIDON_CHECK(path_throws(&"/aa/%2F"));
    POSEIDON_CHECK(path_throws(&"/aa/%2f"));
    POSEIDON_CHECK(path_throws(&"/aa/%41%2F"));
    POSEIDON_CHECK(path_throws(&"/aa/%41/%2F"));
    POSEIDON_CHECK(path_throws(&"/aa/%41/%2Fb"));

    // parse_network_reference(): RFC 3986 reg-name and RFC 6874 IP-literal
    auto view_equals = [](chars_view view, const char* str) -> bool
      {
        size_t n = ::std::strlen(str);
        return (view.n == n) && ((n == 0) || (::std::memcmp(view.p, str, n) == 0));
      };

    auto full_parse = [&](const char* text) -> Network_Reference
      {
        Network_Reference ref;
        size_t n = parse_network_reference(ref, text);
        POSEIDON_TEST_CHECK(n == ::std::strlen(text));
        return ref;
      };

    // host + port + path + query + fragment
    {
      auto ref = full_parse("example.com:80/a/b?x=1#frag");
      POSEIDON_TEST_CHECK(view_equals(ref.host, "example.com"));
      POSEIDON_TEST_CHECK(view_equals(ref.port, "80"));
      POSEIDON_TEST_CHECK(ref.port_num == 80);
      POSEIDON_TEST_CHECK(view_equals(ref.path, "/a/b"));
      POSEIDON_TEST_CHECK(view_equals(ref.query, "x=1"));
      POSEIDON_TEST_CHECK(view_equals(ref.fragment, "frag"));
      POSEIDON_TEST_CHECK(ref.is_ipv6 == false);
    }

    // reg-name = *( unreserved / pct-encoded / sub-delims )
    {
      auto ref = full_parse("foo_bar~baz!qux:0");
      POSEIDON_TEST_CHECK(view_equals(ref.host, "foo_bar~baz!qux"));
      POSEIDON_TEST_CHECK(view_equals(ref.port, "0"));
      POSEIDON_TEST_CHECK(ref.port_num == 0);
    }
    {
      auto ref = full_parse("ex%41mple.com:80");
      POSEIDON_TEST_CHECK(view_equals(ref.host, "ex%41mple.com"));
      POSEIDON_TEST_CHECK(ref.port_num == 80);
    }

    // absent optional parts are left unmodified
    {
      Network_Reference ref;
      ref.port = chars_view("keep");
      ref.path = chars_view("keep");
      size_t n = parse_network_reference(ref, "example.com");
      POSEIDON_TEST_CHECK(n == 11);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "example.com"));
      POSEIDON_TEST_CHECK(view_equals(ref.port, "keep"));
      POSEIDON_TEST_CHECK(view_equals(ref.path, "keep"));
      POSEIDON_TEST_CHECK(ref.port_num == 0);
    }

    // RFC 6874 IP-literal with a zone ID
    {
      auto ref = full_parse("[fe80::1%25eth0]:80");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "fe80::1%25eth0"));
      POSEIDON_TEST_CHECK(view_equals(ref.port, "80"));
      POSEIDON_TEST_CHECK(ref.port_num == 80);
    }

    // IPvFuture and IPv4-mapped IPv6
    {
      auto ref = full_parse("[v1.fe80]:80");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "v1.fe80"));
    }
    {
      auto ref = full_parse("[::ffff:1.2.3.4]:443");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "::ffff:1.2.3.4"));
      POSEIDON_TEST_CHECK(ref.port_num == 443);
    }

    // no port, or no port and no path
    {
      auto ref = full_parse("example.com/path");
      POSEIDON_TEST_CHECK(view_equals(ref.host, "example.com"));
      POSEIDON_TEST_CHECK(ref.port.n == 0);
      POSEIDON_TEST_CHECK(view_equals(ref.path, "/path"));
    }
    {
      auto ref = full_parse("[::1]");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "::1"));
      POSEIDON_TEST_CHECK(ref.port.n == 0);
    }

    // port boundaries
    {
      auto ref = full_parse("example.com:65535");
      POSEIDON_TEST_CHECK(ref.port_num == 65535);
    }
    {
      Network_Reference ref;
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "example.com:65536") == 0);
    }

    // malformed inputs
    {
      Network_Reference ref;
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, ":80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "ex%zzmple.com:80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "ex%4:80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "[fe80::1%eth0]:80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "[::1:80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "[::1 ]:80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "foo^bar:80") != 10);
    }
  }
