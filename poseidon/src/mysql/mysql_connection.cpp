// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../mysql/mysql_connection.hpp"
#include "../../mysql/mysql_value.hpp"
#include "../../utils.hpp"
namespace poseidon {

MySQL_Connection::
MySQL_Connection(const cow_string& service_uri, const cow_string& password)
  :
    m_service_uri(service_uri), m_password(password)
  {
  }

MySQL_Connection::
~MySQL_Connection()
  {
  }

bool
MySQL_Connection::
reset() noexcept
  {
    if(!this->m_mysql)
      return true;

    // Discard the current result set.
    this->m_meta.reset();
    this->m_stmt.reset();

    // Reset the connection on the server. This is a blocking function.
    this->m_reset_clear = ::mysql_reset_connection(this->m_mysql) == 0;
    return this->m_reset_clear;
  }

void
MySQL_Connection::
execute(const cow_string& stmt, const cow_vector<MySQL_Value>& args)
  {
    if(stmt.empty())
      POSEIDON_THROW(("Empty SQL statement"));

    if(!this->m_mysql) {
      // Parse the service URI in a hacky way.
      cow_string user = &"root";
      cow_string host = &"localhost";
      uint16_t port = 3306;
      cow_string database;

      cow_string uri = this->m_service_uri;
      size_t t = uri.find_of("@/");
      if((t != cow_string::npos) && (uri[t] == '@')) {
        user.assign(uri, 0, t);
        uri.erase(0, t + 1);
      }

      Network_Reference ref;
      if(parse_network_reference(ref, uri) != uri.size())
        POSEIDON_THROW((
            "Invalid MySQL service URI `$1`",
            "[`parse_network_reference()` failed]"),
            this->m_service_uri);

      if(ref.host.n != 0)
        host.assign(ref.host.p, ref.host.n);

      if(ref.port.n != 0)
        port = ref.port_num;

      if(ref.wire_path.n != 0)
        database = decode_and_canonicalize_uri_path(ref.wire_path).substr(1);

      details_mysql::uniptr_MYSQL mysql;
      if(!mysql.reset(::mysql_init(nullptr)))
        POSEIDON_THROW((
            "Could not allocate MySQL client for `$1`: ${errno:full}",
            "[`mysql_init()` failed]"),
            this->m_service_uri);

      ::mysql_options(mysql, MYSQL_OPT_COMPRESS, "1");
      ::mysql_options(mysql, MYSQL_SET_CHARSET_NAME , "utf8mb4");

      if(!::mysql_real_connect(mysql, host.c_str(), user.c_str(),
                               this->m_password.c_str(), database.c_str(), port,
                               nullptr, CLIENT_FOUND_ROWS))
        POSEIDON_THROW((
            "Could not connect to MySQL server `$1`: ERROR $2: $3",
            "[`mysql_real_connect()` failed]"),
            this->m_service_uri, ::mysql_errno(mysql), ::mysql_error(mysql));

      ::asteria::exchange(this->m_password);
      this->m_mysql.swap(mysql);
      POSEIDON_LOG_INFO(("Connected to MySQL server `$1`"), this->m_service_uri);
    }

    // Create a prepared statement.
    if(!this->m_stmt.reset(::mysql_stmt_init(this->m_mysql)))
      POSEIDON_THROW((
          "Could not create MySQL statement: ERROR $1: $2",
          "[`mysql_stmt_init()` failed]"),
          ::mysql_errno(this->m_mysql), ::mysql_error(this->m_mysql));

    if(::mysql_stmt_prepare(this->m_stmt, stmt.safe_c_str(), stmt.length()) != 0)
      POSEIDON_THROW((
          "Could not prepare MySQL statement: ERROR $1: $2",
          "[`mysql_stmt_prepare()` failed]"),
          ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));

    // Bind arguments.
    unsigned long nparams = ::mysql_stmt_param_count(this->m_stmt);
    if(args.size() < nparams)
      POSEIDON_THROW((
          "No enough arguments for MySQL statement (`$1` < `$2`)"),
          args.size(), nparams);

    struct timespec ts;
    struct tm tm;
    ::std::vector<::MYSQL_TIME> time_buf;

