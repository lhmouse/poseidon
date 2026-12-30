## Copyright (C) 2024-2026 LH_Mouse <lh_mouse@126.com>
##
## Permission to use, copy, modify, and/or distribute this
## software for any purpose with or without fee is hereby granted.
##
## THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
## WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
## WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL
## THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR
## CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
## LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT,
## NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
## CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

project('poseidon',
        'cpp',
        version: '0.3.alpha',
        license: 'BSD-3-Clause',
        default_options: [ 'cpp_std=c++17', 'warning_level=2' ],
        meson_version: '>= 1.10.0')

project_url = 'https://github.com/lhmouse/poseidon'
project_bugs = 'lh_mouse@126.com'

#===========================================================
# List of files
#===========================================================

poseidon_include = [
  'poseidon/fwd.hpp', 'poseidon/utils.hpp', 'poseidon/details/openssl_fwd.hpp',
  'poseidon/details/zlib_fwd.hpp', 'poseidon/static/main_config.hpp',
  'poseidon/static/logger.hpp', 'poseidon/static/timer_scheduler.hpp',
  'poseidon/static/fiber_scheduler.hpp', 'poseidon/static/task_scheduler.hpp',
  'poseidon/static/network_scheduler.hpp', 'poseidon/base/uuid.hpp',
  'poseidon/base/datetime.hpp', 'poseidon/base/config_file.hpp',
  'poseidon/base/abstract_timer.hpp', 'poseidon/base/abstract_task.hpp',
  'poseidon/base/abstract_deflator.hpp', 'poseidon/base/abstract_inflator.hpp',
  'poseidon/base/once.hpp', 'poseidon/base/mutex.hpp', 'poseidon/base/recursive_mutex.hpp',
  'poseidon/fiber/abstract_fiber.hpp', 'poseidon/fiber/abstract_future.hpp',
  'poseidon/fiber/dns_query_future.hpp', 'poseidon/fiber/read_file_future.hpp',
  'poseidon/socket/enums.hpp', 'poseidon/socket/ipv6_address.hpp',
  'poseidon/socket/abstract_socket.hpp', 'poseidon/socket/udp_socket.hpp',
  'poseidon/socket/tcp_acceptor.hpp', 'poseidon/socket/tcp_socket.hpp',
  'poseidon/socket/ssl_socket.hpp', 'poseidon/socket/http_server_session.hpp',
  'poseidon/socket/http_client_session.hpp', 'poseidon/socket/https_server_session.hpp',
  'poseidon/socket/https_client_session.hpp', 'poseidon/socket/ws_server_session.hpp',
  'poseidon/socket/ws_client_session.hpp', 'poseidon/socket/wss_server_session.hpp',
  'poseidon/socket/wss_client_session.hpp', 'poseidon/socket/dns_connect_task.hpp',
  'poseidon/http/enums.hpp', 'poseidon/http/http_method.hpp', 'poseidon/http/http_value.hpp',
  'poseidon/http/http_field_name.hpp', 'poseidon/http/http_header_parser.hpp',
  'poseidon/http/http_query_parser.hpp', 'poseidon/http/http_request_headers.hpp',
  'poseidon/http/http_request_parser.hpp', 'poseidon/http/http_response_headers.hpp',
  'poseidon/http/http_response_parser.hpp', 'poseidon/http/websocket_frame_header.hpp',
  'poseidon/http/websocket_frame_parser.hpp', 'poseidon/http/websocket_deflator.hpp',
  'poseidon/details/mysql_fwd.hpp', 'poseidon/static/mysql_connector.hpp',
  'poseidon/mysql/enums.hpp', 'poseidon/mysql/mysql_table_structure.hpp',
  'poseidon/mysql/mysql_value.hpp', 'poseidon/mysql/mysql_table_column.hpp',
  'poseidon/mysql/mysql_table_index.hpp', 'poseidon/mysql/mysql_connection.hpp',
  'poseidon/fiber/mysql_query_future.hpp', 'poseidon/fiber/mysql_check_table_future.hpp',
  'poseidon/details/mongo_fwd.hpp', 'poseidon/static/mongo_connector.hpp',
  'poseidon/mongo/enums.hpp', 'poseidon/mongo/mongo_value.hpp',
  'poseidon/mongo/mongo_connection.hpp', 'poseidon/fiber/mongo_query_future.hpp',
  'poseidon/details/redis_fwd.hpp', 'poseidon/static/redis_connector.hpp',
  'poseidon/redis/enums.hpp', 'poseidon/redis/redis_value.hpp',
  'poseidon/redis/redis_connection.hpp', 'poseidon/fiber/redis_query_future.hpp',
  'poseidon/fiber/redis_scan_and_get_future.hpp', 'poseidon/base/appointment.hpp',
  'poseidon/geometry.hpp',
  'poseidon/easy/static.hpp', 'poseidon/easy/easy_timer.hpp',
  'poseidon/easy/easy_udp_server.hpp', 'poseidon/easy/easy_udp_client.hpp',
  'poseidon/easy/easy_tcp_server.hpp', 'poseidon/easy/easy_http_server.hpp',
  'poseidon/easy/easy_hws_server.hpp', 'poseidon/easy/easy_ws_server.hpp',
  'poseidon/easy/easy_ssl_server.hpp', 'poseidon/easy/easy_https_server.hpp',
  'poseidon/easy/easy_hwss_server.hpp', 'poseidon/easy/easy_wss_server.hpp',
  'poseidon/easy/easy_tcp_client.hpp', 'poseidon/easy/easy_http_client.hpp',
  'poseidon/easy/easy_ws_client.hpp', 'poseidon/easy/easy_ssl_client.hpp',
  'poseidon/easy/easy_https_client.hpp', 'poseidon/easy/easy_wss_client.hpp' ]

