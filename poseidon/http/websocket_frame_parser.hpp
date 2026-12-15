// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_HTTP_WEBSOCKET_FRAME_PARSER_
#define POSEIDON_HTTP_WEBSOCKET_FRAME_PARSER_

#include "../fwd.hpp"
#include "websocket_frame_header.hpp"
namespace poseidon {

class WebSocket_Frame_Parser
  {
  private:
    WebSocket_Frame_Header m_header;
    linear_buffer m_payload;
    uint64_t m_payload_rem = 0;
    const char* m_error_desc = nullptr;

    enum WSHS_State : uint8_t
      {
        wshs_pending     = 0,
        wshs_c_req_sent  = 1,
        wshs_s_accepted  = 2,
        wshs_c_accepted  = 3,
      };

    enum WSF_State : uint8_t
      {
        wsf_p_opcode       = 0,
        wsf_p_length       = 1,
        wsf_p_masking_key  = 2,
        wsf_header_done    = 3,
        wsf_payload_done   = 4,
        wsf_error          = 9,
      };

    WSHS_State m_wshs = wshs_pending;
    WSF_State m_wsf = wsf_p_opcode;
    uint8_t m_default_compression_level = 0;
    uint8_t m_pmce_compression_level = 0;
    bool m_pmce_sender_no_context_takeover = false;
    uint8_t m_pmce_sender_window_bits = 0;
    uint8_t m_pmce_receiver_window_bits = 0;
    bool m_ext_zero_masking = false;
    uint64_t m_max_message_length = 0;

  public:
    // Constructs a parser for incoming frames.
    WebSocket_Frame_Parser();

  public:
    WebSocket_Frame_Parser(const WebSocket_Frame_Parser&) = delete;
    WebSocket_Frame_Parser& operator=(const WebSocket_Frame_Parser&) & = delete;
    ~WebSocket_Frame_Parser();

    // Returns the compression level to be applied to messages, which is read from
    // `network.http.default_compression_level` when the parser is constructed.
    // This value is in the range `[0,9]`, where zero means that the
    // permessage-deflate extension is turned off and shall not be negotiated in
    // a handshake.
    uint8_t
    default_compression_level() const noexcept
      {
        return this->m_default_compression_level;
      }

    // Returns the maximum number of bytes that the total (unfragmented) payload
    // of an incoming message is allowed to contain, which is read from
    // `network.http.max_websocket_message_length` when the parser is
    // constructed. Larger messages are rejected.
    uint64_t
    max_message_length() const noexcept
      {
        return this->m_max_message_length;
      }

    // Returns `true` if an error has occurred.
    bool
    error() const noexcept
      {
        return this->m_wsf == wsf_error;
      }

    // Returns a human-readable description of the error, or `"success"` if no
    // error has occurred.
    const char*
    description() const noexcept
      {
        return this->m_error_desc ? this->m_error_desc : "success";
      }

    // Returns `true` if the handshake has completed and this parser operates as
    // a client.
    bool
    is_client_mode() const noexcept
      {
        return this->m_wshs == wshs_c_accepted;
      }

    // Returns `true` if the handshake has completed and this parser operates as
    // a server.
    bool
    is_server_mode() const noexcept
      {
        return this->m_wshs == wshs_s_accepted;
      }

    // Returns the compression level agreed upon in the permessage-deflate
    // extension, or zero if PMCE is not active.
    uint8_t
    pmce_compression_level() const noexcept
      {
        return this->m_pmce_compression_level;
      }

    // Returns `true` if this endpoint's deflator shall not reuse its LZ77
    // sliding window across messages, as negotiated by the permessage-deflate
    // extension.
    bool
    pmce_sender_no_context_takeover() const noexcept
      {
        return this->m_pmce_sender_no_context_takeover;
      }

    // Returns the LZ77 sliding window size of this endpoint's deflator in bits,
    // or zero if PMCE is not active.
    uint8_t
    pmce_sender_window_bits() const noexcept
      {
        return this->m_pmce_sender_window_bits;
      }

