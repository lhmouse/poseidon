// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../poseidon/easy/easy_tcp_server.hpp"
#include "../poseidon/utils.hpp"
namespace {
using namespace ::poseidon;

constexpr char bind_addr[] = "[::]:3802";
Easy_TCP_Server my_server;

void
my_server_callback(const shptr<TCP_Socket>& socket, Abstract_Fiber& fiber,
      Easy_TCP_Server::Event_Type event, linear_buffer& data, int code)
  {
    (void) fiber;

    switch(event) {
      case Easy_TCP_Server::event_open:
        POSEIDON_LOG_ERROR(("example TCP server accepted connection: $1"),
                           socket->remote_address());
        break;

      case Easy_TCP_Server::event_stream:
        POSEIDON_LOG_ERROR(("example TCP server received data (eof = $1): $2"),
                            code, data);
        socket->tcp_send(data);
        data.clear();
        break;

      case Easy_TCP_Server::event_close:
        POSEIDON_LOG_ERROR(("example TCP server closed connection: (errno = $1) $2"),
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
    POSEIDON_LOG_ERROR(("example TCP server started: $1"), bind_addr);
  }
