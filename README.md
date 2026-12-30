<div align="center">

<img src="docs/screenshots/icon.png" alt="LightSuite icon" width="96">

<h1>LightSuite</h1>

<p><strong>Install, update and control every Light app from one window</strong></p>

<p>LightSuite is one small window that installs, updates, uninstalls and monitors LightAPM, LightAPO, LightMonitor, LightMusic, LightCleaner, LightTaskMgr, LightExplorer and LightCompressor.</p>

<p>It also mirrors each running app's live controls, so the essentials are within reach without hunting through trays. The apps stay independent and fully standalone — nothing is bundled or replaced, and any piece can be removed on its own.</p>

<p>
  <a href="https://github.com/LightSuite/LightSuite/releases/latest"><img src="https://img.shields.io/github/v/release/LightSuite/LightSuite?style=flat&label=release&color=08C" alt="Latest release"></a>
  <a href="#notes"><img src="https://img.shields.io/badge/Windows%2010%2022H2%20%7C%2011%20x64-4493F8?style=flat-square&logo=windows&logoColor=white" alt="Windows 10 22H2 and Windows 11 x64"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/LightSuite/LightSuite?style=flat&color=08C" alt="MIT License"></a>
</p>

<p>
  <a href="https://github.com/LightSuite/LightSuite/releases/latest">Download</a> ·
  <a href="#features">Features</a> ·
  <a href="#screenshots">Screenshots</a> ·
  <a href="#installation">Installation</a> ·
  <a href="#usage">Usage</a> ·
  <a href="#building-from-source">Build from source</a> ·
  <a href="#notes">Notes</a>
</p>

</div>

<p align="center"><img src="docs/screenshots/demo.gif" alt="LightSuite browsing app pages" width="100%"></p>

## Why LightSuite

Keeping a handful of standalone utilities up to date usually means bookmarking each release page, keeping versions straight in your head, and opening separate trays to reach a volume slider or a boost button. LightSuite puts the whole family on one Home page while every app keeps its own config, process and tray behavior.

| | LightSuite | Managing each app separately |
|---|---|---|
| See what is installed and what has an update | One Home page with a card per app | One release page per app |
| Install and update | Official GitHub release asset checked against its `.sha256` sidecar before install | Manual download and install per app |
| Live controls | Mirrored from the running app over LightLink | Only in each app's own tray panel |
| Start mode | Silent, Minimized or Off per app or all at once, applied without restart | Depends on each app's settings |
| Apps stay standalone | Yes; LightSuite never bundles or rewrites them | N/A |
| Telemetry | None | N/A |

## Table of contents

