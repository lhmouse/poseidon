// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../socket/dns_connect_task.hpp"
#include "../../socket/abstract_socket.hpp"
#include "../../static/network_scheduler.hpp"
#include "../../utils.hpp"
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netdb.h>
namespace poseidon {

DNS_Connect_Task::
DNS_Connect_Task(Network_Scheduler& scheduler, const shptr<Abstract_Socket>& socket,
      const cow_string& host, uint16_t port)
  :
    m_scheduler(&scheduler), m_wsock(POSEIDON_CHECK(socket)),
    m_host(host), m_port(port)
  {
  }

DNS_Connect_Task::
~DNS_Connect_Task()
  {
  }

void
DNS_Connect_Task::
do_on_abstract_task_execute()
  {
    auto socket = this->m_wsock.lock();
    bool connected = false;

    if(!socket)
      return;

    try {
      // Perform DNS query. This will block the worker thread.
      ::asteria::unique_ptr<::addrinfo, vfn<::addrinfo*>> guard(::freeaddrinfo);
      ::addrinfo* res = nullptr;
      ::addrinfo hints = { };
      hints.ai_flags = AI_V4MAPPED | AI_ADDRCONFIG | AI_NUMERICSERV;
      int err = ::getaddrinfo(this->m_host.safe_c_str(), nullptr, &hints, &res);
      if(err == 0)
        guard.reset(res);
      else
        POSEIDON_THROW((
            "Could not resolve host `$1`",
            "[`getaddrinfo()` failed: $2]"),
            this->m_host, ::gai_strerror(err));

      for(res = guard;  !connected && res;  res = res->ai_next)
        if(res->ai_family == AF_INET) {
          // IPv4
          auto sa = reinterpret_cast<::sockaddr_in*>(res->ai_addr);
          ::sockaddr_in6 v6addr = { };
          v6addr.sin6_family = AF_INET6;
          v6addr.sin6_addr.s6_addr16[5] = 0xFFFF;  // v4-mapped `::ffff:0.0.0.0/96`
          v6addr.sin6_addr.s6_addr32[3] = sa->sin_addr.s_addr;
          ::asteria::store_be<uint16_t>(&(v6addr.sin6_port), this->m_port);
          connected = (::connect(socket->fd(),
                                 reinterpret_cast<const ::sockaddr*>(&v6addr),
                                 sizeof(::sockaddr_in6)) == 0)
                      || (errno == EINPROGRESS);
        }
        else if(res->ai_family == AF_INET6) {
          // IPv6
          auto sa = reinterpret_cast<::sockaddr_in6*>(res->ai_addr);
          ::asteria::store_be<uint16_t>(&(sa->sin6_port), this->m_port);
          connected = (::connect(socket->fd(),
                                 reinterpret_cast<const ::sockaddr*>(sa),
                                 sizeof(::sockaddr_in6)) == 0)
                      || (errno == EINPROGRESS);
        }

      if(!connected)
        POSEIDON_LOG_WARN(("Could not connect to any address of `$1`"), this->m_host);
    }
    catch(exception& stdex) {
      POSEIDON_LOG_ERROR((
          "DNS error: $3",
          "[Socket `$1` (class `$2`)]"),
          socket, typeid(*socket), stdex);
    }

    if(!connected)
      socket->quick_shut_down();

    // Register the socket for polling. If the connection has been initiated,
    // the network thread will report an establishment event; otherwise the
    // socket has been shut down and will be reported as hung up immediately,
    // and the callback will be invoked on the correct thread.
    Mutex::unique_lock lock(this->m_scheduler->m_epoll_mutex);
    ::epoll_event pev;
    pev.events = connected ? (EPOLLIN | EPOLLOUT | EPOLLET) : 0;
    pev.data.ptr = socket.get();
    if(::epoll_ctl(this->m_scheduler->m_epoll_fd, EPOLL_CTL_ADD, socket->m_fd, &pev) != 0) {
      POSEIDON_LOG_FATAL((
          "Could not add socket `$1` (class `$2`)",
          "[`epoll_ctl()` failed: ${errno:full}]"),
          socket, typeid(*socket));

      if(connected)
        socket->quick_shut_down();

      // Enter emergency mode!
      lock.lock(this->m_scheduler->m_event_mutex);
      pev.events = EPOLLHUP;
      this->m_scheduler->m_event_buf.putn(reinterpret_cast<char*>(&pev), sizeof(::epoll_event));
    }
  }

}  // namespace poseidon
