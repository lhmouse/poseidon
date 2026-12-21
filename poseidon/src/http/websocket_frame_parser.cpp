// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../http/websocket_frame_parser.hpp"
#include "../../http/http_request_headers.hpp"
#include "../../http/http_response_headers.hpp"
#include "../../http/http_header_parser.hpp"
#include "../../base/config_file.hpp"
#include "../../static/main_config.hpp"
#include "../../socket/enums.hpp"
#include "../../socket/abstract_socket.hpp"
#include "../../utils.hpp"
#define OPENSSL_API_COMPAT  0x10100000L
#include <openssl/sha.h>
#include <openssl/evp.h>
namespace poseidon {
namespace {

enum From : uint8_t
  {
    from_client = 0,
    from_server = 1,
  };

struct Sec_WebSocket
  {
    char key_str[25] = "";  // ceil(16 / 3) * 4 + 1
    char accept_str[29] = "";  // ceil(20 / 3) * 4 + 1

    void
    make_key_str(const void* self)
      {
        ::SHA_CTX ctx;
        ::SHA1_Init(&ctx);
        int64_t nonce[] = { ::getpid(), reinterpret_cast<intptr_t>(self) };
        ::SHA1_Update(&ctx, nonce, sizeof(nonce));
        uint8_t checksum[20];
        ::SHA1_Final(checksum, &ctx);
        ::EVP_EncodeBlock(reinterpret_cast<uint8_t*>(this->key_str), checksum, 16);
      }

    void
    make_accept_str()
      {
        ::SHA_CTX ctx;
        ::SHA1_Init(&ctx);
        ::SHA1_Update(&ctx, this->key_str, 24);
        ::SHA1_Update(&ctx, "258EAFA5-E914-47DA-95CA-C5AB0DC85B11", 36);
        uint8_t checksum[20];
        ::SHA1_Final(checksum, &ctx);
        ::EVP_EncodeBlock(reinterpret_cast<uint8_t*>(this->accept_str), checksum, 20);
      }
  };

struct PerMessage_Deflate
  {
    uint8_t compression_level = 0;
    bool server_no_context_takeover = false;
    uint8_t server_max_window_bits = 0;
    bool client_no_context_takeover = false;
    uint8_t client_max_window_bits = 0;

    bool
    use_hparser(HTTP_Header_Parser& hparser, From from, uint8_t req_compression_level)
      {
        if(this->compression_level != 0)
          return false;

        // Clear existent parameters. In case of errors, we return immediately.
        // PMCE is accepted only if all parameters are valid and accepted.
        // https://datatracker.ietf.org/doc/html/rfc7692
        this->server_no_context_takeover = false;
        this->server_max_window_bits = 0;
        this->client_no_context_takeover = false;
        this->client_max_window_bits = 0;

        if(req_compression_level == 0)
          return false;

        while(hparser.next_attribute())
          if(hparser.current_name() == "server_no_context_takeover") {
            // This attribute states that the server will not reuse a previous
            // LZ77 sliding window when compressing a message. Our server
            // honors it and echoes it back; our client ignores it, as keeping
            // the decompression context is always safe.
            if(!hparser.current_value().is_null())
              return false;

            this->server_no_context_takeover = true;
          }
          else if(hparser.current_name() == "client_no_context_takeover") {
            // This attribute states that the client will not reuse a previous
            // LZ77 sliding window when compressing a message. Our server
            // echoes it back; our client honors it by resetting its deflator.
            if(!hparser.current_value().is_null())
              return false;

            this->client_no_context_takeover = true;
          }
          else if(hparser.current_name() == "server_max_window_bits") {
            // This attribute specifies the maximum size of the LZ77 sliding
            // window that the server will use, in number of bits.
            if(!hparser.current_value().is_integer())
              return false;

            // zlib's compressor doesn't support a window of 8 bits, so an
            // offer that requires it cannot be satisfied and is declined as a
            // whole. If a server announces a window of 8 bits, however, the
            // client may decompress with 9 bits, which is always sufficient.
            int64_t value = hparser.current_value().as_integer();
            if((value == 8) && (from == from_server))
              value = 9;
            else if((value < 9) || (value > 15))
              return false;

            this->server_max_window_bits = static_cast<uint8_t>(value);
          }
          else if(hparser.current_name() == "client_max_window_bits") {
            // This attribute specifies the maximum size of the LZ77 sliding
            // window that the client will use, in number of bits. A client
            // offer may leave the value out to inform the server that it
            // supports this parameter.
            if((from == from_client) && hparser.current_value().is_null())
              continue;
            else if(!hparser.current_value().is_integer())
              return false;

            // zlib's compressor doesn't support a window of 8 bits, so a
            // response that requires it cannot be satisfied. If a client
            // announces a window of 8 bits, however, the server may respond
            // with 9 bits, which the client may then use to compress.
            int64_t value = hparser.current_value().as_integer();
            if((value == 8) && (from == from_client))
              value = 9;
            else if((value < 9) || (value > 15))
              return false;

            this->client_max_window_bits = static_cast<uint8_t>(value);
          }
          else
            return false;  // unknown attribute; fail.

        if(hparser.error())
          return false;

        // Accept PMCE now.
        this->compression_level = req_compression_level;
        return true;
      }
  };

struct Zero_Masking
  {
    uint8_t accepted = false;

