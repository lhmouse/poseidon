// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_EASY_EASY_WSS_SERVER_
#define POSEIDON_EASY_EASY_WSS_SERVER_

#include "../fwd.hpp"
#include "../socket/wss_server_session.hpp"
namespace poseidon {

class Easy_WSS_Server
  {
  public:
    // Note event values are globally unique.
    enum Event_Type : uint8_t
      {
        event_open    =  1,  // connection established
        event_text    = 13,  // text message received
        event_binary  = 14,  // binary message received
        event_pong    = 15,  // pong notification received
        event_close   =  2,  // closure notification received
      };

    // This is the user-defined callback, where `session` points to an internal
    // client session object, and if `event` is
    // 1) `event_open`, then `data` is the request URI; or
    // 2) `event_text`, then `data` is a complete text message that has been
    //    received; or
    // 3) `event_binary`, then `data` is a complete binary message that has
    //    been received; or
    // 4) `event_pong`, then `data` is a PONG notification that has been
    //    received, usually a copy of a previous PING notification; or
    // 5) `event_close`, then `data` is a string about the reason, such as
    //    `"1002: invalid opcode"`.
    //
    // The server object owns all client socket objects. As a recommendation,
    // applications should store only `weak`s to client sockets, and call
    // `.lock()` as needed. This server object stores a copy of the callback,
    // which is invoked accordingly in the main thread. The callback object is
    // never copied, and is allowed to modify itself.
    using callback_type = shared_function<
            void
             (const shptr<WSS_Server_Session>& session,
              Abstract_Fiber& fiber,
              Event_Type event,
              linear_buffer&& data)>;

  private:
    struct X_Session_Table;
    shptr<X_Session_Table> m_table;
    shptr<TCP_Acceptor> m_acceptor;

  public:
    Easy_WSS_Server() noexcept = default;
    Easy_WSS_Server(const Easy_WSS_Server&) = delete;
    Easy_WSS_Server& operator=(const Easy_WSS_Server&) & = delete;
    ~Easy_WSS_Server();

    // Gets the local address of the listening socket. If the server is not
    // active, `ipv6_unspecified` is returned.
    const IPv6_Address&
    local_address() const noexcept;

    // Starts listening the given address and port for incoming connections.
    shptr<TCP_Acceptor>
    start(const IPv6_Address& addr, const callback_type& callback);

    shptr<TCP_Acceptor>
    start(const cow_string& addr, const callback_type& callback);

    shptr<TCP_Acceptor>
    start(uint16_t port, const callback_type& callback);

    // Shuts down the listening socket, if any. All existent clients are also
    // disconnected immediately.
    void
    stop() noexcept;
  };

}  // namespace poseidon
#endif
