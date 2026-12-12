// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_DETAILS_MYSQL_FWD_
#define POSEIDON_DETAILS_MYSQL_FWD_

#include "../fwd.hpp"
#include "../base/datetime.hpp"
#include <mysql/mysql.h>
namespace poseidon::details_mysql {

struct MYSQL_deleter
  {
    void
    operator()(::MYSQL* p) const noexcept
      {
        ::mysql_close(p);
      }
  };

struct STMT_deleter
  {
    void
    operator()(::MYSQL_STMT* p) const noexcept
      {
        ::mysql_stmt_close(p);
      }
  };

struct RES_deleter
  {
    void
    operator()(::MYSQL_RES* p) const noexcept
      {
        ::mysql_free_result(p);
      }
  };

using uniptr_MYSQL = ::asteria::unique_ptr<::MYSQL, MYSQL_deleter>;
using uniptr_STMT = ::asteria::unique_ptr<::MYSQL_STMT, STMT_deleter>;
using uniptr_RES = ::asteria::unique_ptr<::MYSQL_RES, RES_deleter>;

}  // namespace poseidon::details_mysql
#endif