poseidon_src_min = [
  'poseidon/src/fwd.cpp', 'poseidon/src/utils.cpp', 'poseidon/src/static/main_config.cpp',
  'poseidon/src/static/logger.cpp', 'poseidon/src/static/timer_scheduler.cpp',
  'poseidon/src/static/fiber_scheduler.cpp', 'poseidon/src/static/task_scheduler.cpp',
  'poseidon/src/static/network_scheduler.cpp', 'poseidon/src/base/uuid.cpp',
  'poseidon/src/base/datetime.cpp', 'poseidon/src/base/config_file.cpp',
  'poseidon/src/base/abstract_timer.cpp', 'poseidon/src/base/abstract_task.cpp',
  'poseidon/src/base/abstract_deflator.cpp', 'poseidon/src/base/abstract_inflator.cpp',
  'poseidon/src/base/once.cpp', 'poseidon/src/base/mutex.cpp',
  'poseidon/src/fiber/abstract_fiber.cpp', 'poseidon/src/fiber/abstract_future.cpp',
  'poseidon/src/fiber/dns_query_future.cpp', 'poseidon/src/fiber/read_file_future.cpp',
  'poseidon/src/socket/ipv6_address.cpp', 'poseidon/src/socket/abstract_socket.cpp',
  'poseidon/src/socket/udp_socket.cpp', 'poseidon/src/socket/tcp_acceptor.cpp',
  'poseidon/src/socket/tcp_socket.cpp', 'poseidon/src/socket/ssl_socket.cpp',
  'poseidon/src/socket/http_server_session.cpp', 'poseidon/src/socket/http_client_session.cpp',
  'poseidon/src/socket/https_server_session.cpp', 'poseidon/src/socket/https_client_session.cpp',
  'poseidon/src/socket/ws_server_session.cpp', 'poseidon/src/socket/ws_client_session.cpp',
  'poseidon/src/socket/wss_server_session.cpp', 'poseidon/src/socket/wss_client_session.cpp',
  'poseidon/src/socket/dns_connect_task.cpp', 'poseidon/src/http/http_method.cpp',
  'poseidon/src/http/http_value.cpp',
  'poseidon/src/http/http_field_name.cpp', 'poseidon/src/http/http_header_parser.cpp',
  'poseidon/src/http/http_query_parser.cpp', 'poseidon/src/http/http_request_headers.cpp',
  'poseidon/src/http/http_request_parser.cpp', 'poseidon/src/http/http_response_headers.cpp',
  'poseidon/src/http/http_response_parser.cpp', 'poseidon/src/http/websocket_deflator.cpp',
  'poseidon/src/http/websocket_frame_header.cpp', 'poseidon/src/http/websocket_frame_parser.cpp',
  'poseidon/src/static/mysql_connector.cpp', 'poseidon/src/mysql/mysql_table_structure.cpp',
  'poseidon/src/mysql/mysql_value.cpp', 'poseidon/src/mysql/mysql_table_column.cpp',
  'poseidon/src/mysql/mysql_table_index.cpp', 'poseidon/src/mysql/mysql_connection.cpp',
  'poseidon/src/fiber/mysql_query_future.cpp', 'poseidon/src/fiber/mysql_check_table_future.cpp',
  'poseidon/src/static/mongo_connector.cpp', 'poseidon/src/mongo/mongo_value.cpp',
  'poseidon/src/mongo/mongo_connection.cpp', 'poseidon/src/fiber/mongo_query_future.cpp',
  'poseidon/src/static/redis_connector.cpp', 'poseidon/src/redis/redis_value.cpp',
  'poseidon/src/redis/redis_connection.cpp', 'poseidon/src/fiber/redis_query_future.cpp',
  'poseidon/src/fiber/redis_scan_and_get_future.cpp', 'poseidon/src/base/appointment.cpp',
  'poseidon/src/geometry.cpp' ]

