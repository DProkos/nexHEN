/*
Copyright (C) 2026 ItsJokerZz

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING. If not, see
<http://www.gnu.org/licenses/>.
*/

#include "config.h"
#include "daemon.h"
#include "errors.h"
#include "globals.h"
#include "log.h"
#include "process.h"
#include "system.h"
#include "system_includes.h"

namespace {
std::mutex lifecycle;
std::atomic_bool requested{false};

#ifdef __PROSPERO__
process_info admitted_shell{};
bool idle_for_unload(std::string &message, process_info *identity = nullptr) {
  if (path_exists(UPDATE_PENDING_MARKER)) {
    message = "Wait for the HEN update to finish";
    return false;
  }
  if (pkg_queue_busy()) {
    message = "Finish or clear package operations before unloading HEN";
    return false;
  }
  if (held_game_pid() > 0) {
    message = "Wait for game startup to finish";
    return false;
  }
  bool shell = false;
  for (const process_info &process : proc_list()) {
    if (process.name == "SceShellUI") {
      shell = true;
      if (identity)
        *identity = process;
    }
    if (process.tid.starts_with("PPSA") || process.tid.starts_with("CUSA")) {
      message = "Close the running game before unloading HEN";
      return false;
    }
  }
  if (!shell) {
    message = "ShellUI is not available; HEN was left running";
    return false;
  }
  return true;
}
#endif
}

bool unload_requested() { return requested.load(); }
std::mutex &shellui_lifecycle_mutex() { return lifecycle; }

bool unload_allowed(std::string &message) {
#ifdef __PROSPERO__
  std::unique_lock<std::mutex> lock(lifecycle, std::try_to_lock);
  if (!lock.owns_lock() || requested.load()) {
    message = "ShellUI is being loaded or HEN is already stopping";
    return false;
  }
  if (!idle_for_unload(message, &admitted_shell))
    return false;
  message = "Unload accepted; Home will reload and HEN will stop";
  return true;
#else
  message = "This unload action is available on PS5 only";
  return false;
#endif
}

void unload_now() {
#ifdef __PROSPERO__
  // The IPC acknowledgement has been sent before this function is called.
  std::unique_lock<std::mutex> lock(lifecycle, std::try_to_lock);
  std::string message;
  if (!lock.owns_lock() || requested.exchange(true)) {
    hen_log(WARN, "[Unload] Busy; no process was stopped");
    return;
  }
  // Recheck after admission so a newly started game/package aborts the action.
  process_info shell{};
  if (!idle_for_unload(message, &shell)) {
    requested = false;
    hen_log(WARN, "[Unload] %s", message.c_str());
    notify("%s", message.c_str());
    return;
  }
  if (shell.process_id <= 0 || shell.process_id != admitted_shell.process_id ||
      shell.born_microseconds != admitted_shell.born_microseconds) {
    requested = false;
    admitted_shell = {};
    hen_log(WARN, "[Unload] ShellUI changed after admission; no process was stopped");
    return;
  }
  admitted_shell = {};
  hen_log(INFO, "[Unload] Reloading SceShellUI pid %d, then exiting daemon pid %d; service payloads remain running",
          (int)shell.process_id, (int)getpid());
  // Reload removes injected threads, hooks and RNPS state as one UI process.
  // Never kill a replacement PID or retry if this specific stop fails.
  if (kill(shell.process_id, SIGKILL)) {
    const int error = errno;
    requested = false;
    hen_log(ERROR, "[Unload] ShellUI stop failed: %s; daemon remains running", sce_error(error).c_str());
    notify("HEN was not unloaded: ShellUI stop failed");
    return;
  }
  unlink(SHELLUI_READY_MARKER);
  unlink(DAEMON_READY_MARKER);
  hen_log(PASS, "[Unload] ShellUI stop accepted; daemon exiting without reinjection");
  fflush(nullptr);
  _exit(0);
#endif
}
