---
name: lightsuite-ui
description: Visual and interaction rules for LightSuite's custom-drawn Win32 UI (pages, app panel replicas, quick panel, splash, settings). Use before any UI/layout change.
---

# LightSuite UI

All UI is custom-painted with the shared Light visual layer: `Canvas` (32-bit DIB + anti-aliased shapes), DirectWrite grayscale text, system light/dark + accent, system fonts (`Segoe UI Variable Display/Text`). No child controls, no WebView.

## Layout System

- Logical pixels: client `960x640`, sidebar `84` px, content `x=108`, width `828`. Scale with `S(v)`; hit rects (`rebuild_hot`) and painting (`paint`, `paint_*`) must use identical logical coordinates.
- Spacing scale: 4/8/12/16. Cards 64 px rows with 8 px gaps; panel replica content inset 12 px; bottom padding 18 px; controls never closer than 8 px to a card edge or each other.
- Fixed window; no scrollbars. Content must fit at 96 DPI and scale cleanly on DPI change (`WM_DPICHANGED` recreates fonts, rebuilds hots).

## Text Hierarchy (never flat)

- Page title: `page_title` 22 semibold; app title: `app_title` 24 semibold; subtitle `small` 11 regular `text2` directly under it.
- Section headers / eyebrows (`TONE`, `ABOUT`): `small`/`label` 10-11 semibold `text2`; card titles `card_title` 13 semibold `text`.
- Body/control labels: `body` 12 regular `text`; values (`-6 dB`, `46.5°C`, `Session 6:10`) `card_title`/`body_strong`.
- Hints/metadata (`small` 11 `text2`); status/feedback colored (`theme_.good` / `theme_.warn` / `theme_.accent`), never the same style as a hint.
- State tag next to the page title: small pill (`small_strong`, accent/good/warn/neutral) for APM (`Idle`/`Active`/`Paused`) and Music (`Playing`/`Paused`/`Stopped`). Do not float chips in the replica's top-right corner.

## Pages

- **Sidebar**: suite icon top, `Home`, five app icons (`NavApp`), `Settings` pinned bottom. Selected pill uses `style_selected_side`; app icons lit/greyed by install state.
- **Home**: title+subtitle; hero card ("Your suite", Installed X / 5, Updates, primary contextual action + optional secondary `Check`); 2-column grid of app cards, 12 px gaps both directions (card width `(828-12)/2`, height `102`, pitch `114`). Card: icon 38, name, status line with green dot when running, tagline, action button `Open`/`Close`/`Update`/`Install`. Card hover/activation uses `CardOpen`.
- **App page**: header with app icon, name, subtitle (`Category · Installed vX`), live state tag when linked, and the big top-right action button: `Close` (secondary) while the app has a visible main window, `Open` (primary) when installed but hidden/silent, `Install` when missing. Do not repeat that button in the status row.
  - Linked layout: 324 px replica of the app's own tray quick panel on the left (12 px inset, mirroring row order/proportions: APO EQ button, preset row, TONE sliders, Auto clip, Record/Pause, Discard inline confirm, Refresh, Open row; APM stats card, Show overlay switch, Reset session, Refresh, admin row, Open row; Monitor card with display glyph U+E7F4, brightness/contrast sliders, Reset, Refresh, Open row; Music toggles, now-playing card, transport, volume, Open row; Cleaner boost card, Boost, Analyze now, Open row). Every replica ends with `Open Light<app>`.
  - Right column: `Status` row, `Updates`, `Install location`, `Uninstall`, then `ABOUT` card sized to its wrapped text (eyebrow `ABOUT`, tagline title, description).
  - Without LightLink: full-width info rows + About card.
- **Settings**: `Start with Windows` toggle, `Check for updates on start` toggle, `Start installed apps` segmented control (`Silent | Minimized | Off`, selected segment accent fill + `on_accent`), `Data folder` row, `LightSuite on GitHub` row. Rows 64 px high, 8 px gaps, icon tile 34x34 at x+16, title at x+64.
- **Bottom strip**: job progress (`Downloading ... 42%`, progress bar, `Cancel`) or notice (auto-dismiss 8 s).
- **Quick panel** (348 px, topmost, bottom-right of cursor monitor work area, 8 px margin): header suite icon + LightSuite + installed count/updates + refresh glyph; 5 app rows (icon, name, status line, trailing `Open`/`Close`/`Update`/`Install`); optional job line; footer `Open LightSuite`. Rounded 16. Tray single click only toggles this panel.
- **Startup splash** (420x156, centered, topmost tool window): suite icon + `LightSuite`, subtitle `Starting your apps in the background…`, one 40x40 tile per launched app with app icon, short name and green check when ready, 4 px progress bar. Click skips. Used at startup and on start-mode switches.

## Interaction

- Hover uses subtle fills (`style_hover_*`), pressed a stronger one; disabled buttons use neutral blend + dimmed text; primary buttons use accent + `on_accent`. Danger buttons use `theme_.bad`; destructive confirmations are inline (`Are you sure?` + Yes/No), never modal message boxes.
- Sliders: 4 px track, 7 px thumb with white center; drag sends the LightLink command on mouse release; while dragging show the drag value.
- Switches: 42x24 pill, inset 12 px from the row's right edge; `Show overlay`/`Auto clip` labels stop at `right - 62`.
- Cursor is `IDC_HAND` only over valid hots (not over sliders).
- All strings in English (UI + code + docs); user chat may be Spanish.

## Visual Verification Gate

- When the user asks for captures/review, build, capture the affected pages with `PrintWindow` + `PW_RENDERFULLCONTENT` (works occluded) and inspect alignment, spacing, clipped text, hierarchy and icon states.
- Do not launch, close or click apps in the user's live session on your own; follow the workspace Safe Testing rule. Never leave temp scripts/screenshots behind.

## Known UI Lessons

- Tray quick panel show must not hide/show the main window: with the main window open, both stay visible (panel topmost); with main hidden in tray, only the panel appears.
- Windows controls must not sit flush to card edges (switch inset 12 px), and stacked rows must keep 8 px gaps (`Refresh`/`Open`/admin rows).
- `TONE` eyebrow collided with `Preamp` label: keep 8 px between an eyebrow and the first slider label (labels sit 20 px above their track).
- Replica cards must size to content (Monitor card 76 px tall, Cleaner card ends at 146) instead of fixed tall pills with large empty space.
- About card height follows wrapped description (`measure_wrapped`) so it never stretches into an empty block.
