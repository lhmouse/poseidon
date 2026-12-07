// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../poseidon/easy/easy_ssl_server.hpp"
#include "../poseidon/utils.hpp"
namespace {
using namespace ::poseidon;

constexpr char bind_addr[] = "[::]:3803";
Easy_SSL_Server my_server;

void
my_server_callback(const shptr<SSL_Socket>& socket, Abstract_Fiber& fiber,
      Easy_SSL_Server::Event_Type event, linear_buffer& data, int code)
  {
    (void) fiber;

    switch(event) {
      case Easy_SSL_Server::event_open:
        POSEIDON_LOG_WARN(("example SSL server accepted connection: $1"),
                          socket->remote_address());
        break;

      case Easy_SSL_Server::event_stream:
        POSEIDON_LOG_WARN(("example SSL server received data (eof = $1): $2"),
                          code, data);
        socket->ssl_send(data);
        data.clear();
        break;

      case Easy_SSL_Server::event_close:
        POSEIDON_LOG_WARN(("example SSL server closed connection: (errno = $1) $2"),
                          code, data);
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
    POSEIDON_LOG_WARN(("example SSL server started: $1"), bind_addr);
  }
