# LightSuite - QA coverage inventory (derived from code)

Source of truth: `src\ui\main_window.cpp`, `src\main.cpp`, `src\setup\setup.cpp`, `src\tests\render_main.cpp`, `src\tests\test_main.cpp`, `src\tests\test_lightlink.cpp`.
Harnesses: `build\LightSuiteRender.exe --flows build\qa\flows` (29 flows, 365 assertions and 52 PNG per variant x light/dark x 96/144 = 4 variants, 0 failures) and `--render build\qa\renders` (38 cases x 4 variants = 152 PNG). Pure tests: `scripts\build.bat` -> `TEST_OK 367 checks`, `LIGHTLINK_TEST_OK 24 checks`.
Status: **probado** = driven by a flow assertion (real `find_hot`/`find_quick_hot`, `activate`/`quick_activate`, fake in-memory platform/LightLink state) or pure test; **falla** = known defect; **no cubrible** = windowless cannot drive it (HWND/message loop, modal tray menu, placement/capture, timers, async workers, real install/network/UAC); **pendiente** = drivable / not yet covered.

Counts: 54 rows — probado 39, falla 0, no cubrible 11, pendiente 4.

## Main window: sidebar, Home, app page

| Control / surface | Code | Status | Evidence / gap |
|---|---|---|---|
| Sidebar Home, 8 app icons incl. Compressor (open even when not installed), Settings pinned in taller 698px client | `main_window.cpp` `rebuild_hot`/`paint_sidebar` | probado | `home_nav sidebar.hots,sidebar.extended,nav_home,nav_app_music,nav_settings,nav.app_icon`, `app_compressor_lifecycle page.compressor`; renders `home/normal`, `settings/normal`, `app/compressor` |
| Home hero primary: Update all / Install missing / Check updates / Retry check / Working… / Checking… | `main_window.cpp:1704-1731,2291-2319` | probado | `home_hero_update_all`, `home_hero_install_missing`, `home_hero_retry_check`, `home_checking`, `home_busy_cancel`; renders `home/normal,empty,updates,checking,progress,error,long` |
| Home hero secondary `Check updates` | `main_window.cpp:2121-2122,2280-2284` | probado (hot) | `home_hero_update_all.hero.secondary`, `home_checking.hero.disabled`; click starts async check (no cubrible worker) |
| Home hero `Retry check` click | `main_window.cpp:1724-1726`, `start_check:1146` | no cubrible | async check worker needs HWND (`FLOW_NOT_COVERED home.hero_retry_click`) |
| Home app cards: body click = `CardOpen` (distinct from action), works when actions disabled | `main_window.cpp:2126-2131,1676-1692` | probado | `home_nav card_open_apo,card.distinct_from_action`, `home_hero_retry_check.cards.no_actions` |
| Home card action: Close (running incl. tray-hidden, red Danger) / Open / Install (primary) / Update; disabled without release; hidden while busy | `main_window.cpp:2132-2135,2321-2331,1526-1549` | probado | `home_card_actions cards.enabled,cards.disabled_no_release,card_close,card_open,update.*,install.*,busy_disables_cards`; `failure_edges` open/close failures |
| App page header action (Close red Danger while running incl. tray-hidden / Open / Install; absent when missing release) | `main_window.cpp:2161-2173` | probado | `app_lifecycle header.open_hot,open_app,header.close_hot,close_app`, `app_install_update header.install_hot,install.*`, `edges.notinstalled.hots` |
| App page Updates row: Update / Retry / Release | `main_window.cpp:2175-2183,2333-2366` | probado | `app_install_update.update.*`, `app_rows_edges release.*,retry.hot,missing.no_release`, `edges.offline.row_retry` |
| App page Open folder row | `main_window.cpp:2185-2191,1759-1765` | probado | `app_lifecycle open_folder.*,folder.opened` |
| App page Uninstall row: Ask -> inline confirm (Yes / No / Cancel) -> job -> notice/state | `main_window.cpp:2192-2212,1772-1784,1379-1430,1445-1522` | probado | `app_lifecycle ask_uninstall,confirm.shown,cancel_uninstall,ask_again,confirm_uninstall,job.started,uninstall.notice,uninstall.state`; failure: `failure_edges.uninstall.failure_notice` |
| App page Esc cancels confirm dialogs | `main_window.cpp:3990-4006` | no cubrible | WM_KEYDOWN needs HWND loop (`FLOW_NOT_COVERED keyboard_escape_confirm`) |
| App page About card / status rows / live state tag / replica layout (linked + unlinked) | `main_window.cpp:2775-2992` | probado | renders `app/*-linked`, `apo-unlinked`, `music-unlinked`, `notinstalled`, `error`, `long`; flows drive hots |
| Status/notice strip: success, error, progress %, indeterminate, Cancel while downloading | `main_window.cpp:3114-3210,578-597` | probado | `strip_notices` (4 PNG), `home_busy_cancel.cancel.*`, `failure_edges` notices |
| Notice auto-dismiss timer (8 s) / WM_TIMER 1 | `main_window.cpp:4008-4015,584` | no cubrible | `FLOW_NOT_COVERED notice_auto_dismiss_timer` |
| Busy policy: mutating hots hidden while job active, navigation + Cancel kept | `main_window.cpp:2099-2262,1659-1663` | probado | `home_busy_cancel`, `quick_progress`, `app_cleaner_replica.busy.disabled` |
| Quit refused while busy (error notice, current page kept) | `main_window.cpp:483-492` | probado | `failure_edges.quit.busy_refused` |

