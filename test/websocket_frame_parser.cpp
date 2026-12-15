// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/http/websocket_frame_header.hpp"
#include "../poseidon/http/websocket_frame_parser.hpp"
#include "../poseidon/http/http_request_headers.hpp"
#include "../poseidon/http/http_response_headers.hpp"
#include "../poseidon/socket/udp_socket.hpp"
using namespace ::poseidon;

struct Empty_Socket final
  :
    UDP_Socket
  {
    Empty_Socket()
      :
        UDP_Socket()
      {
      }

    void
    do_on_udp_packet(IPv6_Address&& /*addr*/, linear_buffer&& /*data*/) override
      {
      }
  };

int
main()
  {
    tinyfmt_str fmt;
    WebSocket_Frame_Header header;
    HTTP_Request_Headers req;
    HTTP_Response_Headers resp;
    WebSocket_Frame_Parser client, server;
    Empty_Socket socket;
    client.create_handshake_request(req);
    server.accept_handshake_request(resp, socket, req);
    POSEIDON_TEST_CHECK(server.is_server_mode());

    constexpr char expected_payload[126] = "split WebSocket payload";
    linear_buffer data;
    for(auto opcode : { ws_opcode_BINARY, ws_opcode_PING, ws_opcode_CONTINUATION }) {
      header.clear();
      header.opcode = opcode;
      header.fin = opcode != ws_opcode_BINARY;
      header.masked = 1;
      header.masking_key = 0x3d21fa37;
      size_t payload_size = (opcode == ws_opcode_BINARY) ? sizeof(expected_payload) : 0;
      header.payload_len = payload_size;

      fmt.clear_string();
      header.encode(fmt);
      auto encoded = fmt.extract_string();
      for(size_t offset = 0; offset < encoded.size(); ++offset) {
        data.putn(encoded.data() + offset, 1);
        server.parse_frame_header_from_stream(data);
        POSEIDON_TEST_CHECK(!server.error());
        POSEIDON_TEST_CHECK(server.frame_header_complete() == (offset + 1 == encoded.size()));
      }

      POSEIDON_TEST_CHECK(data.empty());
      POSEIDON_TEST_CHECK(server.frame_header().opcode == opcode);
      POSEIDON_TEST_CHECK(server.frame_header().payload_len == payload_size);

      if(payload_size != 0) {
        char payload[sizeof(expected_payload)];
        ::memcpy(payload, expected_payload, payload_size);
        header.mask_payload(payload, payload_size);

        data.putn(payload, 1);
        server.parse_frame_payload_from_stream(data);
        POSEIDON_TEST_CHECK(!server.frame_payload_complete());
        POSEIDON_TEST_CHECK(server.frame_payload().size() == 1);

        data.putn(payload + 1, payload_size - 1);
      }

      server.parse_frame_payload_from_stream(data);
      POSEIDON_TEST_CHECK(server.frame_payload_complete());
      POSEIDON_TEST_CHECK(data.empty());
      POSEIDON_TEST_CHECK(server.frame_payload().size() == payload_size);
      if(payload_size != 0)
        POSEIDON_TEST_CHECK(xmemeq(server.frame_payload().data(),
                                  expected_payload, payload_size));

      server.next_frame();
    }

    // A zero masking key shall leave the payload unchanged.
    {
      header.clear();
      header.opcode = ws_opcode_BINARY;
      header.fin = true;
      header.masked = 1;
      header.masking_key = 0;
      header.payload_len = sizeof(expected_payload);

      fmt.clear_string();
      header.encode(fmt);
      auto encoded = fmt.extract_string();
      data.putn(encoded.data(), encoded.size());
      data.putn(expected_payload, sizeof(expected_payload));
      server.parse_frame_header_from_stream(data);
      POSEIDON_TEST_CHECK(!server.error());
      POSEIDON_TEST_CHECK(server.frame_header_complete());
      POSEIDON_TEST_CHECK(server.frame_header().masking_key == 0);

      server.parse_frame_payload_from_stream(data);
      POSEIDON_TEST_CHECK(server.frame_payload_complete());
      POSEIDON_TEST_CHECK(data.empty());
      POSEIDON_TEST_CHECK(xmemeq(server.frame_payload().data(),
                                expected_payload, sizeof(expected_payload)));
      server.next_frame();
    }

    // Frame header validation. Errors are sticky, so every case has its own parser.
    auto parse_header = [&](WebSocket_Frame_Parser& p, WS_Opcode opcode, bool fin, unsigned rsv,
                            uint64_t len, bool masked) {
      header.clear();
      header.opcode = opcode;
      header.fin = fin;
      header.rsv1 = rsv & 1;
      header.rsv2 = rsv >> 1 & 1;
      header.rsv3 = rsv >> 2 & 1;
      header.masked = masked;
      header.masking_key = masked ? 0x3d21fa37U : 0U;
      header.payload_len = len;

      fmt.clear_string();
      header.encode(fmt);
      auto encoded = fmt.extract_string();
      linear_buffer buf;
      buf.putn(encoded.data(), encoded.size());
      p.parse_frame_header_from_stream(buf);
      return p.frame_header_complete() && !p.error();
    };

    auto make_server = [&](WebSocket_Frame_Parser& p, bool pmce) {
      WebSocket_Frame_Parser cli;
      HTTP_Request_Headers hreq;
      HTTP_Response_Headers hresp;
      cli.create_handshake_request(hreq);
      if(!pmce)
        for(size_t k = 0; k != hreq.headers.size(); ++k)
          if((hreq.headers.at(k).first == "Sec-WebSocket-Extensions")
              && (hreq.headers.at(k).second.as_string() ==
                  "permessage-deflate; client_max_window_bits")) {
            hreq.headers.erase(k, 1);
            break;
          }
      p.accept_handshake_request(hresp, socket, hreq);
      POSEIDON_TEST_CHECK(p.is_server_mode());
      POSEIDON_TEST_CHECK((p.pmce_compression_level() != 0) == pmce);
    };

    auto make_client = [&](WebSocket_Frame_Parser& p) {
      WebSocket_Frame_Parser srv;
      HTTP_Request_Headers hreq;
      HTTP_Response_Headers hresp;
      p.create_handshake_request(hreq);
      srv.accept_handshake_request(hresp, socket, hreq);
      p.accept_handshake_response(hresp);
      POSEIDON_TEST_CHECK(p.is_client_mode());
    };

    auto expect_server = [&](bool expected, WS_Opcode opcode, bool fin, unsigned rsv,
                             uint64_t len, bool pmce = true) {
      WebSocket_Frame_Parser p;
      make_server(p, pmce);
      POSEIDON_TEST_CHECK(parse_header(p, opcode, fin, rsv, len, true) == expected);
      POSEIDON_TEST_CHECK(p.error() == !expected);
    };

    // Control frames shall be neither fragmented nor longer than 125 bytes, and
    // shall not have any RSV bits.
    for(auto opcode : { ws_opcode_CLOSE, ws_opcode_PING, ws_opcode_PONG }) {
      expect_server(true, opcode, true, 0, 0);
      expect_server(true, opcode, true, 0, 125);
      expect_server(false, opcode, true, 0, 126);
      expect_server(false, opcode, true, 0, 65535);
      expect_server(false, opcode, true, 0, 65536);
      expect_server(false, opcode, false, 0, 0);
      expect_server(false, opcode, true, 1, 0);
      expect_server(false, opcode, true, 2, 0);
      expect_server(false, opcode, true, 4, 0);
    }

    // RSV1 is accepted in the first data frame of a message only if PMCE has been
    // negotiated. RSV2 and RSV3 are never accepted.
    for(auto opcode : { ws_opcode_TEXT, ws_opcode_BINARY }) {
      expect_server(true, opcode, true, 0, 0);
      expect_server(true, opcode, false, 0, 200);
      expect_server(true, opcode, true, 0, 70000);
      expect_server(true, opcode, true, 1, 10);
      expect_server(false, opcode, true, 1, 10, false);
      expect_server(false, opcode, true, 2, 10);
      expect_server(false, opcode, true, 4, 10);
    }

    expect_server(true, ws_opcode_CONTINUATION, true, 0, 10);
    expect_server(false, ws_opcode_CONTINUATION, true, 1, 10);
    expect_server(false, ws_opcode_CONTINUATION, true, 2, 10);
    expect_server(false, ws_opcode_CONTINUATION, true, 4, 10);

    for(int value : { 3, 4, 5, 6, 7, 11, 12, 13, 14, 15 })
      expect_server(false, static_cast<WS_Opcode>(value), true, 0, 0);

    // Servers shall not accept unmasked frames from clients. Clients accept
    // unmasked frames from servers, but control frames are subject to the same
    // length limit.
    WebSocket_Frame_Parser unmasked_server, unmasked_client, oversized_client;
    make_server(unmasked_server, true);
    POSEIDON_TEST_CHECK(!parse_header(unmasked_server, ws_opcode_TEXT, true, 0, 5, false));
    POSEIDON_TEST_CHECK(unmasked_server.error());

    make_client(unmasked_client);
    POSEIDON_TEST_CHECK(parse_header(unmasked_client, ws_opcode_TEXT, true, 0, 5, false));
    POSEIDON_TEST_CHECK(unmasked_client.frame_header().payload_len == 5);

    make_client(oversized_client);
    POSEIDON_TEST_CHECK(!parse_header(oversized_client, ws_opcode_PING, true, 0, 126, false));
    POSEIDON_TEST_CHECK(oversized_client.error());
  }
