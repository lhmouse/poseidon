// This file is part of Poseidon.
// Copyright (C) 2022-2027 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../socket/abstract_socket.hpp"
#include "../../utils.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <fcntl.h>
namespace poseidon {

Abstract_Socket::
Abstract_Socket(Socket_Mode mode, unique_posix_fd&& fd_opt, const IPv6_Address& addr)
  :
    m_mode(mode)
  {
    if((this->m_mode == socket_stream_established) && !fd_opt)
      POSEIDON_THROW(("`socket_stream_established` requires valid socket descriptor"));

    if(is_any_of(this->m_mode, { socket_stream_acceptor, socket_stream_connector,
                                 socket_stream_established })) {
      // Create a TCP socket.
      if(fd_opt)
        this->m_fd.swap(fd_opt);
      else if(!this->m_fd.reset(::socket(AF_INET6,
                                         SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC,
                                         IPPROTO_TCP)))
        POSEIDON_THROW((
            "Could not create TCP/IPv6 socket",
            "[`socket()` failed: ${errno:full}]"));

#ifdef ASTERIA_DEBUG
      // Verify that this is a non-blocking TCP/IPv6 socket.
      int value = ::fcntl(this->m_fd, F_GETFL);
      ASTERIA_ASSERT(value != -1);
      ASTERIA_ASSERT(value & O_NONBLOCK);

      ::socklen_t len = sizeof(value);
      ASTERIA_ASSERT(::getsockopt(this->m_fd, SOL_SOCKET, SO_DOMAIN, &value, &len) == 0);
      ASTERIA_ASSERT(value == AF_INET6);

      len = sizeof(value);
      ASTERIA_ASSERT(::getsockopt(this->m_fd, SOL_SOCKET, SO_TYPE, &value, &len) == 0);
      ASTERIA_ASSERT(value == SOCK_STREAM);

      len = sizeof(value);
      ASTERIA_ASSERT(::getsockopt(this->m_fd, SOL_SOCKET, SO_PROTOCOL, &value, &len) == 0);
      ASTERIA_ASSERT(value == IPPROTO_TCP);
#endif
    }
    else if(is_any_of(this->m_mode, { socket_datagram_acceptor, socket_datagram_connector })) {
      // Create a UDP socket.
      if(fd_opt)
        this->m_fd.swap(fd_opt);
      else if(!this->m_fd.reset(::socket(AF_INET6,
                                         SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC,
                                         IPPROTO_UDP)))
        POSEIDON_THROW((
            "Could not create UDP/IPv6 socket",
            "[`socket()` failed: ${errno:full}]"));

#ifdef ASTERIA_DEBUG
      // Verify that this is a non-blocking UDP/IPv6 socket.
      int value = ::fcntl(this->m_fd, F_GETFL);
      ASTERIA_ASSERT(value != -1);
      ASTERIA_ASSERT(value & O_NONBLOCK);

      ::socklen_t len = sizeof(value);
      ASTERIA_ASSERT(::getsockopt(this->m_fd, SOL_SOCKET, SO_DOMAIN, &value, &len) == 0);
      ASTERIA_ASSERT(value == AF_INET6);

      len = sizeof(value);
      ASTERIA_ASSERT(::getsockopt(this->m_fd, SOL_SOCKET, SO_TYPE, &value, &len) == 0);
      ASTERIA_ASSERT(value == SOCK_DGRAM);

      len = sizeof(value);
      ASTERIA_ASSERT(::getsockopt(this->m_fd, SOL_SOCKET, SO_PROTOCOL, &value, &len) == 0);
      ASTERIA_ASSERT(value == IPPROTO_UDP);
#endif
    }
    else
      POSEIDON_THROW(("Invalid socket mode `$1`"), mode);

    if(is_any_of(this->m_mode, { socket_stream_acceptor, socket_datagram_acceptor })) {
      // Set bind address.
      static constexpr int one = 1;
      if(::setsockopt(this->m_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) != 0)
        POSEIDON_THROW((
            "Could not set `SO_REUSEADDR` on socket",
            "[`setsockopt()` failed: ${errno:full}]"));

      ::sockaddr_in6 sa = { };
      sa.sin6_family = AF_INET6;
      sa.sin6_addr = addr.addr();
      ::asteria::store_be<uint16_t>(&(sa.sin6_port), addr.port());
      if(::bind(this->m_fd, reinterpret_cast<::sockaddr*>(&sa), sizeof(sa)) != 0)
        POSEIDON_THROW((
            "Could not bind socket to address `$1`",
            "[`bind()` failed: ${errno:full}]"),
            addr);

      if((this->m_mode == socket_stream_acceptor) && (::listen(this->m_fd, SOMAXCONN) != 0))
        POSEIDON_THROW((
            "Could not set TCP to accept mode on `$1`",
            "[`listen()` failed: ${errno:full}]"),
            addr);

      POSEIDON_LOG_INFO((
          "$1 socket started listening on `$2`"),
          (this->m_mode == socket_stream_acceptor) ? "TCP" : "UDP", this->local_address());
    }

    if(is_any_of(this->m_mode, { socket_stream_connector, socket_stream_established })) {
      // Set `TCP_NODELAY` on connections, always.
      static constexpr int one = 1;
      if(::setsockopt(this->m_fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one)) != 0)
        POSEIDON_THROW((
            "Could not set `TCP_NODELAY` on socket",
            "[`setsockopt()` failed: ${errno:full}]"));
    }

