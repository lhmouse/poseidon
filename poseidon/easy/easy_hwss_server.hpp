// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_EASY_EASY_HWSS_SERVER_
#define POSEIDON_EASY_EASY_HWSS_SERVER_

#include "../fwd.hpp"
#include "../socket/wss_server_session.hpp"
namespace poseidon {

class Easy_HWSS_Server
  {
  public:
    // Note event values are globally unique.
    enum Event_Type : uint8_t
      {
        event_http       = 11,  // HTTP GET/HEAD/POST/PUT/PATCH/DELETE received
        event_ws_open    =  1,  // WebSocket connection established
        event_ws_text    = 13,  // WebSocket text message received
        event_ws_binary  = 14,  // WebSocket binary message received
        event_ws_pong    = 15,  // WebSocket pong notification received
        event_close      =  2,  // HTTP/WebSocket connection closed
      };

    // This is the user-defined callback, where `session` points to an internal
    // client session object, and if `event` is
    // 1) `event_http`, then `http_req` contains the headers of a complete
    //    HTTP request message and `data` is its body, after which a response
    //    can be sent by calling `session->http_response()`; or
    // 2) `event_ws_open`, then the WebSocket handshake has been accepted;
    //    `http_req` contains the request headers while `data` is the request
    //    URI, so the request URI is available from both of them, which is
    //    compatible with `Easy_WS_Server` and `Easy_HTTP_Server`; or
    // 3) `event_ws_text`, then `data` is a complete text message that has been
    //    received; or
    // 4) `event_ws_binary`, then `data` is a complete binary message that has
    //    been received; or
    // 5) `event_ws_pong`, then `data` is a PONG notification that has been
    //    received, usually a copy of a previous PING notification; or
    // 6) `event_close`, then `data` is a string about the reason, such as
    //    `"http"` or `"1002: invalid opcode"`.
    //
    // For events 3) to 6), `http_req` is unspecified and must not be used. It
    // happens to be empty, but the same object may be reused for subsequent
    // invocations.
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
