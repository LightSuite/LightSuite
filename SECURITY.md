# Security Policy

## Reporting a vulnerability

Please do not open a public issue for security problems.

Use GitHub's private vulnerability reporting: open the repository **Security** tab and click **Report a vulnerability**. This sends the report privately to the maintainers.

Include as much detail as possible:

- Affected version (`LightSuite vX.Y.Z`) and Windows build.
- Steps to reproduce or a proof of concept.
- Impact and any suggested fix.

## Scope notes

- LightSuite itself never requires administrator rights. Only the official
  setup/uninstaller of an app runs elevated through `runas` (one UAC prompt per
  action).
- Downloads are verified against the release `.sha256` sidecar before anything
  runs; an asset with a missing or mismatched checksum is never executed.
- LightSuite only reads the Light apps' install entries (HKLM/HKCU Uninstall
  keys, per-user portable folder, file version resource, running process) and
  runs their own installer, uninstaller or executable. It never edits another
  app's configuration or presets; live controls go through the LightLink file
  bus (`%LOCALAPPDATA%\LightSuite\link`) and the owner app stays the only
  writer of its settings.
- Network access is limited to GitHub (`api.github.com`, `github.com`) for
  release metadata and downloads. No telemetry.
