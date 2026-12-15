// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../socket/https_client_session.hpp"
#include "../../utils.hpp"
namespace poseidon {

HTTPS_Client_Session::
HTTPS_Client_Session(const cow_string& default_host_name, uint16_t default_host_port)
  :
    m_default_host_name(default_host_name), m_default_host_port(default_host_port)
  {
  }

HTTPS_Client_Session::
~HTTPS_Client_Session()
  {
  }

void
HTTPS_Client_Session::
do_on_ssl_stream(linear_buffer& data, bool eof)
  {
    if(this->m_upgrade_ack.load()) {
      this->do_on_https_upgraded_stream(data, eof);
      return;
    }

    for(;;) {
      // If something has gone wrong, ignore further incoming data.
      if(this->m_resp_parser.error()) {
        data.clear();
        return;
      }

      auto& resp = this->m_resp_parser.mut_headers();
      auto& content = this->m_resp_parser.mut_content();

      if(!this->m_resp_parser.headers_complete()) {
        HTTP_Method method = http_method_null;
        Mutex::unique_lock pipeline_lock(this->m_pipeline_mutex);
        this->m_pipeline.peekn(reinterpret_cast<char*>(&method), sizeof(method));
        pipeline_lock.unlock();
        this->m_resp_parser.parse_headers_from_stream(method, data, eof);

        if(this->m_resp_parser.error()) {
          data.clear();
          this->quick_shut_down();
          return;
        }

        if(!this->m_resp_parser.headers_complete())
          return;

        // Check headers.
        this->do_on_https_response_headers(method, resp);

        if((resp.status == 101) || !((resp.status >= 100) && (resp.status <= 199))) {
          // Pop a request and check whether the connection has switched to
          // another protocol.
          pipeline_lock.lock(this->m_pipeline_mutex);
          if(((method == http_method_CONNECT) && (resp.status >= 200) && (resp.status <= 299))
              || (resp.status == 101)) {  // switching protocols
            ::asteria::exchange(this->m_pipeline);
            pipeline_lock.unlock();

            // The message is complete now.
            this->m_upgrade_ack.store(true);
            resp.no_content = true;
            this->do_on_https_response_finish(move(resp), move(content));

            this->m_resp_parser.deallocate();
            this->do_on_https_upgraded_stream(data, eof);
            return;
          }

          this->m_pipeline.discard(sizeof(method));
        }
      }

      if(!this->m_resp_parser.content_complete()) {
        this->m_resp_parser.parse_content_from_stream(data, eof);

        if(this->m_resp_parser.error()) {
          data.clear();
          this->quick_shut_down();
          return;
        }

        this->do_on_https_response_content_stream(content);

        if(!this->m_resp_parser.content_complete())
          return;

        // The message is complete now.
        bool connection_close = resp.close_after_content;
        this->do_on_https_response_finish(move(resp), move(content));
        if(connection_close)
          this->ssl_shut_down();
      }

      this->m_resp_parser.next_message();
      POSEIDON_LOG_TRACE(("HTTP parser done: data.size = $1, eof = $2"), data.size(), eof);
    }
  }

void
HTTPS_Client_Session::
do_append_host_header(HTTP_Request_Headers& req)
  {
    if(req.is_absolute || this->m_default_host_name.empty())
      return;

    tinyfmt_str fmt;
    if(this->m_default_host_name.find(':') != this->m_default_host_name.npos)
      fmt << '[' << this->m_default_host_name << ']';
    else
      fmt << this->m_default_host_name;

    uint16_t actual_port = this->remote_address().port();
    if(actual_port == 0)
      actual_port = this->m_default_host_port;

    if((actual_port != 0) && (actual_port != 443))
      fmt << ':' << actual_port;

    req.headers.emplace_back(&"Host", fmt.extract_string());
  }

void
HTTPS_Client_Session::
do_on_https_response_headers(HTTP_Method method, HTTP_Response_Headers& resp)
  {
    POSEIDON_LOG_DEBUG((
        "HTTP client received response for method $3: $4 $5",
        "[HTTP client session `$1` (class `$2`)]"),
        this, typeid(*this), method, resp.status, resp.reason);
  }

void
HTTPS_Client_Session::
do_on_https_response_content_stream(linear_buffer& data)
  {
    // Leave `data` alone for consumption by `do_on_https_response_finish()`,
    // but perform some security checks, so we won't be affected by compromised
    // 3rd-party servers.
    if(data.size() > this->m_resp_parser.max_content_length())
      POSEIDON_THROW((
          "HTTP response content too large: `$3` > `$4`",
          "[HTTP client session `$1` (class `$2`)]"),
          this, typeid(*this), data.size(), this->m_resp_parser.max_content_length());
  }

__attribute__((__noreturn__))
void
HTTPS_Client_Session::
do_on_https_upgraded_stream(linear_buffer& data, bool eof)
  {
    POSEIDON_THROW((
        "`do_on_https_upgraded_stream()` not implemented: data.size `$3`, eof `$4`",
        "[HTTP client session `$1` (class `$2`)]"),
        this, typeid(*this), data.size(), eof);
  }

bool
HTTPS_Client_Session::
https_request(HTTP_Request_Headers& req, chars_view data)
  {
    if(this->m_upgrade_ack.load())
      POSEIDON_THROW((
          "HTTP connection switched to another protocol",
          "[HTTP client session `$1` (class `$2`)]"),
          this, typeid(*this));

    bool has_host = false;

    // Erase `Transfer-Encoding:` and `Content-Length:` headers, if any. Check
    // whether `Host:` has been set.
    for(size_t index = 0;  index != req.headers.size();  index ++)
      if(req.headers[index].first == "Transfer-Encoding")
        req.headers.erase(index --, 1);
      else if(req.headers[index].first == "Content-Length")
        req.headers.erase(index --, 1);
      else if(!req.is_absolute && (req.headers[index].first == "Host"))
        has_host = true;

    // Ensure `Host:` is set, as per HTTP/1.1.
    if(!req.is_absolute && !has_host)
      this->do_append_host_header(req);

    // For a request, lack of `Content-Length:` means there's no message body.
    // When a message body is given, do set it.
    if(data.n != 0)
      req.headers.emplace_back(&"Content-Length", static_cast<int64_t>(data.n));

    tinyfmt_ln fmt;
    req.encode(fmt);
    fmt.putn(data.p, data.n);

    Mutex::unique_lock pipeline_lock(this->m_pipeline_mutex);
    this->m_pipeline.putn(reinterpret_cast<const char*>(&(req.method)), sizeof(req.method));
    bool sent = this->ssl_send(fmt);
    pipeline_lock.unlock();

    // The return value indicates whether no error has occurred. There is no
    // guarantee that data will eventually arrive, due to network flapping.
    return sent;
  }

bool
HTTPS_Client_Session::
https_chunked_request_start(HTTP_Request_Headers& req)
  {
    if(this->m_upgrade_ack.load())
      POSEIDON_THROW((
          "HTTP connection switched to another protocol",
          "[HTTP client session `$1` (class `$2`)]"),
          this, typeid(*this));

    bool has_host = false;

    // Erase `Transfer-Encoding:` and `Content-Length:` headers, if any. Sending
    // both would allow request smuggling.
    for(size_t index = 0;  index != req.headers.size();  index ++)
      if(req.headers[index].first == "Transfer-Encoding")
        req.headers.erase(index --, 1);
      else if(req.headers[index].first == "Content-Length")
        req.headers.erase(index --, 1);
      else if(!req.is_absolute && (req.headers[index].first == "Host"))
        has_host = true;

    // Ensure `Host:` is set, as per HTTP/1.1.
    if(!req.is_absolute && !has_host)
      this->do_append_host_header(req);

    // Write a chunked header.
    req.headers.emplace_back(&"Transfer-Encoding", &"chunked");

    tinyfmt_ln fmt;
    req.encode(fmt);

    Mutex::unique_lock pipeline_lock(this->m_pipeline_mutex);
    this->m_pipeline.putn(reinterpret_cast<const char*>(&(req.method)), sizeof(req.method));
    return this->ssl_send(fmt);
  }

bool
HTTPS_Client_Session::
https_chunked_request_send(chars_view data)
  {
    if(this->m_upgrade_ack.load())
      POSEIDON_THROW((
          "HTTP connection switched to another protocol",
          "[HTTP client session `$1` (class `$2`)]"),
          this, typeid(*this));

    // Ignore empty chunks, which would mark the end of the content.
    if(data.n == 0)
      return this->ssl_send("");

    // Compose a chunk and send it as a whole. The length of this chunk is
    // written as a hexadecimal integer without the `0x` prefix.
    tinyfmt_ln fmt;
    ::asteria::ascii_numput nump;
    nump.put_XU(data.n);
    fmt.putn(nump.data() + 2, nump.size() - 2);
    fmt << "\r\n";
    fmt.putn(data.p, data.n);
    fmt << "\r\n";

    return this->ssl_send(fmt);
  }

bool
HTTPS_Client_Session::
https_chunked_request_finish(HTTP_Request_Headers& /*req*/)
  {
    if(this->m_upgrade_ack.load())
      POSEIDON_THROW((
          "HTTP connection switched to another protocol",
          "[HTTP client session `$1` (class `$2`)]"),
          this, typeid(*this));

    // Send an empty chunk trailer.
    bool sent = this->ssl_send("0\r\n\r\n");

    // The return value indicates whether no error has occurred. There is no
    // guarantee that data will eventually arrive, due to network flapping.
    return sent;
  }

}  // namespace poseidon