poseidon_src_easy = [
  'poseidon/src/easy/static.cpp', 'poseidon/src/easy/easy_timer.cpp',
  'poseidon/src/easy/easy_udp_server.cpp', 'poseidon/src/easy/easy_udp_client.cpp',
  'poseidon/src/easy/easy_tcp_server.cpp', 'poseidon/src/easy/easy_http_server.cpp',
  'poseidon/src/easy/easy_hws_server.cpp', 'poseidon/src/easy/easy_ws_server.cpp',
  'poseidon/src/easy/easy_ssl_server.cpp', 'poseidon/src/easy/easy_https_server.cpp',
  'poseidon/src/easy/easy_hwss_server.cpp', 'poseidon/src/easy/easy_wss_server.cpp',
  'poseidon/src/easy/easy_tcp_client.cpp', 'poseidon/src/easy/easy_http_client.cpp',
  'poseidon/src/easy/easy_ws_client.cpp', 'poseidon/src/easy/easy_ssl_client.cpp',
  'poseidon/src/easy/easy_https_client.cpp', 'poseidon/src/easy/easy_wss_client.cpp' ]

poseidon_etc = [
  'etc/poseidon/main.conf', 'etc/poseidon/ssl/test.crt', 'etc/poseidon/ssl/test.key' ]

example_src = [
  'example/udp_echo_server.cpp', 'example/tcp_echo_server.cpp',
  'example/ssl_echo_server.cpp',
  'example/hws_server.cpp', 'example/http_client.cpp', 'example/ws_client.cpp',
  'example/hwss_server.cpp', 'example/https_client.cpp', 'example/wss_client.cpp' ]

test_src = [
  'test/utils.cpp', 'test/ipv6_address.cpp', 'test/uuid.cpp', 'test/datetime.cpp',
  'test/once.cpp', 'test/mutex.cpp', 'test/recursive_mutex.cpp',
  'test/http_value.cpp', 'test/http_field_name.cpp', 'test/http_header_parser.cpp',
  'test/http_query_parser.cpp', 'test/websocket_frame_header.cpp', 'test/mysql_value.cpp',
  'test/websocket_handshake.cpp', 'test/mysql_connection.cpp', 'test/mongo_value.cpp',
  'test/mongo_connection.cpp', 'test/redis_value.cpp', 'test/redis_connection.cpp',
  'test/geometry.cpp', 'test/http_method.cpp', 'test/http_request_parser.cpp',
  'test/http_response_headers.cpp', 'test/websocket_frame_parser.cpp' ]