## Linked app replicas (LightLink controls)

| Control / surface | Code | Status | Evidence / gap |
|---|---|---|---|
| APO: EQ, preset prev/next, Auto clip, Record, Record pause, Refresh, Discard (+ inline confirm No/Yes), Preamp/Bass gain/Bass freq sliders (drag preview, command on release), Open LightAPO | `main_window.cpp:2394-2645,1814-1852` | probado | `app_apo_replica` (eq, preset_prev/next, auto_clip, record, record_pause, refresh, discard.*, slider.4/5/6 hit/drag/cmd, open_row) |
| APM: Show overlay, Refresh, Run as admin, Reset session (+ inline confirm No/Yes -> end_session), Install sensor pill, Open LightAPM | `main_window.cpp:2394-2645,1853-1882` | probado | `app_apm_replica` (overlay, refresh, admin, end_session, reset_no/yes, sensor.pill_hot/sensor_install, open_row) |
| Monitor: Reset (+ inline confirm No/Yes -> brightness_set 50 + contrast_set 50), Brightness slider (drag value + command on release), Refresh, Open LightMonitor | `main_window.cpp:1883-1902` | probado | `app_monitor_replica` (reset.*, slider.hit/value/cmd, refresh, open_row) |
| Music: Prev, Play/Pause, Next, Log volume switch, ReplayGain switch, Volume slider, Open LightMusic | `main_window.cpp:1903-1917` | probado | `app_music_replica` (prev, play_pause, next, log_volume, replaygain, slider.cmd, open_row) |
| Cleaner: Analyze now, Boost (+ inline confirm No/Yes -> boost), busy disables Boost/Analyze, Open LightCleaner | `main_window.cpp:1918-1938` | probado | `app_cleaner_replica` (analyze, boost.*, busy.disabled, open_row) |
| TaskMgr: read-only LightLink summary (CPU/memory, top process, process count, up time), Update row, Open LightTaskMgr; no commands sent (catalog v1.2.1 fixtures) | `main_window.cpp` `compute_controls`/`paint_controls` TaskMgr; `catalog.cpp` | probado | `app_taskmgr_replica` (replica.hots, replica.read_only, update.*, open_row); renders `app/taskmgr-linked,taskmgr-unlinked`; `test_main` v1.2.1 asset/sidecar fixture |
| Explorer: read-only LightLink state (Visible/Hidden badge, folder, items, selected, view, dark summary), Update row, Open LightExplorer; no commands sent | `main_window.cpp` `compute_controls`/`paint_controls`/title tag Explorer; `catalog.cpp` per-user entry | probado | `app_explorer_replica` (link.fresh_fields, replica.hots, replica.read_only, update.*, open.launch, uninstall.notice, install.notice); renders `app/explorer-linked,explorer-unlinked`; `test_main` v0.1.8 asset/sidecar/start_explorer fixture; private repo -> fake release fixtures only |
| Compressor: catalog entry (LightCompressor v0.2.1 Setup-win64 asset + zip + sha sidecars), sidebar/Card page, Update/Open/Uninstall/Install, no LightLink commands | `catalog.cpp` `AppId::Compressor`; `main_window.cpp` sidebar/Home/quick; `resources\LightSuite.rc` icon 208 | probado | `app_compressor_lifecycle` (page.compressor, entry.hots, entry.read_only, update.version, open.launch, uninstall.notice, install.notice); renders `app/compressor`, `home/normal`, `settings/normal`, `quick/normal`; `test_main` v0.2.1 asset/sidecar/start_compressor fixture |
| Replica visibility gating (fresh state accepted only while the app process is actually alive; installed+running) | `main_window.cpp` `poll_links` (`ok && !snap_running -> reject`), replica gates | probado | `app_stale_link_closed` (stale fresh state of dead app ignored; live state accepted); `replica.visible` / `replica.hots` asserts in all 7 replica flows; renders linked/unlinked |
| LightLink state poll/freshness (4 s + live process requirement), window_visible/running detection, no commands to dead mailboxes, command send failure notice, timer tick caches runtime snapshot / throttles background state reads / refreshes forced or due apps | `main_window.cpp` `poll_links` | probado (freshness/process gate + timer throttle) | `app_stale_link_closed` (stale_state_ignored, live_state_linked, no_commands_sent); `link_timer_throttle` (forced.both_linked, timer.cached, timer.one_force_read, timer.due_refresh); file bus covered by `LIGHTLINK_TEST_OK 24`; send-failure notice still injected by flows |

