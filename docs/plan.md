# LightSuite - Plan (pending only)

Executed items: `docs\history\plan-executed.md`. Ordered by value; `[ ]` = pending.

## Real install/update/uninstall verification

- [ ] End-to-end download + checksum + elevated setup install on a fresh machine or after uninstalling via the app's own uninstaller.
- [ ] LightMonitor portable-zip install/update/uninstall (folder, shortcuts, Run entries) for a zip-only release.
- [ ] `Install missing` / `Update all` batches with real releases, including UAC-cancel and checksum-mismatch paths.
- [ ] Quick panel actions (`Open`/`Install`/`Update`, refresh, row click) exercised against the live tray.

## Visual and platform QA

- [ ] Dark theme review of Home, app pages, Settings, strip and quick panel.
- [ ] High-DPI (125-200%) and multi-monitor / mixed-DPI tray panel placement.
- [ ] Keyboard focus/accessibility pass (Esc, tab order, readable contrast).

## Cross-app recipes (after LightLink)

- [ ] Game Mode: LightAPM active game session -> LightAPO game preset + LightMonitor game display preset; restore on session end.
- [ ] Recording cues: overlay REC / audio peak from LightAPO in LightAPM.
- [ ] Now playing chip and preset actions shared between LightMusic and LightAPO/LightAPM.

## Hub distribution

- [ ] Hub self-update check (reuse the catalogue path).

## Smaller polish

- [ ] Forward `--quick` to an already running instance (`--page=` already forwards via `WM_APP_SHOW`; `--quick` is ignored on the second-instance path in `src\main.cpp`).
- [ ] Tray balloon/toast for finished background jobs with the window hidden.
- [ ] Optional: remember last page; open-at-login state reflected live.
