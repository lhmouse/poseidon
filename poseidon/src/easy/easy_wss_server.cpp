// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../easy/easy_wss_server.hpp"
#include "../../easy/static.hpp"
#include "../../socket/tcp_acceptor.hpp"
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
    Easy_WSS_Server::Event_Type type;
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

struct Easy_WSS_Server_Fiber final
  :
    Abstract_Fiber
  {
    Easy_WSS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_WSS_Server_Fiber(const Easy_WSS_Server::callback_type& callback,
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

          if(ASTERIA_UNEXPECT(event.type != Easy_WSS_Server::event_close))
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
            // Process a message.
            this->m_callback(session, *this, event.type, move(event.data));
          }
          catch(exception& stdex) {
            // Shut the connection down with a message.
            POSEIDON_LOG_ERROR(("Unhandled exception: $1"), stdex);
            session->wss_shut_down(ws_status_unexpected_error);
          }
        }
      }
  };

struct Easy_WSS_Server_Session final
  :
    WSS_Server_Session
  {
    Easy_WSS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_WSS_Server_Session(unique_posix_fd&& fd, const IPv6_Address& peer_addr,
          const Easy_WSS_Server::callback_type& callback,
          const shptr<Session_Table>& table, uint64_t serial)
      :
        SSL_Socket(network_scheduler, move(fd), peer_addr), m_callback(callback),
        m_wtable(table), m_serial(serial)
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
            fiber_scheduler.launch(new_sh<Easy_WSS_Server_Fiber>(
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
    do_on_wss_accepted(HTTP_Request_Headers&& req) override
      {
        tinyfmt_ln fmt;
        req.is_absolute = true;
        req.encode_uri(fmt, nullptr);

        Event event;
        event.type = Easy_WSS_Server::event_open;
        event.data = fmt.extract_buffer();
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_wss_message_finish(WS_Opcode opcode, linear_buffer&& data) override
      {
        Easy_WSS_Server::Event_Type event_type;
        if(opcode == ws_opcode_TEXT)
          event_type = Easy_WSS_Server::event_text;
        else if(opcode == ws_opcode_BINARY)
          event_type = Easy_WSS_Server::event_binary;
        else if(opcode == ws_opcode_PONG)
          event_type = Easy_WSS_Server::event_pong;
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
        fmt << status << ": " << reason;

        Event event;
        event.type = Easy_WSS_Server::event_close;
        event.data = fmt.extract_buffer();
        this->do_push_event_common(move(event));
      }
  };

struct Easy_WSS_Server_Acceptor final
  :
    TCP_Acceptor
  {
    Easy_WSS_Server::callback_type m_callback;
    wkptr<Session_Table> m_wtable;

    Easy_WSS_Server_Acceptor(const IPv6_Address& addr,
          const Easy_WSS_Server::callback_type& callback,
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

        auto session = new_sh<Easy_WSS_Server_Session>(move(fd), peer_addr,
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

POSEIDON_HIDDEN_X_STRUCT(Easy_WSS_Server,
    Session_Table);

Easy_WSS_Server::
~Easy_WSS_Server()
  {
  }

const IPv6_Address&
Easy_WSS_Server::
local_address() const noexcept
  {
    if(!this->m_acceptor)
      return ipv6_unspecified;

    return this->m_acceptor->local_address();
  }

shptr<TCP_Acceptor>
Easy_WSS_Server::
start(const IPv6_Address& addr, const callback_type& callback)
  {
    auto table = new_sh<X_Session_Table>();
    auto acceptor = new_sh<Easy_WSS_Server_Acceptor>(addr, callback, table);

    network_scheduler.insert_weak(acceptor);
    this->m_table = move(table);
    this->m_acceptor = acceptor;
    return acceptor;
  }

shptr<TCP_Acceptor>
Easy_WSS_Server::
start(const cow_string& addr, const callback_type& callback)
  {
    return this->start(IPv6_Address(addr), callback);
  }

shptr<TCP_Acceptor>
Easy_WSS_Server::
start(uint16_t port, const callback_type& callback)
  {
    return this->start(IPv6_Address(ipv6_unspecified, port), callback);
  }

void
Easy_WSS_Server::
stop() noexcept
  {
    this->m_table = nullptr;
    this->m_acceptor = nullptr;
  }

}  // namespace poseidon
