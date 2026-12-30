#pragma once

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "app_version.h"
#include "core/catalog.h"
#include "core/dock.h"
#include "core/lightlink.h"
#include "fonts.h"
#include "gfx.h"
#include "icons.h"
#include "platform/platform.h"
#include "theme.h"

// Messages posted to the main window from workers / other instances.
constexpr UINT WM_APP_TRAY = WM_APP + 1;
constexpr UINT WM_APP_RELEASE = WM_APP + 2;
constexpr UINT WM_APP_CHECK_DONE = WM_APP + 3;
constexpr UINT WM_APP_JOB_UPDATE = WM_APP + 4;
constexpr UINT WM_APP_JOB_DONE = WM_APP + 5;
constexpr UINT WM_APP_SHOW = WM_APP + 8;
constexpr UINT WM_APP_QUIT_REQUEST = WM_APP + 9;

// wParam values for WM_APP_SHOW.
constexpr int kShowDefault = 0;
constexpr int kShowHome = 1;
constexpr int kShowAppBase = 2; // kShowAppBase + app index
constexpr int kShowSettings = 7;

class MainWindow {
public:
    MainWindow(HINSTANCE instance, const std::wstring& initial_page);
    ~MainWindow();

    bool create(bool start_minimized);
    HWND hwnd() const { return hwnd_; }
    // Runtime (dev-aware) main window class name (used by other instances).
    static const wchar_t* class_name();
    void start_initial_checks();
    void open_quick_panel() { show_quick_panel(); }

private:
    static constexpr int kAppCount = static_cast<int>(core::AppId::Count);
    // Runtime (dev-aware) window class names.
    static const wchar_t* quick_class();
    static const wchar_t* splash_class();
    static std::wstring window_title();

    enum class Page { Home, App, Settings };
    enum class ButtonStyle { Primary, Secondary, Danger, DangerSolid };
    enum class Action {
        None = 0,
        NavHome,
        NavApp,
        CardOpen,
        NavSettings,
        HeroPrimary,
        CheckUpdates,
        SuiteUpdateAction,
        CardAction,
        OpenApp,
        CloseApp,
        InstallApp,
        UpdateApp,
        OpenFolder,
        OpenRelease,
        AskUninstall,
        ConfirmUninstall,
        CancelUninstall,
        CancelJob,
        ToggleStartup,
        ToggleStartupChecks,
        ToggleCloseToTray,
        ToggleDock,
        SetDockBackground,
        SetDockMode,
        ToggleCustomizeApps,
        ResetAppStartModes,
        SetStartMode,
        OpenAppStartMode,
        SetAppStartMode,
        OpenDataFolder,
        OpenGithub,
        PanelOpenMain,
        // Standard-view controls (LightLink)
        Slider,
        ApoPresetPrev,
        ApoPresetNext,
        ApoToggleEq,
        ApoToggleAutoClip,
        ApoRecord,
        ApoRecordPause,
        ApoDiscard,
        ApoDiscardYes,
        ApoDiscardNo,
        ApoRefresh,
        ApmOverlay,
        ApmEndSession,
        ApmResetYes,
        ApmResetNo,
        ApmRefresh,
        ApmRunAdmin,
        ApmInstallSensor,
        MonReset,
        MonResetYes,
        MonResetNo,
        MonRefresh,
        MusPrev,
        MusPlayPause,
        MusNext,
        MusToggleLogVolume,
        MusToggleReplayGain,
        CleanerAnalyze,
        CleanerBoost,
        CleanerBoostYes,
        CleanerBoostNo,
    };
    enum class JobType { None, Install, Uninstall, SelfUpdate };

