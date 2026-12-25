---
name: lightsuite-qa
description: Safe verification playbook for LightSuite (unit tests, LightLink sandbox, installer sandbox, release checks) without disturbing the user's live session.
---

# LightSuite QA - Safe Verification Playbook

## Ground rules

- **The user works on the same PC while agents run.** Never launch, close, restart, kill, elevate, install or schedule LightSuite or any Light app during agent QA; never send mouse/keyboard input, click tray icons, steal foreground, change scheduled tasks or trigger UAC.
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
