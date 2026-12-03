// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_DETAILS_REDIS_FWD_
#define POSEIDON_DETAILS_REDIS_FWD_

#include "../fwd.hpp"
#include <hiredis/hiredis.h>
namespace poseidon::details_redis {

struct Context_deleter
  {
    void
    operator()(::redisContext* p) const noexcept
      {
        ::redisFree(p);
      }
  };

struct Reply_deleter
  {
    void
    operator()(::redisReply* p) const noexcept
      {
        ::freeReplyObject(p);
      }
  };

using uniptr_context = ::asteria::unique_ptr<::redisContext, Context_deleter>;
using uniptr_reply = ::asteria::unique_ptr<::redisReply, Reply_deleter>;

}  // namespace poseidon::details_redis
#endif
