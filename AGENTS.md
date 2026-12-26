# LightSuite - Agent Guide

LightSuite is the tiny native Win32 hub for the Light app family (LightAPM,
LightAPO, LightMonitor, LightMusic, LightCleaner). One window shows installed
versions and running state, lets the user download and silently install,
update or uninstall each app from its GitHub release, and a compact tray panel
mirrors the same status. The five apps stay independent: each keeps its own
repo, installer and release cadence, and works without LightSuite.

## Portable agent rules (self-contained)

This repo is self-contained: these rules apply in any clone, on any machine, with any agent tool or none. Optional user-level or workspace-level rules may add to — never replace — this block; identical wording across layers is intentional (loaders merge texts, they do not enforce precedence), so a rule needed everywhere is repeated verbatim instead of referenced.

- Precedence: explicit user request > safety/Safe testing > this file > active repo skill > memory/history (never normative).
- Safe by default (phase 1): investigation, tests, subagents, audits and docs-only work do not launch/close/kill/elevate/install/schedule apps, send synthetic input, trigger UAC, or touch the user's live session. Pure tests, static review, sandbox runs and attach-only measurement only; report what was not verified live.
- Delivery (phase 2): only the parent session, only for code changes, only with the user present or on explicit request in this session. Subagents never deliver; they hand back build + checks + what was not verified live. A phase-2 code edit ends with the local rebuild installed/running (the copy this machine actually runs) left open for the user to test, with checks reported. Docs/rules-only and audit tasks end at phase 1 with a plain report.
- Context zoom in debugging, fixes and edits (micro/macro): zoom in (micro) = smallest repro and exact call site before changing code; zoom out (macro) = who contains/controls it, who consumes the result, and shared state (caches, registries, handles, config) before editing shared infrastructure. A symptom in several surfaces ⇒ shared layer, zoom out; in exactly one place ⇒ zoom in. Enumerate every consumer/writer and re-check aliasing, cache-key completeness and cross-context reuse. Declare the level when diagnosing (not for trivial edits). This condensed form is the portable method; a fuller method in optional user-level rules may expand it when present, never contradict it.
- Git/language: never commit/push/tag/publish unless explicitly asked; Conventional Commits in English. Chat in Spanish; code, docs and artifacts in English.
- Verification/tests by phase: while iterating, compile only (use the repo's fast/skip-tests build path when one exists) and run only the pure test exe when pure logic changed. The full gate — complete build, full test set, installer/sandbox and visual checks — runs at phase-2 delivery, pre-release or release only; never run slow or invasive suites per iteration. Report actual output; if a check was not run or failed, say so plainly.

## Commands

| Command | Purpose |
|---|---|
| `cmd /c scripts\build.bat` | Build `build\LightSuite.exe`, `build\LightSuiteSetup.exe` (installer/uninstaller) and `build\LightSuite-tests.exe`, run the core tests (`TEST_OK`, `BUILD_OK`) |
| `build\LightSuiteSetup.exe` | Installer UI (asInvoker, elevates on Install); `--uninstall` uninstaller UI; `--unattended [--dir <path>] [--no-system] [--no-shortcuts] [--no-launch] [--remove-data]` silent QA/automation |
| `build\LightSuite.exe` | Launch the app (main window + tray icon) |
| `build\LightSuite.exe --minimized` | Start hidden in the tray (`--tray` alias) |
| `build\LightSuite.exe --quick` | Start with the compact tray panel open (visual QA) |
| `build\LightSuite.exe --page=home\|settings\|apm\|apo\|monitor\|music\|cleaner` | Open a specific page |
| `build\LightSuite.exe --quit` | Close the running instance |
| `build\LightSuite.exe --version` | Print `LightSuite v<version>` |
| `scripts\build.ps1 [-SkipTests]` | Underlying PowerShell build script |
| `scripts\make-icon.ps1` | Regenerate `resources\lightsuite.ico` (committed) |

Toolchain: MinGW-w64 g++/windres on PATH (WinLibs), no MSVC, no third-party
libraries. Links `winhttp`, `bcrypt`, `dwrite`, `gdiplus`, `version`, `dwmapi`.

## Versioning

- Single source of truth: `src\app_version.h` (`LIGHTSUITE_VERSION_MAJOR/MINOR/PATCH`,
  `LIGHTSUITE_VERSION_ANSI`, `LIGHTSUITE_VERSION_WIDE`).
- Window title shows `LightSuite v<version>`; resource VERSIONINFO and the tray
  tooltip use the same header. Bump only `app_version.h`, rebuild, then release.

## Architecture

- `src\main.cpp` - `wWinMain`: PerMonitorV2 DPI, COM, GDI+, DirectWrite init,
  single-instance mutex (`Local\LightSuite.SingleInstance`), CLI flags and
  second-instance forwarding (`WM_APP_SHOW`, `WM_APP_QUIT_REQUEST`).
- `src\core\` (pure logic, no Win32, unit-tested by `build\LightSuite-tests.exe`):
  - `catalog.*` - the 5 app records (key, name, repo, exe, Uninstall key, copy,
    setup args, uninstall fallback args), version parsing/comparison, release
    JSON parsing (`json.*` minimal parser), install asset selection (setup exe
    preferred, portable win64 zip fallback, `.sha256` sidecar lookup), settings
    (de)serialization, byte formatting.
  - `json.*` - small strict JSON parser used for the GitHub release payload.
  - `lightlink.h` / `lightlink.c` - the shared LightLink bus (valid C and C++),
    vendored unchanged into the five app repos. State files
    `%LOCALAPPDATA%\LightSuite\link\state\<key>.state` (atomic rename, header
    `version/app/pid/updated` plus `key=value` fields) and per-app command
    mailboxes `cmd\<key>\*.cmd` drained in timestamp order. The build compiles
    `lightlink.c` with `gcc` into `build\lightlink.o`; `LightLink-tests.exe`
    covers publish/read, sanitization, ordering and validation.
- LightLink state/commands used by the hub and the apps:
  - `apo`: `enabled`, `preset`, `dirty`, `limiter`, `auto_clip`, `recording`,
    `recording_paused`, `recording_seconds`, `preamp_x100`, `bass_gain_x100`,
    `bass_freq`; commands `preset_next`, `preset_prev`, `toggle_eq`,
    `toggle_limiter`, `toggle_auto_clip`, `record_toggle`,
    `record_pause_toggle`, `preamp_set` (arg dB x100), `bass_gain_set`
    (arg dB x100), `bass_freq_set` (arg Hz), `discard_changes`, `refresh`.
  - `apm`: `paused`, `overlay`, `click_through`, `box`, `session`, `apm`,
    `keys`, `clicks`, `fps`, `cpu_temp_deci`, `gpu_temp_deci` (tenths of
    °C, -1 unavailable), `sensor_state` (0 not supported, 1 PawnIO ready,
    2 fallback active, 3 not installed), `session_seconds`, `elevated`;
    commands `toggle_overlay`, `toggle_click_through`, `toggle_pause`,
    `end_session`, `refresh`, `run_admin`, `install_sensor`.
  - `monitor`: `monitor`, `brightness`, `contrast`, `preset`, `input`,
    `software`, `count`; commands `brightness_set`, `contrast_set`,
    `preset_next`, `input_next`, `refresh`.
  - `music`: `playing`, `paused`, `track`, `artist`, `position`, `duration`,
    `volume`, `log_volume`, `replaygain_enabled`; commands `play_pause`,
    `next`, `prev`, `stop`, `volume_set`, `seek`, `toggle_log_volume`,
    `toggle_replaygain`.
  - `cleaner`: `busy`, `status`, `last_clean`, `schedule`, `next_clean`,
    `boost_mem_pct`, `boost_temp_bytes`; commands `refresh`, `analyze`
    (non-destructive scan only), `boost`.
- `src\platform\` (Win32 integration; blocking work runs on worker threads):
  - `platform.cpp` - `%LOCALAPPDATA%\LightSuite` paths, files, settings INI,
    HKCU Run autostart (`LightSuite` = `"<exe>" --minimized`), release cache
    (`cache\release_<repo>.json`), shell launch helpers, portable shortcuts.
  - `http.cpp` - WinHTTP `GET` (GitHub API, `User-Agent: LightSuite`) and
    streaming download with progress + cancel; partial files are removed.
  - `installed.cpp` - read-only detection: HKLM/HKCU Uninstall keys in 64- and
    32-bit views, DisplayVersion/InstallLocation/DisplayIcon/QuietUninstallString,
    fallback to `%LOCALAPPDATA%\Programs\<name>\<exe>` (portable zip installs
    such as LightMonitor), file version resource, running check via Toolhelp32.
  - `jobs.cpp` - `install_release`: download into `downloads\`, verify the
    `.sha256` sidecar (BCrypt), then either run the setup exe elevated
    (`runas`, `app.setup_args`, hidden, wait exit code) or extract a portable
    zip with `%SystemRoot%\System32\tar.exe` into `%LOCALAPPDATA%\Programs\<name>`
    and create Desktop/Start Menu shortcuts. `uninstall_app`: portable removes
    files, shortcuts and matching Run values; setup-based runs the quiet
    uninstall command elevated and polls until the app is gone.
- `src\ui\`:
  - `theme.*`, `text.*`, `gfx.*`, `widgets.*`, `ui_style.h` - shared Light visual
    layer (system light/dark + accent, DirectWrite grayscale text, off-screen
    32-bit DIB `Canvas`, rounded primitives). `fonts.h` holds the suite font set.
  - `icons.*` - loads embedded app icons (`101` suite, `201..205` apps) via
    GDI+; disabled apps are desaturated and dimmed.
  - `main_window.*` - everything visible: main window (`960x640` logical, fixed
    size, sidebar `84` px), pages, tray icon/menu, compact quick panel and
    input/hit-testing. Layout uses logical px and `S()` scales to the DPI.
- `resources\LightSuite.rc` + `app.manifest` + `lightsuite.ico` + `icons\*.ico`
  (copies of the five app icons) - icons, manifest, VERSIONINFO.
- `src\setup\setup.cpp` + `resources\LightSuiteSetup.rc` + `src\setup\setup.manifest`
  - self-contained installer/uninstaller cloned from the sibling Light apps
  (`LightSuiteSetup.exe` embeds `build\LightSuite.exe` as RCDATA 501; asInvoker,
  elevates on Install/Uninstall with `--auto`; installs to `%ProgramFiles%\LightSuite`
  with `LightSuite.exe` + `Uninstall.exe`, Desktop/Start Menu `LightSuite.lnk`
  shortcuts, and the HKLM `Uninstall\LightSuite` Add/Remove Programs entry with
  DisplayIcon, UninstallString/QuietUninstallString, EstimatedSize; closes a
  running LightSuite via `WM_APP_QUIT_REQUEST` before replacing files; launches
  the installed app unelevated on Finish when checked; uninstall removes
  shortcuts and the `LightSuite` HKCU Run value, optionally `%LOCALAPPDATA%\LightSuite`
  with `--remove-data`, and runs from a temp copy to self-delete).

## UI map

- **Sidebar**: suite icon, `Home`, the five app icons lit when installed and
  grey when not, `Settings` pinned at the bottom. Clicking an app opens its page
  even when it is not installed.
- **Home**: "Your suite" hero card with Installed `X / 5` and Updates counters
  plus the contextual primary action (`Update all`, `Install missing`,
  `Check now` / `Retry check`) and a secondary `Check`; below it a 2-column grid
  of app cards (icon, name, state/version, tagline, `Open`/`Install`/`Update`).
- **App page**: when the app is installed, running and has a fresh LightLink
  state (4 s freshness, polled every 250 ms) the page splits in two columns:
  on the left a 324 px replica of the app's own tray quick panel (same row
  order, grouping and proportions; suite chrome kept outside), on the right
  the status / updates / location / uninstall rows and the About card.
  Panel contents mirrored: APO (EQ button, preset prev/next, Auto clip
  switch, TONE sliders Preamp / Bass gain / Bass freq with label+value above
  the track mirroring the panel ranges, record, pause, Discard changes with
  inline confirmation, Refresh, Open row), LightAPM (stats card: APM,
  session time, keys/clicks, CPU/GPU temps, CPU sensor state with Install
  pill, state chip, Show overlay switch, Reset session with inline
  confirmation, Refresh, admin row, Open row), LightMonitor (monitor card,
  brightness/contrast sliders, Reset brightness & contrast with inline
  confirmation, Refresh, Open row), LightMusic (state chip, Log volume /
  ReplayGain switches, now-playing card with track/artist/time, centered
  prev/play-pause/next, volume, Open row) and LightCleaner (PC boost card
  with Memory usage / Temporary files metrics, Boost with inline
  confirmation, Analyze now row, Open row). Every replica ends with the
  panel's `Open Light<app>` row (suite-wide rule: bottom row of every Light
  quick panel). Replica content starts at a uniform 12 px inset (no empty
  header band): the live panel state (APM `Idle`/`Active`/`Paused`, Music
  `Playing`/`Paused`/`Stopped`) is a small tag next to the page title, not a
  chip floating in the panel corner. The right-column About card sizes to its
  wrapped text (`ABOUT` eyebrow, tagline title, description) instead of a
  fixed height. Panel actions with no LightLink field/command yet (Music
  Rescan) stay out until the protocol grows them. Full use stays in the app
  itself via `Open`. Without a link the page keeps the current full-width
  rows and About card.
  Below it:
  status row, updates row, install location row and uninstall row. Every app
  page header carries the big action button at the top right: `Close` (secondary,
  `Action::CloseApp`, posts WM_CLOSE to the app main window so it closes/hides
  to tray) while the app has a visible main window (`AppState::window_visible`,
  polled every 250 ms via `platform::app_window_visible`, also true for
  minimized windows), `Open` when installed but hidden/silent, `Install` when
  missing. Home cards and the quick panel trailing button mirror the same
  `Open`/`Close`/`Update`/`Install` label (`activate_app_primary` closes an open
  window, else launches/opens); the status row no longer repeats the button.
  Without a link the page keeps the
  status/update/location/uninstall rows and the About card. The LightMonitor
  replica card uses the display glyph (U+E7F4), not the generic app glyph.
- **Settings**: Start with Windows toggle, Check for updates on start toggle,
  Start installed apps segmented control (`start_mode`: `Silent` | `Minimized`
  | `Off`, default Off = launcher only), Data folder row (`Open folder`),
  GitHub row (`Open`).
- **Bottom strip**: job progress (`Downloading ... 42%`, indeterminate
  installing/uninstalling, `Cancel` while downloading) or the latest notice
  (auto-dismisses after 8 s).
- **Tray**: legacy registration and handler exactly like the other Light
  apps (no `NIM_SETVERSION`; event in `LOWORD(lParam)`). Single left-click
  opens only the compact quick panel (after the double click delay, via the
  pending-click timer), double-click opens only the main window, right-click
  menu (Open, Check for updates, Quit). `show_main` always hides the quick
  panel first, so the topmost panel can never stay visible over the main
  window (e.g. when a second instance forwards `WM_APP_SHOW`). A tray single
  click only toggles the quick panel (`toggle_quick_panel` ->
  `show_quick_panel`/`hide_quick_panel`); it never opens or hides the main
  window (if the window is visible it stays visible behind the topmost panel,
  if it is hidden in the tray it stays hidden). `force_foreground` (with
  AttachThreadInput/SwitchToThisWindow fallback) raises the panel. Close hides to tray. Quick panel rows open the app
  page on click and run `Open`/`Install`/`Update` on the trailing button;
  header refresh starts a check; footer `Open LightSuite`.

## Invariants

- Hub itself never requires admin: only the official setup/uninstaller runs
  elevated via `runas` (one UAC prompt per action). `pick_install_asset`
  prefers a setup exe and falls back to the portable win64 zip (per-user
  `%LOCALAPPDATA%\Programs\<name>`, hub-owned shortcuts/Run cleanup); newer
  LightMonitor releases ship both, so the setup path is used when present.
- Verify downloads against the release `.sha256` sidecar; never run an asset
  when the checksum is missing or mismatched.
- Never write another Light app's config or presets. The hub only reads install
  state and runs the app's own installer/uninstaller/exe. Live controls go
  through LightLink commands; the owner app remains the only writer of its own
  settings.
- Sliders send their command on mouse release (`brightness_set`,
  `contrast_set`, `volume_set`, `seek`, `preamp_set`, `bass_gain_set`,
  `bass_freq_set`); while dragging the UI shows the drag value and the next
  state poll settles it.
- Open always surfaces the app: a running instance is brought to the front
  (its own `show_window` LightLink command first, then direct main-window
  enumeration/restore), a closed instance is launched with window shown and
  focused. LightMonitor launches with `--window` because its normal startup
  hides in the tray. `AllowSetForegroundWindow` is issued before asking an app
  to show, so elevated LightAPM can foreground itself.
- Home app cards use `CardOpen` for hover/activation; the sidebar uses
  `NavApp`. Do not merge them or card hover leaks into the sidebar.
- LightLink failures must never break an app: `lightlink_init` failure is
  silent and the app keeps working standalone; commands are drained on the UI
  thread and unknown names are ignored.
- All apps are optional; missing releases/network must leave installed apps
  fully usable with clear, non-blocking messages.
- Start mode (`start_mode`, default `Off`): how the suite starts installed
  apps so the live cards work without opening their windows. `Silent` is
  system-tray only (no taskbar button); `Minimized` is tray plus a taskbar
  button (window minimized to the taskbar). Both launch with
  `--minimized`/`--tray` when supported (tray, LightLink live), falling back
  to `--silent` (invisible, LightLink only) for exes without a tray switch;
  `Minimized` then iconifies the window into the taskbar in place. `Off`
  makes the suite a launcher only (nothing starts until the user clicks
  `Open`). Per-app capability is detected from the installed exe itself
  (`platform::app_background_caps` scanning the binary for the switch
  literals via `core::binary_has_switch`, never version numbers): caps bit 1
  = `--silent`, bit 2 = `--minimized`/`--tray`. `launch_app_background`
  prefers the tray switch and falls back to `--silent`; apps with no
  background caps are left closed rather than opened visibly. At suite
  startup the background apps are launched before the window shows; if any
  were launched a small centered splash (`LightSuite.Splash`, 420x156: suite
  icon, "Starting your apps in the background…", one tile per launched app
  with a check when its LightLink state is fresh, progress bar) is shown until
  all are live or a short timeout, then the main window appears with
  everything populated (click the splash to skip). With `start_mode=off`
  (default) nothing auto-starts; `Open` launches normally. Portable-install
  shortcuts (LightMonitor) are created with the app's `launch_args`
  (`--window` for LightMonitor; its default startup hides in the tray). `main_window::poll_links`
  keeps them running once per not-running spell and `Open` sends `show_window`
  through LightLink (never a second process; the suite checks running state
  with `platform::app_instance_running` and each app keeps its single-instance
  mutex); the app unsilences to its normal visible behavior. LightMonitor
  keeps a hidden `--service` color helper after its UI closes, so its running
  state is decided by the UI mutex `Local\LightMonitor.UI`, not the process
  name alone — background launch and Open then start/show only the UI and
  never duplicate it. Changing the mode reacts immediately and reuses the
  splash as visual feedback (`set_start_mode`): mode conversions happen in place without restarting apps — choosing `Silent` hides visible/iconic windows back into the tray (`app_hide_window`, tracked by `silent_running_`; terminate + relaunch only as fallback when a window cannot be driven from here, e.g. elevated), and choosing `Minimized` iconifies every app into tray + taskbar (`app_iconify_window` via the startup sweep: visible windows minimize in place, tray-hidden windows surface only a taskbar button). The sweep never asks an app to show itself and never activates a window, so mode changes never flash app windows on screen; hidden tray/invisible apps are left untouched. Choosing `Off` leaves running apps
  alone. The startup splash also runs for `Minimized` startup. Settings carries a per-app start-mode card (`Auto | Silent | Minimized | Off` per app): an override (`start_<app>` keys in `settings.ini`, `Settings::app_start_mode` indexed by `AppId`, -1 = Auto) wins over the global mode everywhere the mode is consumed — startup sweep, `poll_links` auto-start and on-the-fly conversions — via `core::effective_start_mode` (e.g. LightMusic `Off` while everything else follows global `Silent`). Suite-driven
  installs pass `--no-launch` in `setup_args` so the setup never
  opens the app afterwards (manual setup installs keep their
  Finish-launches-app behavior); after a suite install the app comes up
  through the background auto-start above.
- Status/notice strings are English (matches the suite UI); user chat may be
  Spanish.
- Fixed logical window `960x640`; no scrollbars. Rebuild hots on every state or
  page change. Keep the 4/8/12/16 spacing scale and text hierarchy rules from
  the sibling repos (titles, labels, values and hints must differ in
  weight/size/colour).
- Single job at a time; navigation and cancel stay available while a job runs,
  mutating actions are disabled; quitting is refused until the job finishes.

## Skills

- `skills\lightsuite-engineering\SKILL.md` - architecture, LightLink, jobs, tray/quick panel, background modes, installer, context zoom, portability.
- `skills\lightsuite-ui\SKILL.md` - layout system, text hierarchy, pages, replica panels, quick panel, splash, visual gate.
- `skills\lightsuite-release\SKILL.md` - version bump, packaging, repo hygiene grep, tag/CI/release workflow.
- `skills\lightsuite-qa\SKILL.md` - safe verification playbook (unit tests, LightLink temp sandbox, installer sandbox, release checks).
- `docs\memory.md` - short non-normative handoff log (newest/current entries operative; promote lasting invariants into this file or a skill).

## Verification

- While iterating, compile only with `scripts\build.ps1 -SkipTests` (no test run
  per iteration). Before final delivery/reporting, run `cmd /c scripts\build.bat`
  once; it must end with `TEST_OK <n> checks` and `BUILD_OK`.
- Live inspection (phase 2 or sandbox only): launch `build\LightSuite.exe`; inspect Home, each app page, Settings and the
  quick panel (`--quick`) in both light and dark themes where possible: check
  icon lit/grey states, alignment, no clipped text, hover/disabled buttons.
- Do not run destructive install/uninstall smoke tests against real apps unless
  the user asks; UI-only runs are safe.
- Never commit, push, tag or publish releases unless the user explicitly asks.

## Delivery

- Delivery (phase 2 only, parent session; see Portable agent rules above):
  for code changes, end with the freshly built app running (`build\LightSuite.exe`
  or `--minimized`) left open for inspection, plus the test/build output
  reported. Subagents and docs-only tasks stop at phase 1 (build + tests +
  plain report). If something could not be verified, say so plainly.