    struct Hot {
        RECT r{}; // logical client pixels
        Action action = Action::None;
        int arg = 0;
    };
    struct Key {
        Action action = Action::None;
        int arg = 0;
        bool operator==(const Key& o) const { return action == o.action && arg == o.arg; }
        bool operator!=(const Key& o) const { return !(*this == o); }
        bool valid() const { return action != Action::None; }
    };
    struct LinkInfo {
        bool linked = false;
        LightLinkState state{};
    };
    struct AppState {
        platform::InstalledInfo installed;
        core::ReleaseInfo release;
        bool release_ok = false;
        bool release_error = false;
        std::wstring release_message;
        bool update_available = false;
        bool window_visible = false; // app main window is open (visible/minimized)
        LinkInfo link;
    };
    struct CtrlBtn {
        RECT r{};
        Action action = Action::None;
        std::wstring label;
        const wchar_t* glyph = nullptr;
        ButtonStyle style = ButtonStyle::Secondary;
        bool enabled = true;
        bool is_switch = false; // pill switch instead of a button box
        bool switch_on = false;
        bool is_row = false; // flat panel row: glyph + left-aligned label, hover fill only
    };
    struct CtrlSlider {
        int id = 0; // 0 brightness, 1 contrast, 2 volume, 3 seek, 4 preamp, 5 bass gain, 6 bass freq
        RECT r{};
        int value = 0;
        int max_value = 100;
        bool enabled = true;
        std::wstring label;
        std::wstring value_text;
    };
    struct CtrlLayout {
        bool visible = false;
        int top = 0;
        int h = 0;
        std::vector<CtrlBtn> btns;
        std::vector<CtrlSlider> sliders;
    };
    struct AppLayout {
        int controls_top = 0;
        int controls_h = 0;
        int rows_top = 100;
        int about_top = -1;
    };
    // Single source of truth for the whole Settings page: cards, rows, unified
    // segmented groups, per-app expander rows, dropdown popup, scrollbar and
    // tooltip rects. Paint, hit-test, keyboard and scroll all read this.
    struct SettingsLayout {
        bool expander_open = false;
        int installed_count = 0;
        int installed[static_cast<size_t>(core::AppId::Count)]{};
        int customized_count = 0;
        RECT startup_card{};
        RECT appearance_card{};
        RECT update_card{};
        RECT ready_card{};
        RECT data_card{};
        RECT github_card{};
        RECT startup_win_row{};
        RECT checks_row{};
        RECT close_tray_row{};
        RECT startapps_row{};
        RECT expander_row{};
        RECT empty_row{};
        RECT reset_row{};
        RECT reset_button{};
        RECT start_mode_seg[3]{};
        RECT dock_row{};
        RECT dock_mode_row{};
        RECT dock_mode_seg[2]{};
        RECT dock_bg_row{};
        RECT dock_bg_seg[3]{};
        RECT app_row[static_cast<size_t>(core::AppId::Count)]{};
        RECT app_ctl[static_cast<size_t>(core::AppId::Count)]{};
        RECT update_action{};
        RECT data_action{};
        RECT github_action{};
        RECT ready_install_path{};
        RECT ready_data_path{};
        RECT data_path{};
        int viewport_top = 68;
        int viewport_bottom = 624;
        int content_h = 0;
        int max_scroll = 0;
        bool scrollbar_visible = false;
        int scrollbar_x = 944;
        int scrollbar_track_y = 76;
        int scrollbar_track_h = 0;
        int scrollbar_thumb_y = 0;
        int scrollbar_thumb_h = 0;
        bool menu_open = false;
        int menu_app = -1;
        RECT menu{};
        RECT item[4]{};
    };
    struct CheckResult {
        int index = -1;
        bool ok = false;
        core::ReleaseInfo release;
        std::wstring error;
    };
    struct RowBtn {
        bool visible = false;
        bool enabled = false;
        bool primary = false;
        std::wstring label;
        Action action = Action::None;
    };
    struct JobOutcome {
        bool ok = false;
        bool canceled = false;
        bool restart_self = false;
        std::wstring message;
        int index = -1;
        JobType type = JobType::None;
    };

    // window plumbing
    static LRESULT CALLBACK wnd_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static LRESULT CALLBACK quick_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static LRESULT CALLBACK splash_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT wnd_proc(UINT msg, WPARAM wp, LPARAM lp);
    LRESULT quick_proc(UINT msg, WPARAM wp, LPARAM lp);
    LRESULT splash_proc(UINT msg, WPARAM wp, LPARAM lp);
    void register_classes();
    HWND create_quick_window();
    void apply_initial_layout();
    void reload_theme_fonts();
    void show_main(int page_code);
    void quit_app();
    void close_requested();
    // force=true refreshes runtime + all LightLink states immediately (direct
    // calls, tests, startup); timer ticks pass false to reuse the cached
    // runtime snapshot and poll background app state files at a slower cadence.
    void poll_links(bool force = true);
    void set_poll_interval(UINT interval_ms);
    void send_link_command(int app, const char* cmd);
    void send_link_command_int(int app, const char* cmd, int value);
    std::wstring link_str(int app, const char* key) const;
    int link_int(int app, const char* key, int fallback) const;
    long long link_int64(int app, const char* key, long long fallback) const;
    bool link_bool(int app, const char* key, bool fallback) const;
    bool link_has(int app, const char* key) const;
    CtrlLayout compute_controls(int app) const;
    AppLayout compute_app_layout(int app) const;
    int slider_display_value(const CtrlSlider& slider) const;
    int slider_value_from_x(int id, int lx) const;
    void paint_controls(Canvas& c, int app, const CtrlLayout& layout);
    void paint_slider(Canvas& c, const CtrlSlider& slider);
    void begin_slider_drag(int id, int lx);
    void finish_slider_drag();
    void clear_slider_state();

