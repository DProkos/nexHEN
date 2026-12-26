# Home HEN Options and confirmed unload

Press Options while the HEN button is focused in Home's top navigation. A compact
HEN Options dropdown opens over Home. Cross on the same icon continues opening
Toolbox. Circle or Options dismisses the dropdown and restores focus to the HEN
button when its native ref supports focus.

## Confirmed unload

Unload HEN opens a separate confirmation with Cancel highlighted first. Merely
opening, focusing, closing or cancelling the menu does not request an unload.
Confirming dispatches once per menu session through the existing ShellUI frame
thread and a one-shot IPC call. The IPC path does not revive the daemon or retry
an uncertain operation.

The daemon checks for running games, held game startup, pending updates, package
queue/upload activity and concurrent ShellUI injection. It rechecks state and
compares the admitted ShellUI PID and birth timestamp before stopping it. After
acknowledging the request, it stops that UI process and exits its own daemon,
without reinjecting into the replacement Home process. A failed stop leaves the
daemon running and is not retried.

Game/save files, HEN configuration, installed payload files and independent
services are preserved. kstuff and the underlying jailbreak remain active.
This operation stops the HEN daemon and reloads its injected UI; it does not
restore a stock kernel or uninstall HEN's files.

## Adding actions

The Home script exposes NX.henMenu.registerAction. Each row has a unique id,
title, optional detail, onSelect handler and optional confirmation object with
title, message and confirmLabel. Registration is additive, rejects invalid or
duplicate ids, and updates open menus through a subscription. Action definitions
are frozen and returned action lists are copies. Up to 12 rows are accepted;
a native ScrollView keeps the panel compact where available.

```js
NX.henMenu.registerAction({
  id: "status",
  title: "Status",
  detail: "Show the current HEN status.",
  onSelect: function () { /* open this feature's UI */ }
});
```

Contributors add a handler and register a row without replacing controller
interception, popup focus, Back handling or confirmation. Native commands need
their own explicit bridge handler. The unload bridge recognises one exact
confirmed action. Registry callbacks are trusted injected project code, not an
authorisation boundary for untrusted network or plugin input.

The native HEN Options settings page remains an internal fallback route. Its
rows live in source/shellui/toolbox/xml/hen_options.xml and row_detours.cpp;
the top-navigation action registry is separate from that settings-page XML.

## UI compatibility and failure handling

The binding targets the smallest native View containing the HEN Button. This
preserves existing Button callbacks and avoids capturing other navigation icons
or ancestor containers. The popup uses native Modal and FocusLayerPS, the RNPS
show/hide animation-object contract, and platform FontSizePS values for every
Text element. Its measured anchor is constrained to Home's 1920x1080 safe area;
if measurement is unavailable, it uses a fixed safe-area position.

A scoped React error boundary logs a bounded renderer error and component stack,
closes the popup and disables further attempts in that Home instance. It does
not promise recovery from native process faults.

## Validation

One complete dropdown/unload cycle passed on PS5 firmware 14.23 using custom
build48 on 26 December 2026. The dropdown opened smoothly, its focused action row
and separate Cancel-first confirmation were photographed, and confirming Unload
HEN produced an accepted IPC request. ShellUI132 stopped, daemon135 exited
without reinjection, and replacement ShellUI136 appeared. The user confirmed
successful unloading. kstuff, ShadowMount, Payload Manager, PS5Upload and the ELF
loader remained running with their original PIDs.

The tested ELF is 2,363,088 bytes, SHA-256:
141e0ccdfc22c83930773b6ff724e0d3321c124e99a5ce7e3640e25b9a182ba3.
It was built with Clang23.1.8 and ps-payload-sdk commit
73de00befc07913698457e2152f3bbdae2a8e297. The contribution excludes local
build-number changes, binaries, console dumps and raw device logs.

Host tests cover 12 daemon admission/lifecycle scenarios with all process stops
mocked, one-shot IPC failure without daemon revival, icon/ancestor scoping,
Cross/ref preservation, the Modal and FontSizePS contracts, Cancel-first
confirmation, dismissal, duplicate-confirm suppression, additive registration
and containment of renderer failures.

```sh
clang++-23 -std=c++20 -pthread -Itests/unload/mocks \
  tests/unload/backend.cpp -o /tmp/nexhen-unload-backend
/tmp/nexhen-unload-backend
clang++-23 -std=c++20 -Itests/unload/mocks -Isource/common/headers \
  tests/unload/ipc_once.cpp -o /tmp/nexhen-unload-ipc
/tmp/nexhen-unload-ipc
node tests/unload/navigation.js source/shellui/folders/scripts/home.js
```

Other firmware, PS4, repeated-cycle stability and concurrent busy-state races
have not been hardware-tested. Cancellation and duplicate-confirm suppression
in this dropdown were tested on the host; only the Cancel-first default and
confirmed-unload path were observed during this console cycle. Package and
startup refusal paths require additional hardware coverage. Review these limits
before broadening compatibility claims.
