// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../socket/tcp_acceptor.hpp"
#include "../../static/network_scheduler.hpp"
#include "../../utils.hpp"
#include <sys/socket.h>
#include <netinet/tcp.h>
namespace poseidon {

TCP_Acceptor::
TCP_Acceptor(const IPv6_Address& addr)
  :
    Abstract_Socket(SOCK_STREAM, IPPROTO_TCP)
  {
    static constexpr int one = 1;
    ::setsockopt(this->do_socket_fd(), SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    ::sockaddr_in6 sa = { };
    sa.sin6_family = AF_INET6;
    sa.sin6_addr = addr.addr();
    ::asteria::store_be<uint16_t>(&(sa.sin6_port), addr.port());
    if(::bind(this->do_socket_fd(), reinterpret_cast<::sockaddr*>(&sa), sizeof(sa)) != 0)
      POSEIDON_THROW((
          "Could not bind TCP socket to address `$1`",
          "[`bind()` failed: ${errno:full}]"),
          addr);

    if(::listen(this->do_socket_fd(), SOMAXCONN) != 0)
      POSEIDON_THROW((
          "Could not set TCP to accept mode on `$1`",
          "[`listen()` failed: ${errno:full}]"),
          addr);

    POSEIDON_LOG_INFO((
        "TCP socket started listening on `$3`",
        "[TCP acceptor `$1` (class `$2`)]"),
        this, typeid(*this), this->local_address());
  }

TCP_Acceptor::
~TCP_Acceptor()
  {
  }

void
TCP_Acceptor::
do_abstract_socket_on_closed()
  {
    POSEIDON_LOG_INFO((
        "TCP socket stopped listening on `$3`: ${errno:full}",
        "[TCP acceptor `$1` (class `$2`)]"),
        this, typeid(*this), this->local_address());
  }

void
TCP_Acceptor::
do_abstract_socket_on_readable()
  {
    Recursive_Mutex::unique_lock io_lock;
    auto& scheduler = this->do_abstract_socket_lock_scheduler(io_lock);
    auto& from_addr = this->m_from_addr;

    for(;;) {
      ::sockaddr_in6 sa;
      ::socklen_t salen = sizeof(sa);
      unique_posix_fd fd(::accept4(this->do_socket_fd(), reinterpret_cast<::sockaddr*>(&sa),
                                   &salen, SOCK_NONBLOCK));
      if(fd == -1) {
        if(is_any_of(errno, { EAGAIN, EWOULDBLOCK, ENFILE, EMFILE }))
          return;

        POSEIDON_LOG_DEBUG((
            "TCP socket accept error: ${errno:full}",
            "[TCP acceptor `$1` (class `$2`)]"),
            this, typeid(*this));

        // For TCP accept sockets, errors are ignored.
        continue;
      }

      from_addr.set_addr(sa.sin6_addr);
      from_addr.set_port(::asteria::load_be<uint16_t>(&(sa.sin6_port)));

      // Use `TCP_NODELAY`. Errors are ignored.
      static constexpr int one = 1;
      ::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

      shptr<Abstract_Socket> client;
      bool scheduled = false;

      try {
        // Call the user-defined accept callback. If a null pointer is returned,
        // the accepted socket will be closed immediately.
        client = this->do_accept_socket_opt(move(from_addr), move(fd));
        if(ASTERIA_UNEXPECT(!client))
          continue;

        POSEIDON_LOG_DEBUG((
            "TCP socket accepted new connection from `$3`",
            "[TCP client socket `$4` (class `$5`)]",
            "[TCP acceptor `$1` (class `$2`)]"),
            this, typeid(*this), client->remote_address(), client, typeid(*client));

        scheduler.insert_weak(client);
        scheduled = true;
      }
      catch(exception& stdex) {
        POSEIDON_LOG_ERROR((
            "TCP socket accept error: ${errno:full}",
            "[TCP acceptor `$1` (class `$2`)]"),
            this, typeid(*this));
      }

      if(client && !scheduled) {
        // Ensure this is invoked at least once.
        client->quick_shut_down();
        errno = ENOMEM;
        POSEIDON_CATCH_EVERYTHING(client->do_abstract_socket_on_closed());
      }

      POSEIDON_LOG_TRACE(("TCP acceptor `$1` (class `$2`) IN"), this, typeid(*this));
    }
  }

void
TCP_Acceptor::
do_abstract_socket_on_writeable()
  {
  }

void
TCP_Acceptor::
defer_accept(seconds timeout)
  {
    int iv = clamp_cast<int>(timeout.count(), 0, INT_MAX);
    if(::setsockopt(this->do_socket_fd(), IPPROTO_TCP, TCP_DEFER_ACCEPT, &iv, sizeof(iv)) != 0)
      POSEIDON_THROW((
          "Could not set TCP deferred accept timeout to `$3`",
          "[`setsockopt()` failed: ${errno:full}]",
          "[TCP acceptor `$1` (class `$2`)]"),
          this, typeid(*this), timeout);
  }

}  // namespace poseidon
