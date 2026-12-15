// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_HTTP_HTTP_REQUEST_HEADERS_
#define POSEIDON_HTTP_HTTP_REQUEST_HEADERS_

#include "../fwd.hpp"
#include "http_method.hpp"
#include "http_field_name.hpp"
#include "http_value.hpp"
#include "enums.hpp"
namespace poseidon {

struct HTTP_Request_Headers
  {
  public:
    HTTP_Method method = http_method_null;
    cow_string host;
    union {
      uint64_t packed_fields_1 = 0;
      struct {
        uint16_t port;
        HTTP_Version http_version;
        uint8_t is_absolute : 1;
        uint8_t is_ssl : 1;
        uint8_t host_set : 1;
        uint8_t close_after_content : 1;
      };
    };
    cow_string wire_path;
    cow_string wire_query;
    cow_bivector<HTTP_Field_Name, HTTP_Value> headers;

  public:
    HTTP_Request_Headers() noexcept = default;
    HTTP_Request_Headers(const HTTP_Request_Headers&) = default;
    HTTP_Request_Headers(HTTP_Request_Headers&&) = default;
    HTTP_Request_Headers& operator=(const HTTP_Request_Headers&) & = default;
    HTTP_Request_Headers& operator=(HTTP_Request_Headers&&) & = default;
    ~HTTP_Request_Headers();

    HTTP_Request_Headers&
    swap(HTTP_Request_Headers& other) noexcept
      {
        ::std::swap(this->method, other.method);
        this->host.swap(other.host);
        ::std::swap(this->packed_fields_1, other.packed_fields_1);
        this->wire_path.swap(other.wire_path);
        this->wire_query.swap(other.wire_query);
        this->headers.swap(other.headers);
        return *this;
      }

  public:
    // Clears all fields.
    void
    clear() noexcept
      {
        this->method = http_method_null;
        this->host.clear();
        this->packed_fields_1 = 0;
        this->wire_path.clear();
        this->wire_query.clear();
        this->headers.clear();
      }

    // Percent-encodes an arbitrary path and assigns it to `wire_path`.
    void
    set_path(chars_view path);

    // Percent-encodes a key-value pair and appends it to `wire_query`.
    void
    append_query(chars_view key, chars_view value);

    // Encodes the request URI in wire format. If `scheme_opt` is specified, it
    // is written only for an absolute-form request target, and is ignored
    // otherwise.
    void
    encode_uri(tinyfmt& fmt, const char* scheme_opt) const;

    // Encodes headers in wire format. Lines are separated by CR LF pairs. The
    // output will be suitable for sending through a stream socket.
    void
    encode(tinyfmt& fmt) const;
  };

inline
void
swap(HTTP_Request_Headers& lhs, HTTP_Request_Headers& rhs) noexcept
  {
    lhs.swap(rhs);
  }

}  // namespace poseidon
#endif