#===========================================================
# Global configuration
#===========================================================

cxx = meson.get_compiler('cpp')
cxx_is_i386 = cxx.has_define('__i386__')
cxx_is_amd64 = cxx.has_define('__amd64__')

add_project_arguments(
    '-D_FILE_OFFSET_BITS=64', '-D_POSIX_C_SOURCE=200809', '-D_GNU_SOURCE',
    '-fstack-protector-strong', '-fvisibility-inlines-hidden',
    '-fstrict-aliasing', '-fstrict-overflow', '-fmerge-all-constants',
    '-fno-rounding-math', '-fno-math-errno', '-fno-trapping-math',
    '-fno-semantic-interposition', '-fno-plt',
    '-fno-omit-frame-pointer', '-momit-leaf-frame-pointer',
    '-Werror=conversion', '-Werror=sign-compare', '-Werror=sign-conversion',
    '-Werror=write-strings', '-Werror=return-type', '-Werror=double-promotion',
    '-Werror=non-virtual-dtor',
    '-Wzero-as-null-pointer-constant', '-Wmissing-declarations', '-Wswitch-enum',
    '-Wmissing-field-initializers', '-Wshadow', '-Wunused-function',
    '-Wunused-label', '-Wunused-local-typedefs', '-Wunused-but-set-variable',
    '-Wunused-but-set-parameter',
    '-Wno-redundant-move', '-Wno-missing-braces',
    cxx.get_supported_arguments(
      '-masm=intel', '-msse4.2', '-msahf', '-mcx16', '-fno-ident',
      '-fno-devirtualize-speculatively', '-fimplicit-constexpr',
      '-Wsuggest-attribute=noreturn', '-Wno-option-ignored', '-Wno-string-plus-int',
      '-Wno-unused-command-line-argument', '-Wno-unqualified-std-cast-call',
      '-Wno-bitwise-instead-of-logical', '-Wno-potentially-evaluated-expression'),
    language: 'cpp')

if get_option('enable-avx2') and (cxx_is_i386 or cxx_is_amd64)
  add_project_arguments('-mavx2', language: 'cpp')
endif

if get_option('enable-debug-checks')
  add_project_arguments('-D_GLIBCXX_DEBUG', '-D_LIBCPP_DEBUG', language: 'cpp')
endif

#===========================================================
# Dependencies
#===========================================================

dep_pthread = dependency('threads')
dep_asteria = dependency('asteria')
dep_libunwind = dependency('libunwind')
dep_openssl = dependency('openssl', version: '>= 3.0.0')
dep_zlib = dependency('zlib', version: '>= 1.2.9')
dep_llhttp = dependency('llhttp')

dep_mysqlclient = dependency('mysqlclient')
dep_bson = dependency('bson2')
dep_mongoc = dependency('mongoc2')
dep_hiredis = dependency('hiredis')
dep_zstd = dependency('libzstd')
dep_sasl2 = dependency('libsasl2')

#===========================================================
# Rules for headers
#===========================================================

ver = { 'abi_major': meson.project_version().split('.')[0],
        'abi_minor': meson.project_version().split('.')[1],
        'abi_string': meson.project_version(),
        'project_url': project_url,
        'project_bugs': project_bugs }

version_h = configure_file(output: 'version.h',
                           input: 'poseidon/version.h.in',
                           configuration: ver,
                           install: false)

install_headers(version_h, subdir: 'poseidon')
install_headers(poseidon_include, preserve_path: true)

#===========================================================
# Rules for 'lib/libposeidon.so'
#===========================================================

libposeidon_minimal = shared_library('poseidon-minimal',
      build_subdir: 'lib',
      implicit_include_directories: false,
      include_directories: include_directories('.'),
      cpp_pch: 'poseidon/src/xprecompiled.hpp',
      sources: [ version_h, poseidon_src_min ],
      dependencies: [ dep_pthread, dep_asteria, dep_libunwind, dep_openssl,
                      dep_zlib, dep_llhttp, dep_mysqlclient, dep_bson, dep_mongoc,
                      dep_hiredis, dep_zstd, dep_sasl2 ],
      link_args: [ '-Wl,--no-undefined' ],
      soversion: ver['abi_major'],
      version: '.'.join([ ver['abi_major'], ver['abi_minor'], '0' ]),
      install: true)

