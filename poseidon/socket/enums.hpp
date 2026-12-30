// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_SOCKET_ENUMS_
#define POSEIDON_SOCKET_ENUMS_

#include "../fwd.hpp"
namespace poseidon {

enum IP_Address_Class : uint8_t
  {
    ip_address_unspecified        = 0,  // all zeroes
    ip_address_reserved           = 1,
    ip_address_public             = 2,
    ip_address_loopback           = 3,
    ip_address_private            = 4,
    ip_address_link_local         = 5,
    ip_address_multicast          = 6,
    ip_address_ipv4_broadcast     = 7,
    ip_address_local_translation  = 8,
  };

enum Socket_Mode : uint8_t
  {
    socket_stream_acceptor      = 0,
    socket_stream_connector     = 1,
    socket_stream_established   = 2,
    socket_datagram_acceptor    = 3,
    socket_datagram_connector   = 4,
  };

enum Socket_State : uint8_t
  {
    socket_pending      = 0,  // TCP, SSL
    socket_established  = 1,  // TCP, SSL, UDP
    socket_closing      = 2,  // TCP, SSL
    socket_closed       = 3,  // TCP, SSL, UDP
  };

}  // namespace poseidon
#endif
