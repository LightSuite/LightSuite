# LightSuite — Repo Agent Rules

Extends global (`~/.config/opencode/AGENTS.md`) and workspace (`windows_tools/AGENTS.md`).
Read `docs/agents/memory.md` first and update it at task close.

## UI look (mandatory)

**UI look**: read `windows_tools/UI-STANDARD.md` before any UI edit; it overrides older style wording.
Known visual gaps (seen in screenshots; some captures were mid-edit: confirm in code, delete the line if already fixed, fix only when that view is in scope):
- `Close` button on the app detail page is in-window navigation: label it `Back`.
- Nav selection: apply the standard fill + accent pill.

## Purpose and architecture

- Native Win32 C++17 hub for installing/updating/uninstalling/monitoring LightAPM, LightAPO,
  LightMonitor, LightMusic, LightCleaner, LightTaskMgr, LightExplorer and LightCompressor, and
  mirroring panels through LightLink. `lightlink.c` stays valid C (C99+), vendored unchanged
  across apps.
- Per-user apps (LightExplorer) use `per_user` catalog entries: asInvoker setup/uninstall
  (`--silent --no-launch`, never `runas`), installed under `%LOCALAPPDATA%\Programs\<name>`;
  state-only LightLink publishers (`link_read_only`) never receive commands.
- `src/core/`: pure logic (`catalog.*`, `json.*`, `identity.h`, `lightlink.*`); keep free of
  Win32 UI and testable in `test_main.cpp`.
- `src/platform/`: `platform.cpp` (paths/settings/HKCU Run/cache/shell/DEV walls),
  `installed.cpp` (read-only detection HKLM/HKCU/portable/Toolhelp32), `http.cpp`
  (WinHTTP + cancel + SHA-256 BCrypt), `jobs.cpp` (install/uninstall).
- `src/ui/`: `theme/text/gfx/widgets/icons/ui_style.h/fonts.h` plus `main_window.*`
  (Home/apps/Settings/strip/tray/quick panel/splash/hit-testing).
- `src/setup/`: installer/uninstaller with embedded `LightSuite.exe` RCDATA 501.
- `src/tests/`: `test_main.cpp` (core), `test_lightlink.cpp`, `render_main.cpp` (windowless
  harness).

## Build, tests, and harness

- Fast iteration: `scripts\build.ps1 -SkipTests` (compile only).
- Full gate: `cmd /c scripts\build.bat` (tests core + LightLink + app + setup + render; prints
  `TEST_OK n checks`, `LIGHTLINK_TEST_OK n checks`, `BUILD_OK`). MinGW-w64 UCRT64 required.
- Outputs: `build\LightSuite.exe`, `build\LightSuite-DEV.exe`, `build\LightSuiteSetup.exe`,
  `build\LightSuite-tests.exe`, `build\LightLink-tests.exe`, `build\LightSuiteRender.exe`.
- Harness (`build\LightSuiteRender.exe`, fake in-memory platform/LightLink state):
  - `--render <out_dir> [screen|all]` (default lean light-96; `all` = light/dark × 96/144).
  - `--flows <out_dir> [all]` (default light-96; `all` = full variants).
  - Prints `RENDER_OK`/`RENDER_DONE`, `ASSERT ... PASS/FAIL`, `FLOWS_DONE`; supports internal
    `--render-one`/`--flows-one`; no `--qa` flag.
- `scripts\release-local.ps1` builds/packages `dist\LightSuite-v<ver>-win64.zip`,
  `-setup.exe` and `.sha256`; local release/install/relaunch is part of the global delivery
  rule, full GitHub release/tag/push requires explicit approval. CI/release workflows exist
  (`.github\workflows\ci.yml`, `release.yml` tag `v*` must equal `app_version.h` version).

## DEV sandbox and safety

- DEV if exe name contains `*-DEV.*` or `--dev`; identity resolved before data/AUMID/mutex
  (`LightSuite-DEV`). Fail-closed: aborts with MessageBox if data dir is not absolute
  `...\LightSuite-DEV` or DEV mutex cannot be created.
- Walls live in the lowest layer: `suite_can_mutate() == false` blocks jobs, network/downloads,
  autostart, app enumeration, launch/close/terminate/minimize, shell/URL, and LightLink
  (`platform`, `http`, `jobs`, `main_window`). New mutating capability must be blocked in
  `platform`/`http`/`jobs`, not only in UI, and covered by tests.
- Never run a downloaded asset before verifying its `.sha256` sidecar (BCrypt); missing/
  invalid/mismatch removes the file and fails; cancelled downloads remove partial files.
- Hub never writes another app's config/presets; read-only installation/state inspection,
  live controls via LightLink, owner app is the only writer. Network limited to
  `api.github.com`/`github.com`; no telemetry. Only setup/uninstaller elevates via `runas`
  (one UAC per action); hub never runs as admin.
- Installations driven by hub pass `--no-launch`; portable extraction uses
  `%SystemRoot%\System32\tar.exe` into `%LOCALAPPDATA%\Programs\<name>`; uninstall removes
  folder/shortcuts/Run entries. Do not run production hub/jobs/installers against the user's
  live apps; use `LightSuite-DEV.exe`/`--dev` only.

## Invariants

- One job at a time (`job_active_ || batch_active_`): while busy only navigation and Cancel
  are active; leaving is blocked with notice; batch stops at first failure. Destructive
  actions (uninstall, reset APM/Monitor, discard APO, boost Cleaner) use inline Yes/No;
  job errors go verbatim to the strip without mutating state/version; autostart failure does
  not change the setting. `CardOpen` (card body) is distinct from `CardAction`; mutating hots
  are hidden while busy.
- Sliders: preview during drag, send LightLink command only on release; `poll_links`
  freshness 4 s, cadence 250 ms visible / 1500 ms hidden. Detection of LightMonitor UI uses
  mutex `Local\LightMonitor.UI` (hidden `--service` process exists).
- LightLink contract: atomic `state\<key>.state` and ordered `cmd\<key>\*.cmd`; failed init
  is silent and app continues standalone. Changes to layout/protocol require updating
  `test_lightlink.cpp` and app compatibility.
- Data lives in `%LOCALAPPDATA%\LightSuite` (`settings.ini`), removed only with `--remove-data`.
  No hardcoded machine paths; all DEV/prod names/routes/captions come from
  `core::suite_identity()`.
- Version: single source `src\app_version.h`; keep `src\setup\setup.manifest` (`X.Y.Z.0`)
  manually synchronized; release tag `vX.Y.Z` must match header. Bump/tag/release only with
  explicit request.
- UI changes: keep `ui_style.h`/theme/fonts centralized; update `docs\qa-coverage.md` and
  never report `FLOW_NOT_COVERED`/`ASSERT FAIL` as pass.
