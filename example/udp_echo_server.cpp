// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../poseidon/easy/easy_udp_server.hpp"
#include "../poseidon/utils.hpp"
namespace {
using namespace ::poseidon;

constexpr char bind_addr[] = "[::]:3801";
Easy_UDP_Server my_server;

void
my_server_callback(const shptr<UDP_Socket>& socket, Abstract_Fiber& fiber,
      IPv6_Address&& addr, linear_buffer&& data)
  {
    (void) fiber;

    POSEIDON_LOG_FATAL(("example UDP server received data from `$1`: $2"), addr, data);
    socket->udp_send(addr, data);
    data.clear();
  }

}  // namespace

void
poseidon_module_main()
  {
    my_server.start(&bind_addr, my_server_callback);
    POSEIDON_LOG_FATAL(("example UDP server started: $1"), bind_addr);
  }
