#include "runtime.h"
#include <cassert>
#include <thread>
#include <future>
#define __PROSPERO__ 1
#define kill test_kill
#define getpid test_getpid
#define unlink test_unlink
#define _exit test_exit
#include "../../source/daemon/source/unload.cpp"
#undef kill
#undef getpid
#undef unlink
#undef _exit

static std::vector<process_info> processes;
static bool update_busy, package_busy, kill_failure;
static pid_t held;
static std::vector<std::pair<pid_t,int>> kills;
std::vector<process_info> proc_list() { return processes; }
bool path_exists(const char *) { return update_busy; }
bool pkg_queue_busy() { return package_busy; }
pid_t held_game_pid() { return held; }
std::string sce_error(int n) { return std::to_string(n); }
void hen_log(Level, const char *, ...) {}
void notify(const char *, ...) {}
int test_kill(pid_t p,int s) { kills.push_back({p,s}); if(kill_failure) {errno=EPERM;return -1;}return 0; }
pid_t test_getpid() { return 4242; }
int test_unlink(const char *) { return 0; }
[[noreturn]] void test_exit(int n) { throw ExitDone{n}; }
static void reset() {
 requested=false; admitted_shell={}; update_busy=package_busy=kill_failure=false; held=0; kills.clear();
 processes={{96,"SceShellUI","NPXS40087",1000},{4242,"nexHEN Daemon","",2000}};
}
int main() {
 std::string message;
 reset(); assert(unload_allowed(message));
 reset(); update_busy=true; assert(!unload_allowed(message)); assert(kills.empty());
 reset(); package_busy=true; assert(!unload_allowed(message)); assert(kills.empty());
 reset(); held=101; assert(!unload_allowed(message)); assert(kills.empty());
 reset(); processes.push_back({101,"Game","PPSA38500",3000}); assert(!unload_allowed(message));
 reset(); processes.erase(processes.begin()); assert(!unload_allowed(message));
 reset(); std::promise<void> locked, release; auto go=release.get_future();
 std::thread worker([&]{std::lock_guard<std::mutex> lock(shellui_lifecycle_mutex());locked.set_value();go.wait();});
 locked.get_future().wait(); assert(!unload_allowed(message)); assert(kills.empty()); release.set_value();worker.join();
 reset(); assert(unload_allowed(message)); processes[0].process_id=97; unload_now(); assert(kills.empty()); assert(!unload_requested());
 reset(); assert(unload_allowed(message)); processes[0].born_microseconds=1001; unload_now(); assert(kills.empty()); assert(!unload_requested());
 reset(); assert(unload_allowed(message));package_busy=true;unload_now();assert(kills.empty());assert(!unload_requested());
 reset(); assert(unload_allowed(message));kill_failure=true;unload_now();assert(kills.size()==1);assert(!unload_requested());
 reset(); assert(unload_allowed(message)); bool exited=false;
 try {unload_now();} catch(const ExitDone &e) {exited=true;assert(e.status==0);}
 assert(exited && kills.size()==1 && kills[0].first==96 && kills[0].second==SIGKILL);
 assert(unload_requested());
 puts("PASS: 12 unload admission/lifecycle scenarios; system calls mocked, no processes stopped");
}
