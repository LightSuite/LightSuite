---
name: lightsuite-release
description: Release workflow for LightSuite (version bump, packaging, repo hygiene, git/GitHub release with CI + tag workflows). Load before tagging or publishing.
---

# LightSuite Release - Checklist

Only run when the user explicitly asks to push/tag/release.

## 1. Repo hygiene before any push

- No machine-specific data: grep the repo (excluding `build/`, `dist/`, `.git/`) for user names, drive paths (`C:\Users\...`), `%TEMP%` paths, local config, personal hostnames or IPs. `LICENSE`/setup publisher may carry the author credit only.
- No stray files: `build/` and `dist/` are gitignored; scratch scripts/screenshots stay out of the repo.
- Skills under `skills/` reflect the latest lessons (update them for every new finding before tagging).
- Portability check: paths resolved through `%LOCALAPPDATA%`/`%APPDATA%`/`%TEMP%`/known folders; installer works for any user (`FOLDERID_ProgramFiles`, `FOLDERID_Programs`, `FOLDERID_Desktop`); `C:\msys64\ucrt64\bin` in workflows is the GitHub runner path only.
- Version literals in sync: `src\app_version.h` (`LIGHTSUITE_VERSION_*`) and `src\setup\setup.manifest` (`<version>.0`).

## 2. Version and checks

- Single source: `src\app_version.h`; bump only there (plus setup.manifest when the release skill expects `<version>.0`).
- `cmd /c scripts\build.bat` -> `TEST_OK <n> checks`, `LIGHTLINK_TEST_OK <n> checks`, `BUILD_OK`.
- The LightLink test sandbox lives under `%TEMP%\LightSuite-lltest-<pid>` and is removed after the run; it must never touch `%LOCALAPPDATA%\LightSuite\link`.
- Never kill a running LightSuite/app to unblock a build; report the locked exe instead.

## 3. Package

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\release-local.ps1
```

Outputs:
- `dist\LightSuite-v<version>-win64.zip` + `.sha256` (LightSuite.exe, scripts, resources, docs/plan.md + screenshots if any, src, README/LICENSE/SECURITY).
- `dist\LightSuite-v<version>-win64-setup.exe` + `.sha256` (installer/uninstaller with the exe embedded as RCDATA 501).

Sandbox QA of the installer without UAC (temp dir, no registry/shortcuts):
`LightSuiteSetup.exe --unattended --dir "<temp>\ls_install_test" --no-system --no-shortcuts --no-launch`
then verify `LightSuite.exe` + `Uninstall.exe` exist and delete the temp dir. UI preview: launch `LightSuiteSetup.exe` / `--uninstall` and capture via `PrintWindow` (class `LightSuite.Setup`), close with WM_CLOSE.

## 4. Git and GitHub release

- Conventional commits, English, imperative: `feat: initial LightSuite hub with installer and release workflow`, `fix(tests): ...`.
- `gh auth status` must be logged in (account with repo + workflow scopes).
- First push: `git init -b main`, `git remote add origin https://github.com/LightSuite/LightSuite.git`, add, commit, `git push -u origin main`.
- Release tag: `git tag -a v<version> -m "LightSuite v<version>"` then `git push origin v<version>`. The `Release` workflow validates the tag against `LIGHTSUITE_VERSION_ANSI`, runs `scripts\release-local.ps1`, attests provenance and publishes the GitHub release with the 4 assets (zip, zip.sha256, setup, setup.sha256).
- If a tag run fails, fix on `main`, then move the tag: `git push origin :refs/tags/v<version>`, retag on the fixed commit and push it again.
- Verify: `gh run list -R LightSuite/LightSuite`, `gh run watch <id> --exit-status`, `gh release view v<version>` lists all four assets, `git status` clean.
- Report the release URL, tag, version, asset names/sha256 status and which checks ran, honestly.
