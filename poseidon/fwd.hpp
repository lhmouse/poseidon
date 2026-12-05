// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_FWD_
#define POSEIDON_FWD_

#include "version.h"
#include <asteria/rocket/atomic.hpp>
#include <asteria/rocket/mutex.hpp>
#include <asteria/rocket/recursive_mutex.hpp>
#include <asteria/rocket/condition_variable.hpp>
#include <asteria/rocket/tinyfmt_str.hpp>
#include <asteria/rocket/tinyfmt_ln.hpp>
#include <asteria/rocket/unique_posix_fd.hpp>
#include <asteria/rocket/unique_posix_file.hpp>
#include <asteria/rocket/unique_posix_dir.hpp>
#include <asteria/rocket/shared_function.hpp>
#include <asteria/rocket/static_char_buffer.hpp>
#include <asteria/utils.hpp>
#include <array>
#include <string>
#include <vector>
#include <cxxabi.h>
#include <x86intrin.h>
#include <emmintrin.h>

extern "C++" void poseidon_module_main();  // see below

#define POSEIDON_HIDDEN_X_STRUCT(C, S)  \
  struct __attribute__((__visibility__("hidden"))) C::X_##S  \
    : S { using S::S, S::operator=;  }  // no semicolon

#define POSEIDON_VISIBILITY_HIDDEN   \
  __attribute__((__visibility__("hidden"))) inline

#define POSEIDON_USING(Ts)  \
  template<typename... Ts> using

