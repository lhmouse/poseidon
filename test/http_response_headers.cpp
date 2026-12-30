// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/http/http_response_headers.hpp"
using namespace ::poseidon;

int
main()
  {
    // String values shall be written verbatim, even if they contain separators
    // such as `:` and `/` (which `HTTP_Value` would otherwise quote).
    HTTP_Response_Headers resp;
    resp.status = http_status_ok;
    resp.headers.emplace_back(&"Content-Type", &"text/plain");
    resp.headers.emplace_back(&"Connection", &"keep-alive");
    resp.headers.emplace_back(&"Content-Length", 9);

    tinyfmt_str fmt;
    resp.encode(fmt);
    POSEIDON_TEST_CHECK(fmt.extract_string()
              == "HTTP/1.1 200 OK\r\n"
                 "Content-Type: text/plain\r\n"
                 "Connection: keep-alive\r\n"
                 "Content-Length: 9\r\n\r\n");

    // Non-string values are still printed in their own forms.
    HTTP_Response_Headers typed_resp;
    typed_resp.status = http_status_ok;
    typed_resp.headers.emplace_back(&"Date",
                                    system_clock::from_time_t(1469118411));
    typed_resp.headers.emplace_back(&"X-Boolean", true);
    typed_resp.headers.emplace_back(&"X-Double", 42.5);

    tinyfmt_str typed_fmt;
    typed_resp.encode(typed_fmt);
    POSEIDON_TEST_CHECK(typed_fmt.extract_string()
              == "HTTP/1.1 200 OK\r\n"
                 "Date: Thu, 21 Jul 2016 16:26:51 GMT\r\n"
                 "X-Boolean: ?1\r\n"
                 "X-Double: 42.5\r\n\r\n");
  }
