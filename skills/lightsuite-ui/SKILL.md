---
name: lightsuite-ui
description: Visual and interaction rules for LightSuite's custom-drawn Win32 UI (pages, app panel replicas, quick panel, splash, settings). Use before any UI/layout change.
---

# LightSuite UI

Custom-painted only: `Canvas` (32-bit DIB + anti-aliased shapes), DirectWrite grayscale text, system light/dark + accent, system fonts (`Segoe UI Variable Display/Text`). No child controls, no WebView. All strings English (user chat may be Spanish).

## Measures (single table — the only home for these numbers)

| Element | Value |
|---|---|
| Window / sidebar / content | `960x640` logical fixed, no scrollbars; sidebar `84` px; content `x=108`, width `828`; scale `S(v)`; hit rects and painting use identical logical coords (`WM_DPICHANGED` recreates fonts, rebuilds hots) |
| Spacing scale / rows | 4/8/12/16; settings/app rows `64` px with `8` px gaps; controls never closer than `8` px to a card edge or each other; bottom padding `18` px |
| Home cards | 2 columns, `12` px gaps both directions; card width `(828-12)/2`, height `102`, pitch `114`; icon `38` |
| App replica column | `324` px panel replica left, content inset `12` px (uniform, no header band); right column starts at `cx+324+16` when linked |
| Quick panel | `348` px wide, topmost, bottom-right of cursor-monitor work area, `8` px margin, rounded `16` |
| Startup splash | `420x156` centered topmost tool window; tiles `40x40`; progress bar `4` px |
| Settings rows | icon tile `34x34` at `x+16`, title at `x+64` |
| Sliders / switches | track `4` px, thumb `7` px with white center; first slider label `20` px above its track, eyebrow-to-label gap `8` px; switch pill `42x24`, inset `12` px from row right edge; `Show overlay`/`Auto clip` labels stop at `right-62` |
| Replica cards | size to content: Monitor card `76` px tall, Cleaner card ends at `146`; About card height follows wrapped description (`measure_wrapped`) |
| LightLink freshness / poll | state fresh < `4` s; `poll_links` every `250` ms (also drives `window_visible`) — other files reference this row, do not restate |

## Text hierarchy (never flat)

| Role | Style |
|---|---|
| Page title / app title | `page_title` 22 semibold / `app_title` 24 semibold; subtitle `small` 11 regular `text2` directly under |
| Eyebrows (`TONE`, `ABOUT`) / card titles | `small`/`label` 10-11 semibold `text2` / `card_title` 13 semibold `text` |
| Labels / values | `body` 12 regular `text` / `card_title`/`body_strong` (e.g. `-6 dB`, `46.5°C`) |
| Hints / status | `small` 11 `text2` / colored (`theme_.good`/`warn`/`accent`), never hint style |
| Live state tag | small pill (`small_strong`) next to page title — APM `Idle`/`Active`/`Paused`, Music `Playing`/`Paused`/`Stopped`; never float chips in the replica corner |

## Pages

| Surface | Contents |
|---|---|
| Sidebar | Suite icon, `Home`, five app icons (`NavApp`, lit installed / greyed not), `Settings` pinned bottom; selected pill `style_selected_side`; clicking an app opens its page even when not installed |
| Home | Title+subtitle; hero card ("Your suite", Installed X/5, Updates, contextual primary `Update all`/`Install missing`/`Check now`/`Retry check`, secondary `Check`); 2-column app cards (icon, name, status line with green dot when running, tagline, `Open`/`Close`/`Install`/`Update`); card hover/activation `CardOpen` (never merge with `NavApp`) |
| App page | Header (icon, name, `Category · Installed vX`, live state tag, big top-right action `Close`/`Open`/`Install` — not repeated in the status row); linked: replica column (Measures: App replica column) of the app's own tray quick panel left (same row order/proportions, suite chrome outside, ends with `Open Light<app>`), right column Status/Updates/Install location/Uninstall rows + `ABOUT` card sized to text; unlinked: full-width rows + About card |
| Replica panels | APO: EQ button, preset prev/next, Auto clip, TONE sliders (Preamp/Bass gain/Bass freq, label+value above track, panel ranges), record/pause, Discard inline confirm, Refresh, Open. APM: stats card (APM, session, keys/clicks, CPU/GPU temps, sensor state + Install pill), state chip, Show overlay, Reset session inline confirm, Refresh, admin row, Open. Monitor: monitor card (display glyph U+E7F4), brightness/contrast sliders, Reset inline confirm, Refresh, Open. Music: state chip, Log volume/ReplayGain switches, now-playing card, centered transport, volume, Open. Cleaner: boost card (Memory/Temporary files), Boost inline confirm, Analyze now, Open |
| Settings | `Start with Windows`, `Check for updates on start`, `Start installed apps` segmented (`Silent`\|`Minimized`\|`Off`, selected = accent fill + `on_accent`), per-app start-mode card, Data folder (`Open folder`), GitHub row |
| Bottom strip | Job progress (`Downloading ... 42%`, indeterminate installing/uninstalling, `Cancel` while downloading) or latest notice (auto-dismiss `8` s) |
| Quick panel | Header (suite icon, LightSuite, installed/updates, refresh glyph); 5 app rows (icon, name, status, trailing primary action); optional job line; footer `Open LightSuite`. Row click opens the app page; trailing button runs the action; header refresh starts a check |
| Splash | Suite icon + `LightSuite`, "Starting your apps in the background…", one tile per launched app (green check when LightLink-live), progress bar; click skips; reused on start-mode switches |