namespace poseidon {
namespace noadl = poseidon;
namespace fwd {

// Aliases
using ::std::initializer_list;
using ::std::nullptr_t;
using ::std::max_align_t;
using ::std::int8_t;
using ::std::uint8_t;
using ::std::int16_t;
using ::std::uint16_t;
using ::std::int32_t;
using ::std::uint32_t;
using ::std::int64_t;
using ::std::uint64_t;
using ::std::intptr_t;
using ::std::uintptr_t;
using ::std::intmax_t;
using ::std::uintmax_t;
using ::std::ptrdiff_t;
using ::std::size_t;
using ::std::wint_t;
using ::std::exception;
using ::std::exception_ptr;
using ::std::type_info;
using ::std::pair;

using namespace ::std::literals;
using ::std::chrono::duration;
using ::std::chrono::time_point;
using ::std::chrono::system_clock;
using system_time = system_clock::time_point;
using ::std::chrono::steady_clock;
using steady_time = steady_clock::time_point;

using nanoseconds = ::std::chrono::duration<int64_t, ::std::nano>;
using milliseconds = ::std::chrono::duration<int64_t, ::std::milli>;
using seconds = ::std::chrono::duration<int, ::std::ratio<1>>;
using minutes = ::std::chrono::duration<int, ::std::ratio<60>>;
using hours = ::std::chrono::duration<int, ::std::ratio<3600>>;
using days = ::std::chrono::duration<int, ::std::ratio<86400>>;
using weeks = ::std::chrono::duration<int, ::std::ratio<604800>>;

using ::std::abs;
using ::std::static_pointer_cast;
using ::std::dynamic_pointer_cast;
using ::std::const_pointer_cast;
using ::std::chrono::duration_cast;
using ::std::chrono::time_point_cast;

using ::asteria::atomic;
using ::asteria::atomic_relaxed;
using ::asteria::atomic_acq_rel;
using ::asteria::atomic_seq_cst;
using plain_mutex = ::asteria::mutex;
using ::asteria::recursive_mutex;
using ::asteria::condition_variable;
using ::asteria::array;
using ::asteria::cow_vector;
using ::asteria::cow_hashmap;
using ::asteria::static_vector;
using ::asteria::cow_string;
using ::asteria::cow_bstring;
using ::asteria::cow_u16string;
using ::asteria::cow_u32string;
using ::asteria::phcow_string;
using ::asteria::shallow_string;
using ::asteria::linear_buffer;
using ::asteria::tinyfmt;
using ::asteria::tinyfmt_str;
using ::asteria::tinyfmt_ln;
using ::asteria::unique_posix_fd;
using ::asteria::unique_posix_file;
using ::asteria::unique_posix_dir;
using ::asteria::shared_function;
using charbuf_16 = ::asteria::static_char_buffer<16>;
using charbuf_256 = ::asteria::static_char_buffer<256>;

POSEIDON_USING(Ts) cow_bivector = cow_vector<pair<Ts...>>;
POSEIDON_USING(Ts) cow_dictionary = cow_hashmap<phcow_string, Ts..., phcow_string::hash>;
POSEIDON_USING(Ts) opt = ::asteria::optional<Ts...>;
POSEIDON_USING(Ts) vfn = void (Ts...);
POSEIDON_USING(Ts) uniptr = ::std::unique_ptr<Ts...>;
POSEIDON_USING(Ts) shptr = ::std::shared_ptr<Ts...>;
POSEIDON_USING(Ts) wkptr = ::std::weak_ptr<Ts...>;

using ::asteria::begin;
using ::asteria::end;
using ::asteria::swap;
using ::asteria::xswap;
using ::asteria::move;
using ::asteria::forward;
using ::asteria::forward_as_tuple;
using ::asteria::exchange;
using ::asteria::size;
using ::asteria::ssize;
using ::asteria::static_pointer_cast;
using ::asteria::dynamic_pointer_cast;
using ::asteria::const_pointer_cast;
using ::asteria::make_unique_handle;
using ::asteria::min;
using ::asteria::max;
using ::asteria::clamp;
using ::asteria::clamp_cast;
using ::asteria::is_any_of;
using ::asteria::is_none_of;
using ::asteria::all_of;
using ::asteria::any_of;
using ::asteria::none_of;
using ::asteria::nullopt;

using ::asteria::xstrlen;
using ::asteria::xstrchr;
using ::asteria::xstrcmp;
using ::asteria::xstreq;
using ::asteria::xstrpcpy;
using ::asteria::xstrrpcpy;
using ::asteria::xmemchr;
using ::asteria::xmemcmp;
using ::asteria::xmemeq;
using ::asteria::xmempset;
using ::asteria::xmemrpset;
using ::asteria::xmempcpy;
using ::asteria::xmemrpcpy;

using ::asteria::format;
using ::asteria::sformat;

template<typename xValue, typename... xArgs>
ASTERIA_ALWAYS_INLINE
uniptr<xValue>
new_uni(xArgs&&... args)
  {
    return ::std::make_unique<xValue>(forward<xArgs>(args)...);
  }

template<typename xValue>
ASTERIA_ALWAYS_INLINE
uniptr<typename ::std::decay<xValue>::type>
new_uni(xValue&& value)
  {
    return ::std::make_unique<typename ::std::decay<xValue>::type>(forward<xValue>(value));
  }

template<typename xValue, typename... xArgs>
ASTERIA_ALWAYS_INLINE
shptr<xValue>
new_sh(xArgs&&... args)
  {
    return ::std::make_shared<xValue>(forward<xArgs>(args)...);
  }

template<typename xValue>
ASTERIA_ALWAYS_INLINE
shptr<typename ::std::decay<xValue>::type>
new_sh(xValue&& value)
  {
    return ::std::make_shared<typename ::std::decay<xValue>::type>(forward<xValue>(value));
  }

struct chars_view
  {
    const char* p;
    size_t n;

    constexpr chars_view(nullptr_t = nullptr) noexcept
      :
        p(nullptr), n(0U)
      {
      }

    constexpr chars_view(const char* xp, size_t xn) noexcept
      :
        p(xp), n(xn)
      {
      }

    constexpr chars_view(const char* xs) noexcept
      :
        p(xs), n(xs ? ::asteria::xstrlen(xs) : 0U)
      {
      }

