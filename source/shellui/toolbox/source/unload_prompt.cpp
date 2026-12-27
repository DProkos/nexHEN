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

#include "ipc.h"
#include "log.h"
#include "system_includes.h"
#include "defs.h"
#include "funcs.h"
#include "helpers.h"
#include "utilities.h"
#include "ui.h"
#include "system.h"
#include "shellui_hooks.h"
#include <atomic>

#ifdef __PROSPERO__
namespace {
std::atomic_bool prompt_requested{false};
std::atomic_bool confirmed_requested{false};
std::atomic_bool options_requested{false};
uint32_t dialog_handle;
bool dialog_shown;
unsigned dialog_frames;
}
#endif

void request_hen_options() {
#ifdef __PROSPERO__
  options_requested = true;
#endif
}

void request_unload_prompt() {
#ifdef __PROSPERO__
  prompt_requested = true;
#endif
}

void request_confirmed_hen_unload() {
#ifdef __PROSPERO__
  confirmed_requested = true;
#endif
}

void poll_unload_prompt() {
#ifdef __PROSPERO__
  if (confirmed_requested.exchange(false)) {
    // The Home modal provided a separate Cancel-first confirmation. Keep the
    // same daemon admission checks and one-shot transport as the Toolbox path.
    if (!dialog_handle && !ipc_send_once(ACTION, {(int32_t)ACTION_UNLOAD_HEN}))
      notify("HEN unload was refused; no retry was sent");
  }
  if (options_requested.exchange(false))
    open_hen_options();
  if (prompt_requested.exchange(false) && !dialog_handle) {
    MonoObject *dialog = show_message_dialog(current_setting_page(), "Unload " NAME,
        "Unload HEN and reload the Home screen? Close games and package operations first. "
        "Service payloads and kstuff stay running. Your files are kept.",
        "Cancel", "Unload HEN");
    if (!dialog) {
      hen_log(WARN, "[Unload] Confirmation could not open; HEN remains running");
      return;
    }
    dialog_handle = mono_gchandle_new(dialog, 0);
    dialog_shown = false;
    dialog_frames = 0;
  }
  if (!dialog_handle)
    return;
  const int choice = alert_dialog_choice(handle_target(dialog_handle), dialog_shown);
  if (choice == -1 && ++dialog_frames < 3600)
    return;
  release_handle(&dialog_handle);
  if (choice != 1)
    return;
  // A stop request must never trigger the IPC client's daemon-revival retry.
  if (!ipc_send_once(ACTION, {(int32_t)ACTION_UNLOAD_HEN}))
    notify("HEN unload was refused or not confirmed; no retry was sent");
#endif
}
