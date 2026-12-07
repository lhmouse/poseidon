// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_EASY_EASY_SSL_CLIENT_
#define POSEIDON_EASY_EASY_SSL_CLIENT_

#include "../fwd.hpp"
#include "../socket/ssl_socket.hpp"
namespace poseidon {

class Easy_SSL_Client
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
    // This client object stores a copy of the callback, which is invoked
    // accordingly in the main thread. The callback object is never copied,
    // and is allowed to modify itself.
    using callback_type = shared_function<
            void (
              const shptr<SSL_Socket>& socket,
              Abstract_Fiber& fiber,
              Event_Type event,
              linear_buffer& data,
              int code)>;

  private:
    struct X_Session_Table;
    shptr<X_Session_Table> m_table;

  public:
    Easy_SSL_Client() noexcept = default;
    Easy_SSL_Client(const Easy_SSL_Client&) = delete;
    Easy_SSL_Client& operator=(const Easy_SSL_Client&) & = delete;
    ~Easy_SSL_Client();

    // Initiates a new connection to the given address. `addr` shall specify the
    // host and port to connect, such as `localhost:12345`.
    shptr<SSL_Socket>
    connect(const cow_string& addr, const callback_type& callback);

    // Shuts down all connections.
    void
    close_all() noexcept;
  };

}  // namespace poseidon
#endif
