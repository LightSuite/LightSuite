---
name: lightsuite-engineering
description: Work on LightSuite's Win32 hub, LightLink bus, app install/uninstall jobs, tray quick panel, panel replicas and installer. Use when modifying LightSuite source, build scripts or docs.
---

# LightSuite Engineering

## Key Files

- `src\main.cpp` - `wWinMain`: PerMonitorV2 DPI, COM, DirectWrite init, single-instance mutex `Local\LightSuite.SingleInstance`, CLI flags (`--minimized`, `--quick`, `--page=...`, `--quit`, `--version`), second-instance forwarding (`WM_APP_SHOW`, `WM_APP_QUIT_REQUEST`).
- `src\core\` (pure logic, unit-tested):
  - `catalog.*` - the 5 app records (key, name, repo, exe, Uninstall key, copy, setup/uninstall args, launch_args), version parsing/comparison, release JSON parsing, asset selection (setup exe preferred, portable win64 zip fallback, `.sha256` sidecar), `Settings` (`start_with_windows`, `check_updates_on_start`, `start_mode` = Silent | Minimized | Off, default Off), `binary_has_switch` (narrow/wide switch literal scan).
  - `json.*` - small strict JSON parser for release payloads.
  - `lightlink.*` - shared file bus: state `%LOCALAPPDATA%\LightSuite\link\state\<key>.state`, command mailboxes `cmd\<key>\*.cmd`, `ll_ensure_tree` skips drive/share roots. Vendored into the five app repos; keep C/C++ compatible.
- `src\platform\`:
  - `platform.cpp` - known folders/path helpers, settings INI, HKCU Run autostart, release cache, `launch_app` (show existing or launch + foreground), `launch_app_background` (`--minimized`/tray when caps 2 else `--silent`; `app_background_caps` scans the installed exe for switch literals, never version numbers), `app_instance_running` (LightMonitor uses `Local\LightMonitor.UI` mutex because its `--service` helper outlives the UI), `app_window_visible` / `app_minimize_window` / `app_window_iconic` / `app_iconify_window` / `app_hide_window` / `app_request_show` / `close_app`, `create_shortcut` (arguments included from `app.launch_args`), `terminate_app`, `shell_open*`.
  - `http.cpp` - WinHTTP GET (GitHub API, `User-Agent: LightSuite`) and streaming download with progress + cancel.
  - `installed.cpp` - read-only detection: HKLM/HKCU Uninstall keys (64/32-bit), DisplayVersion/InstallLocation/DisplayIcon/QuietUninstallString, fallback `%LOCALAPPDATA%\Programs\<name>\<exe>`, file version resource, running check.
  - `jobs.cpp` - `install_release`: download to `downloads\`, verify `.sha256` (BCrypt), run setup elevated (`runas`, hidden) or extract portable zip with `%SystemRoot%\System32\tar.exe` into `%LOCALAPPDATA%\Programs\<name>` + Desktop/Start Menu shortcuts carrying `app.launch_args`; `uninstall_app`; never runs unverified assets.
- `src\ui\`:
  - `theme.*`, `text.*`, `gfx.*`, `widgets.*`, `ui_style.h`, `fonts.h` - shared Light visual layer (system light/dark + accent, grayscale DirectWrite, off-screen 32-bit Canvas).
  - `icons.*` - embedded app icons (101 suite, 201..205 apps), desaturated/dimmed when not installed.
  - `main_window.*` - everything visible: main window (960x640 logical, sidebar 84 px), pages, tray icon/menu, compact quick panel (348 px), startup splash (420x156), hit testing.
- `src\setup\setup.cpp` + `resources\LightSuiteSetup.rc` + `src\setup\setup.manifest` - self-contained installer/uninstaller cloned from the sibling Light apps: asInvoker, elevates on Install/Uninstall with `--auto`, installs to `%ProgramFiles%\LightSuite` (`LightSuite.exe` + `Uninstall.exe`), Desktop/Start Menu `LightSuite.lnk`, HKLM `Uninstall\LightSuite` ARP entry, closes running LightSuite via `WM_APP_QUIT_REQUEST`, launches unelevated on Finish when checked; unattended flags `--unattended [--dir] [--no-system] [--no-shortcuts] [--no-launch] [--remove-data]`; uninstall runs from a temp copy and removes the `LightSuite` HKCU Run value.
- `scripts\build.bat` / `build.ps1 [-SkipTests]` - MinGW g++/windres; builds `build\LightSuite.exe`, `build\LightSuiteSetup.exe` (embeds the exe as RCDATA 501), `build\LightSuite-tests.exe`, runs core and LightLink tests (`TEST_OK`, `LIGHTLINK_TEST_OK`, `BUILD_OK`).
- `scripts\release-local.ps1 [-BackupDir]` - build + test + package `dist\LightSuite-v<ver>-win64.zip` + `.sha256` and `dist\LightSuite-v<ver>-win64-setup.exe` + `.sha256`.
- `.github\workflows\ci.yml` / `release.yml` - CI on main; tag `v*` validates `LIGHTSUITE_VERSION_ANSI`, builds/packages, attests provenance and publishes the GitHub release.

## Behavior Contracts

- Single source of version: `src\app_version.h` (`LIGHTSUITE_VERSION_*`).
- Hub never requires admin; only the app's official setup/uninstaller runs elevated via `runas`.
- Start mode (`start_mode`, default `Off`): Off = launcher only; Silent = tray only (no taskbar button); Minimized = tray + taskbar button (window minimized to taskbar). Both launch `--minimized`/tray when supported (else `--silent`); Minimized iconifies in place via the startup sweep (`app_iconify_window`, never shows/activates), Silent hides visible/iconic windows back to the tray in place (`app_hide_window`, terminate+relaunch only as fallback). Mode switches never restart running apps and never flash windows; switching reuses the startup splash as feedback. Per-app overrides in Settings (`Auto | Silent | Minimized | Off` per app, `start_<app>` keys, `core::effective_start_mode`) win over the global mode for that app in every consumer (startup sweep, poll_links auto-start, conversions).
- Open always surfaces the app: running instance gets LightLink `show_window` then window enumeration/foreground fallback; closed instance launches with `app.launch_args` (`--window` for LightMonitor) and foreground. While an app has a visible main window the header/card/quick-panel action shows `Close` (`WM_CLOSE`, apps hide to tray) instead of `Open`.
- Tray: legacy single-click delayed by `GetDoubleClickTime()` toggles only the quick panel (never opens or hides the main window); double-click opens only the main window; right-click native menu (Open, Check for updates, Quit). `show_main` hides the quick panel first.
- Never write another app's config/presets; live controls go through LightLink commands; owner app is the only writer.
- Sliders send their command on mouse release; while dragging the UI shows the drag value and the next state poll settles it.
- Home cards use `CardOpen`; sidebar uses `NavApp` (never merge hover states).
- Fixed logical window 960x640, no scrollbars; rebuild hots on every state/page change; keep the 4/8/12/16 spacing scale and text hierarchy from sibling repos.
- Single job at a time; navigation and cancel stay available while a job runs; mutating actions disabled; quitting refused while busy.

## Portability and Hygiene

- No hardcoded user paths, drive letters, user names or machine config in code/docs/scripts. Resolve everything via `%LOCALAPPDATA%`, `%APPDATA%`, `%TEMP%`, `%SystemRoot%`, shell known folders and `HKCU`/`HKLM`.
- Network only for GitHub release metadata/downloads; verify `.sha256` before running any asset.
- Installer/uninstaller must work for any user: `FOLDERID_Programs`, `FOLDERID_Desktop`, `FOLDERID_ProgramFiles` (fallback `C:\Program Files` only if the known folder fails).
- Tests must isolate their state: LightLink tests point `LOCALAPPDATA` at a unique `%TEMP%` sandbox and clean it up; never write into the real user LightLink folder from tests.

## Context Zoom

- **Zoom in**: smallest repro, exact call site (e.g. wrong label/action, missing hwnd check).
- **Zoom out**: before editing shared state (LightLink bus, settings serialization, hots cache, tray/quick-panel visibility state, background caps detection, job engine), enumerate every writer/consumer and re-check invariants: mode flags (`silent_running_`, `window_visible`, `minimize_phase_`), cached caps, panel visibility/hidden timestamps.
- Levels: N0 pixel/message · N1 widget/action · N2 page/pipeline · N3 global state (settings, LightLink files, tray/panel, jobs) · N4 OS/shell/installers/UAC.
- Mandatory zoom-out triggers: 2 failed attempts at one level; measurement contradicts the code; fix needs magic numbers/sleeps/special cases; works isolated but fails integrated; same symptom elsewhere; previous fix moved the problem.
- Regression lesson: tray click closing the main window was a fix in `show_quick_panel` fighting a symptom; the real contract is "tray click only toggles the quick panel, never touches the main window".

## Build and Verify

- `cmd /c scripts\build.bat` -> `TEST_OK <n> checks`, `LIGHTLINK_TEST_OK <n> checks`, `BUILD_OK`.
- While iterating use `scripts\build.ps1 -SkipTests`; run the full `build.bat` once before delivery/release.
- Never kill a running LightSuite/app just to unblock a build from an agent session; report the locked output if that happens.
- Live UI flows are verified by the user; agents stay within unit tests, static review and sandboxed installer flags.
