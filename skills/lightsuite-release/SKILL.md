---
name: lightsuite-release
description: Release workflow for LightSuite (version bump, packaging, repo hygiene, git/GitHub release with CI + tag workflows). Load before tagging or publishing.
---

# LightSuite Release - Checklist

Only when the user explicitly asks to push/tag/release. Never delete/move a published tag/release, never force-push/retag, unless explicitly asked.

## 1. Repo hygiene before any push

- Grep (excluding `build/`, `dist/`, `.git/`) for user names, drive paths (`C:\Users\...`), `%TEMP%` paths, local config, personal hostnames/IPs; `LICENSE`/setup publisher may carry author credit only.
- No stray files: `build/` and `dist/` gitignored; scratch scripts/screenshots stay out of the repo.
- Skills under `skills/` reflect the latest lessons (update before tagging).
- Portability: paths via `%LOCALAPPDATA%`/`%APPDATA%`/`%TEMP%`/known folders; installer works for any user (`FOLDERID_ProgramFiles`, `FOLDERID_Programs`, `FOLDERID_Desktop`); `C:\msys64\ucrt64\bin` in workflows is the GitHub runner path only.

## 2. Version and checks

- Single source `src\app_version.h` (`LIGHTSUITE_VERSION_*`); keep `src\setup\setup.manifest` in sync (`<version>.0`).
- `cmd /c scripts\build.bat` -> `TEST_OK <n> checks`, `LIGHTLINK_TEST_OK <n> checks`, `BUILD_OK`. LightLink sandbox under `%TEMP%\LightSuite-lltest-<pid>`, removed after the run, never touching `%LOCALAPPDATA%\LightSuite\link`.
- Never kill a running LightSuite/app to unblock a build; report the locked exe instead.

## 3. Package

- `powershell -NoProfile -ExecutionPolicy Bypass -File scripts\release-local.ps1` -> `dist\LightSuite-v<version>-win64.zip` + `.sha256` (contents: `LightSuite.exe`, scripts, resources, `docs\screenshots` if any, `docs\plan.md`, src, README/LICENSE/SECURITY) and `dist\LightSuite-v<version>-win64-setup.exe` + `.sha256` (exe embedded as RCDATA 501).
- Sandbox QA the installer temp-only (`--unattended --dir <temp> --no-system --no-shortcuts --no-launch`; verify `LightSuite.exe`+`Uninstall.exe`, delete temp dir) — commands in `skills\lightsuite-qa\SKILL.md`. UI preview: `LightSuiteSetup.exe`/`--uninstall`, capture `PrintWindow` (class `LightSuite.Setup`), close with `WM_CLOSE`.

## 4. Git and GitHub release

- Conventional commits, English, imperative. `gh auth status` logged in (repo + workflow scopes).
- Tag: `git tag -a v<version> -m "LightSuite v<version>"`, `git push origin v<version>`. The `Release` workflow validates the tag against `LIGHTSUITE_VERSION_ANSI`, runs `release-local.ps1`, attests provenance, publishes the 4 assets (zip, zip.sha256, setup, setup.sha256).
- If a tag run fails before publishing: fix on `main`, cut a new version tag (bump `app_version.h`).
- Verify: `gh run list -R LightSuite/LightSuite`, `gh run watch <id> --exit-status`, `gh release view v<version>` lists all four assets, `git status` clean.
- Report release URL, tag, version, asset names/sha256 status and which checks ran, honestly.
