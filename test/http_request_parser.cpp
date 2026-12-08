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
    request.raw_host = &"2001:db8::1";
    request.port = 443;

    tinyfmt_str fmt;
    request.encode(fmt);
    POSEIDON_TEST_CHECK(fmt.extract_string()
                        == "CONNECT [2001:db8::1]:443 HTTP/1.1\r\n\r\n");

    HTTP_Request_Headers proxy_request;
    proxy_request.method = http_method_GET;
    proxy_request.is_proxy = true;
    proxy_request.raw_host = &"2001:db8::1";
    proxy_request.port = 8080;
    proxy_request.raw_path = &"/resource";

    tinyfmt_str proxy_fmt;
    proxy_request.encode(proxy_fmt);
    POSEIDON_TEST_CHECK(proxy_fmt.extract_string()
              == "GET http://[2001:db8::1]:8080/resource HTTP/1.1\r\n\r\n");

    // The scheme of an absolute-form request target follows `is_ssl`.
    HTTP_Request_Headers proxy_ssl_request;
    proxy_ssl_request.method = http_method_GET;
    proxy_ssl_request.is_proxy = true;
    proxy_ssl_request.is_ssl = true;
    proxy_ssl_request.raw_host = &"example.com";
    proxy_ssl_request.port = 8443;
    proxy_ssl_request.raw_path = &"/resource";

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

    // Userinfo is part of an absolute-form request target only.
    HTTP_Request_Headers userinfo_proxy_request;
    userinfo_proxy_request.method = http_method_GET;
    userinfo_proxy_request.is_proxy = true;
    userinfo_proxy_request.raw_userinfo = &"user";
    userinfo_proxy_request.raw_host = &"example.com";
    userinfo_proxy_request.raw_path = &"/resource";

    tinyfmt_str userinfo_proxy_fmt;
    userinfo_proxy_request.encode(userinfo_proxy_fmt);
    POSEIDON_TEST_CHECK(userinfo_proxy_fmt.extract_string()
                        == "GET http://user@example.com/resource HTTP/1.1\r\n\r\n");

    // A CONNECT request target is in authority-form, which cannot contain
    // userinfo, even if `is_proxy` has been set.
    HTTP_Request_Headers userinfo_connect_request;
    userinfo_connect_request.method = http_method_CONNECT;
    userinfo_connect_request.is_proxy = true;
    userinfo_connect_request.raw_userinfo = &"user";
    userinfo_connect_request.raw_host = &"example.com";
    userinfo_connect_request.port = 443;

    tinyfmt_str userinfo_connect_fmt;
    userinfo_connect_request.encode(userinfo_connect_fmt);
    POSEIDON_TEST_CHECK(userinfo_connect_fmt.extract_string()
                        == "CONNECT example.com:443 HTTP/1.1\r\n\r\n");

    // A scheme is only meaningful for an absolute-form request target, and is
    // ignored otherwise.
    HTTP_Request_Headers origin_scheme_request;
    origin_scheme_request.method = http_method_GET;
    origin_scheme_request.raw_path = &"/resource";

    tinyfmt_str origin_scheme_fmt;
    origin_scheme_request.encode_uri(origin_scheme_fmt, "http");
    POSEIDON_TEST_CHECK(origin_scheme_fmt.extract_string() == "/resource");

    HTTP_Request_Headers options_request;
    options_request.method = http_method_OPTIONS;
    options_request.raw_path = &"/resource";
    options_request.raw_query = &"q=1";

    tinyfmt_str options_fmt;
    options_request.encode(options_fmt);
    POSEIDON_TEST_CHECK(options_fmt.extract_string()
              == "OPTIONS /resource?q=1 HTTP/1.1\r\n\r\n");

    // An origin-form request target must not contain an authority, even if
    // `port` has been set.
    HTTP_Request_Headers origin_request;
    origin_request.method = http_method_GET;
    origin_request.raw_host = &"example.com";
    origin_request.port = 8080;
    origin_request.raw_path = &"/resource";

    tinyfmt_str origin_fmt;
    origin_request.encode(origin_fmt);
    POSEIDON_TEST_CHECK(origin_fmt.extract_string()
              == "GET /resource HTTP/1.1\r\n\r\n");

    // An empty path is encoded as `/`.
    HTTP_Request_Headers empty_path_request;
    empty_path_request.method = http_method_GET;
    empty_path_request.raw_host = &"example.com";

    tinyfmt_str empty_path_fmt;
    empty_path_request.encode(empty_path_fmt);
    POSEIDON_TEST_CHECK(empty_path_fmt.extract_string()
              == "GET / HTTP/1.1\r\n\r\n");

    HTTP_Request_Parser parser;
    linear_buffer data;
    data.puts("CONNECT [2001:db8::1]:443 HTTP/1.1\r\n"
              "Host: [2001:db8::1]:443\r\n\r\n");
    parser.parse_headers_from_stream(data, false);
    POSEIDON_TEST_CHECK(!parser.error());
    POSEIDON_TEST_CHECK(parser.headers_complete());
    POSEIDON_TEST_CHECK(parser.headers().method == http_method_CONNECT);
    POSEIDON_TEST_CHECK(parser.headers().raw_host == "2001:db8::1");
    POSEIDON_TEST_CHECK(parser.headers().port == 443);
    POSEIDON_TEST_CHECK(parser.headers().is_proxy);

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
    POSEIDON_TEST_CHECK(options_parser.headers().raw_path == "*");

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
    POSEIDON_TEST_CHECK(!origin_slashes_parser.headers().is_proxy);
    POSEIDON_TEST_CHECK(origin_slashes_parser.headers().raw_path == "/r");
    POSEIDON_TEST_CHECK(origin_slashes_parser.headers().raw_query
                        == "u=http://example.com");

    // An absolute URI indicates a proxy request, whose scheme is parsed apart.
    HTTP_Request_Parser absolute_parser;
    linear_buffer absolute_data;
    absolute_data.puts("GET HTTPS://user@example.com:8443/a/b?q=1 HTTP/1.1\r\n"
                       "Host: example.com\r\n\r\n");
    absolute_parser.parse_headers_from_stream(absolute_data, false);
    POSEIDON_TEST_CHECK(!absolute_parser.error());
    POSEIDON_TEST_CHECK(absolute_parser.headers_complete());
    POSEIDON_TEST_CHECK(absolute_parser.headers().is_proxy);
    POSEIDON_TEST_CHECK(absolute_parser.headers().is_ssl);
    POSEIDON_TEST_CHECK(absolute_parser.headers().raw_userinfo == "user");
    POSEIDON_TEST_CHECK(absolute_parser.headers().raw_host == "example.com");
    POSEIDON_TEST_CHECK(absolute_parser.headers().port == 8443);
    POSEIDON_TEST_CHECK(absolute_parser.headers().raw_path == "/a/b");
    POSEIDON_TEST_CHECK(absolute_parser.headers().raw_query == "q=1");

    // An explicit port in `Host:` is parsed apart, so `raw_host` contains the
    // host only.
    HTTP_Request_Parser host_port_parser;
    linear_buffer host_port_data;
    host_port_data.puts("GET /resource HTTP/1.1\r\nHost: example.com:8080\r\n\r\n");
    host_port_parser.parse_headers_from_stream(host_port_data, false);
    POSEIDON_TEST_CHECK(!host_port_parser.error());
    POSEIDON_TEST_CHECK(host_port_parser.headers_complete());
    POSEIDON_TEST_CHECK(!host_port_parser.headers().is_proxy);
    POSEIDON_TEST_CHECK(host_port_parser.headers().raw_host == "example.com");
    POSEIDON_TEST_CHECK(host_port_parser.headers().port == 8080);

    HTTP_Request_Headers host_port_headers = host_port_parser.headers();
    host_port_headers.is_proxy = true;

    tinyfmt_str host_port_fmt;
    host_port_headers.encode_uri(host_port_fmt, "scheme");
    POSEIDON_TEST_CHECK(host_port_fmt.extract_string()
                        == "scheme://example.com:8080/resource");

    // Brackets around an IPv6 address in `Host:` are not part of `raw_host`.
    HTTP_Request_Parser host_v6_parser;
    linear_buffer host_v6_data;
    host_v6_data.puts("GET /resource HTTP/1.1\r\nHost: [2001:db8::1]:8443\r\n\r\n");
    host_v6_parser.parse_headers_from_stream(host_v6_data, false);
    POSEIDON_TEST_CHECK(!host_v6_parser.error());
    POSEIDON_TEST_CHECK(host_v6_parser.headers_complete());
    POSEIDON_TEST_CHECK(host_v6_parser.headers().raw_host == "2001:db8::1");
    POSEIDON_TEST_CHECK(host_v6_parser.headers().port == 8443);

    HTTP_Request_Headers host_v6_headers = host_v6_parser.headers();
    host_v6_headers.is_proxy = true;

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
