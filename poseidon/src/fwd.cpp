// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "xprecompiled.hpp"
#include "../fwd.hpp"
#include "../static/main_config.hpp"
#include "../static/fiber_scheduler.hpp"
#include "../static/logger.hpp"
#include "../static/timer_scheduler.hpp"
#include "../static/task_scheduler.hpp"
#include "../static/network_scheduler.hpp"
#include "../static/mysql_connector.hpp"
#include "../static/mongo_connector.hpp"
#include "../static/redis_connector.hpp"
#include <asteria/utils.hpp>
#include <locale.h>
#define UNW_LOCAL_ONLY  1
#include <libunwind.h>
namespace poseidon {
namespace {

::locale_t
do_create_c_locale()
  {
    ::locale_t loc = ::newlocale(0, "C.UTF-8", nullptr);
    if(!loc)
      loc = ::newlocale(0, "C", nullptr);
    if(!loc)
      ASTERIA_TERMINATE(("Could not initialize C locale: ${errno:full}"));
    return loc;
  }

cow_string
do_get_hostname()
  {
    char str[HOST_NAME_MAX];
    if(::gethostname(str, sizeof(str)) != 0)
      ASTERIA_TERMINATE(("Could not read hostname: ${errno:full}"));
    return cow_string(str, ::strnlen(str, sizeof(str)));
  }

}  // namespace

const ::locale_t c_locale = do_create_c_locale();
const cow_string hostname = do_get_hostname();
const cow_string empty_cow_string;
const phcow_string empty_phcow_string;

alignas(::std::hardware_constructive_interference_size) Main_Config main_config;
alignas(::std::hardware_constructive_interference_size) Logger logger;

alignas(::std::hardware_constructive_interference_size) Timer_Scheduler timer_scheduler;
alignas(::std::hardware_constructive_interference_size) Task_Scheduler task_scheduler;
alignas(::std::hardware_constructive_interference_size) Network_Scheduler network_scheduler;
alignas(::std::hardware_constructive_interference_size) Fiber_Scheduler fiber_scheduler;
alignas(::std::hardware_constructive_interference_size) MySQL_Connector mysql_connector;
alignas(::std::hardware_constructive_interference_size) Mongo_Connector mongo_connector;
alignas(::std::hardware_constructive_interference_size) Redis_Connector redis_connector;

bool
is_log_enabled(uint8_t level) noexcept
  {
    return logger.enabled(level);
  }

bool
push_log_message(uint8_t level, const Abstract_Log_Composer& composer) noexcept
  try {
    tinyfmt_str fmt;
    composer.compose(fmt);
    cow_string sbuf = fmt.extract_string();
    sbuf.erase(sbuf.rfind_not_of(" \t\r\n") + 1);

    logger.enqueue(level, composer.func(), composer.file(), composer.line(), sbuf);
    return true;
  }
  catch(::std::exception& stdex) {
    ::fprintf(stderr,
        "WARNING: Caught an exception when writting log: %s\n"
        "[exception class `%s`]\n",
        stdex.what(), typeid(stdex).name());

    // Ignore the error and move on.
    return false;
  }

::std::runtime_error
create_runtime_error(const Abstract_Log_Composer& composer)
  {
    tinyfmt_str fmt;
    composer.compose(fmt);
    ::std::string sbuf(fmt.c_str(), fmt.length());
    sbuf.erase(sbuf.find_last_not_of(" \t\r\n") + 1);

    // Append the source location and function name.
    ::asteria::ascii_numput nump;
    nump.put_DU(composer.line());
    sbuf += "\n[thrown from function `";
    sbuf += composer.func();
    sbuf += "` at '";
    sbuf += composer.file();
    sbuf += ":";
    sbuf.append(nump.data(), nump.size());
    sbuf += "']";

    ::unw_context_t unw_ctx;
    ::unw_cursor_t unw_top;
    if((::unw_getcontext(&unw_ctx) == 0) && (::unw_init_local(&unw_top, &unw_ctx) == 0)) {
      sbuf += "\n[stack backtrace:";

      // Calculate the number of caller frames.
      size_t nframes = 0;
      ::unw_cursor_t unw_cur = unw_top;
      while(::unw_step(&unw_cur) > 0)
        nframes ++;

      nump.put_DU(nframes);
      static_vector<char, 8> numfield(nump.size(), ' ');

      // Append frames to the exception message.
      nframes = 0;
      unw_cur = unw_top;
      while(::unw_step(&unw_cur) > 0) {
        // * frame index
        nump.put_DU(++ nframes);
        ::std::reverse_copy(nump.begin(), nump.end(), numfield.mut_rbegin());
        sbuf += "\n  ";
        sbuf.append(numfield.data(), numfield.size());
        sbuf += ") ";

        // * instruction pointer
        ::unw_word_t unw_offset;
        ::unw_get_reg(&unw_cur, UNW_REG_IP, &unw_offset);
        nump.put_XU(unw_offset);
        sbuf.append(nump.data(), nump.size());

        char unw_name[1024];
        if(::unw_get_proc_name(&unw_cur, unw_name, sizeof(unw_name), &unw_offset) != 0)
          sbuf += " (unknown)";
        else {
          // * function signature and offset
          sbuf += " `";
          sbuf += unw_name;
          sbuf += "`";
          if(unw_offset > 0) {
            sbuf += "+";
            nump.put_XU(unw_offset);
            sbuf.append(nump.data(), nump.size());
          }
        }
      }

      sbuf += "\n  -- end of stack backtrace]";
    }

    return ::std::runtime_error(sbuf);
  }

}  // namespace poseidon
