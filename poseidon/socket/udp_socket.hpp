// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_SOCKET_UDP_SOCKET_
#define POSEIDON_SOCKET_UDP_SOCKET_

#include "../fwd.hpp"
#include "enums.hpp"
#include "abstract_socket.hpp"
#include <asteria/value.hpp>
namespace poseidon {

class UDP_Socket
  :
    public Abstract_Socket
  {
  private:
    friend class Network_Scheduler;

    IPv6_Address m_from_addr;
    ::asteria::Value m_user_data;

  protected:
    // Creates a socket that is bound onto `addr`. [server-side constructor]
    explicit UDP_Socket(const IPv6_Address& addr);

    // Creates an unbound socket. [client-side constructor]
    UDP_Socket();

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

    // This callback is invoked by the network thread when a packet has been
    // received, and is intended to be overriden by derived classes.
    // These arguments compose a complete packet. The `data` object may be reused
    // for subsequent packets.
    virtual
    void
    do_on_udp_packet(IPv6_Address&& addr, linear_buffer&& data) = 0;

  public:
    UDP_Socket(const UDP_Socket&) = delete;
    UDP_Socket& operator=(const UDP_Socket&) & = delete;
    virtual ~UDP_Socket();

    // Gets user-defined private data. This value is not used by the framework.
    const ::asteria::Value&
    socket_user_data() const noexcept
      {
        return this->m_user_data;
      }

    // Gets user-defined private data. This value is not used by the framework.
    ::asteria::Value&
    mut_socket_user_data() noexcept
      {
        return this->m_user_data;
      }

    // Joins/leaves a multicast group.
    // `maddr` is the multicast group to join/leave, and must be a valid multicast
    // address. It is also used to determine which network interface to use. `ttl`
    // specifies the TTL of multicast packets. `loopback` specifies whether packets
    // should be sent back to the sender. `ifname` should specify the name of a
    // network interface to use; by default, the second interface is used (the first
    // one is usually the loopback one, namely `lo`).
    // If these functions fail, an exception is thrown, and the state of this socket
    // is unspecified.
    // These functions are thread-safe.
    void
    join_multicast_group(const IPv6_Address& maddr,
          const cow_string& ifname, uint8_t ttl, bool loopback);

    void
    leave_multicast_group(const IPv6_Address& maddr, const cow_string& ifname);

    // Enqueues a packet for sending.
    // If this function returns `true`, data will have been enqueued; however it
    // is not guaranteed that they will arrive at the destination host. It should
    // also be noted that UDP packets may be truncated if they are too large, which
    // is not considered errors; overflowed data are dropped silently.
    // If this function throws an exception, there is no effect.
    // This function is thread-safe.
    bool
    udp_send(const IPv6_Address& addr, chars_view data);
  };

}  // namespace poseidon
#endif