    if((this->m_mode == socket_stream_established) && (addr.port() != 0)) {
      // The peer address is now known.
      Once::unique_sentry sentry(this->m_peername_once);
      this->m_peername = addr;
      sentry.complete();
    }
  }

Abstract_Socket::
~Abstract_Socket()
  {
  }

Network_Scheduler&
Abstract_Socket::
do_abstract_socket_lock_scheduler(Recursive_Mutex::unique_lock& lock) const noexcept
  {
    lock.lock(this->m_sched_mutex);
    ASTERIA_ASSERT(this->m_scheduler);
    return *(this->m_scheduler);
  }

linear_buffer&
Abstract_Socket::
do_abstract_socket_lock_read_queue(Recursive_Mutex::unique_lock& lock) noexcept
  {
    lock.lock(this->m_sched_mutex);
    return this->m_sched_read_queue;
  }

linear_buffer&
Abstract_Socket::
do_abstract_socket_lock_write_queue(Recursive_Mutex::unique_lock& lock) noexcept
  {
    lock.lock(this->m_sched_mutex);
    return this->m_sched_write_queue;
  }

const IPv6_Address&
Abstract_Socket::
local_address() const noexcept
  {
    if(!this->m_sockname_once.completed()) {
      int old_errno = errno;
      Once::unique_sentry sentry(this->m_sockname_once);
      if(sentry) {
        ::sockaddr_in6 sa;
        ::socklen_t salen = sizeof(sa);
        if(::getsockname(this->m_fd, reinterpret_cast<::sockaddr*>(&sa), &salen) != 0) {
          errno = old_errno;
          return ipv6_invalid;
        }

        if((sa.sin6_family != AF_INET6) || (salen < sizeof(sa)))
          return ipv6_invalid;

        // If this is an unspecified address, don't cache it.
        if(sa.sin6_port == 0)
          return ipv6_unspecified;

        // Save the result.
        this->m_sockname.set_addr(sa.sin6_addr);
        this->m_sockname.set_port(::asteria::load_be<uint16_t>(&(sa.sin6_port)));
        sentry.complete();
      }

      // Restore `errno` so this function will be callable in logs.
      errno = old_errno;
    }
    return this->m_sockname;
  }

const IPv6_Address&
Abstract_Socket::
remote_address() const noexcept
  {
    if(!this->m_peername_once.completed()) {
      int old_errno = errno;
      Once::unique_sentry sentry(this->m_peername_once);
      if(sentry) {
        ::sockaddr_in6 sa;
        ::socklen_t salen = sizeof(sa);
        if(::getpeername(this->m_fd, reinterpret_cast<::sockaddr*>(&sa), &salen) != 0) {
          ::std::swap(errno, old_errno);
          return (old_errno == ENOTCONN) ? ipv6_unspecified : ipv6_invalid;
        }

        if((sa.sin6_family != AF_INET6) || (salen < sizeof(sa)))
          return ipv6_invalid;

        // If this is an unspecified address, don't cache it.
        if(sa.sin6_port == 0)
          return ipv6_unspecified;

        // Save the result.
        this->m_peername.set_addr(sa.sin6_addr);
        this->m_peername.set_port(::asteria::load_be<uint16_t>(&(sa.sin6_port)));
        sentry.complete();
      }

      // Restore `errno` so this function will be callable in logs.
      errno = old_errno;
    }
    return this->m_peername;
  }

bool
Abstract_Socket::
quick_shut_down() noexcept
  {
    if(this->m_state.load() == socket_closed)
      return true;

    int r = ::shutdown(this->m_fd, SHUT_RDWR);
    this->m_state.store(socket_closed);
    return r == 0;
  }

}  // namespace poseidon
