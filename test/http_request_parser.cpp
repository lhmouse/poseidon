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
  }