    // state
    void refresh_installed();
    void recompute_update_flags();
    void create_settings_tooltip();
    void settings_update_tooltips(const SettingsLayout& lay);
    void settings_clear_tooltips();
    void set_settings_scroll(int value);
    void ensure_settings_visible(int local_top, int local_bottom);
    void open_app_mode_menu(int app);
    void reset_app_start_modes();
    std::wstring middle_truncate(const UiFont& font, const std::wstring& value, int max_logical_w) const;
    void draw_segmented(Canvas& c, const RECT seg[3], const wchar_t* const labels[3], int selected,
                        Action action, bool enabled) const;
    void draw_segmented2(Canvas& c, const RECT seg[2], const wchar_t* const labels[2], int selected,
                         Action action, bool enabled) const;
    void start_check(bool force, bool allow_network);
    static void check_worker(HWND hwnd, bool force, bool allow_network);
    void on_release_result(CheckResult* result);
    void on_check_done();
    void on_job_update_message();
    void on_job_done_message();

    // actions
    void activate(const Hot& hot);
    void activate_app_primary(int app);
    void toggle_setting(bool startup);
    void toggle_close_to_tray();
    void set_start_mode(core::StartMode mode);
    void set_app_start_mode(int app, int override_mode);
    SettingsLayout settings_layout() const;
    // Viewport-space (scroll-applied) geometry for Settings controls; paint,
    // hit-test and click prechecks share the same logical layout + scroll.
    RECT settings_viewport_rect(const RECT& local) const;
    bool settings_menu_contains_logical(int lx, int ly) const;
    // Runs the open-dropdown click precheck for logical client coords. Returns
    // true when the click was consumed (any click outside the menu closes it,
    // including the menu's own control; clicking an item returns false).
    bool settings_menu_press(int lx, int ly);
    // Closes the Settings dropdown from any non-item event (wheel, resize,
    // non-client click, focus loss, tab/page change) and refreshes hots/UI.
    void settings_dismiss_popup();
    void close_mode_menu(bool keep_focus);
    void paint_app_mode_menu(Canvas& c, const SettingsLayout& lay);
    void apply_mode_conversion(int app);
    void finish_mode_change();
    void start_install_queue(std::vector<int> queue, bool updating);
    void start_next_queued();
    void start_install_job(int app, bool updating);
    void start_uninstall_job(int app);
    void start_self_update_job();
    void activate_suite_update();
    bool suite_update_available() const;
    bool suite_update_ready() const;
    bool suite_update_enabled() const;
    std::wstring suite_update_label() const;
    void finish_batch();
    void set_notice(const std::wstring& text, bool error);
    void clear_notice();
    bool busy() const { return job_active_ || batch_active_; }
    bool is_installed(int app) const { return apps_[app].installed.installed; }
    int installed_count() const;
    int update_count() const;
    int missing_count() const;
    bool missing_ready() const;
    bool catalog_any() const;
    bool catalog_all_ok() const;
    bool release_ready(const AppState& st) const;

    // Suite Dock: the dock UI runs in its own dock-host process so its
    // lifetime is independent from the hub window/tray. The hub only starts
    // and stops that helper from the persisted show_dock setting.
    void toggle_dock();
    void set_dock_background(int mode);
    void set_dock_mode(int mode);
    void dock_sync();

    // tray / quick panel
    void add_tray_icon();
    void remove_tray_icon();
    void update_tray_tip();
    void on_tray_message(WPARAM wp, LPARAM lp);
    void show_tray_menu();
    void show_quick_panel();
    void hide_quick_panel();
    void toggle_quick_panel();
    void quick_rebuild_hot();
    void quick_activate(const Hot& hot);
    void quick_on_mouse_move(int x, int y);
    void quick_on_lbutton_down(int x, int y);
    void quick_on_lbutton_up(int x, int y);
    void paint_quick(HDC dc, int w, int h, const RECT* dirty = nullptr);

    // startup splash while silent background apps come online
    void show_startup_splash();
    void finish_startup_splash();
    void paint_splash(HDC dc, int w, int h, const RECT* dirty = nullptr);
    void poll_startup_wait();

    // resolution-adaptive UI scale (main window, quick panel, splash)
    void sync_resolution_scale(int monitor_dpi, HWND anchor, const RECT* suggested, bool recenter);
    int outer_window_width() const;
    int outer_window_height() const;

