#pragma once
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include <cstdio>
#include <cerrno>
#include <csignal>
#include <sys/types.h>
#include <unistd.h>
#define UPDATE_PENDING_MARKER "/system_tmp/nexHEN/update.pending"
#define SHELLUI_READY_MARKER "/system_tmp/nexHEN/shellui_ready"
#define DAEMON_READY_MARKER "/system_tmp/nexHEN/daemon_ready"
struct process_info { pid_t process_id = -1; std::string name, tid; long long born_microseconds = 0; };
enum Level { INFO, WARN, ERROR, PASS };
std::vector<process_info> proc_list();
bool path_exists(const char *);
bool pkg_queue_busy();
pid_t held_game_pid();
std::string sce_error(int);
void hen_log(Level, const char *, ...);
void notify(const char *, ...);
int test_kill(pid_t, int);
pid_t test_getpid();
int test_unlink(const char *);
struct ExitDone { int status; };
[[noreturn]] void test_exit(int);

#include <sys/socket.h>
int connect_local(unsigned short, int);
bool send_all(int, const void *, size_t);
bool port_open(unsigned short);
bool revive_daemon();
