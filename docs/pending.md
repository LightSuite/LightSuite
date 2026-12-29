# LightSuite — Pending

Open items (not verified in repo):

- E2E download + checksum + elevated setup install on a fresh/post-uninstall machine.
- Live GitHub release checks for LightTaskMgr (v1.2.1) and LightExplorer (v0.1.8): both repos are
  currently private, so only fake release/update/install/uninstall fixtures run in the harness.
- E2E LightExplorer per-user asInvoker install (`--silent --no-launch`), HKCU detection, retained
  setup uninstaller path and portable zip install/uninstall (folder, ON/OFF shortcuts, HKCU entry).
- LightMonitor portable-zip install/update/uninstall (folder, shortcuts, Run entries).
- `Install missing` / `Update all` batches with real releases, including UAC-cancel and checksum-mismatch.
- Quick panel actions (`Open`/`Install`/`Update`, refresh, row click) against the live tray.
- Dark theme review; high-DPI (125–200%)/multi-monitor placement; keyboard focus/accessibility pass.
- Cross-app recipes (Game Mode, recording cues, now-playing chip), hub self-update check, `--quick` second-instance forwarding, tray balloon/toast, remember-last-page/open-at-login live state.
- Repo README still shows the old `docs/screenshots/suite-collage.png` (6 apps, corner icons overlapping apps); regenerate it with the new LightSuite org collage layout (9 apps, header icons) and update `scripts\make-readme-collages.py` so reruns keep the new grid.
