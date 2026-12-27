# LightSuite - Agent Guide

Tiny native Win32 hub for LightAPM, LightAPO, LightMonitor, LightMusic and LightCleaner: shows installed versions/running state, downloads and silently installs/updates/uninstalls each app from its GitHub release, and mirrors live controls in app pages and a tray panel. The five apps stay independent; each keeps its own repo, installer and cadence, and works without LightSuite.

Safety/delivery/verification phases and the elevated UI-QA contract live canonically in the workspace/global rules; below is only the condensed repo delta (never soften it). Precedence and language/git rules: global file.

- Phase 1 (default): no launch/close/kill/elevate/install/schedule, no synthetic input or UAC, no touching the live session; pure tests/static review/temp-sandbox only; report what was not verified live. Never kill a running exe to unblock a build — report the lock.
- Phase 2 delivery recipe (parent session only, code changes only): end with the freshly built app running (`build\LightSuite.exe` or `--minimized`) left open for inspection, process/hash verified vs the latest build, test/build output reported; if blocked, report actual output and which build remains. Subagents never deliver; docs/audit tasks end at phase 1.
- Never commit/push/tag/publish unless explicitly asked. Iterate compile-only (`scripts\build.ps1 -SkipTests`); full gate at delivery/release: `cmd /c scripts\build.bat` -> `TEST_OK`, `LIGHTLINK_TEST_OK`, `BUILD_OK`. Do not run destructive install/uninstall smoke tests against real apps unless the user asks.

## Commands

