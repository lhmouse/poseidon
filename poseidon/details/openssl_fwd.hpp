// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_DETAILS_OPENSSL_FWD_
#define POSEIDON_DETAILS_OPENSSL_FWD_

#include "../fwd.hpp"
#include <openssl/bio.h>
#include <openssl/ssl.h>
namespace poseidon::details_openssl {

struct BIO_deleter
  {
    void
    operator()(::BIO* p) const noexcept
      {
        ::BIO_free(p);
      }
  };

struct SSL_deleter
  {
    void
    operator()(::SSL* p) const noexcept
      {
        ::SSL_free(p);
      }
  };

struct SSL_CTX_deleter
  {
    void
    operator()(::SSL_CTX* p) const noexcept
      {
        ::SSL_CTX_free(p);
      }
  };

using uniptr_BIO = ::asteria::unique_ptr<::BIO, BIO_deleter>;
using uniptr_SSL = ::asteria::unique_ptr<::SSL, SSL_deleter>;
using uniptr_SSL_CTX = ::asteria::unique_ptr<::SSL_CTX, SSL_CTX_deleter>;

}  // namespace poseidon::details_openssl
#endif
