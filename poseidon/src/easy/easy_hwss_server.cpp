// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../easy/easy_hwss_server.hpp"
#include "../../easy/static.hpp"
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
    Easy_HWSS_Server::Event_Type type;
    bool http_close_after_content = false;
    HTTP_Status http_status = http_status_null;
    HTTP_Method http_method = http_method_null;
    uniptr<HTTP_Request_Headers> http_req_opt;
    linear_buffer data;
  };

struct Event_Queue
  {
    // read-only fields; no locking needed
    shptr<WSS_Server_Session> session;

    // shared fields between threads
    alignas(::std::hardware_destructive_interference_size) ::std::deque<Event> events;
    bool fiber_active = false;
  };

struct Session_Table
  {
    atomic_relaxed<uint64_t> next_serial;
    mutable Mutex mutex;
    ::std::unordered_map<uint64_t, Event_Queue> session_map;
  };

template<typename xSession>
void
do_complete_websocket_handshake(xSession& session, HTTP_Request_Headers&& req);

struct Easy_HWSS_Server_Fiber final
  :
    Abstract_Fiber
  {
    Easy_HWSS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    // For events that carry no request headers, this is passed to the callback
    // instead. Its contents are unspecified and never observed.
    HTTP_Request_Headers m_blank_http_req;

    Easy_HWSS_Server_Fiber(const Easy_HWSS_Server::callback_type& callback,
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
          Mutex::unique_lock lock(table->mutex);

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

          if(ASTERIA_UNEXPECT(event.type != Easy_HWSS_Server::event_close))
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
            auto& http_req = event.http_req_opt ? *(event.http_req_opt) : this->m_blank_http_req;
            if(event.http_status >= http_status_ok) {
              session->https_shut_down(event.http_method, event.http_status);
            }
            else if(event.http_status == http_status_switching_protocols) {
              do_complete_websocket_handshake(*session, move(http_req));
            }
            else if(event.http_status != http_status_null) {
              HTTP_Response_Headers resp;
              resp.status = event.http_status;
              session->https_response(event.http_method, resp, "");
            }
            else {
              bool connection_close = event.http_close_after_content;
              this->m_callback(session, *this, event.type, move(http_req), move(event.data));
              if(connection_close)
                session->ssl_shut_down();
            }
          }
          catch(exception& stdex) {
            // Shut the connection down with a message.
            POSEIDON_LOG_ERROR(("Unhandled exception: $1"), stdex);
            session->wss_shut_down(ws_status_unexpected_error);
          }
        }
      }
  };

