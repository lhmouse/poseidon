// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../http/http_request_headers.hpp"
#include "../../socket/abstract_socket.hpp"
#include "../../utils.hpp"
namespace poseidon {

HTTP_Request_Headers::
~HTTP_Request_Headers()
  {
  }

void
HTTP_Request_Headers::
encode_and_set_path(chars_view path)
  {
    this->raw_path.clear();

    char seq[4] = "%";
    int dval;

    for(size_t k = 0;  k != path.n;  ++k)
      switch(path.p[k]) {
        case '0' ... '9':
        case 'A' ... 'Z':
        case 'a' ... 'z':
        case '-':
        case '_':
        case '~':
        case '.':
        case '/':
          // These characters are safe.
          this->raw_path.push_back(path.p[k]);
          break;

        default:
          // Encode this unsafe character.
          dval = static_cast<unsigned char>(path.p[k]) >> 4 & 0x0F;
          seq[1] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          dval = static_cast<unsigned char>(path.p[k]) & 0x0F;
          seq[2] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          this->raw_path.append(seq, 3);
          break;
      }

    if(this->raw_path.empty())
      this->raw_path = &"/";
  }

void
HTTP_Request_Headers::
encode_and_append_query(chars_view key, chars_view value)
  {
    if(!this->raw_query.empty())
      this->raw_query.push_back('&');

    char seq[4] = "%";
    int dval;

    for(size_t k = 0;  k != key.n;  ++k)
      switch(key.p[k]) {
        case '0' ... '9':
        case 'A' ... 'Z':
        case 'a' ... 'z':
        case '-':
        case '_':
        case '~':
        case '.':
        case '/':
          // These characters are safe.
          this->raw_query.push_back(key.p[k]);
          break;

        case ' ':
          // This is a special case.
          this->raw_query.push_back('+');
          break;

        default:
          // Encode this unsafe character.
          dval = static_cast<unsigned char>(key.p[k]) >> 4 & 0x0F;
          seq[1] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          dval = static_cast<unsigned char>(key.p[k]) & 0x0F;
          seq[2] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          this->raw_query.append(seq, 3);
          break;
      }

    this->raw_query.push_back('=');

    for(size_t k = 0;  k != value.n;  ++k)
      switch(value.p[k]) {
        case '0' ... '9':
        case 'A' ... 'Z':
        case 'a' ... 'z':
        case '-':
        case '_':
        case '~':
        case '.':
        case '/':
        case '=':
          // These characters are safe.
          this->raw_query.push_back(value.p[k]);
          break;

        case ' ':
          // This is a special case.
          this->raw_query.push_back('+');
          break;

        default:
          // Encode this unsafe character.
          dval = static_cast<unsigned char>(value.p[k]) >> 4 & 0x0F;
          seq[1] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          dval = static_cast<unsigned char>(value.p[k]) & 0x0F;
          seq[2] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          this->raw_query.append(seq, 3);
          break;
      }
  }

void
HTTP_Request_Headers::
encode_uri(tinyfmt& fmt, const char* scheme_opt) const
  {
    if(scheme_opt)
      fmt << scheme_opt << "://";

    if(this->is_proxy && (this->raw_userinfo != ""))
      fmt << this->raw_userinfo << '@';

    if(this->is_proxy || (this->method == http_method_CONNECT)) {
      // Write the host.
      if(this->raw_host.find(':') != this->raw_host.npos)
        fmt << '[' << this->raw_host << ']';
      else
        fmt << this->raw_host;

      if((this->port != 0) || (this->method == http_method_CONNECT))
        fmt << ':' << this->port;
    }

    if(this->method == http_method_OPTIONS) {
      // For OPTIONS, the path can be anything.
      fmt << this->raw_path;
    }
    else if(this->method != http_method_CONNECT) {
      // Write the path, which shall be absolute.
      if(this->raw_path[0] != '/')
        fmt << '/' << this->raw_path;
      else
        fmt << this->raw_path;
    }

    if((this->method != http_method_CONNECT) && (this->raw_query != ""))
      fmt << '?' << this->raw_query;
  }

void
HTTP_Request_Headers::
encode(tinyfmt& fmt) const
  {
    // Write the request line. If `method` is not specified, `GET` is assumed.
    // This function does not validate whether these fields contain valid values.
    if(this->method == http_method_null)
      fmt << "GET ";
    else {
      char temp[16];
      size_t len = this->method.print_partial(temp);
      temp[len] = ' ';
      fmt.putn(temp, len + 1);
    }

    const char* scheme = nullptr;
    if(this->is_proxy && (this->method != http_method_CONNECT))
      scheme = "http\0https" + 5U * this->is_ssl;

    this->encode_uri(fmt, scheme);
    fmt << " HTTP/1.1";

    // Write request headers. Empty headers are ignored.
    for(const auto& hr : this->headers)
      if(hr.first != "")
        fmt << "\r\n" << hr.first << ": " << hr.second.as_string();

    // Terminate the request with an empty line.
    fmt << "\r\n\r\n";
  }

}  // namespace poseidon
