// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_EASY_EASY_HWSS_SERVER_
#define POSEIDON_EASY_EASY_HWSS_SERVER_

#include "../fwd.hpp"
#include "enums.hpp"
#include "../socket/wss_server_session.hpp"
namespace poseidon {

class Easy_HWSS_Server
  {
  public:
    // This is the user-defined callback, where `session` points to an internal
    // client session object, and if `event` is
    // 1) `easy_hws_open`, then the WebSocket handshake has been accepted;
    //    `http_req` contains the request headers while `data` is the request
    //    URI, so the request URI is available from both of them, which is
    //    compatible with `Easy_WS_Server` and `Easy_HTTP_Server`; or
    // 2) `easy_hws_http`, then `http_req` contains the headers of a complete
    //    HTTP request message and `data` is its body, after which a response
    //    can be sent by calling `session->https_response()`; or
    // 3) `easy_hws_text`, then `http_req` is empty and `data` is a complete
    //    text message that has been received; or
    // 4) `easy_hws_binary`, then `http_req` is empty and `data` is a complete
    //    binary message that has been received; or
    // 5) `easy_hws_pong`, then `http_req` is empty and `data` is a PONG
    //    notification that has been received, usually a copy of a previous
    //    PING notification; or
    // 6) `easy_hws_close`, then `http_req` is empty and `data` is a string
    //    about the reason, such as `"1002: invalid opcode"`.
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
              Easy_HWS_Event event,
              HTTP_Request_Headers&& http_req,
              linear_buffer&& data)>;

  private:
    struct X_Session_Table;
    shptr<X_Session_Table> m_table;
    shptr<TCP_Acceptor> m_acceptor;

  public:
    Easy_HWSS_Server() noexcept = default;
    Easy_HWSS_Server(const Easy_HWSS_Server&) = delete;
    Easy_HWSS_Server& operator=(const Easy_HWSS_Server&) & = delete;
    ~Easy_HWSS_Server();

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
