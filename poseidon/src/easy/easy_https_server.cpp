// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../easy/easy_https_server.hpp"
#include "../../socket/tcp_acceptor.hpp"
#include "../../http/http_header_parser.hpp"
#include "../../static/network_scheduler.hpp"
#include "../../fiber/abstract_fiber.hpp"
#include "../../static/fiber_scheduler.hpp"
#include "../../utils.hpp"
#include <deque>
#include <unordered_map>
namespace poseidon {
namespace {

struct Event
  {
    Easy_HTTP_Event type;
    bool connection_close = false;
    HTTP_Status status = http_status_null;
    HTTP_Request_Headers req;
    linear_buffer data;
  };

struct Event_Queue
  {
    // read-only fields; no locking needed
    shptr<HTTPS_Server_Session> session;

    // shared fields between threads
    alignas(::std::hardware_destructive_interference_size) ::std::deque<Event> events;
    bool fiber_active = false;
  };

struct Session_Table
  {
    atomic_relaxed<uint64_t> next_serial;
    mutable plain_mutex mutex;
    ::std::unordered_map<uint64_t, Event_Queue> session_map;
  };

struct Easy_HTTPS_Server_Fiber final : Abstract_Fiber
  {
    Easy_HTTPS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_HTTPS_Server_Fiber(const Easy_HTTPS_Server::callback_type& callback,
          const shptr<Session_Table>& table, uint64_t serial)
      :
        m_callback(callback), m_wtable(table), m_serial(serial)
      {
      }

    virtual
    void
    do_on_abstract_fiber_execute() override
      {
        for(;;) {
          // The event callback may stop this server, so we have to check for
          // expiry in every iteration.
          auto table = this->m_wtable.lock();
          if(!table)
            return;

          // Pop an event and invoke the user-defined callback here in the
          // main thread. Exceptions are ignored.
          plain_mutex::unique_lock lock(table->mutex);

          auto session_iter = table->session_map.find(this->m_serial);
          if(session_iter == table->session_map.end())
            return;

          if(session_iter->second.events.empty()) {
            // Terminate now.
            session_iter->second.fiber_active = false;
            return;
          }

          // After `table->mutex` is unlocked, other threads may modify
          // `table->session_map` and invalidate all iterators, so maintain a
          // reference outside it for safety.
          ASTERIA_ASSERT(session_iter->second.fiber_active);
          auto session = session_iter->second.session;
          auto event = move(session_iter->second.events.front());

          if(ASTERIA_UNEXPECT(event.type != easy_http_close))
            session_iter->second.events.pop_front();
          else
            table->session_map.erase(session_iter);

          session_iter = { };
          lock.unlock();

          // `table->mutex` has been unlocked, and we don't need to hold a
          // reference to the table anymore. This allows the table to be
          // destroyed.
          table.reset();

          try {
            if(event.status >= http_status_ok)
              session->https_shut_down(event.req.method, event.status);
            else if(event.status != http_status_null) {
              HTTP_Response_Headers resp;
              resp.status = event.status;
              session->https_response(event.req.method, resp, "");
            }
            else {
              // Process a request.
              this->m_callback(session, *this, event.type, move(event.req), move(event.data));

              // If the client has offered `Connection: close`, shut it down.
              if(event.connection_close)
                session->ssl_shut_down();
            }
          }
          catch(exception& stdex) {
            // Shut the connection down without a message.
            POSEIDON_LOG_ERROR(("Unhandled exception: $1"), stdex);
            session->quick_shut_down();
          }
        }
      }
  };

struct Easy_HTTPS_Server_Session final : HTTPS_Server_Session
  {
    Easy_HTTPS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_HTTPS_Server_Session(unique_posix_fd&& fd,
          const Easy_HTTPS_Server::callback_type& callback,
          const shptr<Session_Table>& table, uint64_t serial)
      :
        SSL_Socket(move(fd), network_scheduler), HTTPS_Server_Session(),
        m_callback(callback), m_wtable(table), m_serial(serial)
      {
      }

    void
    do_push_event_common(Event&& event)
      {
        auto table = this->m_wtable.lock();
        if(!table)
          return;

        // We are in the network thread here.
        plain_mutex::unique_lock lock(table->mutex);

        auto session_iter = table->session_map.find(this->m_serial);
        if(session_iter == table->session_map.end())
          return;

        try {
          if(!session_iter->second.fiber_active) {
            // Create a new fiber, if none is active. The fiber shall only reset
            // `m_fiber_private_buffer` if no event is pending.
            fiber_scheduler.launch(new_sh<Easy_HTTPS_Server_Fiber>(
                                      this->m_callback, table, this->m_serial));
            session_iter->second.fiber_active = true;
          }

          session_iter->second.events.push_back(move(event));
        }
        catch(exception& stdex) {
          POSEIDON_LOG_ERROR(("Could not push network event: $1"), stdex);
          table->session_map.erase(session_iter);
          this->quick_shut_down();
        }
      }

