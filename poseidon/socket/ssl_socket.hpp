// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_SOCKET_SSL_SOCKET_
#define POSEIDON_SOCKET_SSL_SOCKET_

#include "../fwd.hpp"
#include "enums.hpp"
#include "abstract_socket.hpp"
#include "../details/openssl_fwd.hpp"
#include <asteria/value.hpp>
namespace poseidon {

class SSL_Socket
  :
    public Abstract_Socket
  {
  private:
    friend class Network_Scheduler;
    friend class HTTPS_Server_Session;
    friend class HTTPS_Client_Session;

    details_openssl::uniptr_SSL m_ssl;
    ::asteria::Value m_user_data;

  protected:
    // Takes ownership of an accepted socket, using SSL configuration from
    // `scheduler`. [server-side constructor]
    SSL_Socket(const Network_Scheduler& scheduler, unique_posix_fd&& fd,
          const IPv6_Address& peer_addr);

    // Creates a socket for outgoing connections, using SSL configuration
    // from `scheduler`. [client-side constructor]
    SSL_Socket(const Network_Scheduler& scheduler, const cow_string& host_name);

  protected:
    // These callbacks implement `Abstract_Socket`.
    virtual
    void
    do_abstract_socket_on_closed() override;

    virtual
    void
    do_abstract_socket_on_readable() override;

    virtual
    void
    do_abstract_socket_on_writeable() override;

    // This callback is invoked by the network thread after a full-duplex
    // connection has been established.
    // The default implementation merely prints a message.
    virtual
    void
    do_on_ssl_connected();

    // This callback is invoked by the network thread when some bytes have been
    // received, and is intended to be overriden by derived classes.
    // The argument contains all data that have been accumulated so far. Callees
    // should remove processed bytes.
    virtual
    void
    do_on_ssl_stream(linear_buffer& data, bool eof) = 0;

  public:
    SSL_Socket(const SSL_Socket&) = delete;
    SSL_Socket& operator=(const SSL_Socket&) & = delete;
    virtual ~SSL_Socket();

    // Returns user-defined private data. This value is not used by the framework.
    const ::asteria::Value&
    socket_user_data() const noexcept
      {
        return this->m_user_data;
      }

    // Returns a mutable reference to user-defined private data. This value is not
    // used by the framework.
    ::asteria::Value&
    mut_socket_user_data() noexcept
      {
        return this->m_user_data;
      }

    // Gets the maximum segment size (MSS) for outgoing packets.
    uint32_t
    max_segment_size() const;

    // Enqueues some bytes for sending.
    // If this function returns `true`, data will have been enqueued; however it
    // is not guaranteed that they will arrive at the destination host. If this
    // function returns `false`, the connection will have been closed.
    // If this function throws an exception, there is no effect.
    // This function is thread-safe.
    bool
    ssl_send(chars_view data);

    // Shuts the socket down gracefully. Errors during the shutdown operation
    // are ignored.
    // This function is thread-safe.
    bool
    ssl_shut_down() noexcept;
  };

}  // namespace poseidon
#endif