struct Easy_HWSS_Server_Session final
  :
    WSS_Server_Session
  {
    Easy_HWSS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    // This is set once an event has been queued for the main thread. From then
    // on, the fiber in the main thread owns the send order, so the network
    // thread must not send anything else, otherwise responses may be out of
    // order.
    bool m_pipelined = false;

    Easy_HWSS_Server_Session(unique_posix_fd&& fd, const IPv6_Address& peer_addr,
          const Easy_HWSS_Server::callback_type& callback,
          const shptr<Session_Table>& table, uint64_t serial)
      :
        SSL_Socket(network_scheduler, move(fd), peer_addr), WSS_Server_Session(),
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
        Mutex::unique_lock lock(table->mutex);

        auto session_iter = table->session_map.find(this->m_serial);
        if(session_iter == table->session_map.end())
          return;

        try {
          if(!session_iter->second.fiber_active) {
            // Create a new fiber, if none is active. The fiber shall only reset
            // `m_fiber_private_buffer` if no event is pending.
            fiber_scheduler.launch(new_sh<Easy_HWSS_Server_Fiber>(
                                      this->m_callback, table, this->m_serial));
            session_iter->second.fiber_active = true;
          }

          session_iter->second.events.push_back(move(event));
          this->m_pipelined = true;
        }
        catch(exception& stdex) {
          POSEIDON_LOG_ERROR(("Could not push network event: $1"), stdex);
          table->session_map.erase(session_iter);
          this->quick_shut_down();
        }
      }

    virtual
    void
    do_on_https_request_headers(HTTP_Request_Headers& req) override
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
          event.type = Easy_HWSS_Server::event_http;
          event.http_status = http_status_continue;
          event.http_method = req.method;
          this->do_push_event_common(move(event));
        }
      }

    template<typename xSession>
    friend
    void
    do_complete_websocket_handshake(xSession& session, HTTP_Request_Headers&& req)
      {
        static_cast<Easy_HWSS_Server_Session&>(session).do_wss_complete_handshake(move(req));
      }

    virtual
    void
    do_on_https_request_finish(HTTP_Request_Headers&& req, linear_buffer&& data) override
      {
        bool is_wshs = (req.method == http_method_OPTIONS)
                       || ((req.method == http_method_GET) && any_of(req.headers,
                                 [&](const auto& r) { return r.first == "Upgrade";  }));

        if(!this->m_pipelined && is_wshs) {
          // Send the response in the network thread to reduce pression on the
          // main thread. This is only possible before any event has been
          // queued; see `m_pipelined`.
          this->do_wss_complete_handshake(move(req));
          return;
        }

        Event event;
        event.type = Easy_HWSS_Server::event_http;
        if(req.is_absolute) {
          event.http_close_after_content = true;
          event.http_status = http_status_forbidden;
          event.http_method = req.method;
        }
        else if(is_none_of(req.method, { http_method_OPTIONS, http_method_HEAD,
                                         http_method_GET, http_method_POST, http_method_PUT,
                                         http_method_PATCH, http_method_DELETE })) {
          event.http_close_after_content = true;
          event.http_status = http_status_method_not_allowed;
          event.http_method = req.method;
        }
        else if(is_wshs) {
          event.http_close_after_content = req.close_after_content;
          event.http_status = http_status_switching_protocols;
          event.http_method = req.method;
          event.http_req_opt = new_uni(move(req));
        }
        else {
          event.http_close_after_content = req.close_after_content;
          event.http_method = req.method;
          event.http_req_opt = new_uni(move(req));
          event.data = move(data);
        }
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_wss_accepted(HTTP_Request_Headers&& req) override
      {
        tinyfmt_ln fmt;
        req.is_absolute = true;
        req.encode_uri(fmt, nullptr);

        Event event;
        event.type = Easy_HWSS_Server::event_ws_open;
        event.http_close_after_content = req.close_after_content;
        event.http_method = req.method;
        event.http_req_opt = new_uni(move(req));
        event.data = fmt.extract_buffer();
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_wss_message_finish(WS_Opcode opcode, linear_buffer&& data) override
      {
        Easy_HWSS_Server::Event_Type event_type;
        if(opcode == ws_opcode_TEXT)
          event_type = Easy_HWSS_Server::event_ws_text;
        else if(opcode == ws_opcode_BINARY)
          event_type = Easy_HWSS_Server::event_ws_binary;
        else if(opcode == ws_opcode_PONG)
          event_type = Easy_HWSS_Server::event_ws_pong;
        else
          return;

        Event event;
        event.type = event_type;
        event.data = move(data);
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_wss_close(WS_Status status, chars_view reason) override
      {
        tinyfmt_ln fmt;
        if(!this->do_has_upgraded())
          fmt << "http";
        else
          fmt << status << ": " << reason;

        Event event;
        event.type = Easy_HWSS_Server::event_close;
        event.data = fmt.extract_buffer();
        this->do_push_event_common(move(event));
      }
  };

struct Easy_HWSS_Server_Acceptor final
  :
    TCP_Acceptor
  {
    Easy_HWSS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;

    Easy_HWSS_Server_Acceptor(const IPv6_Address& addr,
          const Easy_HWSS_Server::callback_type& callback,
          const shptr<Session_Table>& table)
      :
        TCP_Acceptor(addr), m_callback(callback), m_wtable(table)
      {
      }

    virtual
    shptr<Abstract_Socket>
    do_accept_socket_opt(unique_posix_fd&& fd, IPv6_Address&& peer_addr) override
      {
        auto table = this->m_wtable.lock();
        if(!table)
          return nullptr;

        auto session = new_sh<Easy_HWSS_Server_Session>(move(fd), peer_addr,
                          this->m_callback, table, table->next_serial.xadd(1));

        // We are in the network thread here.
        Mutex::unique_lock lock(table->mutex);

        auto r = table->session_map.try_emplace(session->m_serial);
        ASTERIA_ASSERT(r.second);
        r.first->second.session = session;
        return session;
      }
  };

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(Easy_HWSS_Server,
    Session_Table);

Easy_HWSS_Server::
~Easy_HWSS_Server()
  {
  }

const IPv6_Address&
Easy_HWSS_Server::
local_address() const noexcept
  {
    if(!this->m_acceptor)
      return ipv6_unspecified;

    return this->m_acceptor->local_address();
  }

shptr<TCP_Acceptor>
Easy_HWSS_Server::
start(const IPv6_Address& addr, const callback_type& callback)
  {
    auto table = new_sh<X_Session_Table>();
    auto acceptor = new_sh<Easy_HWSS_Server_Acceptor>(addr, callback, table);

    network_scheduler.insert_weak(acceptor);
    this->m_table = move(table);
    this->m_acceptor = acceptor;
    return acceptor;
  }

shptr<TCP_Acceptor>
Easy_HWSS_Server::
start(const cow_string& addr, const callback_type& callback)
  {
    return this->start(IPv6_Address(addr), callback);
  }

shptr<TCP_Acceptor>
Easy_HWSS_Server::
start(uint16_t port, const callback_type& callback)
  {
    return this->start(IPv6_Address(ipv6_unspecified, port), callback);
  }

void
Easy_HWSS_Server::
stop() noexcept
  {
    this->m_table = nullptr;
    this->m_acceptor = nullptr;
  }

}  // namespace poseidon
