// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_HTTP_HTTP_RESPONSE_HEADERS_
#define POSEIDON_HTTP_HTTP_RESPONSE_HEADERS_

#include "../fwd.hpp"
#include "http_field_name.hpp"
#include "http_value.hpp"
#include "enums.hpp"
namespace poseidon {

struct HTTP_Response_Headers
  {
  public:
    union {
      uint64_t packed_fields_1 = 0;
      struct {
        HTTP_Version http_version;
        HTTP_Status status;
        uint8_t close_after_content : 1;
        uint8_t no_content : 1;
      };
    };
    cow_string reason;
    cow_bivector<HTTP_Field_Name, HTTP_Value> headers;

  public:
    HTTP_Response_Headers() noexcept = default;
    HTTP_Response_Headers(const HTTP_Response_Headers&) = default;
    HTTP_Response_Headers(HTTP_Response_Headers&&) = default;
    HTTP_Response_Headers& operator=(const HTTP_Response_Headers&) & = default;
    HTTP_Response_Headers& operator=(HTTP_Response_Headers&&) & = default;
    ~HTTP_Response_Headers();

    HTTP_Response_Headers&
    swap(HTTP_Response_Headers& other) noexcept
      {
        ::std::swap(this->packed_fields_1, other.packed_fields_1);
        this->reason.swap(other.reason);
        this->headers.swap(other.headers);
        return *this;
      }

  public:
    // Gets a default reason phrase for a status code. The string is allocated
    // statically.
    static ASTERIA_CONST
    shallow_string
    default_reason(HTTP_Status status) noexcept;

    // Clears all fields.
    void
    clear() noexcept
      {
        this->packed_fields_1 = 0;
        this->reason.clear();
        this->headers.clear();
      }

    // Encodes headers in wire format. Lines are separated by CR LF pairs. The
    // output will be suitable for sending through a stream socket.
    void
    encode(tinyfmt& fmt) const;
  };

inline
void
swap(HTTP_Response_Headers& lhs, HTTP_Response_Headers& rhs) noexcept
  {
    lhs.swap(rhs);
  }

}  // namespace poseidon
#endif
