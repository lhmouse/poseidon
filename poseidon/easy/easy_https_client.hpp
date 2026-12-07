// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_EASY_EASY_HTTPS_CLIENT_
#define POSEIDON_EASY_EASY_HTTPS_CLIENT_

#include "../fwd.hpp"
#include "../socket/https_client_session.hpp"
namespace poseidon {

class Easy_HTTPS_Client
  {
  public:
    // Note event values are globally unique.
    enum Event_Type : uint8_t
      {
        event_open      =  1,  // connection established
        event_response  = 12,  // response message received
        event_close     =  2,  // connection closed
      };

    // This is the user-defined callback, where `session` points to an internal
    // client session object, and if `event` is
    // 1) `event_open`, then `data` is empty; or
    // 2) `event_response`, then `req` and `data` are the headers and body
    //    of a response message, respectively; or
    // 3) `event_close`, then `resp` is empty and `data` is the error
    //    description.
    //
    // This client object stores a copy of the callback object, which is invoked
    // accordingly in the main thread. The callback object is never copied, and
    // is allowed to modify itself.
    using callback_type = shared_function<
            void (
              const shptr<HTTPS_Client_Session>&  session,
              Abstract_Fiber& fiber,
              Event_Type event,
              HTTP_Response_Headers&& resp,
              linear_buffer&& data)>;

  private:
    struct X_Session_Table;
    shptr<X_Session_Table> m_table;

  public:
    Easy_HTTPS_Client() noexcept = default;
    Easy_HTTPS_Client(const Easy_HTTPS_Client&) = delete;
    Easy_HTTPS_Client& operator=(const Easy_HTTPS_Client&) & = delete;
    ~Easy_HTTPS_Client();

    // Initiates a new connection to the given address. `addr` shall specify the
    // host name and (optional) port number. User names, paths, query parameters
    // or fragments are not allowed. If no port number is given, 443 is implied.
    shptr<HTTPS_Client_Session>
    connect(const cow_string& addr, const callback_type& callback);

    // Shuts down all connections.
    void
    close_all() noexcept;
  };

}  // namespace poseidon
#endif
