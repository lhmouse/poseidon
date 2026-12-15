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

    // `explode()` splits a string into tokens. Whitespace (spaces and tabs)
    // around each token is removed. A non-whitespace delimiter separates
    // tokens, while runs of a whitespace delimiter collapse into one. The last
    // token is dropped if it is empty; `limit` bounds the number of tokens, the
    // remainder of the string being returned as the last token.
    auto expect_explode = [](::std::initializer_list<const char*> exp,
                             const cow_string& text, char delim = ',', size_t limit = SIZE_MAX) -> bool
      {
        auto segments = explode(text, delim, limit);
        if(segments.size() != exp.size())
          return false;

        size_t k = 0;
        for(const char* token : exp)
          if(segments[k ++] != token)
            return false;

        return true;
      };

    // Empty and blank strings produce no tokens.
    POSEIDON_TEST_CHECK(expect_explode({ }, &""));
    POSEIDON_TEST_CHECK(expect_explode({ }, &" "));
    POSEIDON_TEST_CHECK(expect_explode({ }, &" \t "));

    // A non-whitespace delimiter splits the string.
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a,b"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b", "c" }, &"a,b,c"));

    // Whitespace around each token is removed.
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a  "));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"  a"));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"  a  "));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a  ,  b"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"  a  ,  b  "));

    // Empty tokens between delimiters are preserved.
    POSEIDON_TEST_CHECK(expect_explode({ "", "a" }, &",a"));
    POSEIDON_TEST_CHECK(expect_explode({ "", "a" }, &" \t,a"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "", "b" }, &"a,,b"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "", "b" }, &"a, ,b"));
    POSEIDON_TEST_CHECK(expect_explode({ "", "" }, &",,"));
    POSEIDON_TEST_CHECK(expect_explode({ "" }, &","));

    // The last token is dropped if it is empty.
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a,"));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a, "));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a,  "));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "" }, &"a,,"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a,b,"));

    // `limit` bounds the number of tokens.
    POSEIDON_TEST_CHECK(expect_explode({ "a,b" }, &"a,b", ',', 1));
    POSEIDON_TEST_CHECK(expect_explode({ "," }, &",", ',', 1));
    POSEIDON_TEST_CHECK(expect_explode({ }, &"", ',', 1));
    POSEIDON_TEST_CHECK(expect_explode({ }, &"", ',', 2));
    POSEIDON_TEST_CHECK(expect_explode({ }, &" ", ',', 1));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a,", ',', 2));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a  ", ',', 2));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b,c" }, &"a,b,c", ',', 2));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b," }, &"a,b,", ',', 2));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a,b,", ',', 3));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a,b  ", ',', 2));

    // Runs of a whitespace delimiter collapse into one.
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a b", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a  b", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a b ", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"  a  b  ", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a  ", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a ", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"  a", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ }, &"  ", ' '));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b" }, &"a\t\tb", '\t'));
    POSEIDON_TEST_CHECK(expect_explode({ "a" }, &"a\t\t", '\t'));

    // Only spaces and tabs are whitespace; CR and LF are ordinary data.
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b\r\n" }, &"a,b\r\n"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b \r\n" }, &"a,b \r\n"));
    POSEIDON_TEST_CHECK(expect_explode({ "a", "b\r\n" }, &"a,b\r\n", ',', 2));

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

    // A `..` that would escape the root is discarded.
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("..") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/..") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/../") == "/");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/../aa") == "/aa");
    POSEIDON_CHECK(decode_and_canonicalize_uri_path("/aa/..") == "/");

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
      POSEIDON_TEST_CHECK(view_equals(ref.wire_path, "/a/b"));
      POSEIDON_TEST_CHECK(view_equals(ref.wire_query, "x=1"));
      POSEIDON_TEST_CHECK(view_equals(ref.wire_fragment, "frag"));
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

    // pchar = unreserved / pct-encoded / sub-delims / ":" / "@"
    {
      auto ref = full_parse("example.com/a:b@c!$&'()*+,;=/d");
      POSEIDON_TEST_CHECK(view_equals(ref.wire_path, "/a:b@c!$&'()*+,;=/d"));
    }

    // query = *( pchar / "/" / "?" )
    {
      auto ref = full_parse("example.com/?a:b@c!$&'()*+,;=/d?e");
      POSEIDON_TEST_CHECK(view_equals(ref.wire_query, "a:b@c!$&'()*+,;=/d?e"));
    }

    // fragment = *( pchar / "/" / "?" )
    {
      auto ref = full_parse("example.com#a:b@c!$&'()*+,;=/d?e");
      POSEIDON_TEST_CHECK(view_equals(ref.wire_fragment, "a:b@c!$&'()*+,;=/d?e"));
    }

    // absent optional parts are left unmodified
    {
      Network_Reference ref;
      ref.port = &"keep";
      ref.wire_path = &"keep";
      size_t n = parse_network_reference(ref, "example.com");
      POSEIDON_TEST_CHECK(n == 11);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "example.com"));
      POSEIDON_TEST_CHECK(view_equals(ref.port, "keep"));
      POSEIDON_TEST_CHECK(view_equals(ref.wire_path, "keep"));
      POSEIDON_TEST_CHECK(ref.port_num == 0);
    }

    // RFC 4007 zone ID in an IP-literal (RFC 6874 is obsoleted by RFC 9844)
    {
      auto ref = full_parse("[fe80::1%25eth0]:80");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "fe80::1%25eth0"));
      POSEIDON_TEST_CHECK(view_equals(ref.port, "80"));
      POSEIDON_TEST_CHECK(ref.port_num == 80);
    }
    {
      auto ref = full_parse("[fe80::1%en0]:80");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "fe80::1%en0"));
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
      // IPvFuture = "v" 1*HEXDIG "." 1*( unreserved / sub-delims / ":" )
      auto ref = full_parse("[vF.a:b!~]");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(view_equals(ref.host, "vF.a:b!~"));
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
      POSEIDON_TEST_CHECK(view_equals(ref.wire_path, "/path"));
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
      auto ref = full_parse("example.com:0080");
      POSEIDON_TEST_CHECK(view_equals(ref.port, "0080"));
      POSEIDON_TEST_CHECK(ref.port_num == 80);
    }
    {
      // port = *DIGIT, so an empty port denotes the default one
      auto ref = full_parse("example.com:");
      POSEIDON_TEST_CHECK(view_equals(ref.host, "example.com"));
      POSEIDON_TEST_CHECK(ref.port.n == 0);
      POSEIDON_TEST_CHECK(ref.port_num == 0);
    }
    {
      auto ref = full_parse("[::1]:");
      POSEIDON_TEST_CHECK(ref.is_ipv6 == true);
      POSEIDON_TEST_CHECK(ref.port.n == 0);
      POSEIDON_TEST_CHECK(ref.port_num == 0);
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
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "[]") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "[::1:80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "[::1 ]:80") == 0);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "foo^bar:80") != 10);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "[::1]]") != 6);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "example.com^") != 12);
      POSEIDON_TEST_CHECK(parse_network_reference(ref, "example.com/[x]") != 15);
    }
  }
