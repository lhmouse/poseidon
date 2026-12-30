// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/http/http_request_headers.hpp"
#include "../poseidon/http/http_request_parser.hpp"
using namespace ::poseidon;

int
main()
  {
    HTTP_Request_Headers request;
    request.method = http_method_CONNECT;
    request.host = &"2001:db8::1";
    request.port = 443;

    tinyfmt_str fmt;
    request.encode(fmt);
    POSEIDON_TEST_CHECK(fmt.extract_string()
                        == "CONNECT [2001:db8::1]:443 HTTP/1.1\r\n\r\n");

    HTTP_Request_Headers proxy_request;
    proxy_request.method = http_method_GET;
    proxy_request.is_absolute = true;
    proxy_request.host = &"2001:db8::1";
    proxy_request.port = 8080;
    proxy_request.wire_path = &"/resource";

    tinyfmt_str proxy_fmt;
    proxy_request.encode(proxy_fmt);
    POSEIDON_TEST_CHECK(proxy_fmt.extract_string()
              == "GET http://[2001:db8::1]:8080/resource HTTP/1.1\r\n\r\n");

    // The scheme of an absolute-form request target follows `is_ssl`.
    HTTP_Request_Headers proxy_ssl_request;
    proxy_ssl_request.method = http_method_GET;
    proxy_ssl_request.is_absolute = true;
    proxy_ssl_request.is_ssl = true;
    proxy_ssl_request.host = &"example.com";
    proxy_ssl_request.port = 8443;
    proxy_ssl_request.wire_path = &"/resource";

    tinyfmt_str proxy_ssl_fmt;
    proxy_ssl_request.encode(proxy_ssl_fmt);
    POSEIDON_TEST_CHECK(proxy_ssl_fmt.extract_string()
              == "GET https://example.com:8443/resource HTTP/1.1\r\n\r\n");

    // `encode_uri()` does not invent a scheme when none is given. This is what
    // the easy layer uses for `event_open`.
    HTTP_Request_Headers no_scheme_headers = proxy_request;

    tinyfmt_str no_scheme_fmt;
    no_scheme_headers.encode_uri(no_scheme_fmt, nullptr);
    POSEIDON_TEST_CHECK(no_scheme_fmt.extract_string()
              == "[2001:db8::1]:8080/resource");

    // A scheme is only meaningful for an absolute-form request target, and is
    // ignored otherwise.
    HTTP_Request_Headers origin_scheme_request;
    origin_scheme_request.method = http_method_GET;
    origin_scheme_request.wire_path = &"/resource";

    tinyfmt_str origin_scheme_fmt;
    origin_scheme_request.encode_uri(origin_scheme_fmt, "http");
    POSEIDON_TEST_CHECK(origin_scheme_fmt.extract_string() == "/resource");

    HTTP_Request_Headers options_request;
    options_request.method = http_method_OPTIONS;
    options_request.wire_path = &"/resource";
    options_request.wire_query = &"q=1";

    tinyfmt_str options_fmt;
    options_request.encode(options_fmt);
    POSEIDON_TEST_CHECK(options_fmt.extract_string()
              == "OPTIONS /resource?q=1 HTTP/1.1\r\n\r\n");

    // An origin-form request target must not contain an authority, even if
    // `port` has been set.
    HTTP_Request_Headers origin_request;
    origin_request.method = http_method_GET;
    origin_request.host = &"example.com";
    origin_request.port = 8080;
    origin_request.wire_path = &"/resource";

    tinyfmt_str origin_fmt;
    origin_request.encode(origin_fmt);
    POSEIDON_TEST_CHECK(origin_fmt.extract_string()
              == "GET /resource HTTP/1.1\r\n\r\n");

    // An empty path is encoded as `/`.
    HTTP_Request_Headers empty_path_request;
    empty_path_request.method = http_method_GET;
    empty_path_request.host = &"example.com";

    tinyfmt_str empty_path_fmt;
    empty_path_request.encode(empty_path_fmt);
    POSEIDON_TEST_CHECK(empty_path_fmt.extract_string()
              == "GET / HTTP/1.1\r\n\r\n");

    // Header values that have no string representation shall be printed in
    // their own forms.
    HTTP_Request_Headers typed_request;
    typed_request.method = http_method_GET;
    typed_request.wire_path = &"/resource";
    typed_request.headers.emplace_back(&"Content-Length", 123);
    typed_request.headers.emplace_back(&"Date", system_clock::from_time_t(1469118411));
    typed_request.headers.emplace_back(&"X-Double", 42.5);
    typed_request.headers.emplace_back(&"X-String", &"meow");

    tinyfmt_str typed_fmt;
    typed_request.encode(typed_fmt);
    POSEIDON_TEST_CHECK(typed_fmt.extract_string()
              == "GET /resource HTTP/1.1\r\n"
                 "Content-Length: 123\r\n"
                 "Date: Thu, 21 Jul 2016 16:26:51 GMT\r\n"
                 "X-Double: 42.5\r\n"
                 "X-String: meow\r\n\r\n");

    // String header values shall be written verbatim, even if they contain
    // separators such as `:` and `/` (which `HTTP_Value` would otherwise
    // quote), and the encoded message shall be accepted by the parser.
    HTTP_Request_Headers separator_request;
    separator_request.method = http_method_GET;
    separator_request.wire_path = &"/";
    separator_request.headers.emplace_back(&"Host", &"localhost:3806");
    separator_request.headers.emplace_back(&"Connection", &"keep-alive");
    separator_request.headers.emplace_back(&"Content-Type", &"text/plain");

    tinyfmt_str separator_fmt;
    separator_request.encode(separator_fmt);
    cow_string separator_encoded = separator_fmt.extract_string();
    POSEIDON_TEST_CHECK(separator_encoded
              == "GET / HTTP/1.1\r\n"
                 "Host: localhost:3806\r\n"
                 "Connection: keep-alive\r\n"
                 "Content-Type: text/plain\r\n\r\n");

    HTTP_Request_Parser separator_parser;
    linear_buffer separator_data;
    separator_data.puts(separator_encoded.c_str());
    separator_parser.parse_headers_from_stream(separator_data, false);
    POSEIDON_TEST_CHECK(!separator_parser.error());
    POSEIDON_TEST_CHECK(separator_parser.headers_complete());
    POSEIDON_TEST_CHECK(separator_parser.headers().host == "localhost");
    POSEIDON_TEST_CHECK(separator_parser.headers().port == 3806);

    HTTP_Request_Parser parser;
    linear_buffer data;
    data.puts("CONNECT [2001:db8::1]:443 HTTP/1.1\r\n"
              "Host: [2001:db8::1]:443\r\n\r\n");
    parser.parse_headers_from_stream(data, false);
    POSEIDON_TEST_CHECK(!parser.error());
    POSEIDON_TEST_CHECK(parser.headers_complete());
    POSEIDON_TEST_CHECK(parser.headers().method == http_method_CONNECT);
    POSEIDON_TEST_CHECK(parser.headers().host == "2001:db8::1");
    POSEIDON_TEST_CHECK(parser.headers().port == 443);
    POSEIDON_TEST_CHECK(parser.headers().is_absolute);

    HTTP_Request_Parser invalid_parser;
    linear_buffer invalid_data;
    invalid_data.puts("CONNECT example.com HTTP/1.1\r\n\r\n");
    invalid_parser.parse_headers_from_stream(invalid_data, false);
    POSEIDON_TEST_CHECK(invalid_parser.error());

    HTTP_Request_Parser options_parser;
    linear_buffer options_data;
    options_data.puts("OPTIONS * HTTP/1.1\r\nHost: example.com\r\n\r\n");
    options_parser.parse_headers_from_stream(options_data, false);
    POSEIDON_TEST_CHECK(!options_parser.error());
    POSEIDON_TEST_CHECK(options_parser.headers_complete());
    POSEIDON_TEST_CHECK(options_parser.headers().wire_path == "*");

    HTTP_Request_Parser invalid_asterisk_parser;
    linear_buffer invalid_asterisk_data;
    invalid_asterisk_data.puts("GET * HTTP/1.1\r\nHost: example.com\r\n\r\n");
    invalid_asterisk_parser.parse_headers_from_stream(invalid_asterisk_data, false);
    POSEIDON_TEST_CHECK(invalid_asterisk_parser.error());

    // Unknown methods are recognized as `Not Implemented`.
    HTTP_Request_Parser unknown_method_parser;
    linear_buffer unknown_method_data;
    unknown_method_data.puts("FOOBAR /resource HTTP/1.1\r\nHost: example.com\r\n\r\n");
    unknown_method_parser.parse_headers_from_stream(unknown_method_data, false);
    POSEIDON_TEST_CHECK(unknown_method_parser.error());
    POSEIDON_TEST_CHECK(unknown_method_parser.status_from_error()
                        == http_status_not_implemented);

    // `Content-Length` together with `Transfer-Encoding: chunked` is `Bad Request`.
    HTTP_Request_Parser clte_parser;
    linear_buffer clte_data;
    clte_data.puts("POST /resource HTTP/1.1\r\nHost: example.com\r\n"
                   "Content-Length: 5\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n");
    clte_parser.parse_headers_from_stream(clte_data, false);
    POSEIDON_TEST_CHECK(clte_parser.error());
    POSEIDON_TEST_CHECK(clte_parser.status_from_error() == http_status_bad_request);

    // `://` in a path or query string does not make an origin-form target an
    // absolute URI.
    HTTP_Request_Parser origin_slashes_parser;
    linear_buffer origin_slashes_data;
    origin_slashes_data.puts("GET /r?u=http://example.com HTTP/1.1\r\n"
                             "Host: example.com\r\n\r\n");
    origin_slashes_parser.parse_headers_from_stream(origin_slashes_data, false);
    POSEIDON_TEST_CHECK(!origin_slashes_parser.error());
    POSEIDON_TEST_CHECK(origin_slashes_parser.headers_complete());
    POSEIDON_TEST_CHECK(!origin_slashes_parser.headers().is_absolute);
    POSEIDON_TEST_CHECK(origin_slashes_parser.headers().wire_path == "/r");
    POSEIDON_TEST_CHECK(origin_slashes_parser.headers().wire_query
                        == "u=http://example.com");

    // An absolute-form request target, whose scheme is parsed apart.
    HTTP_Request_Parser absolute_parser;
    linear_buffer absolute_data;
    absolute_data.puts("GET HTTPS://example.com:8443/a/b?q=1 HTTP/1.1\r\n"
                       "Host: example.com\r\n\r\n");
    absolute_parser.parse_headers_from_stream(absolute_data, false);
    POSEIDON_TEST_CHECK(!absolute_parser.error());
    POSEIDON_TEST_CHECK(absolute_parser.headers_complete());
    POSEIDON_TEST_CHECK(absolute_parser.headers().is_absolute);
    POSEIDON_TEST_CHECK(absolute_parser.headers().is_ssl);
    POSEIDON_TEST_CHECK(absolute_parser.headers().host == "example.com");
    POSEIDON_TEST_CHECK(absolute_parser.headers().port == 8443);
    POSEIDON_TEST_CHECK(absolute_parser.headers().wire_path == "/a/b");
    POSEIDON_TEST_CHECK(absolute_parser.headers().wire_query == "q=1");

    // Userinfo is not accepted in a request target (RFC 9110).
    HTTP_Request_Parser userinfo_parser;
    linear_buffer userinfo_data;
    userinfo_data.puts("GET http://user@example.com/a HTTP/1.1\r\n"
                       "Host: example.com\r\n\r\n");
    userinfo_parser.parse_headers_from_stream(userinfo_data, false);
    POSEIDON_TEST_CHECK(userinfo_parser.error());
    POSEIDON_TEST_CHECK(userinfo_parser.status_from_error() == http_status_bad_request);

    // An explicit port in `Host:` is parsed apart, so `host` contains the
    // host only.
    HTTP_Request_Parser host_port_parser;
    linear_buffer host_port_data;
    host_port_data.puts("GET /resource HTTP/1.1\r\nHost: example.com:8080\r\n\r\n");
    host_port_parser.parse_headers_from_stream(host_port_data, false);
    POSEIDON_TEST_CHECK(!host_port_parser.error());
    POSEIDON_TEST_CHECK(host_port_parser.headers_complete());
    POSEIDON_TEST_CHECK(!host_port_parser.headers().is_absolute);
    POSEIDON_TEST_CHECK(host_port_parser.headers().host == "example.com");
    POSEIDON_TEST_CHECK(host_port_parser.headers().port == 8080);

    HTTP_Request_Headers host_port_headers = host_port_parser.headers();
    host_port_headers.is_absolute = true;

    tinyfmt_str host_port_fmt;
    host_port_headers.encode_uri(host_port_fmt, "scheme");
    POSEIDON_TEST_CHECK(host_port_fmt.extract_string()
                        == "scheme://example.com:8080/resource");

    // Brackets around an IPv6 address in `Host:` are not part of `host`.
    HTTP_Request_Parser host_v6_parser;
    linear_buffer host_v6_data;
    host_v6_data.puts("GET /resource HTTP/1.1\r\nHost: [2001:db8::1]:8443\r\n\r\n");
    host_v6_parser.parse_headers_from_stream(host_v6_data, false);
    POSEIDON_TEST_CHECK(!host_v6_parser.error());
    POSEIDON_TEST_CHECK(host_v6_parser.headers_complete());
    POSEIDON_TEST_CHECK(host_v6_parser.headers().host == "2001:db8::1");
    POSEIDON_TEST_CHECK(host_v6_parser.headers().port == 8443);

    HTTP_Request_Headers host_v6_headers = host_v6_parser.headers();
    host_v6_headers.is_absolute = true;

    tinyfmt_str host_v6_fmt;
    host_v6_headers.encode_uri(host_v6_fmt, "scheme2");
    POSEIDON_TEST_CHECK(host_v6_fmt.extract_string()
                        == "scheme2://[2001:db8::1]:8443/resource");

    // An unsupported scheme is `Bad Request`.
    HTTP_Request_Parser ftp_parser;
    linear_buffer ftp_data;
    ftp_data.puts("GET ftp://example.com/a HTTP/1.1\r\nHost: example.com\r\n\r\n");
    ftp_parser.parse_headers_from_stream(ftp_data, false);
    POSEIDON_TEST_CHECK(ftp_parser.error());
    POSEIDON_TEST_CHECK(ftp_parser.status_from_error() == http_status_bad_request);
  }
