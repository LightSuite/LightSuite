# LightSuite - Plan

Working checklist of what LightSuite (the hub) already ships and what is still
missing. Items are ordered by value; `[x]` means implemented and verified in the
working tree, `[ ]` means pending.

## Done

- [x] Hub shell: native C++17/Win32 window (`960x640` logical, fixed), custom
      titlebar-less client drawing with DirectWrite + GDI+, system light/dark
      theme and accent.
- [x] Sidebar: Home, the five app icons lit when installed and grey when not,
      Settings pinned at the bottom.
- [x] Home: "Your suite" hero card (installed/update counters, contextual
      primary action, `Check`) and a 2-column grid of app cards.
- [x] Per-app pages: installed state and version, update status, install
      location, uninstall with inline confirm, About card.
- [x] Settings: Start with Windows toggle (synced from HKCU Run), Check for
      updates on start, data folder, GitHub link.
- [x] Release catalogue: GitHub `releases/latest` per repo, 6 h disk cache,
      force refresh, per-app error handling.
- [x] Downloads: WinHTTP streaming with progress and cancel, `.sha256` sidecar
      verification before executing anything.
- [x] Silent install/update: official setup exes elevated with unattended flags
      (APM/APO/Music/Cleaner); LightMonitor installed per-user from the
      portable zip (`%LOCALAPPDATA%\Programs\LightMonitor`) with Desktop and
      Start Menu shortcuts.
- [x] Uninstall: registered `QuietUninstallString` elevated and polled until
      gone; portable cleanup for LightMonitor (folder, shortcuts, matching Run
      entries).
- [x] Batches: `Install missing`, `Update all`, one job at a time, progress
      strip with cancel while downloading.
- [x] Tray icon and compact quick panel (`348` logical px): per-app state,
      `Open`/`Install`/`Update`, refresh, `Open LightSuite`; menu with Open,
      Check for updates, Quit.
- [x] Icon pipeline: embedded icons downscaled once from the largest frame to
      premultiplied BGRA and composited pixel-exactly (no dark halo, no
      intermediate-size pixelation).
- [x] Core tests (`LightSuite-tests.exe`, 211 checks) and clean build
      (`scripts\build.bat` -> `TEST_OK`, `BUILD_OK`).
- [x] Open behavior (logic tested with hidden, minimized, running and closed
  apps): a running app is surfaced in front (LightLink `show_window` first,
  then window lookup/restore; `--window` for LightMonitor, `AllowSetForegroundWindow`
  for elevated/background cases), a closed app is launched with its window
  shown and brought forward, and LightMonitor launches with `--window`.
- [x] Home hover isolation: app cards use their own hit key (`CardOpen`) so
  hovering a card no longer lights the sidebar icon and vice versa.
- [x] LightAPM page uses the plain layout by design (no live preview card);
  LightAPM still publishes LightLink state for future recipes.

## Missing

### 1. LightLink + standard per-app views (done)
- [x] Shared `lightlink` contract (C/C++ compatible, file based in
      `%LOCALAPPDATA%\LightSuite\link`): atomic state files per app and
      ordered command mailbox, no admin, no UIPI issues with elevated LightAPM.
- [x] LightAPO publishes preset, EQ/bypass, limiter, auto clip, recording
      state and handles `preset_next`, `preset_prev`, `toggle_eq`,
      `toggle_limiter`, `toggle_auto_clip`, `record_toggle`,
      `record_pause_toggle`.
- [x] LightAPM publishes session, APM, keys, clicks, pause, overlay,
      click-through, box mode and FPS state and handles `toggle_overlay`,
      `toggle_click_through`, `toggle_pause`, `end_session`.
- [x] LightMonitor publishes monitor, brightness, contrast, color preset,
      input and software-color state and handles `brightness_set`,
      `contrast_set`, `preset_next`, `input_next`, `refresh`.
- [x] LightMusic publishes playing/paused, track, artist, position, duration
      and volume and handles `play_pause`, `next`, `prev`, `stop`,
      `volume_set`, `seek`.
- [x] LightCleaner publishes status, busy, schedule, next clean and last clean
      and handles `refresh` plus a safe non-destructive `analyze`.
- [x] Hub reads LightLink state (250 ms poll, 4 s freshness), renders the
      standard view per app: APO controls, APM overlay/session controls + live
      stats, Monitor sliders/next preset/input, Music transport/seek/volume,
      Cleaner status; linked view replaces the About card.
- [x] Hub sends LightLink commands from those controls and reflects the
      resulting state; controls degrade to the About/status layout when the app
      is not running or has no link yet.

### 2. Real install/update/uninstall verification
- [ ] End-to-end download + checksum + elevated setup install on a fresh
      machine or after uninstalling via the app's own uninstaller.
- [ ] LightMonitor portable zip install, update and uninstall (folder,
      shortcuts, Run entries).
- [ ] `Install missing`, `Update all` batches with real releases, including
      UAC cancel and checksum mismatch paths.
- [ ] Quick panel actions (`Open`/`Install`/`Update`, refresh, row click)
      exercised against the live tray.

### 3. Visual and platform QA
- [ ] Dark theme review of Home, app pages, Settings, strip and quick panel.
- [ ] High-DPI (125-200%) and multi-monitor / mixed-DPI tray panel placement.
- [ ] Keyboard focus/accessibility pass (Esc, tab order, readable contrast).

### 4. Cross-app recipes (after LightLink)
- [ ] Game Mode: LightAPM active game session -> LightAPO game preset +
      LightMonitor game display preset; restore on session end.
- [ ] Recording cues: overlay REC / audio peak from LightAPO in LightAPM.
- [ ] Now playing chip and preset actions shared between LightMusic and
      LightAPO/LightAPM.

### 5. Hub distribution
- [ ] Git repository/remote and first commit; release workflow.
- [ ] Self-contained setup/uninstaller for LightSuite (suite style) and
      release zip + SHA-256 assets.
- [ ] Hub self-update check (reuse the catalogue path).

### 6. Smaller polish
- [ ] Forward `--quick` / `--page` to an already running instance.
- [ ] Tray balloon/toast for finished background jobs with the window hidden.
- [ ] Optional: remember last page, open-at-login state reflected live.
