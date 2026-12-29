<p align="center">
  <img src="docs/screenshots/icon.png" width="96" height="96" alt="LightSuite icon">
</p>
<h1 align="center">LightSuite</h1>
<p align="center"><strong>Tiny native Win32 hub for the Light apps.</strong></p>
<p align="center">
  <a href="https://github.com/LightSuite/LightSuite/releases/latest"><img src="https://img.shields.io/github/v/release/LightSuite/LightSuite?style=for-the-badge&logo=github&label=release&color=2ea44f" alt="Latest release"></a>
  <a href="#compatibility"><img src="https://img.shields.io/badge/Windows-10%2022H2%20%7C%2011%20x64-0078D4?style=for-the-badge&logo=windows&logoColor=white" alt="Windows 10 22H2 and Windows 11 x64"></a>
  <a href="#building"><img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white" alt="C++17"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/LightSuite/LightSuite?style=for-the-badge&color=blue" alt="MIT License"></a>
</p>
<p align="center">
  <img src="docs/screenshots/demo.gif" alt="LightSuite browsing app pages" width="640">
</p>

## What it is

One window that installs, updates, uninstalls and monitors LightAPM, LightAPO, LightMonitor, LightMusic, LightCleaner, LightTaskMgr, LightExplorer and LightCompressor — and mirrors each app's live controls or summary when it is running.

## Why

Eight independent apps should not mean eight installers, eight update checks and a browser tab. The hub verifies downloads and installs silently, the apps stay fully standalone, and nothing is bundled or replaced.

## Inspiration

The apps kept independent on purpose — one small manager over them, never a suite you cannot remove piece by piece.

## Screenshots

<p align="center">
  <img src="docs/screenshots/main-window.png" alt="LightSuite home" width="340">
  <img src="docs/screenshots/quick-panel.png" alt="LightSuite tray quick panel" width="300">
</p>
<p align="center">
  <img src="docs/screenshots/suite-collage.png" alt="The Light family: LightAPM, LightAPO, LightMonitor, LightCleaner, LightMusic and LightSuite" width="950">
</p>

## Features

- **Home dashboard:** installed/update counters, one card per app with `Open`/`Close`/`Install`/`Update`.
- **Silent, verified installs:** downloads the official GitHub release asset, verifies its `.sha256` sidecar, then installs/updates unattended (per-machine setups elevate; per-user apps like LightExplorer install without admin). Nothing runs on a mismatch.
- **Live app pages:** status, updates, location and uninstall — plus a replica of each app's own tray panel (EQ/tone, APM stats, brightness/contrast, transport, PC boost) driven over LightLink by the app itself, a read-only LightTaskMgr summary (CPU/memory, top process, processes, up time) and a read-only LightExplorer summary (folder, items, selected, view).
- **Start mode:** `Silent` (tray only), `Minimized` (tray + taskbar) or `Off` (launcher only), global or per-app. Switching applies in place without flashing or restarting apps.
- **Tray quick panel:** per-app state and primary actions from one click.

## Download

Get `LightSuiteSetup.exe` from [Releases](https://github.com/LightSuite/LightSuite/releases/latest): all-users install with shortcuts and an Apps entry. Silent: `LightSuiteSetup.exe --unattended`. Settings live in `%LOCALAPPDATA%\LightSuite` and are removed only with `--remove-data`.

## Usage

Run `LightSuite.exe` (`--minimized` tray-only, `--quick` opens with the tray panel, `--page=apo|apm|monitor|music|cleaner|taskmgr|explorer|compressor|settings`). Closing hides to the tray. `Open` surfaces the real app window — same process, never a duplicate.

## Compatibility

Windows 10 22H2 / Windows 11 x64. Internet is needed only for release metadata and downloads; installed apps stay fully usable offline. Note: the LightTaskMgr and LightExplorer repositories are currently private, so live GitHub release checks for those two apps stay unavailable until their repositories are public; the windowless harness exercises their catalog/asset/update/install/uninstall flows with fake release fixtures.

## Building

Requires MinGW-w64 `g++`/`windres` in `PATH`.

```bat
scripts\build.ps1 -SkipTests   :: iteration: compile only, fast
cmd /c scripts\build.bat       :: full gate: tests + setup (TEST_OK, LIGHTLINK_TEST_OK, BUILD_OK)
```

## Author

Daniel Khadour — MIT, see [LICENSE](LICENSE).
