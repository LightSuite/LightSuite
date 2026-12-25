# LightSuite

Tiny native Windows hub for the Light apps: **LightAPM**, **LightAPO**,
**LightMonitor**, **LightMusic** and **LightCleaner**.

One window shows which apps are installed, their versions, whether they are
running, and which updates are available. From there you can download and
silently install, update or uninstall each app straight from its GitHub release,
without a browser or an installer wizard. A compact tray panel gives the same
status at a glance.

Every app remains independent: its own repository, installer and release
cadence. LightSuite is optional and never replaces or bundles them.

## Features

- **Home dashboard**: installed/update counters, contextual primary action
  (`Install missing`, `Update all`, `Check now`) and a card per app with its
  icon lit when installed and grey when not.
- **Sidebar**: Home, the five app icons, Settings.
- **Start mode (default Off)**: the suite starts as a plain launcher until you
  pick another mode in Settings. `Silent` starts installed apps hidden behind a
  small startup splash (`--silent` when the installed build supports it: no
  window or tray icons), so every app page opens with live data;
  `Minimized` starts them in the tray and minimizes their window in the taskbar;
  `Off` starts nothing until you click `Open`. Switching modes applies to
  running apps too, with the startup splash as feedback. Pressing `Open` shows
  the real app window (same process, never a duplicate); while an app window is
  open the button turns into `Close`.
- **App pages**: big `Open`/`Install` button in the header, state and version,
  update check per app with latest version and size, open install folder,
  uninstall with inline confirm, and a short description.
- **Live standard views (LightLink)**: when an installed app is running, its
  page shows a compact control card instead of the description, driven by the
  app itself over a tiny file-based bus (`%LOCALAPPDATA%\LightSuite\link`):
  - LightAPO: preset prev/next, EQ on/bypass, limiter, record/stop,
    pause/resume and live recording timer.
  - LightAPM: no live preview card in the hub (plain status/description page);
    it still publishes LightLink state for future recipes.
  - LightMonitor: hardware brightness and contrast sliders, next color preset,
    next input, refresh.
  - LightMusic: now playing title/artist/state, seek, previous, play/pause,
    next, stop and volume.
  - LightCleaner: status, schedule, last clean and refresh (plus a safe
    non-destructive analyze).
  Every app remains the single writer of its own settings; controls degrade to
  the static description when the app is closed or an older build.
- **Silent installs from releases**:
  - Official setup executables run elevated with their unattended flags
    (`--unattended`, LightAPO `--quiet`), one UAC prompt per action.
  - LightMonitor (no setup asset published yet) is installed per-user from the
    portable zip into `%LOCALAPPDATA%\Programs\LightMonitor` with Desktop and
    Start Menu shortcuts.
- **Verified downloads**: every asset is checked against its `.sha256` release
  sidecar before anything runs. Nothing is executed when the checksum is
  missing or mismatched.
- **Tray quick panel**: compact list with per-app state and `Open`/`Install`/
  `Update`; left-click opens it, double-click opens the main window, right-click
  shows the menu. Closing the main window keeps LightSuite in the tray.
- **Settings**: start with Windows, check for updates on start, start installed
  apps (Silent / Minimized / Off), data folder and GitHub links.
- Native C++17 / Win32, DirectWrite + GDI+, system light/dark theme and accent,
  single portable exe, no WebView, no runtime dependencies.

## Requirements

- Windows 10 (1803+) or Windows 11, 64-bit.
- `tar.exe` in `System32` (included since Windows 10 1803) for portable zip
  extraction.
- Internet access to `api.github.com` and `github.com` for release metadata and
  downloads. Installed apps stay usable offline.

## Build

Requires MinGW-w64 `g++` and `windres` on `PATH`.

```bat
cmd /c scripts\build.bat
```

Outputs `build\LightSuite.exe`, `build\LightSuiteSetup.exe` (installer and
uninstaller) and `build\LightSuite-tests.exe`; the build ends with
`TEST_OK <n> checks` and `BUILD_OK`.

## Install

`build\LightSuiteSetup.exe` installs for all users into
`%ProgramFiles%\LightSuite`, with Desktop and Start Menu shortcuts and an
Add/Remove Programs entry (`Uninstall.exe`). Silent install for automation:
`LightSuiteSetup.exe --unattended`; uninstall from Windows Settings or with
`Uninstall.exe --uninstall [--unattended] [--remove-data]`.

## Run

```bat
build\LightSuite.exe
build\LightSuite.exe --minimized      REM start hidden in the tray
build\LightSuite.exe --quick          REM open with the compact tray panel
build\LightSuite.exe --page=apo       REM open a specific page
build\LightSuite.exe --quit
build\LightSuite.exe --version
```

## Files

- Settings: `%LOCALAPPDATA%\LightSuite\settings.ini`
- Release cache: `%LOCALAPPDATA%\LightSuite\cache\`
- Downloads: `%LOCALAPPDATA%\LightSuite\downloads\`
- LightMonitor portable install: `%LOCALAPPDATA%\Programs\LightMonitor`
- Autostart: `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\LightSuite`

LightSuite only reads other apps' install entries (HKLM/HKCU Uninstall keys)
and runs their own installer, uninstaller or executable. It never edits another
app's configuration.

## How installs work

| App | Release asset | Method |
|---|---|---|
| LightAPM | `LightAPM-v*-Setup-win64.exe` | Setup elevated, `--unattended` |
| LightAPO | `LightAPO-Setup.exe` | Setup elevated, `--quiet` |
| LightMonitor | `LightMonitor-v*-win64.zip` | Extract to `%LOCALAPPDATA%\Programs\LightMonitor`, shortcuts |
| LightMusic | `LightMusic-v*-win64-setup.exe` | Setup elevated, `--unattended` |
| LightCleaner | `LightCleaner-v*-win64-setup.exe` | Setup elevated, `--unattended` |

Uninstall uses each app's registered `QuietUninstallString` elevated (or the
portable cleanup for LightMonitor).
