# LightSuite - Pending doubts

- Resolved (2026-12-27 review): phase-2 delivery = freshly built `build\LightSuite.exe` (or `--minimized`) left open, hash/process-verified vs latest build — see the phase-2 recipe in `AGENTS.md`.
- Closed (2026-12-27, repo-evidence review only): `docs\plan.md` items cross-checked against git log (2026-12-25..2026-12-26), `docs\history\plan-executed.md` (2026-12-27 purge; describes implementation, not dated runs/asserts), `docs\screenshots\` (2026-12-25..2026-12-26), and local gitignored `build\qa\`, `build\qa-rel\`, `dist\` (2026-12-25). No item left a criteria/log/assert evidence pack in the repo:
  - E2E download + checksum + elevated setup on a fresh/post-uninstall machine: sin evidencia en repo (only dated build/package artifacts: `build\qa-rel\LightSuiteSetup.exe` 2026-12-25, `dist\LightSuite-v0.2.1-win64-setup.exe` 2026-12-25; no run log).
  - LightMonitor portable-zip install/update/uninstall: sin evidencia en repo.
  - `Install missing` / `Update all` with real releases incl. UAC-cancel and checksum-mismatch: sin evidencia en repo.
  - Quick panel actions (`Open`/`Install`/`Update`, refresh, row click) against the live tray: evidencia parcial en `docs\screenshots\quick-panel.png` (0bec659, 2026-12-25) and local `build\qa\PanelShot.cs`/`.exe` (2026-12-25) — panel capture only; sin evidencia en repo that the actions were exercised.
  - Dark theme review: sin evidencia en repo (existing captures are light-theme: `docs\screenshots\main-window.png` 0f36921 2026-12-26, `settings.png`/`app-page.png` c9884fe 2026-12-25).
  - High-DPI (125-200%) and multi-monitor/mixed-DPI tray placement: sin evidencia en repo.
  - Keyboard focus/accessibility pass: sin evidencia en repo.
  - Cross-app recipes (Game Mode, recording cues, now-playing chip), hub self-update check, `--quick` forwarding to a running instance (`docs\history\plan-executed.md` states cold-start only), tray balloon/toast, remember-last-page/open-at-login live state: sin evidencia en repo; all remain `[ ]` in `docs\plan.md` unchanged.
  - Anything verified ad-hoc outside the repo left no trace here by definition: not marked verified; user/parent to confirm outside-repo runs separately.
