// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../easy/easy_wss_client.hpp"
#include "../../easy/static.hpp"
#include "../../static/network_scheduler.hpp"
#include "../../fiber/abstract_fiber.hpp"
#include "../../static/fiber_scheduler.hpp"
#include "../../socket/dns_connect_task.hpp"
#include "../../static/task_scheduler.hpp"
#include "../../utils.hpp"
#include <deque>
#include <unordered_map>
namespace poseidon {
namespace {

struct Event
  {
    Easy_WSS_Client::Event_Type type;
    linear_buffer data;
  };

struct Event_Queue
  {
    // read-only fields; no locking needed
    shptr<WSS_Client_Session> session;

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

struct Easy_WSS_Client_Fiber final
  :
    Abstract_Fiber
  {
    Easy_WSS_Client::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_WSS_Client_Fiber(const Easy_WSS_Client::callback_type& callback,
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
          // The event callback may stop this client, so we have to check for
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

          if(ASTERIA_UNEXPECT(event.type != Easy_WSS_Client::event_close))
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

struct Easy_WSS_Client_Session final
  :
    WSS_Client_Session
  {
    Easy_WSS_Client::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_WSS_Client_Session(const Easy_WSS_Client::callback_type& callback,
          const shptr<Session_Table>& table, uint64_t serial, const cow_string& host,
          uint16_t port, const cow_string& path, const cow_string& query)
      :
        SSL_Socket(network_scheduler, host), WSS_Client_Session(host, port, path, query),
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
            fiber_scheduler.launch(new_sh<Easy_WSS_Client_Fiber>(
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
    do_on_wss_connected(HTTP_Request_Headers&& req) override
      {
        tinyfmt_ln fmt;
        req.is_absolute = true;
        req.encode_uri(fmt, nullptr);

        Event event;
        event.type = Easy_WSS_Client::event_open;
        event.data = fmt.extract_buffer();
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_wss_message_finish(WS_Opcode opcode, linear_buffer&& data) override
      {
        Easy_WSS_Client::Event_Type event_type;
        if(opcode == ws_opcode_TEXT)
          event_type = Easy_WSS_Client::event_text;
        else if(opcode == ws_opcode_BINARY)
          event_type = Easy_WSS_Client::event_binary;
        else if(opcode == ws_opcode_PONG)
          event_type = Easy_WSS_Client::event_pong;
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
        event.type = Easy_WSS_Client::event_close;
        event.data = fmt.extract_buffer();
        this->do_push_event_common(move(event));
      }
  };

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(Easy_WSS_Client,
    Session_Table);

Easy_WSS_Client::
~Easy_WSS_Client()
  {
  }

shptr<WSS_Client_Session>
Easy_WSS_Client::
connect(const cow_string& addr, const callback_type& callback)
  {
    // Parse the address string, which shall contain a host name and an optional
    // port to connect, followed by an optional path and an optional query string.
    // If no port is specified, 443 is implied.
    Network_Reference caddr;
    if(parse_network_reference(caddr, addr) != addr.size())
      POSEIDON_THROW(("Invalid address `$1`"), addr);

    if(caddr.port.n == 0)
      caddr.port_num = 443;

    if(caddr.wire_path.n == 0)
      caddr.wire_path = &"/";

    // Pre-allocate necessary objects. The entire operation will be atomic.
    if(!this->m_table)
      this->m_table = new_sh<X_Session_Table>();

    auto session = new_sh<Easy_WSS_Client_Session>(callback,
                      this->m_table, this->m_table->next_serial.xadd(1),
                      cow_string(caddr.host), caddr.port_num, cow_string(caddr.wire_path),
                      cow_string(caddr.wire_query));
    auto dns_task = new_sh<DNS_Connect_Task>(network_scheduler,
                       session, cow_string(caddr.host), caddr.port_num);

    // Initiate the connection.
    Mutex::unique_lock lock(this->m_table->mutex);

    network_scheduler.insert_weak(session);
    task_scheduler.launch(dns_task);
    auto r = this->m_table->session_map.try_emplace(session->m_serial);
    ASTERIA_ASSERT(r.second);
    r.first->second.session = session;
    return session;
  }

void
Easy_WSS_Client::
close_all() noexcept
  {
    this->m_table = nullptr;
  }

}  // namespace poseidon
