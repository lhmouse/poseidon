// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../mongo/mongo_connection.hpp"
#include "../../utils.hpp"
#include <forward_list>
namespace poseidon {

Mongo_Connection::
Mongo_Connection(const cow_string& service_uri, const cow_string& password)
  :
    m_service_uri(service_uri), m_password(password)
  {
  }

Mongo_Connection::
~Mongo_Connection()
  {
  }

bool
Mongo_Connection::
reset() noexcept
  {
    if(!this->m_mongo)
      return true;

    // Discard the current reply and cursor.
    this->m_cursor.reset();
    this->m_reply_available = false;

    // MongoDB client objects are stateless.
    this->m_reset_clear = true;
    return true;
  }

void
Mongo_Connection::
execute_bson(const ::bson_t* bson_cmd)
  {
    if(!bson_cmd || (bson_cmd->len == 0))
      POSEIDON_THROW(("Null or empty BSON query"));

    if(!this->m_mongo) {
      // Parse the service URI.
      ::bson_error_t err;
      cow_string full_uri = "mongodb://" + this->m_service_uri;
      details_mongo::uniptr_uri uri;
      if(!uri.reset(::mongoc_uri_new_with_error(full_uri.c_str(), &err)))
        POSEIDON_THROW((
            "Invalid MongoDB service URI: ERROR $1.$2: $3",
            "[`mongoc_uri_new_with_error()` failed]"),
            err.domain, err.code, err.message);

      if(!::mongoc_uri_set_password(uri, this->m_password.c_str()))
        POSEIDON_THROW((
            "Invalid MongoDB password (maybe it's not valid UTF-8?)",
            "[`mongoc_uri_set_password()` failed]"));

      if(const char* db = ::mongoc_uri_get_database(uri))
        this->m_db.assign(db);

      ::mongoc_uri_set_option_as_utf8(uri, MONGOC_URI_COMPRESSORS, "zlib");

      details_mongo::uniptr_client mongo;
      if(!mongo.reset(::mongoc_client_new_from_uri_with_error(uri, &err)))
        POSEIDON_THROW((
            "Could not create MongoDB client object: ERROR $1.$2: $3",
            "[`mongoc_client_new_from_uri_with_error()` failed]"),
            err.domain, err.code, err.message);

      ::mongoc_client_set_error_api(mongo, MONGOC_ERROR_API_VERSION_2);

      ::bson_t dbStats;
      static constexpr uint8_t s_dbStats_data[] = "\x12\0\0\0\x10""dbStats\0\1\0\0\0";
      POSEIDON_CHECK(::bson_init_static(&dbStats, s_dbStats_data, sizeof(s_dbStats_data)));

      ::bson_destroy(this->m_reply);
      if(!::mongoc_client_command_simple(mongo, this->m_db.c_str(), &dbStats,
                                         nullptr, this->m_reply, &err))
        POSEIDON_THROW((
            "Could not connect to MongoDB server `$1`: ERROR $2.$3: $4",
            "[`mongoc_client_command_simple()` failed]"),
            this->m_service_uri, err.domain, err.code, err.message);

      ::asteria::exchange(this->m_password);
      this->m_mongo.swap(mongo);
      POSEIDON_LOG_INFO(("Connected to MongoDB server `$1`"), this->m_service_uri);
    }

    // Discard the current reply and cursor.
    this->m_cursor.reset();
    this->m_reply_available = false;
    this->m_reset_clear = false;

    // Execute the command. `mongoc_client_command_simple()` always recreate
    // the reply object, so destroy it first.
    ::bson_destroy(this->m_reply);
    ::bson_error_t error;
    if(!::mongoc_client_command_simple(this->m_mongo, this->m_db.c_str(), bson_cmd,
                                       nullptr, this->m_reply, &error))
      POSEIDON_THROW((
          "MongoDB command failed: ERROR $1.$2: $3",
          "[`mongoc_client_command_simple()` failed]"),
          error.domain, error.code, error.message);

    // This will be checked in `fetch_reply_bson_opt()`.
    this->m_reply_available = true;
  }

void
Mongo_Connection::
execute(const Mongo_Document& cmd)
  {
    // Pack the command into a BSON object.
    struct xFrame
      {
        const Mongo_Array* psa;
        const Mongo_Document* pso;
        size_t rpos;
        decltype(::bson_append_array_end)* append_end_fn;
        ::bson_t temp;
      };

    details_mongo::scoped_bson bson_cmd;
    ::std::forward_list<xFrame> stack;
    bool success = true;
    const Mongo_Array* cur_a = nullptr;
    const Mongo_Document* cur_o = &cmd;
    size_t cur_rpos = cmd.size();

  do_unpack_loop_:
    while(success && (cur_rpos != 0)) {
      ::bson_t* pbson = stack.empty() ? bson_cmd : &(stack.front().temp);
      ::asteria::ascii_numput array_key_nump;
      const char* key;
      int key_len;
      const Mongo_Value* pval;

      if(cur_a) {
        // array; keys are subscripts as decimal strings.
        size_t pos = cur_a->size() - cur_rpos;
        cur_rpos --;
        array_key_nump.put_DU(pos);
        key = array_key_nump.data();
        key_len = static_cast<int>(array_key_nump.size());
        pval = &(cur_a->at(pos));
      }
      else {
        // documents
        size_t pos = cur_o->size() - cur_rpos;
        cur_rpos --;
        key = cur_o->at(pos).first.data();
        key_len = clamp_cast<int>(cur_o->at(pos).first.ssize(), 0, INT_MAX);
        pval = &(cur_o->at(pos).second);
      }

      switch(pval->type()) {
        case mongo_value_null:
          success = ::bson_append_null(pbson, key, key_len);
          break;

        case mongo_value_boolean:
          success = ::bson_append_bool(pbson, key, key_len, pval->as_boolean());
          break;

        case mongo_value_integer:
          success = (pval->as_integer() == static_cast<int32_t>(pval->as_integer()))
                    ? ::bson_append_int32(pbson, key, key_len, static_cast<int32_t>(pval->as_integer()))
                    : ::bson_append_int64(pbson, key, key_len, pval->as_integer());
          break;

        case mongo_value_double:
          success = ::bson_append_double(pbson, key, key_len, pval->as_double());
          break;

        case mongo_value_utf8:
          success = (pval->as_utf8_length() <= INT_MAX)
                    && ::bson_append_utf8(pbson, key, key_len, pval->as_utf8_c_str(),
                                          static_cast<int>(pval->as_utf8_length()));
          break;

        case mongo_value_binary:
          success = (pval->as_binary_size() <= UINT_MAX)
                    && ::bson_append_binary(pbson, key, key_len, BSON_SUBTYPE_BINARY,
                                            pval->as_binary_data(),
                                            static_cast<unsigned>(pval->as_binary_size()));
          break;

        case mongo_value_array: {
          auto& frm = stack.emplace_front();
          success = ::bson_append_array_unsafe_begin(pbson, key, key_len, &(frm.temp));
          if(success) {
            // open
            frm.psa = cur_a;
            frm.pso = cur_o;
            frm.rpos = cur_rpos;
            frm.append_end_fn = ::bson_append_array_end;
            cur_a = &(pval->as_array());
            cur_o = nullptr;
            cur_rpos = cur_a->size();
            goto do_unpack_loop_;
          }

          // invalid; shouldn't happen, but be tolerant anyway.
          stack.pop_front();
          break;
        }

        case mongo_value_document: {
          auto& frm = stack.emplace_front();
          success = ::bson_append_document_begin(pbson, key, key_len, &(frm.temp));
          if(success) {
            // open
            frm.psa = cur_a;
            frm.pso = cur_o;
            frm.rpos = cur_rpos;
            frm.append_end_fn = ::bson_append_document_end;
            cur_a = nullptr;
            cur_o = &(pval->as_document());
            cur_rpos = cur_o->size();
            goto do_unpack_loop_;
          }

          // invalid; shouldn't happen, but be tolerant anyway.
          stack.pop_front();
          break;
        }

        case mongo_value_oid:
          success = ::bson_append_oid(pbson, key, key_len, &(pval->as_oid()));
          break;

        case mongo_value_datetime:
          success = ::bson_append_date_time(pbson, key, key_len,
                        duration_cast<milliseconds>(pval->as_time_since_epoch()).count());
          break;

        default:
          ASTERIA_TERMINATE(("Corrupted value type `$1`"), pval->m_stor.index());
      }
    }

    if(success && !stack.empty()) {
      ::std::forward_list<xFrame> top;
      top.splice_after(top.before_begin(), stack, stack.before_begin());
      auto& frm = top.front();
      success = (*(frm.append_end_fn))(stack.empty() ? bson_cmd : &(stack.front().temp), &(frm.temp));
      cur_a = frm.psa;
      cur_o = frm.pso;
      cur_rpos = frm.rpos;
      goto do_unpack_loop_;
    }

    if(!success)
      POSEIDON_THROW(("Failed to compose BSON command"));

    ::bson_error_t error;
    if(!::bson_validate_with_error(bson_cmd, BSON_VALIDATE_UTF8, &error))
      POSEIDON_THROW((
          "Invalid BSON command: $1",
          "[`bson_validate_with_error()` failed]"),
          error.message);

    return this->execute_bson(bson_cmd);
  }

const ::bson_t*
Mongo_Connection::
fetch_reply_bson_opt()
  {
    if(!this->m_cursor) {
      // There are two possibilities: Either the reply has not been parsed yet,
      // or the reply does not contain a cursor.
      if(!this->m_reply_available)
        return nullptr;

      if(!::bson_has_field(this->m_reply, "cursor")) {
        // If the reply contains no cursor, return it directly.
        this->m_reply_available = false;
        return this->m_reply;
      }

      // Create the cursor. `mongoc_cursor_new_from_command_reply_with_opts()`
      // destroys the reply object, so it has to be recreated.
      this->m_cursor.reset(::mongoc_cursor_new_from_command_reply_with_opts(
                                         this->m_mongo, this->m_reply, nullptr));
      ::bson_init(this->m_reply);
      this->m_reply_available = false;
    }

    const ::bson_t* bson_output;
    if(!::mongoc_cursor_next(this->m_cursor, &bson_output)) {
      bson_output = nullptr;

      ::bson_error_t error;
      if(::mongoc_cursor_error(this->m_cursor, &error))
        POSEIDON_THROW((
            "Could not fetch result from Mongo server: ERROR $1.$2: $3",
            "[`mongoc_cursor_next()` failed]"),
            error.domain, error.code, error.message);
    }

    return bson_output;
  }

bool
Mongo_Connection::
fetch_reply(Mongo_Document& output)
  {
    output.clear();

    auto bson_output = this->fetch_reply_bson_opt();
    if(!bson_output)
      return false;

    // Parse the reply and store the result into `output`.
    struct xFrame
      {
        Mongo_Value* parent;
        ::bson_iter_t parent_iter;
      };

    ::std::forward_list<xFrame> stack;
    Mongo_Array* top_a = nullptr;
    Mongo_Document* top_o = &output;

    ::bson_iter_t top_iter;
    if(!::bson_iter_init(&top_iter, bson_output))
      POSEIDON_THROW(("Failed to parse BSON reply from server"));

  do_pack_loop_:
    while(::bson_iter_next(&top_iter)) {
      Mongo_Value* pval;
      const char* str;
      const unsigned char* bytes;
      uint32_t type, len;
      milliseconds dur;

      if(top_a) {
        // array
        pval = &(top_a->emplace_back());
      }
      else {
        // document
        str = reinterpret_cast<const char*>(top_iter.raw + top_iter.key);
        len = top_iter.d1 - top_iter.key - 1;

        auto& pair = top_o->emplace_back();
        pair.first.append(str, len);
        pval = &(pair.second);
      }

      type = ::bson_iter_type_unsafe(&top_iter);
      switch(type) {
        case BSON_TYPE_NULL:
          break;

        case BSON_TYPE_BOOL:
          pval->open_boolean() = ::bson_iter_bool_unsafe(&top_iter);
          break;

        case BSON_TYPE_INT32:
          pval->open_integer() = ::bson_iter_int32_unsafe(&top_iter);
          break;

        case BSON_TYPE_INT64:
          pval->open_integer() = ::bson_iter_int64_unsafe(&top_iter);
          break;

        case BSON_TYPE_DOUBLE:
          pval->open_double() = ::bson_iter_double_unsafe(&top_iter);
          break;

        case BSON_TYPE_UTF8:
          str = ::bson_iter_utf8(&top_iter, &len);
          pval->open_utf8().append(str, len);
          break;

        case BSON_TYPE_BINARY:
          ::bson_iter_binary(&top_iter, nullptr, &len, &bytes);
          pval->open_binary().append(bytes, len);
          break;

        case BSON_TYPE_ARRAY:
        case BSON_TYPE_DOCUMENT:
          switch(type) {
            case BSON_TYPE_ARRAY:
              ::bson_iter_array(&top_iter, &len, &bytes);
              pval->open_array();
              break;

            case BSON_TYPE_DOCUMENT:
              ::bson_iter_document(&top_iter, &len, &bytes);
              pval->open_document();
              break;
          }

          if(len > 5) {
            auto& frm = stack.emplace_front();
            frm.parent = pval;
            frm.parent_iter = top_iter;

            if(::bson_iter_init_from_data(&top_iter, bytes, len)) {
              // open
              top_a = pval->m_stor.mut_ptr<Mongo_Array>();
              top_o = pval->m_stor.mut_ptr<Mongo_Document>();
              goto do_pack_loop_;
            }

            // invalid; shouldn't happen, but be tolerant anyway.
            top_iter = frm.parent_iter;
            stack.pop_front();
          }
          break;

        case BSON_TYPE_OID:
          pval->open_oid() = *::bson_iter_oid_unsafe(&top_iter);
          break;

        case BSON_TYPE_DATE_TIME:
          dur = milliseconds(::bson_iter_date_time(&top_iter));
          pval->open_datetime() = system_time() + dur;
          break;
      }
    }

    if(!stack.empty()) {
      auto& frm = stack.front();
      top_a = frm.parent->m_stor.mut_ptr<Mongo_Array>();
      top_o = frm.parent->m_stor.mut_ptr<Mongo_Document>();
      top_iter = frm.parent_iter;
      stack.pop_front();
      goto do_pack_loop_;
    }

    return true;
  }

}  // namespace poseidon
