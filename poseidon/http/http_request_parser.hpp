// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_HTTP_HTTP_REQUEST_PARSER_
#define POSEIDON_HTTP_HTTP_REQUEST_PARSER_

#include "../fwd.hpp"
#include "http_request_headers.hpp"
#include <llhttp.h>
namespace poseidon {

class HTTP_Request_Parser
  {
  private:
    static const ::llhttp_settings_t s_llhttp_settings;
    ::llhttp_t m_llhttp_parser;
    HTTP_Request_Headers m_headers;
    linear_buffer m_content;

    enum HREQ_State : uint8_t
      {
        hreq_new           = 0,
        hreq_headers_done  = 1,
        hreq_content_done  = 2,
      };

    cow_string m_stash;
    HREQ_State m_hreq = hreq_new;
    uint8_t m_default_compression_level = 0;
    uint32_t m_header_length = 0;
    uint32_t m_max_header_length = 0;
    uint64_t m_max_content_length = 0;

  public:
    // Constructs a parser for incoming requests.
    HTTP_Request_Parser();

  public:
    HTTP_Request_Parser(const HTTP_Request_Parser&) = delete;
    HTTP_Request_Parser& operator=(const HTTP_Request_Parser&) & = delete;
    ~HTTP_Request_Parser();

    // Returns the compression level to be applied to content, which is read from
    // `network.http.default_compression_level` when the parser is constructed.
    // This value is in the range `[0,9]`, where zero means that compression is
    // disabled.
    uint8_t
    default_compression_level() const noexcept
      {
        return this->m_default_compression_level;
      }

    // Returns the maximum number of bytes that the request line and all header
    // fields are allowed to occupy, which is read from
    // `network.http.max_header_length` when the parser is constructed. Requests
    // with longer headers are rejected.
    uint32_t
    max_header_length() const noexcept
      {
        return this->m_max_header_length;
      }

    // Returns the maximum number of bytes that the content of a request is
    // allowed to contain, which is read from
    // `network.http.max_request_content_length` when the parser is constructed.
    // Requests with longer contents are rejected.
    uint64_t
    max_content_length() const noexcept
      {
        return this->m_max_content_length;
      }

    // Returns `true` if an error has occurred.
    bool
    error() const noexcept
      {
        return this->m_llhttp_parser.error != HPE_OK;
      }

    // Marks this parser as having encountered an error, so that it processes
    // no more input.
    void
    set_error() noexcept
      {
        this->m_llhttp_parser.error = HPE_USER;
      }

    // Translates the error code to an HTTP status code.
    ASTERIA_PURE
    HTTP_Status
    status_from_error() const noexcept;

    // Clears the current complete message, so the parser can start the next one.
    void
    next_message() noexcept;

    // Clears all fields. This function shall not be called unless the parser is
    // to be reused for another stream.
    void
    clear() noexcept;

    // Deallocates dynamic memory, if any.
    void
    deallocate() noexcept;

    // Parses the request line and headers of an HTTP request from a stream.
    // `data` may be consumed partially, and must be preserved between calls. If
    // `headers_complete()` returns `true` before the call, this function does
    // nothing.
    void
    parse_headers_from_stream(linear_buffer& data, bool eof);

    // Returns `true` if the request line and all headers have been parsed
    // completely.
    bool
    headers_complete() const noexcept
      {
        return this->m_hreq >= hreq_headers_done;
      }

    // Returns the headers parsed so far. Header fields are appended as more data
    // arrive, so this object may be used before `headers_complete()` returns
    // `true`.
    const HTTP_Request_Headers&
    headers() const noexcept
      {
        return this->m_headers;
      }

    // Returns a mutable reference to the parsed headers.
    HTTP_Request_Headers&
    mut_headers() noexcept
      {
        return this->m_headers;
      }

    // Parses the content of an HTTP request from a stream. `data` may be consumed
    // partially, and must be preserved between calls. If `content_complete()`
    // returns `true` before the call, this function does nothing.
    void
    parse_content_from_stream(linear_buffer& data, bool eof);

    // Returns `true` if the content has been parsed completely.
    bool
    content_complete() const noexcept
      {
        return this->m_hreq >= hreq_content_done;
      }

    // Returns the content parsed so far. Data are appended to this buffer as they
    // arrive, so it may be used before `content_complete()` returns `true`.
    const linear_buffer&
    content() const noexcept
      {
        return this->m_content;
      }

    // Returns a mutable reference to the parsed content.
    linear_buffer&
    mut_content() noexcept
      {
        return this->m_content;
      }
  };

}  // namespace poseidon
#endif