    // Responsive main-window layout derived from the current logical client
    // size (96-DPI units) and shared by paint, hit-test, tooltips and scroll.
    int content_x() const;
    int content_w() const;
    bool status_strip_visible() const;
    int strip_top() const;
    int strip_h() const;
    int set_view_bottom() const;
    int set_left_w() const;
    int set_right_x() const;
    int set_right_w() const;
    int home_columns() const;
    int home_card_w() const;
    int home_card_h() const;
    int home_card_step() const;
    int sidebar_step() const;
    int sidebar_item_h() const;
    int sidebar_settings_top() const;
    int sidebar_settings_bottom() const;
    void set_client_layout_size(int logical_w, int logical_h);
    void update_layout_size_from_hwnd();

    // painting
    void rebuild_hot();
    void add_hot(int l, int t, int r, int b, Action action, int arg = 0);
    void paint(HDC dc, int w, int h, const RECT* dirty = nullptr);
    void paint_sidebar(Canvas& c);
    void paint_home(Canvas& c);
    void paint_app_page(Canvas& c);
    void paint_settings(Canvas& c);
    void paint_strip(Canvas& c);
    void paint_sidebar_item(Canvas& c, int l, int t, int r, int b, int app, const wchar_t* label,
                            int icon_kind, bool active, bool hover);

    int S(int logical) const { return MulDiv(logical, dpi_, 96); }
    int logical_x(int px) const { return px <= 0 ? px : MulDiv(px, 96, dpi_); }
    int logical_y(int px) const { return py_or_zero(px); }
    static int py_or_zero(int px) { return px <= 0 ? px : px; }
    int text_w(const UiFont& font, const std::wstring& value) const;
    void txt(Canvas& c, const UiFont& font, const std::wstring& value, int l, int t, int r, int b,
             UINT flags, COLORREF color) const;
    void pill(Canvas& c, int l, int t, int r, int b, int radius, COLORREF fill, COLORREF edge) const;
    int draw_button(Canvas& c, int l, int t, int w, int h, const std::wstring& label, ButtonStyle style,
                    Key key, bool disabled, const UiFont* label_font = nullptr) const;
    bool hot_hover(Key key) const { return hover_ == key && key.valid(); }
    bool hot_pressed(Key key) const { return pressed_ == key && key.valid(); }
    bool card_action_enabled(int app) const;
    RowBtn row_update_button(int app) const;
    void hero_rects(int& pl, int& pt, int& pw, int& ph, bool& p_enabled, bool& has_secondary, int& sl, int& st,
                    int& sw, int& sh, bool& s_enabled, std::wstring& label) const;
    void draw_status_dot(Canvas& c, int l, int cy, COLORREF color) const;
    void draw_glyph_tile(Canvas& c, int l, int t, const wchar_t* glyph) const;
    void draw_glyph_button(Canvas& c, int l, int t, int size, const wchar_t* glyph, Key key);
    std::wstring hero_primary_label(bool& enabled, bool& is_check) const;
    Key find_hot(int x, int y) const;
    Key find_quick_hot(int x, int y) const;
    void invalidate_key_rect(const Key& key);
    void invalidate_quick_key_rect(const Key& key);

    // members
    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    int client_w_ = 960; // logical 96-DPI client size (resizable window)
    int client_h_ = 698;
    HICON icon_big_ = nullptr;
    HICON icon_small_ = nullptr;
    HWND quick_hwnd_ = nullptr;
    HWND splash_hwnd_ = nullptr;
    DWORD startup_tick_ = 0;
    AppIcons icons_;
    Theme theme_;
    SuiteFonts fonts_;
    int dpi_ = 96;
    int monitor_dpi_ = 96;
    Page page_ = Page::Home;
    int page_app_ = 0;
    bool confirm_uninstall_ = false;
    bool confirm_mon_reset_ = false; // inline "Are you sure?" on the Monitor card
    bool confirm_apm_reset_ = false; // inline "Are you sure?" on the LightAPM card
    bool confirm_apo_discard_ = false; // inline "Are you sure?" on the LightAPO card
    bool confirm_cleaner_boost_ = false; // inline "Are you sure?" on the LightCleaner card
    bool start_minimized_ = false;
    bool shutting_down_ = false;

