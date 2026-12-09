// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../poseidon/easy/easy_hwss_server.hpp"
#include "../poseidon/utils.hpp"
namespace {
using namespace ::poseidon;

constexpr char bind_addr[] = "[::]:3807";
Easy_HWSS_Server my_server;

void
my_server_callback(const shptr<WSS_Server_Session>& session,
      Abstract_Fiber& /*fiber*/, Easy_HWSS_Server::Event_Type event,
      HTTP_Request_Headers&& http_req, linear_buffer&& data)
  {
    switch(event) {
      case Easy_HWSS_Server::event_http: {
        POSEIDON_LOG_INFO(("example HTTPS/WSS server received HTTP from `$1`: $2 $3:$4$5?$6"),
                          session->remote_address(), http_req.method, http_req.raw_host,
                          http_req.port, http_req.raw_path, http_req.raw_query);

        HTTP_Response_Headers resp;
        resp.status = http_status_ok;
        resp.headers.emplace_back(&"Content-Type", &"text/plain");
        session->https_response(http_req.method, resp, "example HTTPS/WSS server GET\n");
        break;
      }

      case Easy_HWSS_Server::event_ws_open:
        POSEIDON_LOG_INFO(("example HTTPS/WSS server accepted connection from `$1`: $2:$3$4?$5"),
                          session->remote_address(), http_req.raw_host, http_req.port,
                          http_req.raw_path, http_req.raw_query);
        break;

      case Easy_HWSS_Server::event_ws_text:
        POSEIDON_LOG_INFO(("example HTTPS/WSS server received TEXT data: $1"), data);
        session->wss_send(ws_opcode_TEXT, data);
        break;

      case Easy_HWSS_Server::event_ws_binary:
        POSEIDON_LOG_INFO(("example HTTPS/WSS server received BINARY data: $1"), data);
        session->wss_send(ws_opcode_BINARY, data);
        break;

      case Easy_HWSS_Server::event_ws_pong:
        POSEIDON_LOG_INFO(("example HTTPS/WSS server received PONG data: $1"), data);
        break;

      case Easy_HWSS_Server::event_close:
        POSEIDON_LOG_INFO(("example HTTPS/WSS server closed connection: $1"), data);
        break;

      default:
        ASTERIA_TERMINATE(("shouldn't happen: event = $1"), event);
    }
  }

}  // namespace

void
poseidon_module_main()
  {
    my_server.start(&bind_addr, my_server_callback);
    POSEIDON_LOG_INFO(("example HTTPS/WSS server started: $1"), bind_addr);
  }