## Interaction

- Hover subtle fills (`style_hover_*`), pressed stronger; disabled neutral blend + dimmed text; primary accent + `on_accent`; danger `theme_.bad`. Destructive confirmations inline (`Are you sure?` + Yes/No), never modal message boxes.
- Cursor `IDC_HAND` only over valid hots (not over sliders). Dragging a slider shows the drag value (command-on-release rule: `AGENTS.md`).
- Visual gate: phase rules in `AGENTS.md` + canonical QA contract in the QA skill; capture affected pages with `PrintWindow`+`PW_RENDERFULLCONTENT`; inspect Home, each app page, Settings and the quick panel (`--quick`) in both light and dark themes where possible — alignment, spacing, clipped text, hierarchy, icon lit/grey states, hover/disabled buttons. Phase 1 never launches/clicks in the live session.

## Windowless render gate (tests only)

`build\LightSuiteRender.exe --render build\qa\renders [home|app|settings|quick|splash]` (`scripts\build.ps1` step 6 builds it; source `src\tests\render_main.cpp` unity-includes the real `src\ui\main_window.cpp`) paints the production paint code with fake in-memory state: no window is created and no install/process/network/version query runs (only the Windows theme/accent registry read; settings shows a fake harness-local data-dir path, never the real %LOCALAPPDATA%). Each variant runs in a child process at light/dark x 96/144 DPI, with a DirectWrite text probe and a blank-image check that fail loudly when glyphs are absent. Lean/optional: use DEV or at most 1-2 changed-surface captures/PNGs when useful; render/flows are self-check/debug/pre-release tools, never per-iteration/pixel-sweep requirements (full matrix pre-release only); report "not visually verified" without a reviewed capture. PNG renders are lossless-compressed; pixel assertions are against decoded pixels.

## Windowless flow harness (tests only)

`build\LightSuiteRender.exe --flows build\qa\flows` drives the real hit-test and action handlers (`find_hot`/`find_quick_hot`, `activate`/`quick_activate`, inline confirms, job-done handler) with fake in-memory platform/LightLink state at light/dark x 96/144 DPI (no window, no OS input, no jobs/network/registry/shell): covers sidebar/Home nav, hero primary batches, card actions per state, app pages open/close/install/update/uninstall + confirms, replica controls and slider release commands, Settings toggles/start mode/per-app overrides, quick panel rows/actions/footer, tray click hits, job/notice strip and empty/offline/long edges. Output: one `ASSERT <flow>.<id> PASS|FAIL <detail>` line per assertion and one PNG per step — review the affected PNGs in `build\qa\flows\`. Parts a windowless harness cannot drive (window/message loop, modal tray menu, quick-panel placement/capture, splash, async release worker, notice dismiss timer, Esc key, live DPI/theme) are printed as `FLOW_NOT_COVERED`, never counted as PASS.


## Coverage inventory

Every window/page/dialog/button/menu/shortcut listed from code with its status (probado / falla / no cubrible / pendiente) and code/harness reference: `docs\qa-coverage.md`. Keep it updated when a control or harness item is added; it is a reference map, not a per-iteration ritual.