    std::array<AppState, kAppCount> apps_{};
    std::array<bool, kAppCount> auto_silent_tried_{};  // background auto-start attempted this not-running spell
    std::array<int, kAppCount> background_caps_{};     // installed exe background switch caps (1 silent, 2 minimized)
    std::array<bool, kAppCount> silent_running_{};     // running in the Silent-mode background style (tray or invisible)
    std::array<int, kAppCount> minimize_phase_{};      // splash: 1 minimize in place once visible (never shows the window)
    std::array<bool, kAppCount> startup_wait_{};       // splash still waiting for this app
    std::array<bool, kAppCount> splash_apps_{};        // apps listed by the splash progress row
    core::Settings settings_;
    std::vector<Hot> hots_;
    std::vector<Hot> quick_hots_;
    Key hover_;
    Key pressed_;
    int dropdown_open_app_ = -1; // Settings per-app start-mode popup (-1 closed)
    int dropdown_active_ = 0;    // highlighted/checked choice in the open popup
    int settings_focus_app_ = -1; // dropdown row with keyboard focus on Settings
    bool settings_expander_open_ = false; // collapsed by default
    int settings_scroll_ = 0;             // logical px, Settings content offset
    bool settings_scroll_drag_ = false;
    int settings_scroll_drag_offset_ = 0;
    HWND settings_tip_hwnd_ = nullptr;
    int settings_tips_added_ = 0;
    std::array<std::wstring, 4> settings_tip_texts_;
    Key quick_hover_;
    Key quick_pressed_;
    bool mouse_tracking_ = false;
    bool quick_tracking_ = false;
    bool disabled_actions_ = false;

    // standard-view sliders (logical geometry, rebuilt with the hots)
    static constexpr int kSliderCount = 7;
    RECT slider_rect_[kSliderCount]{};
    int slider_max_[kSliderCount]{};
    bool slider_active_[kSliderCount]{};
    int drag_slider_ = -1;
    int drag_value_ = 0;
    // Optimistic value for the slider just released: keeps showing the chosen
    // value until the app's fresh LightLink state reflects it (no snap-back
    // to the old value while the command is being applied).
    int pending_slider_app_ = -1;
    int pending_slider_id_ = -1;
    int pending_slider_value_ = 0;
    ULONGLONG pending_slider_until_ = 0;

    // catalog check
    bool checking_ = false;
    int check_seq_ = 0;

    // LightSuite hub self-update (index kAppCount in the release check)
    core::ReleaseInfo suite_release_;
    bool suite_release_ok_ = false;
    bool suite_release_error_ = false;
    bool suite_checked_ = false;
    std::wstring suite_release_message_;
    std::wstring suite_install_error_;

    // jobs
    bool job_active_ = false;
    bool batch_active_ = false;
    bool batch_updating_ = false;
    int batch_total_ = 0;
    int batch_done_ = 0;
    int job_index_ = -1;
    bool job_was_update_ = false;
    JobType job_type_ = JobType::None;
    std::wstring job_status_;
    int job_percent_ = -1;
    std::vector<int> job_queue_;
    std::thread job_thread_;
    std::atomic<bool> job_cancel_{false};
    std::mutex job_mutex_;
    std::wstring shared_status_;
    int shared_percent_ = -1;
    JobOutcome shared_outcome_;

    // notice
    std::wstring notice_;
    bool notice_error_ = false;
    bool notice_visible_ = false;

    // tray
    NOTIFYICONDATAW nid_{};
    bool tray_added_ = false;
    UINT taskbar_created_msg_ = 0;
    bool tray_click_pending_ = false;
    DWORD tray_last_dblclick_tick_ = 0; // suppress single-click arming after a double-click
    DWORD quick_hidden_tick_ = 0;

    // quick panel
    bool quick_visible_ = false;

    // Suite Dock host lifecycle (separate process; hub never owns dock UI)
    bool dock_enabled_ = false;
    double dock_last_toggle_ms_ = 0.0;
    double dock_last_toggle_save_ms_ = 0.0;
    double dock_last_toggle_sync_ms_ = 0.0;
    double dock_last_toggle_ui_ms_ = 0.0;

    // render perf: skip link polls while dragging (poll_links slows the
    // timer itself while hidden in the tray); app-page controls layout
    // cached by rebuild_hot (paint must not recompute it every frame)
    bool in_size_move_ = false;
    CtrlLayout cached_controls_;
    int cached_controls_app_ = -1;

    // Idle polling: reuse one process/window snapshot across fast ticks,
    // read background LightLink state files less often, and back off while
    // hidden in the tray with no changes.
    std::vector<platform::AppRuntimeState> runtime_cache_;
    DWORD runtime_refresh_tick_ = 0;
    bool runtime_cache_valid_ = false;
    std::array<DWORD, kAppCount> link_next_read_tick_{};
    std::array<bool, kAppCount> link_force_read_{};
    int hidden_idle_ticks_ = 0;
    UINT poll_timer_ms_ = 0;
};
