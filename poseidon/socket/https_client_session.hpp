// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_SOCKET_HTTPS_CLIENT_SESSION_
#define POSEIDON_SOCKET_HTTPS_CLIENT_SESSION_

#include "../fwd.hpp"
#include "enums.hpp"
#include "ssl_socket.hpp"
#include "../http/http_response_parser.hpp"
#include "../http/http_request_headers.hpp"
namespace poseidon {

class HTTPS_Client_Session
  :
    public virtual SSL_Socket
  {
  private:
    HTTP_Response_Parser m_resp_parser;
    cow_string m_default_host_name;
    uint16_t m_default_host_port;
    atomic_relaxed<bool> m_upgrade_ack;

    mutable Mutex m_pipeline_mutex;
    linear_buffer m_pipeline;

  public:
    // Constructs a socket for outgoing connections.
    HTTPS_Client_Session(const cow_string& default_host_name, uint16_t default_host_port);

  protected:
    // This function implements `SSL_Socket`.
    virtual
    void
    do_on_ssl_stream(linear_buffer& data, bool eof) override;

    // Checks whether the protocol has changed.
    bool
    do_has_upgraded() const noexcept
      {
        return this->m_upgrade_ack.load();
      }

    // Appends the default host name and port to `req.headers`. This function is
    // called if no `Host:` header is supplied by the user.
    void
    do_append_host_header(HTTP_Request_Headers& req);

    // This callback is invoked by the network thread after all headers of a
    // response have been received, just before the content of it. This callback
    // is primarily used to examine the status code before processing response
    // data.
    // The default implementation does nothing.
    virtual
    void
    do_on_https_response_headers(HTTP_Method method, HTTP_Response_Headers& resp);

    // This callback is invoked by the network thread for each fragment of the
    // response content that has been received. As with `SSL_Connection::
    // do_on_ssl_stream()`, the argument buffer contains all data that have
    // been accumulated so far and callees are supposed to remove bytes that
    // have been processed.
    // The default implementation leaves all data alone for consumption by
    // `do_on_https_response_finish()`, but it checks the total length of the
    // content so it will not exceed `network.http.max_response_content_length`
    // in 'main.conf'.
    virtual
    void
    do_on_https_response_content_stream(linear_buffer& data);

    // This callback is invoked by the network thread at the end of a response
    // message. Arguments have the same semantics with the other callbacks.
    // Informational responses (statuses from 100 through 199, except 101) have
    // no content but are reported here as well, as there is no other callback
    // for them. Callees that care about the final response only should skip
    // such statuses, and wait for a subsequent invocation.
    virtual
    void
    do_on_https_response_finish(HTTP_Response_Headers&& resp, linear_buffer&& data) = 0;

    // This callback is invoked by the network thread on a connection that has
    // switched to another protocol. Arguments have the same semantics with
    // `SSL_Socket::do_on_ssl_stream()`.
    // The default implementation throws an exception.
    virtual
    void
    do_on_https_upgraded_stream(linear_buffer& data, bool eof);

  public:
    HTTPS_Client_Session(const HTTPS_Client_Session&) = delete;
    HTTPS_Client_Session& operator=(const HTTPS_Client_Session&) & = delete;
    virtual ~HTTPS_Client_Session();

    // For a non-proxy request, if no `Host:` header is supplied, then this
    // string is used. This is required by HTTP/1.1.
    const cow_string&
    https_default_host_name() const noexcept
      {
        return this->m_default_host_name;
      }

    // For a non-proxy request, if no `Host:` header is supplied, then this
    // port is used. This is required by HTTP/1.1.
    uint16_t
    https_default_host_port() const noexcept
      {
        return this->m_default_host_port;
      }

    // Sends a simple request, possibly with the complete content. Callers should
    // not supply `Content-Length` or `Transfer-Encoding` headers, as they
    // will be rewritten. This function may rewrite `req.headers` as necessary.
    // If this function throws an exception, there is no effect.
    // This function is thread-safe.
    bool
    https_request(HTTP_Request_Headers& req, chars_view data);

    // Starts a request whose content is sent in multiple chunks. Callers should
    // not supply `Transfer-Encoding` headers, as they will be rewritten. This
    // function does little error checking, and may rewrite `req.headers` as
    // necessary.
    // If this function throws an exception, there is no effect.
    // This function is thread-safe.
    bool
    https_chunked_request_start(HTTP_Request_Headers& req);

    // Appends a chunk of content to the chunked request that has been started by
    // `https_chunked_request_start()`. The HTTP/1.1 specification says that a
    // chunk of length zero terminates the chunked content; therefore, empty
    // chunks are ignored. Calling this function when no chunked request is active
    // will corrupt the connection.
    // If this function throws an exception, there is no effect.
    // This function is thread-safe.
    bool
    https_chunked_request_send(chars_view data);

    // Completes the chunked request that has been started by
    // `https_chunked_request_start()`, and may rewrite `req.headers` as
    // necessary. Calling this function when no chunked request is active will
    // corrupt the connection.
    // If this function throws an exception, there is no effect.
    // This function is thread-safe.
    bool
    https_chunked_request_finish(HTTP_Request_Headers& req);
  };

}  // namespace poseidon
#endif