libposeidon = shared_library('poseidon',
      build_subdir: 'lib',
      implicit_include_directories: false,
      include_directories: include_directories('.'),
      cpp_pch: 'poseidon/src/xprecompiled.hpp',
      sources: [ version_h, poseidon_src_easy ],
      dependencies: [ dep_pthread, dep_asteria ],
      link_with: libposeidon_minimal,
      link_args: [ '-Wl,--no-undefined' ],
      soversion: ver['abi_major'],
      version: '.'.join([ ver['abi_major'], ver['abi_minor'], '0' ]),
      install: true)

import('pkgconfig').generate(libposeidon_minimal,
      name: 'poseidon-minimal',
      url: project_url,
      description: 'The Poseidon Server Framework is a modern framework for '
                   + 'game server development, with support for plain TCP, '
                   + 'TCP over SSL/TLS, UDP, HTTP, WebSocket, MySQL, MongoDB, '
                   + 'Redis, and coroutines.')

import('pkgconfig').generate(libposeidon,
      name: 'poseidon',
      url: project_url,
      requires: [ 'poseidon-minimal' ],
      description: 'The Poseidon Server Framework is a modern framework for '
                   + 'game server development, with support for plain TCP, '
                   + 'TCP over SSL/TLS, UDP, HTTP, WebSocket, MySQL, MongoDB, '
                   + 'Redis, and coroutines. (minimal library without global '
                   + 'objects or easy classes)')

#===========================================================
# Rules for 'bin/poseidon'
#===========================================================

poseidon = executable('poseidon',
      build_subdir: 'bin',
      implicit_include_directories: false,
      include_directories: include_directories('.'),
      cpp_pch: 'poseidon/src/xprecompiled.hpp',
      sources: [ 'poseidon/src/main.cpp' ],
      dependencies: [ dep_pthread, dep_asteria ],
      link_with: [ libposeidon_minimal, libposeidon ],
      link_args: [ '-Wl,--disable-new-dtags', '-Wl,--no-undefined' ],
      install_rpath: '$ORIGIN/lib:$ORIGIN/../lib',
      install: true)

run_target('run',
      command: [ poseidon, meson.current_source_dir()/'etc/poseidon/' ])

run_target('gdb',
      command: [ 'gdb', '-ex', 'handle SIGPIPE pass print nostop', '--args',
                 poseidon, meson.current_source_dir()/'etc/poseidon/' ])

#===========================================================
# Rules for default configuration files
#===========================================================

install_data(poseidon_etc,
             install_dir: '.',
             preserve_path: true,
             install_tag: 'config')

#===========================================================
# Rules for example libraries
#===========================================================

foreach src : example_src
  shared_module('poseidon-' + src.replace('.cpp', '').underscorify(),
                build_subdir: 'lib',
                implicit_include_directories: false,
                include_directories: include_directories('.'),
                sources: [ src ],
                link_with: [ libposeidon_minimal ],
                install: false)
endforeach

#===========================================================
# Rules for tests
#===========================================================

foreach src : test_src
  basename = src.replace('test/', '')
  test_deps = [ dep_pthread, dep_asteria ]

  if basename.startswith('mysql_')
    test_deps += [ dep_mysqlclient ]
  endif

  if basename.startswith('mongo_')
    test_deps += [ dep_bson, dep_mongoc ]
  endif

  if basename.startswith('redis_')
    test_deps += [ dep_hiredis ]
  endif

  test_exe = executable(src.underscorify(),
                        build_subdir: 'bin',
                        implicit_include_directories: false,
                        include_directories: include_directories('.'),
                        sources: [ src ],
                        dependencies: test_deps,
                        link_with: [ libposeidon, libposeidon_minimal ],
                        build_by_default: false,
                        install: false)

  test('..' / src, test_exe)
endforeach
