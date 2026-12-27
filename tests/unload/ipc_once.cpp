#include "runtime.h"
#include "ipc.h"
#include <cassert>
#include "../../source/common/source/ipc.cpp"
static int connects, revives, probes;
int connect_local(unsigned short, int) { connects++; return -1; }
bool send_all(int, const void *, size_t) { return false; }
bool port_open(unsigned short) { probes++; return false; }
bool revive_daemon() { revives++; return false; }
void hen_log(Level, const char *, ...) {}
int main() {
 ipc_auto_revive=true;
 assert(!ipc_send_once(ACTION,{(int32_t)ACTION_UNLOAD_HEN}));
 assert(connects==1 && revives==0 && probes==0);
 assert(ipc_auto_revive);
 puts("PASS: failed unload IPC attempts one connection, never revives/retries, preserves other IPC clients");
}