    template<typename traitsT, typename allocT>
    constexpr chars_view(const ::std::basic_string<char, traitsT, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<typename allocT>
    constexpr chars_view(const ::std::vector<char, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<size_t N>
    constexpr chars_view(const ::std::array<char, N>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

#ifdef __cpp_lib_string_view
    template<typename traitsT>
    constexpr chars_view(const ::std::basic_string_view<char, traitsT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }
#endif

    constexpr chars_view(const ::asteria::shallow_string rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<size_t N>
    constexpr chars_view(const char (*ps)[N]) noexcept
      :
        p(*ps), n((ASTERIA_ASSERT(*(*ps + N - 1) == '\0'), N - 1))
      {
      }

    template<typename allocT>
    constexpr chars_view(const ::asteria::basic_cow_string<char, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<typename allocT>
    constexpr chars_view(const ::asteria::basic_tinyfmt_str<char, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<typename allocT>
    constexpr chars_view(const ::asteria::basic_linear_buffer<char, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<typename allocT>
    constexpr chars_view(const ::asteria::basic_tinyfmt_ln<char, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<size_t... Ns>
    constexpr chars_view(const ::asteria::array<char, Ns...>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<typename allocT>
    constexpr chars_view(const ::asteria::cow_vector<char, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    template<size_t N, typename allocT>
    constexpr chars_view(const ::asteria::static_vector<char, N, allocT>& rs) noexcept
      :
        p(rs.data()), n(rs.size())
      {
      }

    // Returns the first character. Depending on the nature of the source string,
    // reading one character past the end might be allowed, so we don't check
    // whether `n` equals zero here.
    constexpr
    char
    operator*() const noexcept
      {
        return *(this->p);
      }

    constexpr
    char
    operator[](size_t index) const noexcept
      {
        return ASTERIA_ASSERT(index <= this->n), *(this->p + index);
      }

    // Moves the view to the left.
    constexpr
    chars_view
    operator<<(size_t dist) const noexcept
      {
        return chars_view(this->p - dist, this->n + dist);
      }

    constexpr
    chars_view&
    operator<<=(size_t dist) & noexcept
      {
        return *this = *this << dist;
      }

    // Moves the view to the right.
    constexpr
    chars_view
    operator>>(size_t dist) const noexcept
      {
        return chars_view(this->p + dist, this->n - dist);
      }

    constexpr
    chars_view&
    operator>>=(size_t dist) & noexcept
      {
        return *this = *this >> dist;
      }

    // Makes a copy.
    explicit operator
    cow_string() const
      {
        return cow_string(this->p, this->n);
      }
  };

inline
tinyfmt&
operator<<(tinyfmt& fmt, chars_view data)
  {
    return fmt.putn(data.p, data.n);
  }

inline
chars_view
sview(const char* str) noexcept
  {
    return chars_view(str, ::strlen(str));
  }

inline
chars_view
snview(const char* str, size_t n) noexcept
  {
    return chars_view(str, ::strnlen(str, n));
  }

constexpr
bool
operator==(chars_view lhs, chars_view rhs) noexcept
  {
    return (lhs.n == rhs.n) && (::asteria::xmemcmp(lhs.p, rhs.p, lhs.n) == 0);
  }

constexpr
bool
operator==(chars_view lhs, const char* rhs) noexcept
  {
    return (lhs.n == ::asteria::xstrlen(rhs)) && (::asteria::xmemcmp(lhs.p, rhs, lhs.n) == 0);
  }

constexpr
bool
operator==(const char* lhs, chars_view rhs) noexcept
  {
    return (::asteria::xstrlen(lhs) == rhs.n) && (::asteria::xmemcmp(lhs, rhs.p, rhs.n) == 0);
  }

constexpr
bool
operator!=(chars_view lhs, chars_view rhs) noexcept
  {
    return (lhs.n != rhs.n) || (::asteria::xmemcmp(lhs.p, rhs.p, lhs.n) != 0);
  }

constexpr
bool
operator!=(chars_view lhs, const char* rhs) noexcept
  {
    return (lhs.n != ::asteria::xstrlen(rhs)) || (::asteria::xmemcmp(lhs.p, rhs, lhs.n) != 0);
  }

constexpr
bool
operator!=(const char* lhs, chars_view rhs) noexcept
  {
    return (::asteria::xstrlen(lhs) != rhs.n) || (::asteria::xmemcmp(lhs, rhs.p, rhs.n) != 0);
  }

////////////////////////////////////////////////////////////////////////////
}  // namespace fwd
using namespace fwd;

// Log helpers
class Abstract_Log_Composer
  {
  private:
    const char* m_func;
    const char* m_file;
    uint32_t m_line;

  public:
    Abstract_Log_Composer(const char* func, const char* file, uint32_t line) noexcept
      :
        m_func(func), m_file(file), m_line(line)
      {
      }

  public:
    Abstract_Log_Composer(const Abstract_Log_Composer&) = delete;
    Abstract_Log_Composer& operator=(const Abstract_Log_Composer&) & = delete;
    virtual ~Abstract_Log_Composer() = default;

    const char*
    func() const noexcept
      {
        return this->m_func;
      }

    const char*
    file() const noexcept
      {
        return this->m_file;
      }

    uint32_t
    line() const noexcept
      {
        return this->m_line;
      }

    virtual
    void
    compose(tinyfmt& fmt) const = 0;
  };

template<class xCompose>
class Log_Composer
  :
    public Abstract_Log_Composer
  {
  private:
    static_assert(::std::is_nothrow_copy_constructible<xCompose>::value, "!nothrow copy");
    static_assert(::std::is_nothrow_move_constructible<xCompose>::value, "!nothrow move");
    xCompose m_compose;

  public:
    Log_Composer(const char* func, const char* file, uint32_t line, const xCompose& c) noexcept
      :
        Abstract_Log_Composer(func, file, line), m_compose(c)
      {
      }

    Log_Composer(const char* func, const char* file, uint32_t line, xCompose&& c) noexcept
      :
        Abstract_Log_Composer(func, file, line), m_compose(move(c))
      {
      }

  public:
    virtual
    void
    compose(tinyfmt& fmt) const override
      {
        this->m_compose(fmt);
      }
  };

template<class xCompose>
Log_Composer<typename ::std::decay<xCompose>::type>
make_log_composer(const char* func, const char* file, uint32_t line, xCompose&& c)
  {
    return Log_Composer<typename ::std::decay<xCompose>::type>(
                             func, file, line, forward<xCompose>(c));
  }

__attribute__((__const__, __leaf__))
bool
is_log_enabled(uint8_t level) noexcept;

bool
push_log_message(uint8_t level, const Abstract_Log_Composer& composer) noexcept;

::std::runtime_error
create_runtime_error(const Abstract_Log_Composer& composer);

// Compose a log message and enqueue it into the global logger. The `TEMPLATE`
// argument shall be a list of string literals in parentheses. Multiple strings
// are joined with line separators. `format()` is to be found via ADL.
#define POSEIDON_LOG_(LEVEL, TEMPLATE, ...)  \
  (::poseidon::is_log_enabled(LEVEL)  \
   && ::poseidon::push_log_message(LEVEL, ::poseidon::make_log_composer(  \
             __func__, __FILE__, __LINE__,  \
             [&](::asteria::tinyfmt& fmt_Fgc8rb56) {  \
               using ::asteria::format;  \
               format(fmt_Fgc8rb56,  \
                   (::asteria::make_string_template TEMPLATE), ##__VA_ARGS__);  \
             })))

#define POSEIDON_LOG_FATAL(...)   POSEIDON_LOG_(0, __VA_ARGS__)
#define POSEIDON_LOG_ERROR(...)   POSEIDON_LOG_(1, __VA_ARGS__)
#define POSEIDON_LOG_WARN(...)    POSEIDON_LOG_(2, __VA_ARGS__)
#define POSEIDON_LOG_INFO(...)    POSEIDON_LOG_(3, __VA_ARGS__)
#define POSEIDON_LOG_DEBUG(...)   POSEIDON_LOG_(4, __VA_ARGS__)
#define POSEIDON_LOG_TRACE(...)   POSEIDON_LOG_(5, __VA_ARGS__)

// Throws an `std::runtime_error` object. The `TEMPLATE` argument shall be a
// list of string literals in parentheses. Multiple strings are joined with
// line separators. `format()` is to be found via ADL.
#define POSEIDON_THROW(TEMPLATE, ...)  \
  (throw ::poseidon::create_runtime_error(::poseidon::make_log_composer(  \
             __func__, __FILE__, __LINE__,  \
             [&](::asteria::tinyfmt& fmt_Fgc8rb56) {  \
               using ::asteria::format;  \
               format(fmt_Fgc8rb56,  \
                   (::asteria::make_string_template TEMPLATE), ##__VA_ARGS__);  \
             })))

#define POSEIDON_CATCH_EVERYTHING(...)  \
  do  \
    try { static_cast<void>(__VA_ARGS__);  }  \
    catch(::std::exception& ex_si8R)  \
    { POSEIDON_LOG_WARN(("POSEIDON_CATCH_EVERYTHING: $1"), ex_si8R);  }  \
  while(false)  // no semicolon

#define POSEIDON_CHECK(...)  \
  (static_cast<bool>(__VA_ARGS__)  \
    ? void()  \
    : POSEIDON_THROW(("POSEIDON_CHECK: " #__VA_ARGS__)));

// Base types
class UUID;
class DateTime;
class Config_File;
class Appointment;
class Abstract_Timer;
class Abstract_Task;
class Abstract_Deflator;
class Abstract_Inflator;

// Fiber types
class Abstract_Fiber;
class Abstract_Future;
class DNS_Query_Future;
class Read_File_Future;
class MySQL_Query_Future;
class MySQL_Check_Table_Future;
class Mongo_Query_Future;
class Redis_Query_Future;
class Redis_Scan_and_Get_Future;

// Socket types
enum IP_Address_Class : uint8_t;
enum Socket_State : uint8_t;
class IPv6_Address;
class Abstract_Socket;
class TCP_Acceptor;
class UDP_Socket;
class TCP_Socket;
class SSL_Socket;
class HTTP_Server_Session;
class HTTP_Client_Session;
class HTTPS_Server_Session;
class HTTPS_Client_Session;
class WS_Server_Session;
class WS_Client_Session;
class WSS_Server_Session;
class WSS_Client_Session;
class DNS_Connect_Task;

// HTTP and WebSocket types
enum HTTP_Version : uint16_t;
enum HTTP_Method_Number : uint64_t;
enum HTTP_Status : uint16_t;
enum WS_Opcode : uint8_t;
enum WS_Status : uint16_t;
class HTTP_Method;
class HTTP_Value;
class HTTP_Field_Name;
class HTTP_Header_Parser;
class HTTP_Query_Parser;
struct HTTP_Request_Headers;
class HTTP_Request_Parser;
struct HTTP_Response_Headers;
class HTTP_Response_Parser;
struct WebSocket_Frame_Header;
class WebSocket_Frame_Parser;
class WebSocket_Deflator;

// MySQL types
enum MySQL_Column_Type : uint8_t;
enum MySQL_Index_Type : uint8_t;
enum MySQL_Engine_Type : uint8_t;
enum MySQL_Value_Type : uint8_t;
class MySQL_Value;
class MySQL_Connection;
struct MySQL_Table_Column;
struct MySQL_Table_Index;
struct MySQL_Table_Structure;

// MongoDB types
enum Mongo_Value_Type : uint8_t;
class Mongo_Value;
using Mongo_Array = cow_vector<Mongo_Value>;
using Mongo_Document = cow_bivector<cow_string, Mongo_Value>;
class Mongo_Connection;

// Redis types
enum Redis_Value_Type : uint8_t;
class Redis_Value;
using Redis_Array = cow_vector<Redis_Value>;
class Redis_Connection;

// Easy types
// Being 'easy' means all callbacks are invoked in fibers and can perform
// async/await operations. These are suitable for agile development.
enum Easy_Stream_Event : uint8_t;  // TCP, SSL
enum Easy_HTTP_Event : uint8_t;  // HTTP, HTTPS
enum Easy_HWS_Event : uint8_t;  // HTTP+WS, HTTPS+WSS
enum Easy_WS_Event : uint8_t;  // WS, WSS
class Easy_Timer;
class Easy_UDP_Server;
class Easy_UDP_Client;
class Easy_TCP_Server;
class Easy_HTTP_Server;
class Easy_HWS_Server;
class Easy_WS_Server;
class Easy_SSL_Server;
class Easy_HTTPS_Server;
class Easy_HWSS_Server;
class Easy_WSS_Server;
class Easy_TCP_Client;
class Easy_HTTP_Client;
class Easy_WS_Client;
class Easy_SSL_Client;
class Easy_HTTPS_Client;
class Easy_WSS_Client;

// Singletons
extern const ::locale_t c_locale;
extern const cow_string hostname;
extern const cow_string empty_cow_string;
extern const phcow_string empty_phcow_string;

extern class Main_Config main_config;
extern class Logger logger;

extern class Timer_Scheduler timer_scheduler;
extern class Task_Scheduler task_scheduler;
extern class Network_Scheduler network_scheduler;
extern class Fiber_Scheduler fiber_scheduler;
extern class MySQL_Connector mysql_connector;
extern class Mongo_Connector mongo_connector;
extern class Redis_Connector redis_connector;

// Entry point procedure for modules
// This function is to be defined by users. It will be called after a module
// is loaded.
using ::poseidon_module_main;

}  // namespace poseidon
#endif
