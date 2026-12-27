---
name: lightsuite-qa
description: Safe verification playbook for LightSuite (unit tests, LightLink sandbox, installer sandbox, release checks) without disturbing the user's live session.
---

# LightSuite QA

Canonical method: Safe testing + elevated end-to-end UI QA in the workspace/global rules (criteria/evidence, negative controls, condition waits, `PrintWindow` capture, HWND `PostMessageW` driving, independent-state asserts, cleanup asserts). This skill only adds LightSuite-specific cases; phase/delivery rules live in repo `AGENTS.md`.

Lean QA default per edit: one build/test pass and, for a UI change, inspect only the changed surface (at most 1-2 captures); rely on existing regression assertions; full matrices, pixel sweeps and coverage audits are pre-release only. Never weaken or delete a test to pass.

## Tests

- `cmd /c scripts\build.bat` -> `TEST_OK <n> checks`, `LIGHTLINK_TEST_OK <n> checks`, `BUILD_OK`; iterate with `scripts\build.ps1 -SkipTests`.
- Core tests (`src\tests\test_main.cpp`): catalog/version/release parsing, asset pick/sha256, settings parse/serialize (`start_mode` silent/minimized/off, legacy `silent_background`), `binary_has_switch` narrow/UTF-16LE scan, `format_bytes`.
- `LightLink-tests.exe` points `LOCALAPPDATA` at a unique `%TEMP%\LightSuite-lltest-<pid>` sandbox before any `lightlink_*` call, cleans it up (`remove_tree_a`), uses null-safe string checks (`CHECK_STR`); `build.ps1` compiles shared `src\core\lightlink.c` with gcc into it — keep it C99-clean. Never test against the real user LightLink folder.

## Installer sandbox

```powershell
& build\LightSuiteSetup.exe --unattended --dir "$env:TEMP\ls_install_test" --no-system --no-shortcuts --no-launch
# expect LightSuite.exe + Uninstall.exe in the temp dir
Remove-Item "$env:TEMP\ls_install_test" -Recurse -Force
```

Never run the installer against Program Files/HKLM/shortcuts in an agent session; the user runs the real installer from the Desktop artifact.

## LightSuite profile (suite-level delta to the canonical QA contract)

- Per-app evidence packs stay authoritative: each member app's pack (criteria, numbered log, captures, workflow run IDs) from its own phase-2 run is aggregated by reference (app, version, run ID, verdict), never rewritten/re-graded. Suite PASS needs every in-scope member pack PASS (or explicit `KNOWN-DEFECT`/`BLOCKED`); a missing pack is `BLOCKED`, not PASS.
- Assert on independent shared state: LightLink state files `%LOCALAPPDATA%\LightSuite\link\state\<key>.state` (freshness per UI skill Measures, header `version/app/pid/updated`, expected `key=value` fields) and drained `cmd\<key>\*.cmd` mailboxes; `settings.ini` (`start_mode`/per-app overrides); install detection (HKLM/HKCU Uninstall both views, `%LOCALAPPDATA%\Programs\<name>` portable fallback, file VERSIONINFO vs `LIGHTSUITE_VERSION_ANSI`); release cache `cache\release_<repo>.json`; downloaded asset SHA256 vs its `.sha256` sidecar before any run; window title `LightSuite v<version>`, classes `LightSuite.MainWindow`/`LightSuite.QuickPanel`/`LightSuite.Splash`/`LightSuite.Setup`.
- Negative controls: the same install/state asserts must FAIL before install and after uninstall; repeat launch asserts (pass^2) before uninstall; cleanup asserts cover install dir, `%LOCALAPPDATA%\LightSuite` (with `--remove-data`), HKLM entry, shortcuts and HKCU Run value.
- Elevated surfaces only via member helpers: hub jobs elevate only the member app's official setup/uninstaller (`runas`, one UAC prompt each); tray/splash flows that cannot be driven by HWND messages stay for the user, declared in the log (never `BLOCKED`-as-PASS).
- Workflow evidence in the suite report: each run ID/result (`gh run list`/`gh run watch --exit-status` per repo), release URL and its four assets (zip, zip.sha256, setup exe, setup.sha256) with sha256 verified, plus `TEST_OK`/`LIGHTLINK_TEST_OK`/`BUILD_OK` for the hub build.

## Release checks

- `scripts\release-local.ps1` builds/tests/packages into gitignored `dist\` without touching running apps; inspect printed sha256 + sizes.
- After a tag: `gh run list -R LightSuite/LightSuite`, `gh run watch <id> --exit-status`, `gh release view v<version>` must list the four assets above.
- Known CI failures: LightLink tests touching real `%LOCALAPPDATA%` (stay in temp sandbox, null-check `lightlink_get_value`); `ll_ensure_tree` creating a drive/share root (`D:`, `C:`) — must skip roots and start below them.
- Repo hygiene before tagging is in `skills\lightsuite-release\SKILL.md`; report states exact checks run and what was only checked statically or left for the user to test live.

## External skills (optional, not vendored)

- `microsoft/winappcli@winapp-ui-automation` (skills.sh; needs the `winapp` CLI): UIA inspect/invoke/wait/screenshot where real UIA controls exist — optional aid only; LightSuite/member windows are owner-drawn Win32 (no UIA tree) and elevated surfaces follow the canonical QA contract, so `PrintWindow`/`PostMessageW` stays canonical. `find-skills`: search/verify further skills.
- Never install an external skill without explicit user confirmation, and never as part of a QA run. Before any install: read its `SKILL.md`, check audit status, installs, source reputation and GitHub stars on skills.sh — listing metadata alone is not trustworthy.