    // Returns the LZ77 sliding window size of this endpoint's inflator in bits,
    // or zero if PMCE is not active.
    uint8_t
    pmce_receiver_window_bits() const noexcept
      {
        return this->m_pmce_receiver_window_bits;
      }

    // Returns whether the masking key should always be zero.
    bool
    ext_zero_masking() const noexcept
      {
        return this->m_ext_zero_masking;
      }

    // Clears the current complete frame, so the parser can start the next one.
    void
    next_frame() noexcept;

    // Clears all fields. This function shall not be called unless the parser is
    // to be reused for another stream.
    void
    clear() noexcept;

    // Deallocates dynamic memory, if any.
    void
    deallocate() noexcept;

    // Creates a WebSocket handshake request from a client. The user should set
    // `req.host` and `req.port` before the call, and may also set `req.wire_path`
    // and `req.wire_query` or append new headers to `req.headers`. After this
    // function returns, `req` shall be sent to a WebSocket server without a
    // request body. This function requests PMCE unless compression is disabled
    // by configuration, and always offers the `zero-masking` extension.
    void
    create_handshake_request(HTTP_Request_Headers& req);

    // Accepts a WebSocket handshake request from a client, and composes a
    // corresponding response from the server. The response headers shall be sent
    // back to the WebSocket client verbatim, without a response body.
    // This function enables PMCE for a supported offer unless compression is
    // disabled by configuration or the remote address of `socket` is a loopback
    // address. It also accepts the `zero-masking` extension for private or
    // loopback connections.
    // This function doesn't report errors directly. After this function returns,
    // if `resp.status` equals `101`, a WebSocket connection will have been
    // established. Otherwise, the handshake will have failed and the connection
    // should be closed after the response message.
    void
    accept_handshake_request(HTTP_Response_Headers& resp,
          const Abstract_Socket& socket, const HTTP_Request_Headers& req);

    // Accepts a WebSocket handshake response from the server. On failure,
    // `error()` returns true and the connection is not established.
    void
    accept_handshake_response(const HTTP_Response_Headers& resp);

    // Parses the header of a WebSocket frame. `data` may be consumed partially,
    // and must be preserved between calls. If `frame_header_complete()` returns
    // `true` before the call, this function does nothing.
    void
    parse_frame_header_from_stream(linear_buffer& data);

    // Returns `true` if the frame header has been parsed completely.
    bool
    frame_header_complete() const noexcept
      {
        return this->m_wsf >= wsf_header_done;
      }

    // Returns the frame header parsed so far. Its fields are filled in as more
    // data arrive, so it may be used before `frame_header_complete()` returns
    // `true`.
    const WebSocket_Frame_Header&
    frame_header() const noexcept
      {
        return this->m_header;
      }

    // Returns a mutable reference to the parsed frame header.
    WebSocket_Frame_Header&
    mut_frame_header() noexcept
      {
        return this->m_header;
      }

    // Parses the payload of a frame. `data` may be consumed partially, and must
    // be preserved between calls. If `frame_payload_complete()` returns `true`
    // before the call, this function does nothing.
    void
    parse_frame_payload_from_stream(linear_buffer& data);

    // Returns `true` if the frame payload has been parsed completely.
    bool
    frame_payload_complete() const noexcept
      {
        return this->m_wsf >= wsf_payload_done;
      }

    // Returns the frame payload parsed so far. Data are appended to this buffer
    // as they arrive, so it may be used before `frame_payload_complete()` returns
    // `true`. If the frame has been masked, this buffer contains unmasked data.
    const linear_buffer&
    frame_payload() const noexcept
      {
        return this->m_payload;
      }

    // Returns a mutable reference to the parsed frame payload.
    linear_buffer&
    mut_frame_payload() noexcept
      {
        return this->m_payload;
      }
  };

}  // namespace poseidon
#endif