    ::std::vector<::MYSQL_BIND> binds(nparams);
    for(uint32_t col = 0;  col != binds.size();  ++col)
      switch(args.at(col).type()) {
        case mysql_value_null:
          binds[col].buffer_type = MYSQL_TYPE_NULL;
          break;

        case mysql_value_integer:
          binds[col].buffer_type = MYSQL_TYPE_LONGLONG;
          binds[col].buffer = const_cast<int64_t*>(&(args[col].as_integer()));
          binds[col].buffer_length = sizeof(int64_t);
          break;

        case mysql_value_double:
          binds[col].buffer_type = MYSQL_TYPE_DOUBLE;
          binds[col].buffer = const_cast<double*>(&(args[col].as_double()));
          binds[col].buffer_length = sizeof(double);
          break;

        case mysql_value_blob:
          binds[col].buffer_type = MYSQL_TYPE_BLOB;
          binds[col].buffer = const_cast<char*>(args[col].as_blob_data());
          binds[col].buffer_length = args[col].as_blob_size();
          break;

        case mysql_value_datetime:
          timespec_from_system_time(ts, args[col].as_system_time());
          ::localtime_r(&(ts.tv_sec), &tm);

          time_buf.resize(args.size());
          time_buf[col].year = static_cast<uint32_t>(tm.tm_year) + 1900;
          time_buf[col].month = static_cast<uint32_t>(tm.tm_mon) + 1;
          time_buf[col].day = static_cast<uint32_t>(tm.tm_mday);
          time_buf[col].hour = static_cast<uint32_t>(tm.tm_hour);
          time_buf[col].minute = static_cast<uint32_t>(tm.tm_min);
          time_buf[col].second = static_cast<uint32_t>(tm.tm_sec);
          time_buf[col].second_part = static_cast<uint32_t>(ts.tv_nsec) / 1000000 * 1000;
          time_buf[col].time_type = MYSQL_TIMESTAMP_DATETIME;

          // Hack the value to encode time zone information.
          time_buf[col].second_part += static_cast<uint32_t>(54000 + tm.tm_gmtoff) / 1800;

          // Use the temporary buffer.
          binds[col].buffer_type = MYSQL_TYPE_DATETIME;
          binds[col].buffer = &(time_buf[col]);
          binds[col].buffer_length = sizeof(::MYSQL_TIME);
          break;

        default:
          ASTERIA_TERMINATE(("Corrupted MySQL value type `$1`"), args[col].type());
      }

    if(::mysql_stmt_bind_param(this->m_stmt, binds.data()) != 0)
      POSEIDON_THROW((
          "Could not bind arguments onto MySQL statement: ERROR $1: $2",
          "[`mysql_stmt_bind_param()` failed]"),
          ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));

    // Discard the current result set.
    this->m_meta.reset();
    this->m_reset_clear = false;

    // Execute the bound statement. While this function is blocking, we don't
    // fetch its result here; it's done in `fetch()`.
    if(::mysql_stmt_execute(this->m_stmt) != 0)
      POSEIDON_THROW((
          "Could not execute MySQL statement: ERROR $1: $2",
          "[`mysql_stmt_execute()` failed]"),
          ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));
  }

uint32_t
MySQL_Connection::
warning_count() const noexcept
  {
    if(!this->m_mysql)
      return 0;

    return ::mysql_warning_count(this->m_mysql);
  }

uint64_t
MySQL_Connection::
match_count() const noexcept
  {
    if(!this->m_stmt)
      return 0;

    // Note we have set `CLIENT_FOUND_ROWS`.
    return ::mysql_stmt_affected_rows(this->m_stmt);
  }

uint64_t
MySQL_Connection::
insert_id() const noexcept
  {
    if(!this->m_stmt)
      return 0;

    return ::mysql_stmt_insert_id(this->m_stmt);
  }

bool
MySQL_Connection::
fetch_fields(cow_vector<cow_string>& output)
  {
    output.clear();

    if(!this->m_stmt)
      return false;

    if(::mysql_stmt_field_count(this->m_stmt) == 0)
      return false;

    if(!this->m_meta) {
      this->m_meta.reset(::mysql_stmt_result_metadata(this->m_stmt));
      if(!this->m_meta)
        POSEIDON_THROW((
            "Could not obtain MySQL result metadata: ERROR $1: $2",
            "[`mysql_stmt_result_metadata()` failed]"),
            ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));
    }

    ::MYSQL_FIELD* meta_fields = ::mysql_fetch_fields(this->m_meta);
    size_t nfields = ::mysql_num_fields(this->m_meta);

    output.resize(nfields);
    for(size_t col = 0;  col != nfields;  ++col) {
      // The field name can't be a null pointer, can it?
      output.mut(col).assign(meta_fields[col].name, meta_fields[col].name_length);
    }

    return true;
  }

