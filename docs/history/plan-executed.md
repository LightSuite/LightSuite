# LightSuite - Executed plan (history)

Shipped items moved out of `docs\plan.md` during the 2026-12-27 purge. Non-normative; current truth is `AGENTS.md`, skills and code.

- Hub shell: native C++17/Win32 `960x640` logical fixed window, custom client drawing (DirectWrite + GDI+), system light/dark theme and accent, no scrollbars.
- Sidebar (Home, five app icons lit/greyed, Settings pinned), Home hero card with counters + contextual primary action and 2-column app-card grid, per-app pages (state/version, updates, install location, uninstall with inline confirm, About card), Settings (Start with Windows synced from HKCU Run, Check for updates on start, data folder, GitHub link).
- Release catalogue: GitHub `releases/latest` per repo, 6 h disk cache, force refresh, per-app error handling; WinHTTP streaming downloads with progress/cancel; `.sha256` sidecar verified before executing anything.
- Install/update: official setup exes elevated with unattended flags (`--no-launch` when suite-driven); portable zip fallback per-user (`%LOCALAPPDATA%\Programs\<name>`) with Desktop/Start Menu shortcuts — asset pick prefers the setup exe when a release ships both (e.g. newer LightMonitor).
- Uninstall: registered `QuietUninstallString` elevated and polled until gone; portable cleanup (folder, shortcuts, matching Run entries).
- Batches: `Install missing`, `Update all`, one job at a time, progress strip with cancel while downloading.
- Tray icon and compact quick panel (`348` px): per-app state, `Open`/`Install`/`Update`, refresh, `Open LightSuite`; menu Open / Check for updates / Quit.
- Icon pipeline: embedded icons downscaled once from the largest frame to premultiplied BGRA, composited pixel-exactly (no dark halo/intermediate pixelation).
- Core + LightLink tests green via `scripts\build.bat` (`TEST_OK`, `LIGHTLINK_TEST_OK`, `BUILD_OK`).
- Open behavior: running app surfaced in front (LightLink `show_window` first, then window lookup/restore; `--window` for LightMonitor, `AllowSetForegroundWindow` for elevated/background cases), closed app launched shown and brought forward, never a second process.
- Home hover isolation: cards use `CardOpen`, sidebar uses `NavApp`.
- LightLink: shared C/C++ file contract (atomic state files, ordered command mailboxes, no admin), hub reads state (poll/freshness per UI skill Measures) and renders per-app panel replicas (APO EQ/preset/tone/record, APM stats/overlay/session, Monitor sliders/preset/input, Music transport/seek/volume, Cleaner status/boost/analyze) in the left column with info rows + About card on the right; controls send LightLink commands and degrade to About/status layout without a fresh link. (Supersedes the earlier "APM plain layout / linked view replaces About" notes.)
- Distribution: git repo + remote (`LightSuite/LightSuite`), CI on `main`, tag release workflow (version validation, packaging, provenance attestation, 4 release assets), self-contained `LightSuiteSetup.exe` installer/uninstaller and release zip + SHA-256.
- Second-instance forwarding: `--page=<app|settings|home>` forwards `WM_APP_SHOW` to the running instance (page codes in `src\main.cpp`); `--quick` currently only applies on cold start — see pending in `docs\plan.md`.