    bool
    use_hparser(HTTP_Header_Parser& hparser)
      {
        if(this->accepted != false)
          return false;

        // The extension takes no attribute.
        if(hparser.next_attribute())
          return false;

        if(hparser.error())
          return false;

        // Accept zero-masking now.
        this->accepted = true;
        return true;
      }
  };

}  // namespace

WebSocket_Frame_Parser::
WebSocket_Frame_Parser()
  {
    auto conf_file = main_config.copy();
    this->m_default_compression_level = static_cast<uint8_t>(conf_file.get_integer_opt(
        &"network.http.default_compression_level", 0, 9).value_or(6));
    this->m_max_message_length = static_cast<uint64_t>(conf_file.get_integer_opt(
        &"network.http.max_websocket_message_length", 256, 16777216).value_or(1048576));
  }

WebSocket_Frame_Parser::
~WebSocket_Frame_Parser()
  {
  }

void
WebSocket_Frame_Parser::
next_frame() noexcept
  {
    this->m_header.clear();
    this->m_payload.clear();
    this->m_payload_rem = 0;
    this->m_error_desc = nullptr;
    this->m_wsf = wsf_p_opcode;
  }

void
WebSocket_Frame_Parser::
clear() noexcept
  {
    this->m_wshs = wshs_pending;
    this->m_pmce_compression_level = 0;
    this->m_pmce_sender_no_context_takeover = false;
    this->m_pmce_sender_window_bits = 0;
    this->m_pmce_receiver_window_bits = 0;
    this->m_ext_zero_masking = false;
    this->next_frame();
  }

void
WebSocket_Frame_Parser::
deallocate() noexcept
  {
    ::asteria::exchange(this->m_payload);
  }

void
WebSocket_Frame_Parser::
create_handshake_request(HTTP_Request_Headers& req)
  {
    if((this->m_wshs != wshs_pending) && (this->m_wshs != wshs_c_req_sent))
      POSEIDON_THROW((
          "Invalid call to `create_handshake_request()` (state `$1` not valid)"), this->m_wshs);

    // Compose the handshake request.
    req.method = http_method_GET;
    req.http_version = http_version_1_1;
    req.headers.emplace_back(&"Connection", &"Upgrade");
    req.headers.emplace_back(&"Upgrade", &"websocket");
    req.headers.emplace_back(&"Sec-WebSocket-Version", 13);

    Sec_WebSocket sec_ws;
    sec_ws.make_key_str(this);
    req.headers.emplace_back(&"Sec-WebSocket-Key", cow_string(sec_ws.key_str, 24));

    // Append extensions.
    if(this->m_default_compression_level != 0)
      req.headers.emplace_back(&"Sec-WebSocket-Extensions",
                               &"permessage-deflate; client_max_window_bits");

    req.headers.emplace_back(&"Sec-WebSocket-Extensions", &"zero-masking");

    // Await the response. This cannot fail, so `m_wsf` is not updated.
    this->m_wshs = wshs_c_req_sent;
  }

void
WebSocket_Frame_Parser::
accept_handshake_request(HTTP_Response_Headers& resp,
      const Abstract_Socket& socket, const HTTP_Request_Headers& req)
  {
    if(this->m_wshs != wshs_pending)
      POSEIDON_THROW((
          "Invalid call to `accept_handshake_request()` (state `$1` not valid)"), this->m_wshs);

    // Compose a default response; So in case of errors, we return immediately.
    resp.clear();
    resp.http_version = http_version_1_1;
    resp.status = http_status_bad_request;
    resp.headers.reserve(8);
    resp.headers.emplace_back(&"Connection", &"close");

    if(req.http_version < http_version_1_1)
      return;

    if(req.method == http_method_OPTIONS) {
      // Response with allowed methods and all CORS headers in RFC 6455.
      resp.status = http_status_no_content;
      resp.headers.clear();
      resp.headers.emplace_back(&"Allow", &"GET");
      resp.headers.emplace_back(&"Date", system_clock::now());
      resp.headers.emplace_back(&"Access-Control-Allow-Origin", &"*");
      resp.headers.emplace_back(&"Access-Control-Allow-Methods", &"GET");
      resp.headers.emplace_back(&"Access-Control-Allow-Headers",
                                &"Upgrade, Origin, Sec-WebSocket-Version, Sec-WebSocket-Key, "
                                 "Sec-WebSocket-Extensions, Sec-WebSocket-Protocol");
      return;
    }

    if(req.method != http_method_GET) {
      // The method MUST be GET.
      // Reference: https://datatracker.ietf.org/doc/html/rfc6455#section-4.2.1
      resp.status = http_status_method_not_allowed;
      resp.headers.emplace_back(&"Allow", &"GET");
      POSEIDON_LOG_ERROR(("WebSocket handshake method isn't GET; failing"));
      return;
    }

    this->m_wsf = wsf_error;
    this->m_error_desc = "handshake request invalid";

    // Parse request headers from the client.
    bool connection_upgrade = false;
    bool upgrade_websocket = false;
    bool websocket_version = false;
    Sec_WebSocket sec_ws;
    IP_Address_Class addr_cls = socket.remote_address().classify();
    PerMessage_Deflate pmce;
    Zero_Masking zme;

    HTTP_Header_Parser hparser;
    for(const auto& hr : req.headers)
      if(hr.first == "Connection") {
        // Connection: Upgrade
        hparser.reload(hr.second.as_string());
        while(hparser.next_element())
          if(hparser.current_name() == "close")
            return;
          else if(hparser.current_name() == "upgrade")
            connection_upgrade = true;

        if(hparser.error())
          return;
      }
      else if(hr.first == "Upgrade") {
        // Upgrade: websocket
        hparser.reload(hr.second.as_string());
        while(hparser.next_element())
          if(hparser.current_name() == "websocket")
            upgrade_websocket = true;

        if(hparser.error())
          return;
      }
      else if(hr.first == "Sec-WebSocket-Version") {
        // Sec-WebSocket-Version: 13
        if(hr.second.is_integer() && (hr.second.as_integer() == 13))
          websocket_version = true;
      }
      else if(hr.first == "Sec-WebSocket-Key") {
        // Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==
        if(hr.second.as_string_length() == 24)
          ::memcpy(sec_ws.key_str, hr.second.as_string_c_str(), 25);
      }
      else if(hr.first == "Sec-WebSocket-Extensions") {
        // Sec-WebSocket-Extensions: permessage-deflate; client_max_window_bits
        // The header field may appear multiple times, which is logically the
        // same as a single field containing all elements. Accept the first
        // acceptable offer, and ignore all others.
        // Reference: https://errata.rfc-editor.org/eid3433/
        hparser.reload(hr.second.as_string());
        while(hparser.next_element())
          if(hparser.current_name() == "permessage-deflate") {
            if(addr_cls != ip_address_loopback)
              pmce.use_hparser(hparser, from_client, this->m_default_compression_level);
          }
          else if(hparser.current_name() == "zero-masking") {
            if((addr_cls == ip_address_private) || (addr_cls == ip_address_loopback))
              zme.use_hparser(hparser);
          }

        if(hparser.error())
          return;
      }

    if(!connection_upgrade || !upgrade_websocket || !sec_ws.key_str[0])
      return;

    if(!websocket_version) {
      // Respond with `426 Upgrade Required`.
      // Reference: https://datatracker.ietf.org/doc/html/rfc6455#section-4.2.2
      resp.status = http_status_upgrade_required;
      resp.headers.emplace_back(&"Upgrade", &"websocket");
      resp.headers.emplace_back(&"Sec-WebSocket-Version", &"13");
      POSEIDON_LOG_ERROR(("WebSocket handshake request not valid; failing"));
      return;
    }

    // Compose the response.
    resp.status = http_status_switching_protocols;
    resp.headers.clear();
    resp.headers.emplace_back(&"Connection", &"Upgrade");
    resp.headers.emplace_back(&"Upgrade", &"websocket");
    resp.headers.emplace_back(&"Date", system_clock::now());
    resp.headers.emplace_back(&"Expires", &"0");

    sec_ws.make_accept_str();
    resp.headers.emplace_back(&"Sec-WebSocket-Accept", cow_string(sec_ws.accept_str, 28));

    if(pmce.compression_level != 0) {
      // Accept PMCE parameters from the client.
      this->m_pmce_compression_level = pmce.compression_level;
      this->m_pmce_sender_window_bits = 15;
      this->m_pmce_receiver_window_bits = 15;

      if(pmce.server_no_context_takeover)
        this->m_pmce_sender_no_context_takeover = true;

      if(pmce.server_max_window_bits != 0)
        this->m_pmce_sender_window_bits = pmce.server_max_window_bits;

      if(pmce.client_max_window_bits != 0)
        this->m_pmce_receiver_window_bits = pmce.client_max_window_bits;

      // Compose negotiation result. If `client_no_context_takeover` is specified,
      // it is echoed back to the client. If the client did not send
      // `server_max_window_bits`, then a default size of 15 is used, which is not
      // sent back, as the client will not accept it.
      tinyfmt_str pmce_fmt;
      pmce_fmt << "permessage-deflate";

      if(pmce.server_no_context_takeover)
        pmce_fmt << "; server_no_context_takeover";

      if(pmce.client_no_context_takeover)
        pmce_fmt << "; client_no_context_takeover";

      if(pmce.server_max_window_bits != 0)
        pmce_fmt << "; server_max_window_bits=" << pmce.server_max_window_bits;

      if(pmce.client_max_window_bits != 0)
        pmce_fmt << "; client_max_window_bits=" << pmce.client_max_window_bits;

      resp.headers.emplace_back(&"Sec-WebSocket-Extensions", pmce_fmt.extract_string());
    }

    if(zme.accepted) {
      // Accept zero-masking extension from the client.
      this->m_ext_zero_masking = true;

      resp.headers.emplace_back(&"Sec-WebSocket-Extensions", &"zero-masking");
    }

    // For the server, this connection has now been established.
    this->m_wshs = wshs_s_accepted;
    this->m_wsf = wsf_p_opcode;
    this->m_error_desc = nullptr;
  }

void
WebSocket_Frame_Parser::
accept_handshake_response(const HTTP_Response_Headers& resp)
  {
    if(this->m_wshs != wshs_c_req_sent)
      POSEIDON_THROW((
          "Invalid call to `accept_handshake_response()` (state `$1` not valid)"), this->m_wshs);

    // Set a default state, so in case of errors, we return immediately.
    this->m_wsf = wsf_error;
    this->m_error_desc = "handshake response not valid";

    if(resp.http_version < http_version_1_1)
      return;

    if(resp.status != http_status_switching_protocols)
      return;

    // Parse response headers from the server.
    bool connection_upgrade = false;
    bool upgrade_websocket = false;
    char sec_ws_accept_resp[29] = "";
    PerMessage_Deflate pmce;
    Zero_Masking zme;

    HTTP_Header_Parser hparser;
    for(const auto& hr : resp.headers)
      if(hr.first == "Connection") {
        // Connection: Upgrade
        hparser.reload(hr.second.as_string());
        while(hparser.next_element())
          if(hparser.current_name() == "close")
            return;
          else if(hparser.current_name() == "upgrade")
            connection_upgrade = true;

        if(hparser.error())
          return;
      }
      else if(hr.first == "Upgrade") {
        // Upgrade: websocket
        hparser.reload(hr.second.as_string());
        while(hparser.next_element())
          if(hparser.current_name() == "websocket")
            upgrade_websocket = true;

        if(hparser.error())
          return;
      }
      else if(hr.first == "Sec-WebSocket-Accept") {
        // Sec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=
        if(hr.second.as_string_length() == 28)
          ::memcpy(sec_ws_accept_resp, hr.second.as_string_c_str(), 29);
      }
      else if(hr.first == "Sec-WebSocket-Extensions") {
        // Sec-WebSocket-Extensions: permessage-deflate; client_max_window_bits
        // The header field may appear multiple times, which is logically the
        // same as a single field containing all elements. As we have requested
        // only PMCE and zero-masking, anything else would not have been offered
        // by us, and each extension must not be accepted more than once.
        // Reference: https://errata.rfc-editor.org/eid3433/
        hparser.reload(hr.second.as_string());
        while(hparser.next_element())
          if(hparser.current_name() == "permessage-deflate") {
            if(!pmce.use_hparser(hparser, from_server, this->m_default_compression_level))
              return;
          }
          else if(hparser.current_name() == "zero-masking") {
            if(!zme.use_hparser(hparser))
              return;
          }
          else
            return;  // unknown extension; fail.

        if(hparser.error())
          return;
      }

    if(!connection_upgrade || !upgrade_websocket || !sec_ws_accept_resp[0]) {
      // Don't send a closure notification.
      POSEIDON_LOG_ERROR(("WebSocket handshake response not valid"));
      return;
    }

    // Rebuild the handshake response and compare it.
    Sec_WebSocket sec_ws;
    sec_ws.make_key_str(this);
    sec_ws.make_accept_str();

    // In theory, the final base64-block of the key response contains two padding
    // bits which shouldn't be examined, should they?
    if(::memcmp(sec_ws.accept_str, sec_ws_accept_resp, 28) != 0)
      return;

    if(pmce.compression_level != 0) {
      // Accept PMCE parameters from the server.
      this->m_pmce_compression_level = pmce.compression_level;
      this->m_pmce_sender_window_bits = 15;
      this->m_pmce_receiver_window_bits = 15;

      if(pmce.client_no_context_takeover)
        this->m_pmce_sender_no_context_takeover = true;

      if(pmce.server_max_window_bits != 0)
        this->m_pmce_receiver_window_bits = pmce.server_max_window_bits;

      if(pmce.client_max_window_bits != 0)
        this->m_pmce_sender_window_bits = pmce.client_max_window_bits;
    }

    if(zme.accepted)
      this->m_ext_zero_masking = true;

    // For the client, this connection has now been established.
    this->m_wshs = wshs_c_accepted;
    this->m_wsf = wsf_p_opcode;
    this->m_error_desc = nullptr;
  }

void
WebSocket_Frame_Parser::
parse_frame_header_from_stream(linear_buffer& data)
  {
    if((this->m_wshs != wshs_s_accepted) && (this->m_wshs != wshs_c_accepted))
      POSEIDON_THROW((
          "WebSocket connection not established (state `$1` not valid)"), this->m_wshs);

    switch(this->m_wsf) {
      case wsf_payload_done:
      case wsf_error:
        return;

      case wsf_p_opcode: {
        char bytes[2];
        if(data.peekn(bytes, 2) != 2)
          return;

        data.discard(2);
        uint32_t mask_len_rsv_opcode = ::asteria::load_le<uint16_t>(bytes);
        this->m_header.opcode = static_cast<WS_Opcode>(mask_len_rsv_opcode & 15);
        this->m_header.rsv3 = mask_len_rsv_opcode >> 4 & 1;
        this->m_header.rsv2 = mask_len_rsv_opcode >> 5 & 1;
        this->m_header.rsv1 = mask_len_rsv_opcode >> 6 & 1;
        this->m_header.fin = mask_len_rsv_opcode >> 7 & 1;
        this->m_header.padding_1 = mask_len_rsv_opcode >> 8 & 127;
        this->m_header.masked = mask_len_rsv_opcode >> 15 & 1;
        this->m_header.masking_key = 0;
        ::std::atomic_signal_fence(::std::memory_order_acq_rel);  // workaround for optimizer bug

        if((this->m_wshs == wshs_s_accepted) && (this->m_header.masked == 0)) {
          // RFC 6455 states that clients must masked all frames. It also
          // requires that servers must not masked frames, but we'd be
          // permissive about unnecessary masking.
          this->m_wsf = wsf_error;
          this->m_error_desc = "clients must mask frames to servers";
          return;
        }

        if(is_none_of(this->m_header.opcode, { ws_opcode_CONTINUATION, ws_opcode_TEXT,
                                               ws_opcode_BINARY, ws_opcode_CLOSE,
                                               ws_opcode_PING, ws_opcode_PONG })) {
          // Reject this frame with an unknown opcode.
          this->m_wsf = wsf_error;
          this->m_error_desc = "unknown opcode";
          return;
        }

        if(this->m_header.rsv1
            && !(is_any_of(this->m_header.opcode, { ws_opcode_TEXT, ws_opcode_BINARY })
                 && (this->m_pmce_compression_level != 0))) {
          // Compression is not allowed.
          this->m_wsf = wsf_error;
          this->m_error_desc = "invalid RSV1 bit in data frame";
          return;
        }

        if(this->m_header.rsv2) {
          // RSV2 is reserved for future use.
          this->m_wsf = wsf_error;
          this->m_error_desc = "invalid RSV2 bit in data frame";
          return;
        }

        if(this->m_header.rsv3) {
          // RSV3 is reserved for future use.
          this->m_wsf = wsf_error;
          this->m_error_desc = "invalid RSV3 bit in data frame";
          return;
        }

        if((this->m_header.opcode >= ws_opcode_CLOSE) && (this->m_header.padding_1 > 125)) {
          // RFC 6455
          // 5.5. Control Frames
          // All control frames MUST have a payload length of 125 bytes or less
          // and ...
          this->m_wsf = wsf_error;
          this->m_error_desc = "control frame length not valid";
          return;
        }

        if((this->m_header.opcode >= ws_opcode_CLOSE) && !this->m_header.fin) {
          // ... MUST NOT be fragmented.
          this->m_wsf = wsf_error;
          this->m_error_desc = "control frame not fragmentable";
          return;
        }
      }

      this->m_wsf = wsf_p_length;  // fallthrough
      case wsf_p_length: {
        if(this->m_header.padding_1 <= 125) {
          // one-byte length
          this->m_header.payload_len = this->m_header.padding_1;
          this->m_payload_rem = this->m_header.payload_len;
        }
        else if(this->m_header.padding_1 == 126) {
          // two-byte length
          char bytes[2];
          if(data.peekn(bytes, 2) != 2)
            return;

          data.discard(2);
          this->m_header.payload_len = ::asteria::load_be<uint16_t>(bytes);
          this->m_payload_rem = this->m_header.payload_len;
        }
        else {
          // eight-byte length
          char bytes[8];
          if(data.peekn(bytes, 8) != 8)
            return;

          data.discard(8);
          this->m_header.payload_len = ::asteria::load_be<uint64_t>(bytes);
          this->m_payload_rem = this->m_header.payload_len;
        }
      }

      this->m_wsf = wsf_p_masking_key;  // fallthrough
      case wsf_p_masking_key: {
        if(this->m_header.masked) {
          // four-byte masking key
          char bytes[4];
          if(data.peekn(bytes, 4) != 4)
            return;

          data.discard(4);
          ::memcpy(&(this->m_header.masking_key), bytes, 4);
        }
      }

      this->m_wsf = wsf_header_done;  // fallthrough
      case wsf_header_done:
        break;
    }

    ASTERIA_ASSERT(this->m_wsf >= wsf_header_done);
  }

void
WebSocket_Frame_Parser::
parse_frame_payload_from_stream(linear_buffer& data)
  {
    if((this->m_wshs != wshs_s_accepted) && (this->m_wshs != wshs_c_accepted))
      POSEIDON_THROW((
          "WebSocket connection not established (state `$1` not valid)"), this->m_wshs);

    if(this->m_wsf >= wsf_payload_done)
      return;

    if(this->m_wsf != wsf_header_done)
      POSEIDON_THROW((
          "WebSocket header not parsed yet (state `$1` not valid)"), this->m_wshs);

    size_t navail = clamp_cast<size_t>(data.size(), 0, this->m_payload_rem);
    if(navail != 0) {
      // Move the (maybe partial) payload from `data` into `m_payload`. If the
      // payload has been masked, unmask it first.
      if(this->m_payload.size() + navail > this->m_max_message_length)
        POSEIDON_THROW((
            "WebSocket message length limit exceeded: `$1` > `$2`"),
            this->m_payload.size() + navail, this->m_max_message_length);

      if(this->m_header.masking_key != 0)
        this->m_header.mask_payload(data.mut_data(), navail);

      this->m_payload.putn(data.data(), navail);
      ASTERIA_ASSERT(navail <= data.size());
      data.discard(navail);
      this->m_payload_rem -= navail;
    }

    if(this->m_payload_rem != 0)
      return;

    this->m_wsf = wsf_payload_done;
  }

}  // namespace
