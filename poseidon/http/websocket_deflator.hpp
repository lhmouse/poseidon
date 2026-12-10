// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_HTTP_WEBSOCKET_DEFLATOR_
#define POSEIDON_HTTP_WEBSOCKET_DEFLATOR_

#include "../fwd.hpp"
#include "../details/zlib_fwd.hpp"
namespace poseidon {

class WebSocket_Deflator
  {
  private:
    // deflator (send)
    mutable plain_mutex m_def_mtx;
    details_zlib::scoped_Deflate m_deflate;
    linear_buffer m_def_buf;

    // inflator (recv)
    mutable plain_mutex m_inf_mtx;
    details_zlib::scoped_Inflate m_inflate;
    linear_buffer m_inf_buf;

  public:
    // Initializes a new deflator/inflator with PMCE arguments from `parser`. A
    // previous WebSocket handshake shall have completed.
    explicit WebSocket_Deflator(const WebSocket_Frame_Parser& parser);

  public:
    WebSocket_Deflator(const WebSocket_Deflator&) = delete;
    WebSocket_Deflator& operator=(const WebSocket_Deflator&) & = delete;
    ~WebSocket_Deflator();

    // Returns the buffer where compressed output is accumulated. Data are
    // appended to this buffer, which may be used while a message is being
    // compressed. This function locks the internal deflating mutex with `lock`
    // and leaves it held after the call, so subsequent calls with the same
    // `lock` object are serialized with all other users of this function.
    linear_buffer&
    deflate_output_buffer(plain_mutex::unique_lock& lock) noexcept
      {
        lock.lock(this->m_def_mtx);
        return this->m_def_buf;
      }

    // Resets the deflator state. This is used when `no_context_takeover` is in
    // effect.
    void
    deflate_reset(plain_mutex::unique_lock& lock) noexcept;

    // Compresses a part of the frame payload.
    void
    deflate_message_stream(plain_mutex::unique_lock& lock, chars_view data);

    // Completes this frame. This function flushes all pending output, removes
    // the final `00 00 FF FF`.
    void
    deflate_message_finish(plain_mutex::unique_lock& lock);

    // Returns the buffer where decompressed output is accumulated. Data are
    // appended to this buffer, which may be used while a message is being
    // decompressed. This function locks the internal inflating mutex with
    // `lock` and leaves it held after the call, so subsequent calls with the
    // same `lock` object are serialized with all other users of this function.
    linear_buffer&
    inflate_output_buffer(plain_mutex::unique_lock& lock) noexcept
      {
        lock.lock(this->m_inf_mtx);
        return this->m_inf_buf;
      }

    // Decompresses a part of the frame payload.
    void
    inflate_message_stream(plain_mutex::unique_lock& lock, chars_view data,
          uint32_t max_message_length);

    // Completes this frame. This function appends a final `00 00 FF FF`, flushes
    // all pending output.
    void
    inflate_message_finish(plain_mutex::unique_lock& lock);
  };

}  // namespace poseidon
#endif
