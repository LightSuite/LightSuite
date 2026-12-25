<p align="center">
  <img src="docs/screenshots/icon.png" width="96" height="96" alt="LightSuite icon">
</p>
<h1 align="center">LightSuite</h1>
<p align="center">
  <strong>Tiny native Win32 hub for the Light apps.</strong><br>
  Install, update, uninstall and monitor LightAPM, LightAPO, LightMonitor, LightMusic and LightCleaner from one window.
</p>
<p align="center">
  <a href="https://github.com/LightSuite/LightSuite/releases/latest"><img src="https://img.shields.io/github/v/release/LightSuite/LightSuite?style=for-the-badge&logo=github&label=release&color=2ea44f" alt="Latest release"></a>
  <a href="#compatibility"><img src="https://img.shields.io/badge/Windows-10%2022H2%20%7C%2011%20x64-0078D4?style=for-the-badge&logo=windows&logoColor=white" alt="Windows 10 22H2 and Windows 11 x64"></a>
  <a href="#building"><img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white" alt="C++17"></a>
  <a href="#features"><img src="https://img.shields.io/badge/LightLink-live%20controls-6D28D9?style=for-the-badge" alt="Live controls via LightLink"></a>
  <a href="#features"><img src="https://img.shields.io/badge/Downloads-SHA256%20verified-E11D48?style=for-the-badge" alt="SHA256 verified downloads"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/LightSuite/LightSuite?style=for-the-badge&color=blue" alt="MIT License"></a>
</p>
<p align="center">
  <a href="#demo">Demo</a> ·
  <a href="#features">Features</a> ·
  <a href="#download">Download</a> ·
  <a href="#usage">Usage</a> ·
  <a href="#compatibility">Compatibility</a> ·
  <a href="#building">Building</a>
</p>

One window shows which Light apps are installed, running and up to date — no browser, no installer wizard. Every app stays independent: its own repo, installer and release cadence. LightSuite is optional and never bundles or replaces them.

## Demo

<p align="center">
  <img src="docs/screenshots/demo.gif" alt="LightSuite browsing pages" width="640">
</p>
<p align="center">
  <img src="docs/screenshots/main-window.png" alt="LightSuite home" width="340">
</p>
<p align="center">
  <img src="docs/screenshots/quick-panel.png" alt="LightSuite tray quick panel" width="300">
</p>

## Features

- **Home dashboard:** installed/update counters and one card per app (version, running state, `Open`/`Close`/`Install`/`Update`).
- **Silent, verified installs:** downloads the official GitHub release asset, checks it against its `.sha256` sidecar, then installs or updates unattended (own setup elevated once, or portable zip). Nothing runs on a mismatch.
- **App pages:** status, updates, install folder, uninstall with inline confirmation — plus a live control replica of each app's own tray panel (EQ presets and tone, APM stats, brightness/contrast, transport, PC boost) when the app is running, driven over LightLink straight from the app itself.
- **Start mode (default Off):** `Silent` keeps installed apps in the tray only; `Minimized` puts them in tray + taskbar; `Off` is launcher-only. Switching applies in place — windows are hidden or minimized where they are, never flashed in front or restarted. Settings also has a per-app selector (`Auto` follows the global mode), e.g. keep LightMusic off while everything else starts with the suite.
- **Tray quick panel:** single click opens the compact panel (per-app state, `Open`/`Install`/`Update`), double-click opens the main window, right-click shows the menu. Closing the window hides LightSuite to the tray.
- **Native and tiny:** C++17 / Win32, DirectWrite + GDI+, follows the system light/dark theme and accent, per-monitor DPI, single instance, one portable exe.

## Download

Get the latest `LightSuiteSetup.exe` from [Releases](https://github.com/LightSuite/LightSuite/releases/latest). It installs for all users into `%ProgramFiles%\LightSuite` with Desktop and Start Menu shortcuts and an Add/Remove Programs entry. Silent install: `LightSuiteSetup.exe --unattended`. Uninstall from Windows Settings; your settings in `%LOCALAPPDATA%\LightSuite` are removed only when you ask (`--remove-data`).

## Usage

- Run `LightSuite.exe` (`--minimized` starts hidden in the tray, `--quick` opens with the tray panel, `--page=apo|apm|monitor|music|cleaner|settings`, `--quit` closes, `--version` prints the version).
- Tray: single click toggles the quick panel, double-click opens the main window; closing the window hides to the tray.
- Settings: start with Windows, check for updates on start, start installed apps (Silent / Minimized / Off). Pressing `Open` shows the real app window — same process, never a duplicate; while its window is open the button reads `Close`.

## Compatibility

Windows 10 (22H2) or Windows 11, 64-bit. Internet access to GitHub is needed for release metadata and downloads; installed apps stay usable offline.

## Building

Requires MinGW-w64 `g++` and `windres` on `PATH`.

```bat
cmd /c scripts\build.bat
```

Outputs `build\LightSuite.exe`, `build\LightSuiteSetup.exe` (installer/uninstaller) and `build\LightSuite-tests.exe`; the build ends with `TEST_OK <n> checks` and `BUILD_OK`.

## License

MIT — see [LICENSE](LICENSE).
