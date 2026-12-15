// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../poseidon/http/http_request_headers.hpp"
#include "../poseidon/http/http_response_headers.hpp"
#include "../poseidon/http/http_header_parser.hpp"
#include "../poseidon/http/websocket_frame_parser.hpp"
#include "../poseidon/socket/udp_socket.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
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

    explicit
    Empty_Socket(const IPv6_Address& peer)
      :
        UDP_Socket()
      {
        ::sockaddr_in6 sa = { };
        sa.sin6_family = AF_INET6;
        sa.sin6_addr = peer.addr();
        sa.sin6_port = ::htons(peer.port());
        if(::connect(this->fd(), reinterpret_cast<const ::sockaddr*>(&sa), sizeof(sa)) != 0)
          POSEIDON_THROW(("Could not connect UDP socket to `$1`"), peer);
      }

    void
    do_on_udp_packet(IPv6_Address&& /*addr*/, linear_buffer&& /*data*/) override
      {
      }
  };

int
main()
  {
    // https://datatracker.ietf.org/doc/html/rfc6455#section-1.3
    HTTP_Request_Headers req;
    req.method = http_method_GET;
    req.http_version = http_version_1_1;
    req.wire_path = &"/chat";
    req.headers.emplace_back(&"Host", &"server.example.com");
    req.headers.emplace_back(&"Upgrade", &"other/1, WebSocket");
    req.headers.emplace_back(&"Connection", &"keep-alive, uPgRaDe");
    req.headers.emplace_back(&"Sec-WebSocket-Key", &"dGhlIHNhbXBsZSBub25jZQ==");
    req.headers.emplace_back(&"Origin", &"http://example.com");
    req.headers.emplace_back(&"Sec-WebSocket-Protocol", &"chat, superchat");
    req.headers.emplace_back(&"Sec-WebSocket-Version", 13);

    WebSocket_Frame_Parser parser;
    HTTP_Response_Headers resp;
    Empty_Socket socket;
    parser.accept_handshake_request(resp, socket, req);
    POSEIDON_TEST_CHECK(!parser.error());
    POSEIDON_TEST_CHECK(parser.is_server_mode());
    POSEIDON_TEST_CHECK(resp.status == 101);

    for(const auto& hr : resp.headers)
      if(hr.first == "Upgrade")
        POSEIDON_TEST_CHECK(hr.second.as_string() == "websocket");
      else if(hr.first == "Connection")
        POSEIDON_TEST_CHECK(hr.second.as_string() == "Upgrade");
      else if(hr.first == "Sec-WebSocket-Accept")
        POSEIDON_TEST_CHECK(hr.second.as_string() == "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");

    auto reject_request = [&](const HTTP_Request_Headers& invalid) {
      parser.clear();
      parser.accept_handshake_request(resp, socket, invalid);
      POSEIDON_TEST_CHECK(parser.error());
      POSEIDON_TEST_CHECK(!parser.is_server_mode());
      POSEIDON_TEST_CHECK(resp.status == http_status_bad_request);
    };

    auto invalid = req;
    invalid.headers.erase(2);
    reject_request(invalid);

    invalid = req;
    invalid.headers.mut(2).second = &"keep-alive, upgradex";
    reject_request(invalid);

    // self
    req.clear();
    parser.clear();
    parser.create_handshake_request(req);
    POSEIDON_TEST_CHECK(!parser.error());

    resp.clear();
    WebSocket_Frame_Parser parser2;
    parser2.accept_handshake_request(resp, socket, req);
    POSEIDON_TEST_CHECK(!parser2.error());
    POSEIDON_TEST_CHECK(parser2.is_server_mode());
    POSEIDON_TEST_CHECK(resp.status == 101);

    for(size_t variant = 0; variant < 3; ++variant) {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);
      if(variant == 0)
        resp.status = http_status_ok;
      else if(variant == 1)
        resp.headers.erase(0);
      else {
        resp.headers.mut(0).second = &"keep-alive, uPgRaDe";
        resp.headers.mut(1).second = &" \tWebSocket\t ";
      }

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.error() == (variant != 2));
      POSEIDON_TEST_CHECK(cli.is_client_mode() == (variant == 2));
    }

    auto get_extension = [](const auto& headers,
                           const char* name = "permessage-deflate") -> cow_string {
      for(const auto& hr : headers)
        if(hr.first == "Sec-WebSocket-Extensions") {
          HTTP_Header_Parser hparser;
          hparser.reload(hr.second.as_string());
          while(hparser.next_element())
            if(hparser.current_name() == name)
              return hr.second.as_string();
        }
      return { };
    };

    auto set_header = [](auto& headers, const char* name, const char* value) {
      for(size_t k = 0; k != headers.size(); ++k)
        if(headers.at(k).first == name) {
          headers.mut(k).second = cow_string(value);
          return true;
        }
      return false;
    };

    auto set_extension = [](auto& headers, const char* name, const char* value) {
      for(size_t k = 0; k != headers.size(); ++k)
        if(headers.at(k).first == "Sec-WebSocket-Extensions") {
          HTTP_Header_Parser hparser;
          hparser.reload(headers.at(k).second.as_string());
          while(hparser.next_element())
            if(hparser.current_name() == name) {
              headers.mut(k).second = cow_string(value);
              return true;
            }
        }
      return false;
    };

    for(const char* extension : {
      "permessage-deflate;",
      "permessage-deflate; \t",
      "permessage-deflate; ;",
    }) {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(set_extension(req.headers, "permessage-deflate", extension));
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(get_extension(resp.headers) == "permessage-deflate");

      POSEIDON_TEST_CHECK(set_extension(resp.headers, "permessage-deflate", extension));
      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.pmce_sender_window_bits() == 15);
    }

    for(const char* offer : {
      "permessage-deflate; server_max_window_bits",
      "permessage-deflate; server_max_window_bits=8",
      "permessage-deflate; client_max_window_bits=16",
      "permessage-deflate; unknown",
      "permessage-deflate; client_no_context_takeover=1",
    }) {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(set_extension(req.headers, "permessage-deflate", offer));
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(srv.pmce_sender_window_bits() == 0);
      POSEIDON_TEST_CHECK(get_extension(resp.headers).empty());

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.pmce_sender_window_bits() == 0);
    }

    req.clear();
    parser.create_handshake_request(req);
    POSEIDON_TEST_CHECK(get_extension(req.headers) == "permessage-deflate; client_max_window_bits");
    POSEIDON_TEST_CHECK(set_extension(req.headers, "permessage-deflate",
        "permessage-deflate; unknown, permessage-deflate; server_no_context_takeover; "
        "server_max_window_bits=15; client_max_window_bits=10"));
    parser2.clear();
    parser2.accept_handshake_request(resp, socket, req);
    POSEIDON_TEST_CHECK(parser2.is_server_mode());
    POSEIDON_TEST_CHECK(get_extension(resp.headers) ==
        "permessage-deflate; server_no_context_takeover; server_max_window_bits=15; client_max_window_bits=10");
    POSEIDON_TEST_CHECK(parser2.pmce_sender_no_context_takeover());
    POSEIDON_TEST_CHECK(parser2.pmce_sender_window_bits() == 15);
    POSEIDON_TEST_CHECK(parser2.pmce_receiver_window_bits() == 10);

    parser.accept_handshake_response(resp);
    POSEIDON_TEST_CHECK(!parser.error());
    POSEIDON_TEST_CHECK(parser.is_client_mode());
    POSEIDON_TEST_CHECK(parser.pmce_sender_window_bits() == 10);
    POSEIDON_TEST_CHECK(parser.pmce_receiver_window_bits() == 15);

    for(const char* response : {
      "permessage-deflate; client_max_window_bits",
      "permessage-deflate; server_max_window_bits",
      "permessage-deflate; client_max_window_bits=8",
      "permessage-deflate; server_max_window_bits=16",
      "permessage-deflate; server_no_context_takeover=1",
      "permessage-deflate; unknown",
      "permessage-deflate; client_max_window_bits=10!@",
      "other-extension",
    }) {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(get_extension(resp.headers) == "permessage-deflate");
      POSEIDON_TEST_CHECK(set_extension(resp.headers, "permessage-deflate", response));
      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.error());
      POSEIDON_TEST_CHECK(!cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.pmce_sender_window_bits() == 0);
    }

    // The same extension must not be accepted more than once, even if it is
    // split between multiple header fields.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);
      resp.headers.emplace_back(&"Sec-WebSocket-Extensions", &"permessage-deflate");
      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.error());
      POSEIDON_TEST_CHECK(!cli.is_client_mode());
    }

    // The default offer shall be accepted by both sides.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(get_extension(resp.headers) == "permessage-deflate");
      POSEIDON_TEST_CHECK(srv.pmce_compression_level() != 0);
      POSEIDON_TEST_CHECK(srv.pmce_sender_window_bits() == 15);
      POSEIDON_TEST_CHECK(srv.pmce_receiver_window_bits() == 15);

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.pmce_compression_level() == srv.pmce_compression_level());
      POSEIDON_TEST_CHECK(cli.pmce_sender_window_bits() == 15);
      POSEIDON_TEST_CHECK(cli.pmce_receiver_window_bits() == 15);
    }

    // Extension offers are unconditional; the server enforces address policies.
    for(const char* host : { "localhost", "LocalHost", "127.0.0.1", "::1",
                             "example.com", "192.0.2.1", "2001:db8::1" }) {
      WebSocket_Frame_Parser cli;
      req.clear();
      req.host = cow_string(host);
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(get_extension(req.headers) ==
          "permessage-deflate; client_max_window_bits");
      POSEIDON_TEST_CHECK(get_extension(req.headers, "zero-masking") == "zero-masking");
    }

    // Loopback connections shall negotiate zero-masking instead of PMCE.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(get_extension(req.headers) ==
          "permessage-deflate; client_max_window_bits");

      Empty_Socket loopback_socket(IPv6_Address(ipv4_loopback, 1));
      srv.accept_handshake_request(resp, loopback_socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(get_extension(resp.headers).empty());
      POSEIDON_TEST_CHECK(get_extension(resp.headers, "zero-masking") == "zero-masking");
      POSEIDON_TEST_CHECK(srv.ext_zero_masking());
      POSEIDON_TEST_CHECK(srv.pmce_compression_level() == 0);

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.ext_zero_masking());
      POSEIDON_TEST_CHECK(cli.pmce_compression_level() == 0);

      srv.clear();
      POSEIDON_TEST_CHECK(!srv.ext_zero_masking());
    }

    // zero-masking is accepted only for private and loopback connections.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(get_extension(req.headers, "zero-masking") == "zero-masking");

      IPv6_Address private_addr;
      POSEIDON_TEST_CHECK(private_addr.parse("10.0.0.1:1") != 0);
      Empty_Socket private_socket(private_addr);

      srv.accept_handshake_request(resp, private_socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(srv.pmce_compression_level() != 0);
      POSEIDON_TEST_CHECK(srv.ext_zero_masking());
      POSEIDON_TEST_CHECK(get_extension(resp.headers) == "permessage-deflate");
      POSEIDON_TEST_CHECK(get_extension(resp.headers, "zero-masking") == "zero-masking");

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.pmce_compression_level() != 0);
      POSEIDON_TEST_CHECK(cli.ext_zero_masking());
    }

    // zero-masking is not accepted for public connections.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);

      IPv6_Address public_addr;
      POSEIDON_TEST_CHECK(public_addr.parse("8.8.8.8:1") != 0);
      Empty_Socket public_socket(public_addr);

      srv.accept_handshake_request(resp, public_socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(!srv.ext_zero_masking());
      POSEIDON_TEST_CHECK(get_extension(resp.headers, "zero-masking").empty());

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(!cli.ext_zero_masking());
    }

    // zero-masking must not have attributes.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(set_extension(req.headers, "zero-masking", "zero-masking; foo"));

      IPv6_Address private_addr;
      POSEIDON_TEST_CHECK(private_addr.parse("10.0.0.1:1") != 0);
      Empty_Socket private_socket(private_addr);

      srv.accept_handshake_request(resp, private_socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(!srv.ext_zero_masking());
      POSEIDON_TEST_CHECK(get_extension(resp.headers, "zero-masking").empty());
    }

    // A zero-masking response with attributes or duplicates is invalid.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);
      resp.headers.emplace_back(&"Sec-WebSocket-Extensions", &"zero-masking; foo");
      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.error());
      POSEIDON_TEST_CHECK(!cli.is_client_mode());
      POSEIDON_TEST_CHECK(!cli.ext_zero_masking());
    }

    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);
      resp.headers.emplace_back(&"Sec-WebSocket-Extensions", &"zero-masking");
      resp.headers.emplace_back(&"Sec-WebSocket-Extensions", &"zero-masking");
      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.error());
      POSEIDON_TEST_CHECK(!cli.is_client_mode());
      POSEIDON_TEST_CHECK(!cli.ext_zero_masking());
    }

    // Offers are examined in order, and the first acceptable one is taken.
    struct Offer_Case
      {
        const char* offer;
        const char* extension;
        int sender_bits;
        int receiver_bits;
      };

    const Offer_Case offer_cases[] = {
      { "permessage-deflate; client_max_window_bits",
        "permessage-deflate", 15, 15 },
      { "permessage-deflate; client_max_window_bits=8",
        "permessage-deflate; client_max_window_bits=9", 15, 9 },
      { "permessage-deflate; server_max_window_bits=10; client_max_window_bits",
        "permessage-deflate; server_max_window_bits=10", 10, 15 },
      { "permessage-deflate; client_max_window_bits; client_no_context_takeover",
        "permessage-deflate; client_no_context_takeover", 15, 15 },
      { "other; foo, permessage-deflate; client_max_window_bits",
        "permessage-deflate", 15, 15 },
      { "permessage-deflate; server_max_window_bits=10, permessage-deflate; server_max_window_bits=12",
        "permessage-deflate; server_max_window_bits=10", 10, 15 },
      { "permessage-deflate; server_max_window_bits=10, permessage-deflate; unknown",
        "permessage-deflate; server_max_window_bits=10", 10, 15 },
      { "permessage-deflate; unknown, permessage-deflate; server_max_window_bits=12",
        "permessage-deflate; server_max_window_bits=12", 12, 15 },
    };

    for(const auto& c : offer_cases) {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(set_extension(req.headers, "permessage-deflate", c.offer));
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(get_extension(resp.headers) == c.extension);
      POSEIDON_TEST_CHECK(srv.pmce_sender_window_bits() == c.sender_bits);
      POSEIDON_TEST_CHECK(srv.pmce_receiver_window_bits() == c.receiver_bits);
    }

    // The extension header may appear multiple times, which is logically a
    // single field containing all offers.
    // Reference: https://errata.rfc-editor.org/eid3433/
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(set_extension(req.headers, "permessage-deflate",
          "permessage-deflate; server_max_window_bits=10"));
      req.headers.emplace_back(&"Sec-WebSocket-Extensions",
                               &"permessage-deflate; server_max_window_bits=12");
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(get_extension(resp.headers) ==
          "permessage-deflate; server_max_window_bits=10");
      POSEIDON_TEST_CHECK(srv.pmce_sender_window_bits() == 10);

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(!cli.error());
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.pmce_receiver_window_bits() == 10);
    }

    // An acceptable offer can be in any of the header fields.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(set_extension(req.headers, "permessage-deflate",
          "permessage-deflate; unknown"));
      req.headers.emplace_back(&"Sec-WebSocket-Extensions",
                               &"permessage-deflate; server_max_window_bits=12");
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(get_extension(resp.headers) ==
          "permessage-deflate; server_max_window_bits=12");
      POSEIDON_TEST_CHECK(srv.pmce_sender_window_bits() == 12);
    }

    // An accepted offer shall not be overridden by later header fields.
    {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      POSEIDON_TEST_CHECK(set_extension(req.headers, "permessage-deflate",
          "permessage-deflate; server_max_window_bits=10"));
      req.headers.emplace_back(&"Sec-WebSocket-Extensions",
                               &"permessage-deflate; unknown");
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(srv.is_server_mode());
      POSEIDON_TEST_CHECK(get_extension(resp.headers) ==
          "permessage-deflate; server_max_window_bits=10");
      POSEIDON_TEST_CHECK(srv.pmce_sender_window_bits() == 10);
    }

    // Valid responses from servers.
    struct Response_Case
      {
        const char* response;
        int sender_bits;
        int receiver_bits;
        bool no_context_takeover;
      };

    const Response_Case response_cases[] = {
      { "permessage-deflate", 15, 15, false },
      { "permessage-deflate; client_no_context_takeover", 15, 15, true },
      { "permessage-deflate; server_max_window_bits=8", 15, 9, false },
      { "permessage-deflate; server_no_context_takeover; server_max_window_bits=10; "
        "client_max_window_bits=11", 11, 10, false },
    };

    for(const auto& c : response_cases) {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);
      POSEIDON_TEST_CHECK(set_extension(resp.headers, "permessage-deflate", c.response));
      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(!cli.error());
      POSEIDON_TEST_CHECK(cli.is_client_mode());
      POSEIDON_TEST_CHECK(cli.pmce_sender_window_bits() == c.sender_bits);
      POSEIDON_TEST_CHECK(cli.pmce_receiver_window_bits() == c.receiver_bits);
      POSEIDON_TEST_CHECK(cli.pmce_sender_no_context_takeover() == c.no_context_takeover);
    }

    // The accept key shall have the exact length.
    for(size_t variant = 0; variant < 3; ++variant) {
      WebSocket_Frame_Parser cli, srv;
      req.clear();
      cli.create_handshake_request(req);
      srv.accept_handshake_request(resp, socket, req);

      cow_string accept;
      for(const auto& hr : resp.headers)
        if(hr.first == "Sec-WebSocket-Accept")
          accept = hr.second.as_string();
      POSEIDON_TEST_CHECK(accept.size() == 28);

      if(variant == 1)
        accept = accept + "x";
      else if(variant == 2)
        accept = cow_string(accept.data(), 27);
      POSEIDON_TEST_CHECK(set_header(resp.headers, "Sec-WebSocket-Accept", accept.c_str()));

      cli.accept_handshake_response(resp);
      POSEIDON_TEST_CHECK(cli.error() == (variant != 0));
      POSEIDON_TEST_CHECK(cli.is_client_mode() == (variant == 0));
    }
  }