- [Why LightSuite](#why-lightsuite)
- [Features](#features)
- [Screenshots](#screenshots)
- [Installation](#installation)
- [Usage](#usage)
- [Building from source](#building-from-source)
- [Notes](#notes)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgements](#acknowledgements)

## Features

**Apps**

- **Every Light app on one dashboard:** the Home page shows what is installed, what has an update, and one card per app with the action you need: Open, Close, Install or Update. No separate installers to track down and no spreadsheet of versions.
- **The whole Light family:** LightAPM, LightAPO, LightMonitor, LightMusic, LightCleaner, LightTaskMgr, LightExplorer and LightCompressor.
- **Apps stay standalone:** LightSuite never writes another app's config or presets; the owner app is the only writer, and every app remains usable on its own.
- **Choose how apps start:** set each app — or all of them at once — to **Silent** (tray only), **Minimized** (tray and taskbar) or **Off** (launcher only). Switching a mode applies in place, with no flashing window and no app restart.
- **Close to tray (optional):** keep LightSuite running in the tray when you close its window; off by default so closing exits and removes the optional dock.

**Live controls**

- **Live app pages:** open an app's page for its status, updates, install location and uninstall button, plus a replica of its own tray panel.
- **Controls that matter:** tweak EQ and tone for LightAPO, check APM stats, adjust monitor brightness and contrast, control playback in LightMusic, or run a PC boost in LightCleaner. Everything is driven over LightLink by the app itself.
- **Read-only summaries:** LightTaskMgr and LightExplorer contribute read-only summaries such as CPU and memory, top process, folder, item count and current view.
- **Opening an app surfaces the real window:** the same process, never a duplicate.

**Install & update**

- **Silent, verified installs and updates:** LightSuite downloads the official GitHub release asset, checks it against its `.sha256` sidecar, and then installs or updates unattended. If a checksum does not match, nothing runs.
- **One job at a time:** while an install runs, only navigation and Cancel are active. A failed checksum or cancelled download removes the partial file.
- **Per-machine and per-user installs:** setups that need admin elevate once; per-user apps like LightExplorer install under `%LOCALAPPDATA%\Programs` without admin.
- **Offline after setup:** the internet is used only for release metadata and downloads; installed apps keep working offline.

**Tray**

- **Tray quick panel:** a single click on the tray icon shows every app's state and its primary action. Start, stop, update or install without opening the main window.
- **Tray and close:** `--minimized` / `--quick` park LightSuite in the tray; by default closing the hub window exits completely (dock, hooks and timers torn down), or enable **Close to tray** in Settings to keep it running in the tray while the window hides.
- **Private by default:** no telemetry; network access is limited to GitHub release metadata and downloads. Settings live in `%LOCALAPPDATA%\LightSuite`.
- **Scriptable:** `--minimized`, `--quick`, `--page=<app|settings>` and unattended setup with `--unattended`.

## Screenshots

<p align="center"><img src="docs/screenshots/updates.png" alt="LightSuite Home dashboard with the full app catalog and updates available" width="100%"></p>

<p align="center"><img src="docs/screenshots/app-page.png" alt="LightAPO app page with live EQ controls" width="100%"></p>

## Installation

Download the latest release from [GitHub Releases](https://github.com/LightSuite/LightSuite/releases/latest).

| Asset | What it is |
|---|---|
| `LightSuiteSetup.exe` | Recommended. All-users install with Start Menu and desktop shortcuts and an Apps entry. Silent install: `LightSuiteSetup.exe --unattended`. |
| `LightSuite-v<version>-win64.zip` | Portable archive. Unzip and run `LightSuite.exe`. |

Settings live in `%LOCALAPPDATA%\LightSuite` and are removed only when you pass `--remove-data` to the uninstaller.

<details>
<summary>Installing other Light apps</summary>

LightSuite itself never runs as admin. When you install or update an app that needs elevation, its own setup asks for UAC once. Per-user apps install without admin. Downloads are accepted only when the `.sha256` sidecar matches.

</details>

## Usage

Run `LightSuite.exe` normally, or start it the way you want:

| To… | Do this |
|---|---|
| Open the dashboard | Run `LightSuite.exe` |
| Start tray-only | Run `LightSuite.exe --minimized` |
| Open with the tray quick panel | Run `LightSuite.exe --quick` |
| Open a specific app page | Run `LightSuite.exe --page=apo` (`apo`, `apm`, `monitor`, `music`, `cleaner`, `taskmgr`, `explorer`, `compressor` or `settings`) |
| Install, update, open or close an app | Use the action on its Home card or in the tray quick panel |
| Open an app's page | Click the app's card body |
| Change an app's live controls | Open its app page while the app is running, then use the mirrored controls |
| Change start mode | Open **Settings** and pick Silent, Minimized or Off per app or for all apps |
| Uninstall an app | Open its app page and use the uninstall button |
| Hide the window instead of quitting | Turn on **Close to tray** in Settings, then close the window (LightSuite stays in the tray); with it off, closing exits completely |
| Quit from the tray | Right-click the tray icon and choose **Quit LightSuite** (always exits and tears down the dock) |
| Silent setup | Run `LightSuiteSetup.exe --unattended` |

## Building from source

Requires MinGW-w64 with `g++` and `windres` on `PATH`.

```bat
scripts\build.ps1 -SkipTests   :: iteration: compile only, fast
cmd /c scripts\build.bat       :: full gate: tests + setup (TEST_OK, LIGHTLINK_TEST_OK, BUILD_OK)
```

<details>
<summary>Under the hood</summary>

- **Core:** `src/core/` pure logic — catalog, JSON, identity and the shared LightLink protocol (C99+, vendored unchanged across apps).
- **Platform:** `src/platform/` paths, settings, read-only installed-app detection across HKLM/HKCU/portable/Toolhelp32, WinHTTP downloads with cancel and BCrypt SHA-256, and install/uninstall jobs.
- **UI:** `src/ui/` centralized theme, fonts and widgets; `main_window.*` hosts Home, app pages, Settings, the status strip, tray, quick panel and splash.
- **LightLink:** atomic `state\<key>.state` files and ordered `cmd\<key>*.cmd` commands; a failed init is silent and the app continues standalone. Sliders preview during drag and send the command only on release.
- **DEV sandbox:** `LightSuite-DEV.exe` / `--dev` uses isolated identity and a DEV wall in the lowest layer that blocks jobs, network, autostart, app launch/close, shell calls and LightLink.
- **Tests and harness:** `LightSuite-tests.exe`, `LightLink-tests.exe` and the windowless `LightSuiteRender.exe --render` / `--flows` harness with fake in-memory platform and LightLink state.

</details>

## Notes

- **Compatibility:** Windows 10 22H2 and Windows 11, x64.
- **Offline use:** internet is needed only for release metadata and downloads. Installed apps stay fully usable offline.
- **Private repositories:** the LightTaskMgr and LightExplorer repositories are currently private, so live GitHub release checks for those two apps stay unavailable until their repositories are public. The windowless harness exercises their catalog, asset, update, install and uninstall flows with fake release fixtures.
- **Apps stay standalone:** LightSuite never writes another app's config or presets. Live controls go through LightLink, and the owner app remains the only writer.
- **DEV sandbox:** `LightSuite-DEV.exe` / `--dev` uses isolated identity and blocks jobs, network, autostart, app launch and close, shell calls and LightLink.

## Contributing

Found a bug or have an idea? Open an issue on [LightSuite issues](https://github.com/LightSuite/LightSuite/issues).

## License

MIT License. Created by Daniel Khadour. See [LICENSE](LICENSE).

## Acknowledgements

Created and maintained by Daniel Khadour. LightLink is the shared protocol used by the Light apps.
