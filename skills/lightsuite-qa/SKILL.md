---
name: lightsuite-qa
description: Safe verification playbook for LightSuite (unit tests, LightLink sandbox, installer sandbox, release checks) without disturbing the user's live session.
---

# LightSuite QA - Safe Verification Playbook

## Ground rules

- **The user works on the same PC while agents run.** Phase 1: never launch, close, restart, kill, elevate, install or schedule LightSuite or any Light app, and never touch the user's already-running instance. Phase-2 QA runs an agent-launched instance **elevated by default** (integrity default, every repo — declare any specific non-elevated test in the criteria); never send mouse/keyboard input, click tray icons, steal foreground, change scheduled tasks or trigger UAC beyond the declared QA steps.
- Do NOT kill a running exe to unblock a build: report the locked output; the user closes/installs when they choose.
- Allowed verification: `scripts\build.ps1 -SkipTests` / `scripts\build.bat`, unit tests, static review, and sandboxed installer runs strictly confined to temp dirs with `--no-system --no-shortcuts`.
- Live UI flows (tray clicks, mode switches, background silent starts, Open/Close, splash) are verified by the user; state plainly what was not verified live.

## Tests

- `cmd /c scripts\build.bat` -> `TEST_OK <n> checks`, `LIGHTLINK_TEST_OK <n> checks`, `BUILD_OK`.
- Core tests (`src\tests\test_main.cpp`) cover catalog/version/release parsing, asset pick/sha256, settings parse/serialize (`start_mode` silent/minimized/off, legacy `silent_background`), `binary_has_switch` narrow/UTF-16LE scan, `format_bytes`.
- `LightLink-tests.exe` points `LOCALAPPDATA` at a unique `%TEMP%\LightSuite-lltest-<pid>` sandbox before any `lightlink_*` call, cleans it up (`remove_tree_a`) and uses null-safe string checks (`CHECK_STR`). Never write tests against the real user LightLink folder; tests for other users must stay isolated.
- `build.ps1` compiles the shared `src\core\lightlink.c` with gcc and links it into LightLink-tests; keep it C99-clean.

## Installer sandbox

```powershell
& build\LightSuiteSetup.exe --unattended --dir "$env:TEMP\ls_install_test" --no-system --no-shortcuts --no-launch
# expect LightSuite.exe + Uninstall.exe in the temp dir
Remove-Item "$env:TEMP\ls_install_test" -Recurse -Force
```

Never run the installer against Program Files / HKLM / shortcuts in an agent session; the user runs the real installer from the Desktop artifact.

## Release verification

- `scripts\release-local.ps1` builds/tests/packages into `dist\` (gitignored) without touching the user's running apps; inspect the printed sha256 + sizes.
- After pushing a tag: `gh run list -R LightSuite/LightSuite`, `gh run watch <id> --exit-status`, then `gh release view v<version>` must list `LightSuite-v<ver>-win64.zip`, `.zip.sha256`, `-win64-setup.exe`, `.exe.sha256`.
- Common CI failures:
  - LightLink tests used real `%LOCALAPPDATA%` and crashed/failed on the runner -> stay in the temp sandbox and null-check `lightlink_get_value`.
  - `ll_ensure_tree` tried to create a drive/share root (`D:`, `C:`) -> must skip roots and start below them.
- Repo hygiene grep before tagging: no local user paths/names, no leaked config, no generated binaries (`*.exe`, `*.res`, `*.o`, `build/`, `dist/` are ignored).

## Reporting

- State exact checks run (`TEST_OK n checks`, `LIGHTLINK_TEST_OK n checks`, `BUILD_OK`), workflow run IDs/results, release URL and assets; list explicitly what was only checked statically or left for the user to test live.

## Agent-driven Windows UI QA (elevated end-to-end, always)

Follow the global canonical method (`Agent-driven Windows UI QA` in the
user-level AGENTS.md) in every test situation.

LightSuite profile (suite-level orchestration only):

- **Per-app evidence packs stay authoritative.** Each member app keeps its own
  pack (criteria, numbered log, captures, workflow run IDs) from its own
  phase-2 run; the suite run aggregates them by reference (app, version,
  run ID, verdict) and never rewrites or re-grades them. A suite PASS needs
  every in-scope member pack PASS (or an explicit `KNOWN-DEFECT`/`BLOCKED`
  line); a missing pack is `BLOCKED`, not PASS.
- **Suite asserts on independent shared state, not pixels:** LightLink state
  files `%LOCALAPPDATA%\LightSuite\link\state\<key>.state` (freshness < 4 s,
  header `version/app/pid/updated` plus expected `key=value` fields for the
  app under test) and drained `cmd\<key>\*.cmd` mailboxes; `settings.ini`
  (`start_mode`/per-app overrides); install detection (HKLM/HKCU Uninstall
  entries in both registry views, `%LOCALAPPDATA%\Programs\<name>` portable
  fallback, file VERSIONINFO vs `LIGHTSUITE_VERSION_ANSI`); release cache
  `cache\release_<repo>.json`; downloaded asset SHA256 vs its `.sha256`
  sidecar before any run; window title `LightSuite v<version>` and classes
  `LightSuite.MainWindow` / `LightSuite.QuickPanel` / `LightSuite.Splash` /
  `LightSuite.Setup`. Negative controls: before install and after uninstall
  the same install/state asserts must FAIL. Repeat launch asserts (pass^2)
  before uninstall; cleanup asserts cover install dir, `%LOCALAPPDATA%\LightSuite`
  (with `--remove-data`), HKLM entry, shortcuts and the HKCU Run value.
- **Workflow evidence in the suite report:** cite each run ID and result
  (`gh run list`/`gh run watch --exit-status` per repo), the release URL and
  its four assets (zip, zip.sha256, setup exe, setup.sha256) with sha256
  verified, plus `TEST_OK`/`LIGHTLINK_TEST_OK`/`BUILD_OK` for the hub build.
- **Elevated surfaces only via member helpers:** hub jobs elevate only the
  member app's official setup/uninstaller (`runas`, one UAC prompt each) and
  some members run elevated themselves; clicks/captures on those surfaces
  are driven direct same-integrity by the elevated QA instance in its own
  phase-2 run (elevated is the QA default in every repo) — never simulated
  from medium integrity, and UIPI-dropped
  clicks are `BLOCKED`, not retried blindly. Owner-drawn Win32 has no UIA
  tree: drive by `PostMessageW` (`WM_LBUTTONDOWN/UP`) to the specific HWND
  using the paint geometry; tray/splash flows that cannot be driven that
  way stay for the user, declared in the log.

## External skills (optional, not vendored)

- `microsoft/winappcli@winapp-ui-automation` (skills.sh, read-only verified;
  needs the `winapp` CLI): UIA-driven inspect/invoke/wait/screenshot where
  real UIA controls exist. Optional aid only — LightSuite and member windows
  are owner-drawn Win32 with no UIA tree and elevated surfaces are handled
  same-integrity by the elevated-by-default QA instance, so the
  `PrintWindow`/`PostMessageW` path above
  stays canonical. Never install it as part of a QA run; review its
  `SKILL.md` and audit status on skills.sh before any install.
- `find-skills` (skills.sh): how to search/verify further skills
  (installs, source reputation, GitHub stars, audits) before recommending
  one. Browser/web-oriented skills (e.g. `agent-browser`, Playwright) do
  not apply to this owner-drawn suite.