    virtual
    void
    do_on_ssl_connected() override
      {
        Event event;
        event.type = easy_http_open;
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_https_request_headers(HTTP_Request_Headers& req, bool /*connection_close*/) override
      {
        HTTP_Header_Parser hparser;
        bool expects_100_continue = false;

        if(req.http_version >= http_version_1_1)
          for(const auto& hr : req.headers)
            if(hr.first == "Expect") {
              hparser.reload(hr.second.as_string());
              while(hparser.next_element())
                if(hparser.current_name() == "100-continue")
                  expects_100_continue = true;
            }

        if(expects_100_continue) {
          Event event;
          event.type = easy_http_message;
          event.status = http_status_continue;
          event.req.method = req.method;
          this->do_push_event_common(move(event));
        }
      }

    virtual
    void
    do_on_https_request_finish(HTTP_Request_Headers&& req, linear_buffer&& data,
          bool connection_close) override
      {
        Event event;
        event.type = easy_http_message;  // generic
        if(req.is_proxy) {
          event.connection_close = true;
          event.status = http_status_forbidden;
          event.req.method = req.method;
        }
        else {
          event.connection_close = connection_close;
          event.req = move(req);
          event.data = move(data);
        }
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_https_request_error(HTTP_Method method, HTTP_Status status) override
      {
        Event event;
        event.type = easy_http_message;
        event.req.method = method;
        event.connection_close = true;
        event.status = status;
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_abstract_socket_on_closed() override
      {
        char sbuf[1024];
        int err_code = errno;
        const char* err_str = ::strerror_r(err_code, sbuf, sizeof(sbuf));

        Event event;
        event.type = easy_http_close;
        event.data.puts(err_str);
        this->do_push_event_common(move(event));
      }
  };

struct Easy_HTTPS_Server_Acceptor final : TCP_Acceptor
  {
    Easy_HTTPS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;

    Easy_HTTPS_Server_Acceptor(const IPv6_Address& addr,
          const Easy_HTTPS_Server::callback_type& callback,
          const shptr<Session_Table>& table)
      :
        TCP_Acceptor(addr), m_callback(callback), m_wtable(table)
      {
      }

    virtual
    shptr<Abstract_Socket>
    do_accept_socket_opt(IPv6_Address&& /*addr*/, unique_posix_fd&& fd) override
      {
        auto table = this->m_wtable.lock();
        if(!table)
          return nullptr;

        auto session = new_sh<Easy_HTTPS_Server_Session>(move(fd),
                          this->m_callback, table, table->next_serial.xadd(1));

        // We are in the network thread here.
        plain_mutex::unique_lock lock(table->mutex);

        auto r = table->session_map.try_emplace(session->m_serial);
        ASTERIA_ASSERT(r.second);
        r.first->second.session = session;
        return session;
      }
  };

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(Easy_HTTPS_Server,
  Session_Table);

Easy_HTTPS_Server::
~Easy_HTTPS_Server()
  {
  }

const IPv6_Address&
Easy_HTTPS_Server::
local_address() const noexcept
  {
    if(!this->m_acceptor)
      return ipv6_unspecified;

    return this->m_acceptor->local_address();
  }

shptr<TCP_Acceptor>
Easy_HTTPS_Server::
start(const IPv6_Address& addr, const callback_type& callback)
  {
    auto table = new_sh<X_Session_Table>();
    auto acceptor = new_sh<Easy_HTTPS_Server_Acceptor>(addr, callback, table);

    network_scheduler.insert_weak(acceptor);
    this->m_table = move(table);
    this->m_acceptor = acceptor;
    return acceptor;
  }

shptr<TCP_Acceptor>
Easy_HTTPS_Server::
start(const cow_string& addr, const callback_type& callback)
  {
    return this->start(IPv6_Address(addr), callback);
  }

shptr<TCP_Acceptor>
Easy_HTTPS_Server::
start(uint16_t port, const callback_type& callback)
  {
    return this->start(IPv6_Address(ipv6_unspecified, port), callback);
  }

void
Easy_HTTPS_Server::
stop() noexcept
  {
    this->m_table = nullptr;
    this->m_acceptor = nullptr;
  }

}  // namespace poseidon
