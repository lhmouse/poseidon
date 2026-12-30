// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../easy/easy_ssl_client.hpp"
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
    Easy_SSL_Client::Event_Type type;
    int code = 0;
    linear_buffer data;
  };

struct Event_Queue
  {
    // read-only fields; no locking needed
    shptr<SSL_Socket> socket;
    shptr<linear_buffer> stream;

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

struct Easy_SSL_Client_Fiber final
  :
    Abstract_Fiber
  {
    Easy_SSL_Client::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_SSL_Client_Fiber(const Easy_SSL_Client::callback_type& callback,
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
          auto socket = session_iter->second.socket;
          auto stream = session_iter->second.stream;
          auto event = move(session_iter->second.events.front());

          if(ASTERIA_UNEXPECT(event.type != Easy_SSL_Client::event_close))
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
            // `event_stream` is really special. We append new data to `stream`
            // which is passed to the callback instead of `event.data`. `stream`
            // may be consumed partially by user code, and shall be preserved
            // across callbacks.
            if(event.type == Easy_SSL_Client::event_stream)
              this->m_callback(socket, *this, event.type,
                     splice_buffers(*stream, move(event.data)), event.code);
            else
              this->m_callback(socket, *this, event.type, event.data, event.code);
          }
          catch(exception& stdex) {
            // Shut the connection down asynchronously. Pending output data
            // are discarded, but the user-defined callback will still be called
            // for remaining input data, in case there is something useful.
            POSEIDON_LOG_ERROR(("Unhandled exception: $1"), stdex);
            socket->quick_shut_down();
          }
        }
      }
  };

struct Easy_SSL_Client_Socket final
  :
    SSL_Socket
  {
    Easy_SSL_Client::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_SSL_Client_Socket(const Easy_SSL_Client::callback_type& callback,
          const shptr<Session_Table>& table, uint64_t serial, const cow_string& host_name)
      :
        SSL_Socket(network_scheduler, host_name), m_callback(callback), m_wtable(table),
        m_serial(serial)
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
            fiber_scheduler.launch(new_sh<Easy_SSL_Client_Fiber>(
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
        event.type = Easy_SSL_Client::event_open;
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_ssl_stream(linear_buffer& data, bool eof) override
      {
        Event event;
        event.type = Easy_SSL_Client::event_stream;
        event.data.swap(data);
        event.code = eof;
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
        event.type = Easy_SSL_Client::event_close;
        event.data.puts(err_str);
        event.code = err_code;
        this->do_push_event_common(move(event));
      }
  };

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(Easy_SSL_Client,
    Session_Table);

Easy_SSL_Client::
~Easy_SSL_Client()
  {
  }

shptr<SSL_Socket>
Easy_SSL_Client::
connect(const cow_string& addr, const callback_type& callback)
  {
    // Parse the address string, which shall contain a host name and an optional
    // port to connect. A port is required.
    Network_Reference caddr;
    if(parse_network_reference(caddr, addr) != addr.size())
      POSEIDON_THROW(("Invalid address `$1`"), addr);

    if(caddr.port.n == 0)
      POSEIDON_THROW(("No port specified in address `$1`"), addr);

    // Disallow superfluous components.
    if(caddr.wire_path.n != 0)
      POSEIDON_THROW(("URI path shall not be specified in address `$1`"), addr);

    if(caddr.wire_query.n != 0)
      POSEIDON_THROW(("URI query shall not be specified in address `$1`"), addr);

    if(caddr.wire_fragment.n != 0)
      POSEIDON_THROW(("URI fragment shall not be specified in address `$1`"), addr);

    // Pre-allocate necessary objects. The entire operation will be atomic.
    if(!this->m_table)
      this->m_table = new_sh<X_Session_Table>();

    auto socket = new_sh<Easy_SSL_Client_Socket>(callback, this->m_table,
                     this->m_table->next_serial.xadd(1), cow_string(caddr.host));
    auto dns_task = new_sh<DNS_Connect_Task>(network_scheduler,
                       socket, cow_string(caddr.host), caddr.port_num);
    auto stream = new_sh<linear_buffer>();

    // Initiate the connection.
    Mutex::unique_lock lock(this->m_table->mutex);

    network_scheduler.insert_weak(socket);
    task_scheduler.launch(dns_task);
    auto r = this->m_table->session_map.try_emplace(socket->m_serial);
    ASTERIA_ASSERT(r.second);
    r.first->second.socket = socket;
    r.first->second.stream = move(stream);
    return socket;
  }

void
Easy_SSL_Client::
close_all() noexcept
  {
    this->m_table = nullptr;
  }

}  // namespace poseidon
