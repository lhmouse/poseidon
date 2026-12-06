// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_EASY_ENUMS_
#define POSEIDON_EASY_ENUMS_

#include "../fwd.hpp"
namespace poseidon {

enum Easy_Stream_Event : uint8_t
  {
    easy_stream_open   =  1,  // connection established
    easy_stream_data   = 10,  // binary data received
    easy_stream_close  =  2,  // connection closed
  };

enum Easy_HTTP_Event : uint8_t
  {
    easy_http_open     =  1,  // connection established
    easy_http_message  = 11,  // HTTP message received
    easy_http_close    =  2,  // connection closed
  };

enum Easy_WS_Event : uint8_t
  {
    easy_ws_open    =  1,  // connection established
    easy_ws_text    = 13,  // text message received
    easy_ws_binary  = 14,  // binary message received
    easy_ws_pong    = 15,  // pong notification received
    easy_ws_close   =  2,  // closure notification received
  };

enum Easy_HWS_Event : uint8_t
  {
    easy_hws_open    =  1,  // connection established
    easy_hws_get     = 11,  // simple HTTP GET
    easy_hws_head    = 12,  // simple HTTP HEAD
    easy_hws_text    = 13,  // text message received
    easy_hws_binary  = 14,  // binary message received
    easy_hws_pong    = 15,  // pong notification received
    easy_hws_close   =  2,  // closure notification received
  };

}  // namespace poseidon
#endif
