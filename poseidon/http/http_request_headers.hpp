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
    HTTP_Method method = http_method_null;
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
    cow_string raw_host;
    cow_string raw_userinfo;
    cow_string raw_path;
    cow_string raw_query;
    cow_bivector<HTTP_Field_Name, HTTP_Value> headers;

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
        ::std::swap(this->packed_fields_1, other.packed_fields_1);
        this->raw_host.swap(other.raw_host);
        this->raw_userinfo.swap(other.raw_userinfo);
        this->raw_path.swap(other.raw_path);
        this->raw_query.swap(other.raw_query);
        this->headers.swap(other.headers);
        return *this;
      }

    // Clears all fields.
    void
    clear() noexcept
      {
        this->method = http_method_null;
        this->packed_fields_1 = 0;
        this->raw_host.clear();
        this->raw_userinfo.clear();
        this->raw_path.clear();
        this->raw_query.clear();
        this->headers.clear();
      }

    // Encodes an arbitrary path and assigns it to `raw_path`.
    void
    encode_and_set_path(chars_view path);

    // Encodes a key-value pair and appends it to `raw_query`.
    void
    encode_and_append_query(chars_view key, chars_view value);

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
