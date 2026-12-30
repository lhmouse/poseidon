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
set_path(chars_view path)
  {
    this->wire_path.clear();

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
          this->wire_path.push_back(path.p[k]);
          break;

        default:
          // Encode this unsafe character.
          dval = static_cast<unsigned char>(path.p[k]) >> 4 & 0x0F;
          seq[1] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          dval = static_cast<unsigned char>(path.p[k]) & 0x0F;
          seq[2] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          this->wire_path.append(seq, 3);
          break;
      }

    if(this->wire_path == "")
      this->wire_path = &"/";
  }

void
HTTP_Request_Headers::
append_query(chars_view key, chars_view value)
  {
    if(this->wire_query != "")
      this->wire_query.push_back('&');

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
          this->wire_query.push_back(key.p[k]);
          break;

        case ' ':
          // This is a special case.
          this->wire_query.push_back('+');
          break;

        default:
          // Encode this unsafe character.
          dval = static_cast<unsigned char>(key.p[k]) >> 4 & 0x0F;
          seq[1] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          dval = static_cast<unsigned char>(key.p[k]) & 0x0F;
          seq[2] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          this->wire_query.append(seq, 3);
          break;
      }

    this->wire_query.push_back('=');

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
          this->wire_query.push_back(value.p[k]);
          break;

        case ' ':
          // This is a special case.
          this->wire_query.push_back('+');
          break;

        default:
          // Encode this unsafe character.
          dval = static_cast<unsigned char>(value.p[k]) >> 4 & 0x0F;
          seq[1] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          dval = static_cast<unsigned char>(value.p[k]) & 0x0F;
          seq[2] = static_cast<char>(dval + '0' + ((9 - dval) >> 15 & 7));
          this->wire_query.append(seq, 3);
          break;
      }
  }

void
HTTP_Request_Headers::
encode_uri(tinyfmt& fmt, const char* scheme_opt) const
  {
    if(this->is_absolute && (this->method != http_method_CONNECT) && scheme_opt)
      fmt << scheme_opt << "://";

    if(this->is_absolute || (this->method == http_method_CONNECT)) {
      // Write the host; if it is an IPv6 address, write it in brackets.
      if(this->host.find(':') != this->host.npos)
        fmt << '[' << this->host << ']';
      else
        fmt << this->host;

      // Add a port if a non-default one is specified. For a CONNECT request,
      // the port is mandatory and shall be supplied by the user.
      if((this->port != 0) || (this->method == http_method_CONNECT))
        fmt << ':' << this->port;
    }

    if(this->method != http_method_CONNECT) {
      // Write the path, which shall be asterisk-form or absolute.
      if((this->wire_path != "*") && (this->wire_path[0] != '/'))
        fmt << '/' << this->wire_path;
      else
        fmt << this->wire_path;

      if(this->wire_query != "")
        fmt << '?' << this->wire_query;
    }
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

    this->encode_uri(fmt, "http\0https" + 5U * this->is_ssl);
    fmt << " HTTP/1.1";

    // Write request headers. Empty headers are ignored. String values are
    // written verbatim, as quoting them would change their semantics.
    for(const auto& hr : this->headers)
      if(hr.first != "") {
        fmt << "\r\n" << hr.first << ": ";
        if(hr.second.is_string())
          fmt << hr.second.as_string();
        else
          fmt << hr.second;
      }

    // Terminate the request with an empty line.
    fmt << "\r\n\r\n";
  }

}  // namespace poseidon