| Command | Purpose |
|---|---|
| `cmd /c scripts\build.bat` | Build app + setup + tests; run core + LightLink tests |
| `scripts\build.ps1 [-SkipTests]` | PowerShell build (iteration: `-SkipTests`) |
| `build\LightSuite.exe [--minimized\|--tray] [--quick] [--page=home\|settings\|apm\|apo\|monitor\|music\|cleaner] [--quit] [--version]` | App: tray-only start, quick panel, page, close running instance, print `LightSuite v<version>` |
| `build\LightSuiteSetup.exe [--uninstall] [--unattended [--dir <path>] [--no-system] [--no-shortcuts] [--no-launch] [--remove-data]]` | Own installer UI (elevates on Install) / uninstaller / silent sandbox QA |
| `scripts\release-local.ps1 [-BackupDir]`, `scripts\make-icon.ps1` | Package `dist\` zip+setup with `.sha256`; regenerate committed `resources\lightsuite.ico` |

Toolchain: MinGW-w64 g++/windres on PATH (WinLibs), no MSVC/third-party libs. Version source of truth: `src\app_version.h` (`LIGHTSUITE_VERSION_*`); bump only there (+ `src\setup\setup.manifest` per release skill).

## Module map

- `src\main.cpp` — `wWinMain`: DPI/COM/GDI+/DirectWrite, `Local\LightSuite.SingleInstance`, CLI flags, second-instance forwarding (`WM_APP_SHOW`, `WM_APP_QUIT_REQUEST`).
- `src\core\catalog.*` — 5 app records (key/name/repo/exe/Uninstall key/copy/setup+launch args), version parse/compare, asset pick, settings (de)serialization, `binary_has_switch`, byte formatting.
- `src\core\json.*` — minimal strict JSON parser for GitHub release payloads.
- `src\core\lightlink.*` — shared LightLink file bus (valid C/C++, vendored unchanged into the five app repos): state `%LOCALAPPDATA%\LightSuite\link\state\<key>.state`, command mailboxes `cmd\<key>\*.cmd`.
- `src\platform\platform.cpp` — LightSuite paths/files, settings INI, HKCU Run autostart, release cache, shell/background launch helpers, shortcuts.
- `src\platform\http.cpp` — WinHTTP GET (GitHub API) and streaming download with progress/cancel.
- `src\platform\installed.cpp` — read-only install/running detection (HKLM/HKCU Uninstall 64/32-bit views, portable fallback, file version, Toolhelp32).
- `src\platform\jobs.cpp` — `install_release` / `uninstall_app` worker jobs (see safety invariants).
- `src\ui\theme.*|text.*|gfx.*|widgets.*|ui_style.h|fonts.h` — shared Light visual layer (system light/dark+accent, DirectWrite grayscale, off-screen 32-bit DIB `Canvas`).
- `src\ui\icons.*` — embedded icons (101 suite, 201..205 apps) via GDI+; disabled apps desaturated/dimmed.
- `src\ui\main_window.*` — all visible UI: main window, pages, tray, quick panel, splash, hit-testing.
- `src\setup\setup.cpp` + `resources\LightSuiteSetup.rc` + `setup.manifest` — self-contained installer/uninstaller (embeds `LightSuite.exe` as RCDATA 501).
- `resources\*.rc|*.ico|icons\*.ico`, `scripts\`, `.github\workflows\` — resource/VERSIONINFO, build/package/icon scripts, CI (`ci.yml`) and tag release (`release.yml`).

## Safety invariants (install/uninstall/data — do not soften)

- The hub never requires admin; only an app's official setup/uninstaller (and LightSuite's own) runs elevated via `runas`, one UAC prompt per action.
- Verify every download against the release `.sha256` sidecar (BCrypt) before running anything; never run an asset on a missing/mismatched checksum; partial downloads are removed. Asset pick: setup exe preferred, portable win64 zip fallback (per-user `%LOCALAPPDATA%\Programs\<name>`, hub-owned shortcuts/Run cleanup).
- Never write another Light app's config or presets: read install state only, run the owner app's installer/uninstaller/exe; live controls go through LightLink commands and the owner app stays sole writer of its settings. LightLink init failure is silent — the app keeps working standalone.
- Suite-driven installs pass `--no-launch` (manual setups keep Finish-launches-app); portable extraction uses `%SystemRoot%\System32\tar.exe` and shortcuts carry `app.launch_args` (e.g. `--window` LightMonitor). Uninstall: setup-based = quiet uninstall elevated, polled until gone; portable = remove its files, shortcuts and matching Run values.
- Own setup: installs `%ProgramFiles%\LightSuite` + HKLM ARP entry + Desktop/Start Menu shortcuts; closes a running LightSuite via `WM_APP_QUIT_REQUEST` before replacing files; uninstall removes shortcuts and the HKCU Run value, removes `%LOCALAPPDATA%\LightSuite` only with `--remove-data`, and runs from a temp copy to self-delete.
- Single job at a time; navigation/cancel stay available while busy, mutating actions disabled, quitting refused until the job finishes. Missing releases/network must leave installed apps fully usable with clear non-blocking messages.

## Behavior (details in skills)

- `Open` always surfaces the app (LightLink `show_window`, then window enumeration/restore; version-independent `--minimized`/`--silent` caps scanned from the exe); `Close` shows while a main window is visible (`WM_CLOSE`, hides to tray) on app pages, Home cards and quick panel. Start-mode/background/splash/local state: `skills\lightsuite-engineering\SKILL.md`.
- Sliders send their LightLink command on mouse release; while dragging the UI shows the drag value.
- UI surfaces: sidebar (Home, five app icons, Settings pinned), Home hero+card grid, app pages (status/update/location/uninstall + About; linked replica panel left when fresh (freshness/poll: UI skill Measures)), Settings `start_with_windows`/`check_updates_on_start`/`start_mode`+per-app overrides, bottom job/notice strip, tray+quick panel. Layout/measures: `skills\lightsuite-ui\SKILL.md`.

## Pointers

- `skills\lightsuite-engineering\SKILL.md` — invariants, shared state, LightLink protocol tables, jobs, tray/start-mode contracts.
- `skills\lightsuite-ui\SKILL.md` — single measures table, text hierarchy, pages, interaction, visual gate.
- `skills\lightsuite-qa\SKILL.md` — LightSuite-specific cases under the canonical elevated-QA contract.
- `skills\lightsuite-release\SKILL.md` — release checklist (hygiene, packaging, tag/workflow).
- `docs\plan.md` — pending work only; `docs\history\plan-executed.md` — shipped history; `docs\memory.md` handoff index.

## DEV sandbox

`build\LightSuite-DEV.exe` (or `--dev`) isolates `LightSuite-DEV` data/mutex/AUMID/classes and `(DEV)` captions (`src\core\identity.h`); walls (`suite_can_mutate`) refuse jobs/downloads/network, launch/close/terminate, shell/Run writes, LightLink read/send, app enumeration; fail-closed before data. Parent-only minimized launch. Tests: `build\LightSuiteRender.exe --flows build\qa\flows` | `--render build\qa\renders` (UI skill).
