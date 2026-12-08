// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../http/http_request_parser.hpp"
#include "../../base/config_file.hpp"
#include "../../static/main_config.hpp"
#include "../../utils.hpp"
namespace poseidon {

POSEIDON_VISIBILITY_HIDDEN
const ::llhttp_settings_t
HTTP_Request_Parser::s_llhttp_settings =
#define this   static_cast<HTTP_Request_Parser*>(ps->data)
  {
    // on_message_begin
    nullptr,

    // on_protocol
    nullptr,

    // on_url
    +[](::llhttp_t* ps, const char* str, size_t len) -> int
      {
        if(this->m_header_size + len > this->m_max_header_length)
          POSEIDON_THROW((
              "HTTP header length limit exceeded: `$1` > `$2`"),
              this->m_header_size + len, this->m_max_header_length);

        this->m_stash.append(str, len);
        this->m_header_size += static_cast<uint32_t>(len);
        return 0;
      },

    // on_status
    nullptr,

    // on_method
    nullptr,

    // on_version
    nullptr,

    // on_header_field
    +[](::llhttp_t* ps, const char* str, size_t len) -> int
      {
        if(this->m_hreq >= hreq_headers_done)  // chunk trailer
          return 0;

        if(this->m_header_size + len > this->m_max_header_length)
          POSEIDON_THROW((
              "HTTP header length limit exceeded: `$1` > `$2`"),
              this->m_header_size + len, this->m_max_header_length);

        this->m_stash.append(str, len);
        this->m_header_size += static_cast<uint32_t>(len);
        return 0;
      },

    // on_header_value
    +[](::llhttp_t* ps, const char* str, size_t len) -> int
      {
        if(this->m_hreq >= hreq_headers_done)  // chunk trailer
          return 0;

        if(this->m_header_size + len > this->m_max_header_length)
          POSEIDON_THROW((
              "HTTP header length limit exceeded: `$1` > `$2`"),
              this->m_header_size + len, this->m_max_header_length);

        this->m_stash.append(str, len);
        this->m_header_size += static_cast<uint32_t>(len);
        return 0;
      },

    // on_chunk_extension_name
    nullptr,

    // on_chunk_extension_value
    nullptr,

    // on_headers_complete
    +[](::llhttp_t* ps) -> int
      {
        if(this->m_hreq >= hreq_headers_done)  // chunk trailer
          return 0;

        if(!::llhttp_should_keep_alive(ps))
          this->m_headers.close_after_content = true;

        this->m_hreq = hreq_headers_done;
        this->m_stash.clear();
        return HPE_PAUSED;
      },

    // on_body
    +[](::llhttp_t* ps, const char* str, size_t len) -> int
      {
        if(is_any_of(ps->method, { HTTP_GET, HTTP_HEAD, HTTP_DELETE, HTTP_CONNECT }))
          return 0;  // ignore

        if(this->m_content.size() + len > this->m_max_content_length)
          POSEIDON_THROW((
              "HTTP content length limit exceeded: `$1` > `$2`"),
              this->m_content.size() + len, this->m_max_content_length);

        this->m_content.putn(str, len);
        return 0;
      },

    // on_message_complete
    +[](::llhttp_t* ps) -> int
      {
        this->m_hreq = hreq_content_done;
        return HPE_PAUSED;
      },

    // on_protocol_complete
    nullptr,

    // on_url_complete
    +[](::llhttp_t* ps) -> int
      {
        Network_Reference ref;

        if(this->m_headers.method == http_method_CONNECT) {
          // When using CONNECT, the request URI must be a host with an explicit
          // port, and nothing else.
          if(parse_network_reference(ref, this->m_stash) != this->m_stash.size())
            return -1;  // fail

          if((ref.host.n == 0) || (ref.port.n == 0)
              || (ref.path.n != 0) || (ref.query.n != 0) || (ref.fragment.n != 0))
            return -1;  // fail

          this->m_headers.raw_host.assign(ref.host.p, ref.host.n);
          this->m_headers.port = ref.port_num;
          this->m_headers.is_absolute = true;
          this->m_headers.host_set = true;
        }
        else if((this->m_headers.method == http_method_OPTIONS) && (this->m_stash == "*")) {
          // This is for OPTIONS.
          this->m_headers.raw_path = &"*";
        }
        else {
          // A request target which begins with a scheme is in absolute-form;
          // otherwise it is in origin-form. Do not search for `://` anywhere
          // else, as it may also appear in a path or a query string.
          size_t pos = this->m_stash.find_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+.-");
          if((pos != this->m_stash.npos) && this->m_stash.substr_equals(pos, 3, "://")) {
            // An explicit scheme indicates a proxy request.
            if(::asteria::ascii_ci_equal(this->m_stash.data(), pos, "http", 4)) {
              this->m_headers.is_ssl = false;
              this->m_stash.erase(0, pos + 3);
            }
            else if(::asteria::ascii_ci_equal(this->m_stash.data(), pos, "https", 5)) {
              this->m_headers.is_ssl = true;
              this->m_stash.erase(0, pos + 3);
            }
            else
              return -1;  // fail

            pos = this->m_stash.find_of("@/");
            if((pos != this->m_stash.npos) && (this->m_stash[pos] == '@')) {
              this->m_headers.raw_userinfo.assign(this->m_stash, 0, pos);
              this->m_stash.erase(0, pos + 1);
            }

            if(parse_network_reference(ref, this->m_stash) != this->m_stash.size())
              return -1;  // fail

            this->m_headers.raw_host.assign(ref.host.p, ref.host.n);
            this->m_headers.is_absolute = true;
            this->m_headers.host_set = true;

            if(ref.port.n != 0)
              this->m_headers.port = ref.port_num;
            else
              this->m_headers.port = static_cast<uint16_t>(this->m_headers.is_ssl ? 443 : 80);

            if(ref.path.n != 0)
              this->m_headers.raw_path.assign(ref.path.p, ref.path.n);
            else
              this->m_headers.raw_path = &"/";
          }
          else {
            // This is a request for the origin server. The path must be absolute.
            if(this->m_stash[0] != '/')
              return -1;  // fail

            this->m_stash.insert(0, "a");  // placeholder

            if(parse_network_reference(ref, this->m_stash) != this->m_stash.size())
              return -1;  // fail

            this->m_headers.raw_path.assign(ref.path.p, ref.path.n);
          }

          if(ref.query.n != 0)
            this->m_headers.raw_query.assign(ref.query.p, ref.query.n);
        }

        this->m_stash.clear();
        return 0;
      },

    // on_status_complete
    nullptr,

    // on_method_complete
    +[](::llhttp_t* ps) -> int
      {
        switch(ps->method) {
#define do_set_method_from_llhttp_(n,m,s)  \
          case n:  \
            this->m_headers.method = http_method_##m;  \
            return 0;  // end of macro

            HTTP_METHOD_MAP(do_set_method_from_llhttp_)

          default:
            return -1;
        }
      },

    // on_version_complete
    +[](::llhttp_t* ps) -> int
      {
        this->m_headers.http_version = static_cast<HTTP_Version>(ps->http_major * 100 + ps->http_minor);
        return 0;
      },

    // on_header_field_complete
    +[](::llhttp_t* ps) -> int
      {
        if(this->m_hreq >= hreq_headers_done)  // chunk trailer
          return 0;

        this->m_headers.headers.emplace_back(move(this->m_stash), &"");
        this->m_stash.clear();
        return 0;
      },

    // on_header_value_complete
    +[](::llhttp_t* ps) -> int
      {
        if(this->m_hreq >= hreq_headers_done)  // chunk trailer
          return 0;

        if(!this->m_headers.is_absolute && (this->m_headers.headers.back().first == "Host")) {
          // For an origin-form request, the host name is specified by a
          // `Host:` header. Multiple `Host:` headers are not allowed.
          if(this->m_headers.host_set)
            return -1;

          Network_Reference ref;
          if(parse_network_reference(ref, this->m_stash) != this->m_stash.size())
            return -1;

          if((ref.path.n != 0) || (ref.query.n != 0) || (ref.fragment.n != 0))
            return -1;

          this->m_headers.raw_host.assign(ref.host.p, ref.host.n);
          this->m_headers.port = ref.port_num;
          this->m_headers.host_set = true;
        }

        this->m_headers.headers.mut_back().second = move(this->m_stash);
        this->m_stash.clear();
        this->m_header_size += 32;
        return 0;
      },

    // on_chunk_extension_name_complete
    nullptr,

    // on_chunk_extension_value_complete
    nullptr,

    // on_chunk_header
    nullptr,

    // on_chunk_complete
    nullptr,

    // on_reset
    nullptr,
  };
#undef this

HTTP_Request_Parser::
HTTP_Request_Parser()
  {
    ::llhttp_init(&(this->m_llhttp_parser), HTTP_REQUEST, &s_llhttp_settings);
    this->m_llhttp_parser.data = this;

    auto conf_file = main_config.copy();
    this->m_default_compression_level = static_cast<int>(conf_file.get_integer_opt(
        &"network.http.default_compression_level", 0, 9).value_or(6));
    this->m_max_header_length = static_cast<uint32_t>(conf_file.get_integer_opt(
        &"network.http.max_header_length", 256, 16777216).value_or(262144));
    this->m_max_content_length = static_cast<uint32_t>(conf_file.get_integer_opt(
        &"network.http.max_request_content_length", 256, 16777216).value_or(1048576));
  }

HTTP_Request_Parser::
~HTTP_Request_Parser()
  {
  }

HTTP_Status
HTTP_Request_Parser::
status_from_error() const noexcept
  {
    switch(this->m_llhttp_parser.error) {
      case HPE_OK:
      case HPE_PAUSED:
        return http_status_ok;

      case HPE_INVALID_VERSION:
        return http_status_http_version_not_supported;

      case HPE_INVALID_METHOD:
      case HPE_CB_METHOD_COMPLETE:
        return http_status_not_implemented;

      default:
        return http_status_bad_request;
    }
  }

void
HTTP_Request_Parser::
next_message() noexcept
  {
    this->m_headers.clear();
    this->m_content.clear();
    this->m_stash.clear();
    this->m_header_size = 0;
    this->m_hreq = hreq_new;
  }

void
HTTP_Request_Parser::
clear() noexcept
  {
    ::llhttp_reset(&(this->m_llhttp_parser));
    this->next_message();
  }

void
HTTP_Request_Parser::
deallocate() noexcept
  {
    ::asteria::exchange(this->m_headers.raw_host);
    ::asteria::exchange(this->m_headers.raw_userinfo);
    ::asteria::exchange(this->m_headers.raw_path);
    ::asteria::exchange(this->m_headers.raw_query);
    ::asteria::exchange(this->m_headers.headers);
    ::asteria::exchange(this->m_content);
    ::asteria::exchange(this->m_stash);
  }

void
HTTP_Request_Parser::
parse_headers_from_stream(linear_buffer& data, bool eof)
  {
    if(this->m_hreq >= hreq_headers_done)
      return;

    this->m_llhttp_parser.error_pos = nullptr;
    ::llhttp_errno_t err = ::llhttp_execute(&(this->m_llhttp_parser), data.data(), data.size());

    // If `err` is `HPE_PAUSED` or `HPE_PAUSED_UPGRADE`, we should consume parsed
    // bytes; otherwise it means either all bytes have been consumed or there is
    // an error, and we discard all input data.
    if(is_any_of(err, { HPE_PAUSED, HPE_PAUSED_UPGRADE }))
      data.discard(static_cast<size_t>(this->m_llhttp_parser.error_pos - data.data()));
    else
      data.clear();

    if((err == HPE_OK) && eof) {
      // `llhttp_finish()` doesn't set `m_llhttp_parser.error` so it has to be
      // copied explicitly.
      err = ::llhttp_finish(&(this->m_llhttp_parser));
      if(err != HPE_OK)
        this->m_llhttp_parser.error = err;
    }

    // `HPE_PAUSED` and `HPE_PAUSED_UPGRADE` mean the end of a message has been
    // reached, which should not be passed to the caller.
    if(is_any_of(this->m_llhttp_parser.error, { HPE_PAUSED, HPE_PAUSED_UPGRADE }))
      this->m_llhttp_parser.error = HPE_OK;
  }

void
HTTP_Request_Parser::
parse_content_from_stream(linear_buffer& data, bool eof)
  {
    if(this->m_hreq >= hreq_content_done)
      return;

    if(this->m_hreq != hreq_headers_done)
      POSEIDON_THROW((
          "HTTP request header not parsed yet (state `$1` not valid)"),
          this->m_hreq);

    this->m_llhttp_parser.error_pos = nullptr;
    ::llhttp_errno_t err = ::llhttp_execute(&(this->m_llhttp_parser), data.data(), data.size());

    // If `err` is `HPE_PAUSED` or `HPE_PAUSED_UPGRADE`, we should consume parsed
    // bytes; otherwise it means either all bytes have been consumed or there is
    // an error, and we discard all input data.
    if(is_any_of(err, { HPE_PAUSED, HPE_PAUSED_UPGRADE }))
      data.discard(static_cast<size_t>(this->m_llhttp_parser.error_pos - data.data()));
    else
      data.clear();

    if((err == HPE_OK) && eof) {
      // `llhttp_finish()` doesn't set `m_llhttp_parser.error` so it has to be
      // copied explicitly.
      err = ::llhttp_finish(&(this->m_llhttp_parser));
      if(err != HPE_OK)
        this->m_llhttp_parser.error = err;
    }

    // `HPE_PAUSED` and `HPE_PAUSED_UPGRADE` mean the end of a message has been
    // reached, which should not be passed to the caller.
    if(is_any_of(this->m_llhttp_parser.error, { HPE_PAUSED, HPE_PAUSED_UPGRADE }))
      this->m_llhttp_parser.error = HPE_OK;
  }

}  // namespace poseidon