## Settings

| Control / surface | Code | Status | Evidence / gap |
|---|---|---|---|
| Start with Windows row (+ failure notice, setting kept, nothing saved) | `main_window.cpp` (`toggle_setting`) | probado | `settings_toggles_modes.startup.on/off`; failure: `failure_edges.startup.failure_notice` |
| Check for updates on start row | `main_window.cpp` (`toggle_setting`) | probado | `settings_toggles_modes.toggle_checks/checks.on` |
| Desktop shortcut / Start Menu shortcut rows (independent 40x20 toggles, per-user IShellLinkW, DEV blocked) | `main_window.cpp` (`toggle_shortcut`, `rebuild_hot`), `platform/platform.cpp` (`shortcut_enabled`/`set_shortcut`) | probado (UI/fake) | `settings_toggles_modes.desktop.off/on,startmenu.off`; real shortcut file writes no cubrible |
| Start installed apps segmented Silent / Minimized / Off (hides visible window in place; save) | `main_window.cpp:1569-1584,2223-2231` | probado | `settings_toggles_modes.mode_silent,minimized,off`; icons/terminate fallback (`apply_mode_conversion:1601-1637`) only via code — mode conversion fallback not driven (pendiente) |
| Per-app start-mode card: Auto / Silent / Minimized / Off x 8 apps | `main_window.cpp` `paint_settings`/`rebuild_hot` | probado | `settings_overrides` (app0 all 4 choices + app1/app2 Off; remaining apps' non-Off choices same segmented handler, not individually driven); renders `settings/normal` |
| Data folder `Open folder` row | `main_window.cpp:2244-2249,1804-1806` | probado | `settings_toggles_modes.open_data_folder.*` (isolated fake data dir) |
| About & credits card (`LightSuite <ver>`, Created by Daniel Khadour, MIT License, single `LightSuite on GitHub` standard button, icon/LightLink credits) | `main_window.cpp` (`paint_settings`, `rebuild_hot`, `Action::OpenRepo`) | probado | `settings_toggles_modes.open_repo.*`; renders `settings/normal` (DEV blocks URL open in prod) |
| Settings layout/render (rows, 40x20 switches, overrides, About card) | `main_window.cpp` (`paint_settings`, `rebuild_hot`) | probado | renders `settings/normal` x4 variants; flow PNGs |

## Quick panel, tray, splash

| Control / surface | Code | Status | Evidence / gap |
|---|---|---|---|
| Quick panel header refresh glyph (starts check) | `main_window.cpp:3372-3373,3397-3400` | probado (hot) | `quick_rows.hots.header_rows_footer`, `quick_actions.refresh.available`, hidden while busy `quick_progress.busy.hots`; click is async check (no cubrible) |
| Quick panel 8 app rows (icon/name/status) — click opens app page | `main_window.cpp` `paint_quick`/`quick_rebuild_hot` | probado | `quick_rows row_apo.*,hots.header_rows_footer`, `quick_actions`, `quick_progress`; renders `quick/normal,progress,empty` |
| Quick panel trailing actions (Open/Update/Install/Close) | `main_window.cpp:3377-3378,3408-3419` | probado | `quick_actions open/update/install/close` (+ notices), hidden while busy `quick_progress` |
| Quick panel optional job line (status + percent) | `main_window.cpp:3625-3631` | probado | `quick_progress` renders/PNG; `quick_rebuild_hot:3369-3371` |
| Quick panel footer `Open LightSuite` (works while busy) | `main_window.cpp:3380,3420-3423` | probado | `quick_actions.footer.*`, `quick_progress.footer_busy.*` |
| Quick panel show/hide, placement bottom-right, rounded region, capture dismiss, Esc, click-through | `main_window.cpp:3277-3363,3474-3547` | no cubrible | `FLOW_NOT_COVERED quick.show_hide_placement`; renders `quick/normal,progress,empty` |
| Tray single click arms delayed panel toggle; double click opens main (page preserved); trailing UP after double click suppressed | `main_window.cpp:3212-3249,4028-4035` | probado | `tray_hits single.arms_pending,double.opens_main` (routing only) |
| Tray single-click timer -> panel toggle (`WM_TIMER 2`) | `main_window.cpp:4028-4035` | no cubrible | `FLOW_NOT_COVERED tray.panel_toggle_timer` |
| Tray right-click menu: Open LightSuite / Check for updates (grayed busy/checking) / Quit LightSuite | `main_window.cpp show_tray_menu` (`themed_menu.cpp`) | no cubrible | custom `themed_menu` WS_POPUP modal loop (`FLOW_NOT_COVERED tray.right_click_menu`) |
| Tray icon add/remove/tooltip/taskbar-created re-add | `main_window.cpp:3835-3839`, `add_tray_icon` | no cubrible | native tray icon |
| Splash window paint: suite icon, title, subtitle, tiles, checkmarks, progress bar | `main_window.cpp:3749-3802` | probado (render) | renders `splash/normal` x4; flow does not drive window |
| Splash create/wait/timer/click-key-skip/poll startup wait | `main_window.cpp:3643-3748,3804-3829` | no cubrible | `FLOW_NOT_COVERED splash.window_and_startup_wait` |

## Jobs, start-mode auto launch, workers, CLI/installer/DEV

| Control / surface | Code | Status | Evidence / gap |
|---|---|---|---|
| Install / Update job (single + batch queue, notices, version refresh, busy) | `main_window.cpp:1240-1377,1445-1522` | probado (fake job) | `home_card_actions.update.*`, `home_hero_update_all.batch.*`, `home_hero_install_missing.batch.*`, `app_install_update.*`, `quick_actions.update.*` |
| Uninstall job / cancel download flag / failure notice verbatim / state unchanged | `main_window.cpp:1379-1430,1500-1512` | probado | `app_lifecycle`, `home_busy_cancel.cancel.flag`, `failure_edges.update.failure_notice,uninstall.failure_notice` |
| Real release check worker (HTTP / cache) | `main_window.cpp:1146-1239` | no cubrible | `FLOW_NOT_COVERED release_check_worker`; `home_retry_click` not coverable |
| Start-mode background auto-launch (caps scan, once per not-running spell) | `main_window.cpp` `poll_links`; `platform.cpp` `app_background_caps` | pendiente | not driven in flows; caps parsing pure-tested (`binary_has_switch` in `TEST_OK 343`); `background_launch=false` excludes LightExplorer even though its exe contains `--silent` (CLI toggle) |
| Real install/download/UAC (checksum verify, runas setup incl. LightCompressor elevated setup/uninstall, per-user asInvoker LightExplorer setup/uninstall, portable tar) | `src\platform\jobs.cpp`, `http.cpp` | no cubrible | `FLOW_NOT_COVERED real_install_download_uac`; DEV wall refuses jobs/network/launch/shell/Link; fake harness covers install/update/uninstall jobs only (private repos; LightCompressor public v0.2.1) |
| DEV sandbox identity + fail-closed + walls (`suite_can_mutate`, no jobs/network/process/Run/LightLink/enumeration) | `src\core\identity.h`, `platform.cpp`, `main_window.cpp` | probado | pure tests `TEST_OK 343` (identity + fail-closed checks); flows run tests-only fake platform |
| CLI flags `--minimized/--tray/--quick/--page=/--page .../--quit/--version/--dev`, second-instance forwarding | `src\main.cpp:68-150` | pendiente | not driven by flows; `--quick` forwarding to a running instance is a known pending plan item (`docs\pending.md`) |
| Own installer/uninstaller UI (`LightSuite.Setup`: 3 checkboxes, Cancel, Install/Update, Uninstall + remove-data, Finish/Close) + unattended mode | `src\setup\setup.cpp:648-714` | no cubrible | not rendered/driven by harness; HWND + UAC |
| Own setup QA sandbox (`--unattended --dir ... --no-system --no-shortcuts --no-launch`) | `src\setup\setup.cpp` | pendiente | phase-2 suite (QA skill), not in windowless harness |
| LightLink vendor library (state/command files, safety tree, null-safety) | `src\core\lightlink.c` | probado | `LIGHTLINK_TEST_OK 24 checks` |

## UX review notes (2026-12-27)

- No contract contradiction found in code for the driven surfaces; no production code change. Harness extended with the contract's failure/refusal edges: `failure_edges` flow (13 assertions + 3 PNG per variant) — launch failure notice, close failure notice, update job failure (verbatim error, version/update unchanged), uninstall failure (verbatim error, app stays installed), quit refused while busy (error notice, page kept), Start with Windows failure (error notice, setting kept, nothing saved). Fake platform knob `autostart_ok` added in `render_main.cpp`.
- Verified contract points: `CardOpen` never merged with card action; busy hides mutating hots while nav/Cancel stay; destructive confirms inline with Yes/No; job errors shown verbatim in strip; quit refused while busy; failed autostart does not flip the setting; DEV walls in pure tests.
- Findings / design decisions NOT changed:
  - `row_update_button` keeps the missing-app `Release` button enabled while busy and the app-page header `Open/Close`/`Open folder` hots stay registered while busy (`main_window.cpp:2164,2352-2357`) — interpreted as non-mutating navigation, not changed.
  - Hero batch stops at the first failed install/update (remaining queue dropped, error notice) rather than continuing the batch — documented behavior via code, flagged for user decision.
  - `--quick` on a second-instance launch is ignored (already listed in `docs\pending.md`).
- Not covered (never faked as PASS): message loop/HWND paint dispatch, modal tray menu, single-click panel timer + quick placement/capture, splash window/timer, release check worker, notice auto-dismiss timer, Esc key handling, live DPI/theme change, real install/download/UAC, CLI flags, installer UI.
