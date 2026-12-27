---
name: lightsuite-engineering
description: Work on LightSuite's Win32 hub, LightLink bus, app install/uninstall jobs, tray quick panel, panel replicas and installer. Use when modifying LightSuite source, build scripts or docs.
---

# LightSuite Engineering

Module map, commands and install-safety invariants: repo `AGENTS.md` (canonical). This skill owns shared state and behavior contracts only.

## Shared state (enumerate before editing shared infrastructure)

- LightLink files: state `%LOCALAPPDATA%\LightSuite\link\state\<key>.state` (atomic rename, header `version/app/pid/updated` + `key=value`), mailboxes `cmd\<key>\*.cmd` drained in timestamp order on the UI thread; unknown commands ignored. `ll_ensure_tree` skips drive/share roots; keep `lightlink.*` valid C and C++ (vendored unchanged into the five app repos) and compile `lightlink.c` with gcc (`build\lightlink.o`).
- Settings: `settings.ini` in `%LOCALAPPDATA%\LightSuite` (`start_with_windows`, `check_updates_on_start`, `start_mode`, per-app `start_<app>` overrides, -1 = Auto via `core::effective_start_mode`); release cache `cache\release_<repo>.json`; downloads under `downloads\`.
- UI/job runtime: hots cache (rebuild on every state/page change), tray/quick-panel/splash visibility, `silent_running_`, `window_visible`, `minimize_phase_`, cached background caps, single-job engine. Context-zoom method: canonical global/workspace rules; LightSuite levels — N0 pixel/message · N1 widget/action · N2 page/pipeline · N3 global state (settings, LightLink files, tray/panel, jobs) · N4 OS/shell/installers/UAC.

## LightLink protocol (hub <-> apps; keep in sync with `..\stress-harness\APPS-MAP.md` — relative to this repo's root, i.e. the `windows_tools` workspace root — and each app's own docs)

| App | State fields | Commands |
|---|---|---|
| `apo` | `enabled`, `preset`, `dirty`, `limiter`, `gr_db`, `preset_index`, `preset_count`, `auto_clip`, `recording`, `recording_paused`, `recording_seconds`, `preamp_x100`, `bass_gain_x100`, `bass_freq`, `visible` | `preset_next`, `preset_prev`, `preset_set`, `toggle_eq`, `toggle_limiter`, `toggle_auto_clip`, `record_toggle`, `record_pause_toggle`, `show_window`, `preamp_set` (arg dB x100), `bass_gain_set` (arg dB x100), `bass_freq_set` (arg Hz), `discard_changes`, `refresh` |
| `apm` | `paused`, `overlay`, `click_through`, `box`, `session`, `apm`, `fps`, `keys`, `clicks`, `cpu_temp_deci`, `gpu_temp_deci` (tenths °C, -1 unavailable), `sensor_state` (0 unsupported, 1 PawnIO ready, 2 fallback, 3 not installed), `session_seconds`, `elevated`, `visible` | `toggle_overlay`, `toggle_click_through`, `toggle_box`, `toggle_pause`, `end_session`, `show_window`, `refresh`, `run_admin`, `install_sensor` |
| `monitor` | `monitor`, `brightness`, `contrast`, `preset`, `input`, `software`, `count`, `visible` | `brightness_set`, `contrast_set`, `preset_next`, `input_next`, `refresh`, `show_window` |
| `music` | `playing`, `paused`, `track`, `artist`, `position`, `duration`, `volume`, `queue_count`, `shuffle`, `repeat`, `log_volume`, `replaygain_enabled`, `visible` | `play_pause`, `next`, `prev`, `stop`, `volume_set`, `seek`, `toggle_shuffle`, `toggle_repeat`, `toggle_log_volume`, `toggle_replaygain`, `show_window` |
| `cleaner` | `busy`, `status`, `last_clean`, `schedule`, `next_clean`, `visible`, `boost_mem_pct`, `boost_temp_bytes` | `refresh`, `show_window`, `analyze` (non-destructive scan only), `boost` |

Panel actions with no field/command yet (e.g. Music Rescan) stay out until the protocol grows them.

## Behavior contracts

- Start mode (`start_mode`, default `Off`): `Off` = launcher only; `Silent` = tray only (no taskbar button); `Minimized` = tray + taskbar button. Background launch prefers `--minimized`/`--tray` (caps bit 2), falls back to `--silent` (bit 1), detected by scanning the installed exe for switch literals (`platform::app_background_caps` / `core::binary_has_switch`, never version numbers); apps with no caps stay closed. Per-app overrides win everywhere the mode is consumed (startup sweep, `poll_links` auto-start, conversions).
- Mode switches apply in place without restarting apps or flashing windows: `Silent` hides visible/iconic windows back to tray (`app_hide_window`; terminate+relaunch only as fallback, e.g. elevated), `Minimized` iconifies in place (`app_iconify_window` sweep never shows/activates); `Off` leaves running apps alone. Startup/mode-change splash (`LightSuite.Splash`) shows until all launched apps are LightLink-live or timeout; click skips.
- `Open` surfaces the same process, never a second one: `show_window` via LightLink first, then enumeration/restore/foreground fallback (`AllowSetForegroundWindow` issued so elevated apps can foreground); closed apps launch with `app.launch_args` (`--window` LightMonitor). LightMonitor running state = UI mutex `Local\LightMonitor.UI` (its hidden `--service` helper outlives the UI), not process name alone. While `AppState::window_visible` (poll per UI skill Measures, also true minimized) the primary action is `Close` (`WM_CLOSE`, hides to tray).
- Keepalive: `main_window::poll_links` (re)starts background apps once per not-running spell only (running check via `platform::app_instance_running`; each app keeps its single-instance mutex, never a second process); `Open` then sends `show_window` via LightLink and the app unsilences to its normal visible behavior.
- Tray (legacy packing for all Light apps: no `NIM_SETVERSION`, event in `LOWORD(lParam)`): single click (delayed by `GetDoubleClickTime()`) only toggles the quick panel — never opens/hides the main window; double-click opens only the main window; right-click menu Open / Check for updates / Quit. `show_main` hides the quick panel first; `force_foreground` (AttachThreadInput/SwitchToThisWindow fallback) raises the panel. Close hides to tray.
- Jobs: `install_release` downloads to `downloads\`, runs setup elevated (`runas`, `app.setup_args`, hidden, waits exit code) or extracts the portable zip with `%SystemRoot%\System32\tar.exe`; verification/uninstall semantics per `AGENTS.md` safety invariants. Blocking work runs on worker threads.
- Installer: asInvoker, elevates on Install/Uninstall with `--auto`, ARP entry with DisplayIcon/UninstallString/QuietUninstallString/EstimatedSize, Finish-launch unelevated when checked (details in `AGENTS.md`).
- Portability: no hardcoded user paths/drive letters/names in code/docs/scripts; resolve via known folders, `%LOCALAPPDATA%`, `%APPDATA%`, `%TEMP%`, `%SystemRoot%`, HKCU/HKLM. Installer uses `FOLDERID_Programs`/`FOLDERID_Desktop`/`FOLDERID_ProgramFiles` (fallback `C:\Program Files` only if the known folder fails). Network only for GitHub release metadata/downloads.
- Tests isolate state: LightLink tests point `LOCALAPPDATA` at a unique `%TEMP%` sandbox and clean it up; never write the real user LightLink folder from tests.
