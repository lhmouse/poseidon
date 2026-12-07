// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_EASY_EASY_SSL_SERVER_
#define POSEIDON_EASY_EASY_SSL_SERVER_

#include "../fwd.hpp"
#include "../socket/ssl_socket.hpp"
namespace poseidon {

class Easy_SSL_Server
  {
  public:
    // Note event values are globally unique.
    enum Event_Type : uint8_t
      {
        event_open    =  1,  // connection established
        event_stream  = 10,  // binary data received
        event_close   =  2,  // connection closed
      };

    // This is the user-defined callback, where `socket` points to an internal
    // client socket object, and if `event` is
    // 1) `event_open`, then `data` is empty; or
    // 2) `event_stream`, then `data` contains all data that have been
    //    received and have not been removed so far (this callback shall
    //    `.discard()` processed data from `data`, otherwise they will remain
    //    there for the next call); `code` is non-zero if the remote peer has
    //    closed the connection; or
    // 3) `event_close`, then `data` is the error description and `code`
    //    is the system error number.
    //
    // The server object owns all client socket objects. As a recommendation,
    // applications should store only `weak`s to client sockets, and call
    // `.lock()` as needed. This server object stores a copy of the callback,
    // which is invoked accordingly in the main thread. The callback object is
    // never copied, and is allowed to modify itself.
    using callback_type = shared_function<
            void
             (const shptr<SSL_Socket>& session,
              Abstract_Fiber& fiber,
              Event_Type event,
              linear_buffer& data,
              int code)>;

  private:
    struct X_Session_Table;
    shptr<X_Session_Table> m_table;
    shptr<TCP_Acceptor> m_acceptor;

  public:
    Easy_SSL_Server() noexcept = default;
    Easy_SSL_Server(const Easy_SSL_Server&) = delete;
    Easy_SSL_Server& operator=(const Easy_SSL_Server&) & = delete;
    ~Easy_SSL_Server();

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