bool
MySQL_Connection::
fetch_row(cow_vector<MySQL_Value>& output)
  {
    output.clear();

    if(!this->m_stmt)
      return false;

    if(::mysql_stmt_field_count(this->m_stmt) == 0)
      return false;

    if(!this->m_meta) {
      this->m_meta.reset(::mysql_stmt_result_metadata(this->m_stmt));
      if(!this->m_meta)
        POSEIDON_THROW((
            "Could not obtain MySQL result metadata: ERROR $1: $2",
            "[`mysql_stmt_result_metadata()` failed]"),
            ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));
    }

    ::MYSQL_FIELD* meta_fields = ::mysql_fetch_fields(this->m_meta);
    size_t nfields = ::mysql_num_fields(this->m_meta);

    struct timespec ts;
    struct tm tm;
    ::std::vector<::MYSQL_TIME> time_buf;

    ::std::vector<::MYSQL_BIND> binds(nfields);
    output.resize(nfields);
    for(size_t col = 0;  col != nfields;  ++col) {
      // XXX: Why aren't they used by default?
      binds[col].length = &(binds[col].length_value);
      binds[col].error = &(binds[col].error_value);
      binds[col].is_null = &(binds[col].is_null_value);

      switch(static_cast<uint32_t>(meta_fields[col].type)) {
        case MYSQL_TYPE_NULL:
          binds[col].buffer_type = MYSQL_TYPE_NULL;
          binds[col].buffer = nullptr;
          binds[col].buffer_length = 0;
          break;

        case MYSQL_TYPE_TINY:
        case MYSQL_TYPE_SHORT:
        case MYSQL_TYPE_INT24:
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG:
          binds[col].buffer_type = MYSQL_TYPE_LONGLONG;
          binds[col].buffer = &(output.mut(col).open_integer());
          binds[col].buffer_length = sizeof(int64_t);
          break;

        case MYSQL_TYPE_FLOAT:
        case MYSQL_TYPE_DOUBLE:
          binds[col].buffer_type = MYSQL_TYPE_DOUBLE;
          binds[col].buffer = &(output.mut(col).open_double());
          binds[col].buffer_length = sizeof(double);
          break;

        case MYSQL_TYPE_TIMESTAMP:
        case MYSQL_TYPE_DATETIME:
        case MYSQL_TYPE_DATE:
          binds[col].buffer_type = MYSQL_TYPE_DATETIME;
          time_buf.resize(nfields);
          binds[col].buffer = &(time_buf[col]);
          binds[col].buffer_length = sizeof(::MYSQL_TIME);
          break;

        default:
          binds[col].buffer_type = MYSQL_TYPE_LONG_BLOB;
          output.mut(col).open_blob().resize(255);
          binds[col].buffer = output.mut(col).open_blob().mut_data();
          binds[col].buffer_length = output.mut(col).open_blob().size();
          break;
      }
    }

    if(::mysql_stmt_bind_result(this->m_stmt, binds.data()) != 0)
      POSEIDON_THROW((
          "Could not bind MySQL result: ERROR $1: $2",
          "[`mysql_stmt_bind_result()` failed]"),
          ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));

    int status = ::mysql_stmt_fetch(this->m_stmt);
    if(status == 1)
      POSEIDON_THROW((
          "Could not fetch MySQL result: ERROR $1: $2",
          "[`mysql_stmt_fetch()` failed]"),
          ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));

    if(status == MYSQL_NO_DATA)
      return false;

    for(unsigned col = 0;  col != output.size();  ++col)
      if(binds[col].is_null_value) {
        // Set it to an explicit `NULL`.
        output.mut(col).clear();
      }
      else if(binds[col].buffer_type == MYSQL_TYPE_DATETIME) {
        // Assemble the timestamp.
        tm.tm_year = static_cast<int>(time_buf[col].year - 1900);
        tm.tm_mon = static_cast<int>(time_buf[col].month - 1);
        tm.tm_mday = static_cast<int>(time_buf[col].day);
        tm.tm_hour = static_cast<int>(time_buf[col].hour);
        tm.tm_min = static_cast<int>(time_buf[col].minute);
        tm.tm_sec = static_cast<int>(time_buf[col].second);
        ts.tv_nsec = static_cast<long>(time_buf[col].second_part / 1000 * 1000000);
        tm.tm_isdst = -1;

        if(time_buf[col].second_part % 100 == 0)  // no hacked time zone?
          ts.tv_sec = ::timelocal(&tm);
        else {
          ts.tv_sec = ::timegm(&tm);
          ts.tv_sec -= static_cast<::time_t>(time_buf[col].second_part % 100 * 1800) - 54000;
        }

        output.mut(col).open_datetime() = system_time_from_timespec(ts);
      }
      else if(binds[col].buffer_type == MYSQL_TYPE_LONG_BLOB) {
        // Resize the buffer to the actual length.
        output.mut(col).open_blob().resize(binds[col].length_value);
        if(binds[col].buffer_length < binds[col].length_value) {
          // This indicates that the previous size was too small, and we have to
          // fetch the data again.
          binds[col].buffer = output.mut(col).open_blob().mut_data();
          binds[col].buffer_length = binds[col].length_value;

          if(::mysql_stmt_fetch_column(this->m_stmt, &(binds[col]), col, 0) != 0)
            POSEIDON_THROW((
                "Could not fetch MySQL result column: ERROR $1: $2",
                "[`mysql_stmt_fetch_column()` failed]"),
                ::mysql_stmt_errno(this->m_stmt), ::mysql_stmt_error(this->m_stmt));
        }
      }

    return true;
  }

}  // namespace poseidon
