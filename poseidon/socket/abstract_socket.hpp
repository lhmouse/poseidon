// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_SOCKET_ABSTRACT_SOCKET_
#define POSEIDON_SOCKET_ABSTRACT_SOCKET_

#include "../fwd.hpp"
#include "enums.hpp"
#include "ipv6_address.hpp"
#include "../base/once.hpp"
#include "../base/recursive_mutex.hpp"
namespace poseidon {

class Abstract_Socket
  {
  private:
    friend class Network_Scheduler;
    friend class DNS_Connect_Task;
    friend class TCP_Acceptor;

    unique_posix_fd m_fd;
    Socket_Mode m_mode;
    atomic_relaxed<Socket_State> m_state;

    mutable Once m_sockname_once;
    mutable Once m_peername_once;
    mutable IPv6_Address m_sockname;
    mutable IPv6_Address m_peername;

    mutable Recursive_Mutex m_sched_mutex;
    Network_Scheduler* m_scheduler = reinterpret_cast<Network_Scheduler*>(-1);
    linear_buffer m_sched_read_queue;
    linear_buffer m_sched_write_queue;
    bool m_sched_throttled = false;

  protected:
    // Creates a socket, or takes ownership of an existing one.
    // `socket_stream_established` requires a file descriptor. If the caller
    // specifies a file descriptor, it must denote a non-blocking socket
    // compatible with `mode`; otherwise the behavior is undefined. `addr` is
    // the local address to bind to for acceptor modes, or the peer address for
    // `socket_stream_established`.
    Abstract_Socket(Socket_Mode mode, unique_posix_fd&& fd_opt, const IPv6_Address& addr);

  protected:
    // Transitions the connection state from `from` to `to` if it currently
    // equals `from`, and returns `true` on success.
    bool
    do_socket_test_change(Socket_State from, Socket_State to) noexcept
      {
        Socket_State old = this->m_state.load();
        return (old == from) && this->m_state.cmpxchg(old, to);
      }

    // Returns the network scheduler instance. This function shall be called only
    // inside the callbacks hereafter; if it is called elsewhere, the behavior is
    // undefined.
    Network_Scheduler&
    do_abstract_socket_lock_scheduler(Recursive_Mutex::unique_lock& lock) const noexcept;

    // Locks the scheduler mutex and returns the queue of data received from the
    // socket.
    linear_buffer&
    do_abstract_socket_lock_read_queue(Recursive_Mutex::unique_lock& lock) noexcept;

    // Locks the scheduler mutex and returns the queue of data to be sent to the
    // socket.
    linear_buffer&
    do_abstract_socket_lock_write_queue(Recursive_Mutex::unique_lock& lock) noexcept;

    // This callback is invoked by the network thread when incoming data are
    // available, and is intended to be overriden by derived classes.
    virtual
    void
    do_abstract_socket_on_readable() = 0;

    // This callback is invoked by the network thread when outgoing data are
    // possible, and is intended to be overriden by derived classes.
    virtual
    void
    do_abstract_socket_on_writeable() = 0;

    // This callback is invoked by the network thread when the socket has
    // been closed, and is intended to be overriden by derived classes.
    // `errno` is zero for normal closure, or an error number in the case of
    // an error.
    virtual
    void
    do_abstract_socket_on_closed() = 0;

  public:
    Abstract_Socket(const Abstract_Socket&) = delete;
    Abstract_Socket& operator=(const Abstract_Socket&) & = delete;
    virtual ~Abstract_Socket();

    // Returns the file descriptor.
    int
    fd() const noexcept
      {
        return this->m_fd.get();
      }

    // Returns the socket mode. This is a read-only field and does not change.
    Socket_Mode
    socket_mode() const noexcept
      {
        return this->m_mode;
      }

    // Returns the connection state.
    Socket_State
    socket_state() const noexcept
      {
        return this->m_state.load();
      }

    // Returns the local or bound address of this socket. In case of errors,
    // `ipv6_invalid` is returned. The result is cached and will not reflect
    // changes that other APIs may have made.
    ASTERIA_PURE
    const IPv6_Address&
    local_address() const noexcept;

    // Returns the remote or connected address of this socket. In case of errors,
    // `ipv6_invalid` is returned. The result is cached and will not reflect
    // changes that other APIs may have made.
    ASTERIA_PURE
    const IPv6_Address&
    remote_address() const noexcept;

    // Shut the socket down without flushing unsent data nor sending any
    // protocol-specific notifications, useful for abandoning an abnormal
    // connection. Be advised that data loss or corruption may happen.
    // This function is thread-safe.
    bool
    quick_shut_down() noexcept;
  };

}  // namespace poseidon
#endif
