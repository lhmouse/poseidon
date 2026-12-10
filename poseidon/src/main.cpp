// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#include "xprecompiled.hpp"
#include "../base/config_file.hpp"
#include "../static/main_config.hpp"
#include "../static/fiber_scheduler.hpp"
#include "../static/logger.hpp"
#include "../static/timer_scheduler.hpp"
#include "../static/task_scheduler.hpp"
#include "../static/network_scheduler.hpp"
#include "../static/mysql_connector.hpp"
#include "../static/mongo_connector.hpp"
#include "../static/redis_connector.hpp"
#include "../utils.hpp"
#include <locale.h>
#include <signal.h>
#include <stdarg.h>
#include <dlfcn.h>
#include <pthread.h>
#include <sys/wait.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/resource.h>
namespace {
using namespace poseidon;

#define PACKAGE_STRING      "poseidon master"
#define PACKAGE_URL         "https://github.com/lhmouse/poseidon"
#define PACKAGE_BUGREPORT   "lh_mouse@126.com"

[[noreturn]]
int
do_print_help_and_exit(const char* self)
  {
    ::printf(
//        1         2         3         4         5         6         7     |
// 3456789012345678901234567890123456789012345678901234567890123456789012345|
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""" R"'''''''''''''''(
Usage: %s [OPTIONS] [[--] [DIRECTORY] [MODULE]...]

  -d      daemonize; detach from terminal and run in background
  -h      show help message then exit
  -N      do not read configuration; arguments are modules
  -V      show version information then exit
  -v      enable verbose mode

If `-N` is not specified, the first non-option argument is assumed to be a
DIRECTORY where 'main.conf' is to be located. The working directory is
switched there before configuration is loaded, and therefore, relative paths
in 'main.conf' are relative to 'main.conf' itself, as one may expect.

If at least one MODULE is specified, the `modules` that are specified in
'main.conf' are ignored, and only those from the command line are loaded. In
this case, they are interpreted as file names, possibly relative before the
working directory is switched. If a module from '/usr/lib' is to be loaded,
it is necessary to specify an absolute path.

Visit the homepage at <%s>.
Report bugs to <%s>.
)'''''''''''''''" """"""""""""""""""""""""""""""""""""""""""""""""""""""""+1,
// 3456789012345678901234567890123456789012345678901234567890123456789012345|
//        1         2         3         4         5         6         7     |
      self,
      PACKAGE_URL,
      PACKAGE_BUGREPORT);

    ::fflush(nullptr);
    ::quick_exit(0);
  }

[[noreturn]]
int
do_print_version_and_exit()
  {
    ::printf(
//        1         2         3         4         5         6         7     |
// 3456789012345678901234567890123456789012345678901234567890123456789012345|
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""" R"'''''''''''''''(
%s (internal %s)

Visit the homepage at <%s>.
Report bugs to <%s>.
)'''''''''''''''" """"""""""""""""""""""""""""""""""""""""""""""""""""""""+1,
// 3456789012345678901234567890123456789012345678901234567890123456789012345|
//        1         2         3         4         5         6         7     |
      PACKAGE_STRING, POSEIDON_ABI_VERSION_STRING,
      PACKAGE_URL,
      PACKAGE_BUGREPORT);

    ::fflush(nullptr);
    ::quick_exit(0);
  }

// Define command-line options here.
struct Command_Line_Options
  {
    // options
    bool daemonize = false;
    bool has_config = true;
    bool verbose = false;

    // non-options
    cow_string cd_here;
    cow_vector<cow_string> modules;
  };

// They are declared here for convenience.
atomic_relaxed<int> exit_signal;
Command_Line_Options cmdline;
unique_posix_fd daemon_pipe_wfd;
unique_posix_fd pid_file_fd;

// These are process exit status codes.
enum
  {
    exit_success            = 0,
    exit_system_error       = 1,
    exit_invalid_argument   = 2,
  };

[[noreturn]] ASTERIA_NEVER_INLINE
int
do_exit_printf(int code, const char* fmt = nullptr, ...) noexcept
  {
    // Wait for pending logs to be flushed.
    logger.synchronize();
    ::fflush(nullptr);

    if(fmt) {
      // Output the string to standard error.
      ::va_list ap;
      va_start(ap, fmt);
      ::vfprintf(stderr, fmt, ap);
      va_end(ap);
    }

    // Perform fast exit.
    ::fprintf(stderr, "\n");
    ::quick_exit(code);
  }

ASTERIA_NEVER_INLINE
void
do_parse_command_line(int argc, char** argv)
  {
    bool help = false;
    bool version = false;
    ::asteria::unique_ptr<char, vfn<void*>> abs_path(nullptr, ::free);

    if(argc > 1) {
      // Check for common long options before calling `getopt()`.
      if(::strcmp(argv[1], "--help") == 0)
        do_print_help_and_exit(argv[0]);

      if(::strcmp(argv[1], "--version") == 0)
        do_print_version_and_exit();
    }

    // Parse command-line options.
    int ch;
    while((ch = ::getopt(argc, argv, "dhNVv")) != -1)
      switch(ch) {
        case 'd':
          cmdline.daemonize = true;
          break;

        case 'h':
          help = true;
          break;

        case 'N':
          cmdline.has_config = false;
          break;

        case 'V':
          version = true;
          break;

        case 'v':
          cmdline.verbose = true;
          break;

        default:
          do_exit_printf(exit_invalid_argument,
                "Try `%s -h` for help.", argv[0]);
      }

    // Check for early exit conditions.
    if(help)
      do_print_help_and_exit(argv[0]);

    if(version)
      do_print_version_and_exit();

    for(int k = ::optind;  k < argc;  ++k) {
      // If more arguments follow, they denote the working directory and
      // modules to load.
      if(!abs_path.reset(::realpath(argv[k], nullptr)))
        do_exit_printf(exit_system_error,
              "%s: invalid path -- '%s': %m", argv[0], argv[k]);

      if(cmdline.has_config && (k == ::optind))
        cmdline.cd_here.assign(abs_path.get());
      else
        cmdline.modules.emplace_back(abs_path.get());
    }
  }

ASTERIA_NEVER_INLINE
void
do_set_working_directory()
  {
    if(cmdline.cd_here.empty())
      return;

    if(::chdir(cmdline.cd_here.safe_c_str()) != 0)
      do_exit_printf(exit_system_error,
          "Could not set working directory to '%s': %m",
          cmdline.cd_here.c_str());
  }

[[noreturn]]
int
do_waitpid_and_exit(::pid_t cpid)
  {
    for(;;) {
      int wstat;
      ::pid_t wpid = ::waitpid(cpid, &wstat, 0);
      if((wpid < 0) && (errno == EINTR))
        continue;

      if(wpid < 0)
        do_exit_printf(exit_system_error,
              "Failed to await child process %d: %m", static_cast<int>(cpid));
      else if(WIFSIGNALED(wstat))
        do_exit_printf(128 + WTERMSIG(wstat),
              "Child process %d terminated by signal %d: %s",
              static_cast<int>(cpid), WTERMSIG(wstat), ::strsignal(WTERMSIG(wstat)));
      else if(WIFEXITED(wstat))
        ::quick_exit(WEXITSTATUS(wstat));
    }
  }

ASTERIA_NEVER_INLINE
int
do_daemonize_start()
  {
    if(!cmdline.daemonize)
      return 0;

    //  PARENT               CHILD                GRANDCHILD
    // ---------------------------------------------------------
    //  fork()
    //    |   \------------> setsid()
    //    |                  pipe()
    //    |                  fork()
    //    |                    |   \------------> initialize ...
    //    |                    |                    |
    //    |                    |                    v
    //    |                    v                  write(pipe)
    //    |                  read(pipe) <--------/  |
    //    v                  quick_exit()           |
    //  waitpid() <---------/                       v
    //  quick_exit()                              loop ...
    // ---------------------------------------------------------
    //
    // First fork: Spawn the CHILD process.
    ::pid_t cpid = ::fork();
    if(cpid == -1)
      do_exit_printf(exit_system_error, "Could not spawn child process: %m");
    else if(cpid != 0) {
      // The PARENT shall always wait for the CHILD and forward its exit status.
      do_waitpid_and_exit(cpid);
    }

    // The CHILD shall create a new session and become its leader. This ensures
    // that a later GRANDCHILD will not be a session leader and will not gain a
    // controlling terminal unintentionally.
    ::setsid();

    int pfds[2];
    if(::pipe(pfds) != 0)
      do_exit_printf(exit_system_error, "Could not create pipe: %m");

    // Second fork: Spawn the GRANDCHILD process.
    cpid = ::fork();
    if(cpid == -1)
      do_exit_printf(exit_system_error, "Could not spawn grandchild process: %m");
    else if(cpid != 0) {
      ::close(pfds[1]);

      // The CHILD shall wait for the detach notification from the GRANDCHILD,
      // and if one doesn't arrive, which means the GRANDCHILD fails to start,
      // it should wait for the GRANDCHILD and forward its exit status.
      for(;;) {
        char msg[8];
        ::ssize_t len = ::read(pfds[0], msg, sizeof(msg));
        if((len < 0) && (errno == EINTR))
          continue;

        if(!xmemeq(msg, static_cast<size_t>(len), "OK", 2))
          do_waitpid_and_exit(cpid);
        else
          ::quick_exit(0);
      }
    }

    ::close(pfds[0]);
    daemon_pipe_wfd.reset(pfds[1]);

    // The GRANDCHILD shall continue execution.
    return 1;
  }

ASTERIA_NEVER_INLINE
void
do_daemonize_finish()
  {
    if(!daemon_pipe_wfd)
      return;

    // Print the final message before detaching.
    POSEIDON_LOG_INFO(("Process $1 has been detached successfully"), ::getpid());
    logger.synchronize();

    // Close standard streams in the GRANDCHILD, as it will be detached from
    // the CHILD. An attempt to write data to these streams shall fail.
    unique_posix_fd null_fd(::socket(AF_UNIX, SOCK_STREAM, 0));
    if(!null_fd)
      do_exit_printf(exit_system_error, "Could not create null socket: %m");

    (void)! ::dup2(null_fd, STDIN_FILENO);
    (void)! ::dup2(null_fd, STDOUT_FILENO);
    (void)! ::dup2(null_fd, STDERR_FILENO);

    // Notify the parent process. Errors are ignored.
    (void)! ::write(daemon_pipe_wfd, "OK", 2);
    daemon_pipe_wfd.reset();
  }

template<class xObject>
void
do_create_resident_thread(xObject& obj, const char* name)
  {
    static ::sigset_t s_blocked_signals[1];

    // Initialize the list of signals to block. This is done only once.
    if(::sigismember(s_blocked_signals, SIGINT) == 0)
      for(int sig : { SIGINT, SIGTERM, SIGHUP, SIGALRM, SIGQUIT })
        ::sigaddset(s_blocked_signals, sig);

    // Create the thread now.
    ::pthread_t thrd;
    int err = ::pthread_create(
      &thrd,
      nullptr,
      +[](void* thread_param) -> void*
      {
        auto& xobj = *static_cast<xObject*>(thread_param);

        ::pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, nullptr);
        ::pthread_sigmask(SIG_BLOCK, s_blocked_signals, nullptr);

        for(;;)
          try {
            xobj.thread_loop();
          }
          catch(exception& stdex) {
            ::fprintf(stderr,
                "WARNING: Caught an exception from thread loop: %s\n"
                "[static class `%s`]\n"
                "[exception class `%s`]\n",
                stdex.what(), typeid(xobj).name(), typeid(stdex).name());
          }
      },
      ::std::addressof(obj)
    );

    if(err != 0)
      do_exit_printf(exit_system_error, "Could not spawn thread '%s': %m", name);

    // Name the thread and detach it. Errors are ignored.
    ::pthread_setname_np(thrd, name);
    ::pthread_detach(thrd);
  }

ASTERIA_NEVER_INLINE
void
do_create_threads()
  {
    do_create_resident_thread(logger, "logger");
    do_create_resident_thread(timer_scheduler, "timer");
    do_create_resident_thread(task_scheduler, "task_0");
    do_create_resident_thread(task_scheduler, "task_1");
    do_create_resident_thread(task_scheduler, "task_2");
    do_create_resident_thread(task_scheduler, "task_3");
    do_create_resident_thread(task_scheduler, "task_4");
    do_create_resident_thread(network_scheduler, "network");
  }

ASTERIA_NEVER_INLINE
void
do_init_signal_handlers()
  {
    // Ignore certain signals for good.
    struct sigaction sigact = { };
    sigact.sa_handler = SIG_IGN;
    ::sigaction(SIGPIPE, &sigact, nullptr);
    ::sigaction(SIGCHLD, &sigact, nullptr);

    // Install termination handlers. Errors are ignored.
    sigact.sa_flags = 0;
    sigact.sa_handler = +[](int n) { exit_signal.store(n);  };

    ::sigaction(SIGINT, &sigact, nullptr);
    ::sigaction(SIGTERM, &sigact, nullptr);
    ::sigaction(SIGHUP, &sigact, nullptr);
    ::sigaction(SIGALRM, &sigact, nullptr);
  }

ASTERIA_NEVER_INLINE
void
do_write_pid_file()
  {
    if(!cmdline.modules.empty())
      return;

    auto conf_file = main_config.copy();
    cow_string pid_file = conf_file.get_string_opt(&"pid_file").value_or(&"");
    if(pid_file.empty())
      return;

    // Create the lock file and lock it in exclusive mode before overwriting.
    if(!pid_file_fd.reset(::creat(pid_file.safe_c_str(), 0644)))
      POSEIDON_THROW((
          "Could not create PID file '$1'",
          "[`creat()` failed: ${errno:full}]"),
          pid_file);

    if(::flock(pid_file_fd, LOCK_EX | LOCK_NB) != 0)
      POSEIDON_THROW((
          "Could not lock PID file '$1'",
          "[`flock()` failed: ${errno:full}]"),
          pid_file);

    // Write the PID of myself. Errors are ignored.
    POSEIDON_LOG_DEBUG(("Writing current process ID to '$1'"), pid_file.c_str());
    ::dprintf(pid_file_fd, "%d\n", static_cast<int>(::getpid()));
    ::at_quick_exit([] { (void)! ::ftruncate(pid_file_fd, 0);  });

    // Downgrade the lock so the PID may be read by others.
    ::flock(pid_file_fd, LOCK_SH);
  }

ASTERIA_NEVER_INLINE
void
do_check_ulimits()
  {
    ::rlimit rlim;
    if((::getrlimit(RLIMIT_CORE, &rlim) == 0) && (rlim.rlim_cur <= 0))
      POSEIDON_LOG_WARN((
          "Core dumps have been disabled. We highly suggest you enable them in case "
          "of crashes. See `/etc/security/limits.conf` for details."));

    if((::getrlimit(RLIMIT_NOFILE, &rlim) == 0) && (rlim.rlim_cur <= 10000))
      POSEIDON_LOG_WARN((
          "The limit of number of open files (which is `$1`) is too low. This might "
          "result in denial of service when there are too many simultaneous network "
          "connections. We suggest you set it to least `10000` for production use. "
          "See `/etc/security/limits.conf` for details."),
          rlim.rlim_cur);
  }

ASTERIA_NEVER_INLINE
void
do_load_modules()
  {
    cow_vector<cow_string> modules;
    if(!cmdline.has_config || !cmdline.modules.empty()) {
      // Load only modules from the command line.
      modules = cmdline.modules;
    }
    else {
      // Use `modules` from 'main.conf', which shall be an array of strings.
      auto conf_file = main_config.copy();
      size_t nmodules = conf_file.get_array_size(&"modules");
      modules.reserve(nmodules);
      for(size_t k = 0;  k != nmodules;  ++k)
        modules.emplace_back(conf_file.get_string(sformat("modules[$1]", k)));
    }

    for(const auto& name : modules) {
      POSEIDON_LOG_INFO(("Loading module: $1"), name);
      void* so_handle = ::dlopen(name.safe_c_str(), RTLD_NOW | RTLD_NODELETE);
      if(!so_handle)
        POSEIDON_THROW((
            "Failed to load module '$1': $2",
            "[`dlopen()` failed]"),
            name, ::dlerror());

      void* so_sym = ::dlsym(so_handle, "_Z20poseidon_module_mainv");
      if(so_sym)
        reinterpret_cast<decltype(poseidon_module_main)*>(so_sym) ();
    }

    if(modules.empty())
      POSEIDON_LOG_FATAL(("No module has been loaded. What's the job now?"));
  }

}  // namespace

int
main(int argc, char** argv)
  try {
    // Select the C locale.
    // UTF-8 is required for wide-oriented standard streams.
    ::setlocale(LC_ALL, "C.UTF-8");
    ::tzset();
    ::pthread_setname_np(::pthread_self(), "poseidon");
    ::pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, nullptr);

    // Note that this function shall not return in case of errors.
    do_parse_command_line(argc, argv);
    if(cmdline.has_config) {
      do_set_working_directory();
      main_config.reload();
    }

    // Do global initialization.
    logger.reload(main_config.copy(), !cmdline.has_config || cmdline.verbose);
    do_daemonize_start();
    POSEIDON_LOG_INFO(("Starting up: $1"), PACKAGE_STRING);

    do_check_ulimits();
    do_init_signal_handlers();
    do_write_pid_file();

    mysql_connector.reload(main_config.copy());
    mongo_connector.reload(main_config.copy());
    redis_connector.reload(main_config.copy());

    network_scheduler.reload(main_config.copy());
    fiber_scheduler.reload(main_config.copy());

    do_create_threads();
    do_load_modules();

    POSEIDON_LOG_INFO(("Startup complete: $1"), PACKAGE_STRING);
    do_daemonize_finish();

    // Schedule fibers until a stop signal has been received.
    int s1;
    while((s1 = exit_signal.load()) == 0)
      fiber_scheduler.thread_loop();

    POSEIDON_LOG_INFO(("Shutting down (signal $1: $2)"), s1, ::strsignal(s1));
    do_exit_printf(exit_success);
  }
  catch(exception& stdex) {
    // Print the message in `stdex`. There isn't much we can do.
    POSEIDON_LOG_FATAL(("$1"), stdex);
    do_exit_printf(exit_system_error, "%s", stdex.what());
  }
