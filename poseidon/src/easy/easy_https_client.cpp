// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../easy/easy_https_client.hpp"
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
    Easy_HTTPS_Client::Event_Type type;
    HTTP_Response_Headers resp;
    linear_buffer data;
  };

struct Event_Queue
  {
    // read-only fields; no locking needed
    shptr<HTTPS_Client_Session> session;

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

struct Easy_HTTPS_Client_Fiber final : Abstract_Fiber
  {
    Easy_HTTPS_Client::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_HTTPS_Client_Fiber(const Easy_HTTPS_Client::callback_type& callback,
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

          if(ASTERIA_UNEXPECT(event.type != Easy_HTTPS_Client::event_close))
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
            // Process a response.
            this->m_callback(session, *this, event.type, move(event.resp), move(event.data));
          }
          catch(exception& stdex) {
            // Shut the connection down asynchronously. Pending output data
            // are discarded, but the user-defined callback will still be called
            // for remaining input data, in case there is something useful.
            POSEIDON_LOG_ERROR(("Unhandled exception: $1"), stdex);
            session->quick_shut_down();
          }
        }
      }
  };

struct Easy_HTTPS_Client_Session final : HTTPS_Client_Session
  {
    Easy_HTTPS_Client::callback_type m_callback;
    wkptr<Session_Table> m_wtable;
    uint64_t m_serial;

    Easy_HTTPS_Client_Session(const Easy_HTTPS_Client::callback_type& callback,
          const shptr<Session_Table>& table, uint64_t serial, const cow_string& default_host)
      :
        SSL_Socket(default_host, network_scheduler), HTTPS_Client_Session(default_host),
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
            fiber_scheduler.launch(new_sh<Easy_HTTPS_Client_Fiber>(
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
        event.type = Easy_HTTPS_Client::event_open;
        this->do_push_event_common(move(event));
      }

    virtual
    void
    do_on_https_response_finish(HTTP_Response_Headers&& resp, linear_buffer&& data) override
      {
        Event event;
        event.type = Easy_HTTPS_Client::event_response;
        event.resp = move(resp);
        event.data = move(data);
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
        event.type = Easy_HTTPS_Client::event_close;
        event.data.puts(err_str);
        this->do_push_event_common(move(event));
      }
  };

}  // namespace

POSEIDON_HIDDEN_X_STRUCT(Easy_HTTPS_Client,
    Session_Table);

Easy_HTTPS_Client::
~Easy_HTTPS_Client()
  {
  }

shptr<HTTPS_Client_Session>
Easy_HTTPS_Client::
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

    // Disallow superfluous components.
    if(caddr.path.n != 0)
      POSEIDON_THROW(("URI path shall not be specified in address `$1`"), addr);

    if(caddr.query.n != 0)
      POSEIDON_THROW(("URI query shall not be specified in address `$1`"), addr);

    if(caddr.fragment.n != 0)
      POSEIDON_THROW(("URI fragment shall not be specified in address `$1`"), addr);

    // Pre-allocate necessary objects. The entire operation will be atomic.
    if(!this->m_table)
      this->m_table = new_sh<X_Session_Table>();

    auto session = new_sh<Easy_HTTPS_Client_Session>(callback,
                      this->m_table, this->m_table->next_serial.xadd(1),
                      addr.substr(0, addr.find_of("/?#")));
    auto dns_task = new_sh<DNS_Connect_Task>(network_scheduler,
                       session, cow_string(caddr.host), caddr.port_num);

    // Initiate the connection.
    plain_mutex::unique_lock lock(this->m_table->mutex);

    task_scheduler.launch(dns_task);
    auto r = this->m_table->session_map.try_emplace(session->m_serial);
    ASTERIA_ASSERT(r.second);
    r.first->second.session = session;
    return session;
  }

void
Easy_HTTPS_Client::
close_all() noexcept
  {
    this->m_table = nullptr;
  }

}  // namespace poseidon
