// Windowless PNG render harness (tests executable only, never built into
// LightSuite.exe): paints the real MainWindow code (unity-included below)
// with fake in-memory state into PNG files. No window is created, no
// install/process/network query runs, and MainWindow's constructor (which
// reads settings/autostart) is never called -- members are placement-new'd
// zeroed and filled with fakes. The only registry reads are load_theme's
// Windows theme/accent (forced light/dark via theme_mode 1/2). This TU maps
// platform::suite_data_dir to a fake path below so paint_settings never
// displays the real %LOCALAPPDATA% path; production path resolution is
// untouched.
// Each variant runs in a child process (self re-exec) so the DirectWrite
// font/layout caches, the Canvas thread cache and icon caches never leak
// across DPI/theme.
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cwchar>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <windows.h>
#include <shellapi.h>
#include <gdiplus.h>

// Harness-only fake data folder + fake platform boundary: rename the
// declaration/use in this TU (main_window.cpp is unity-included here, while
// platform.cpp is a separate linked TU) so paint_settings shows a fixed fake
// path and every platform/LightLink call made by the real handlers/actions
// lands in the in-memory fakes below. Nothing in --render or --flows can
// touch the user's %LOCALAPPDATA%, registry, network, processes or shell.
#define private public
#include "../ui/main_window.h"
#undef private
#include "../ui/dock_art.h"

namespace fakes {
struct App {
    bool installed = false;
    bool running = false;
    bool window_visible = false;
    bool portable = false;
    int caps = 0;
    std::wstring version;
    std::wstring install_dir;
    std::wstring exe_path;
    std::wstring latest_version;
};
struct State {
    std::array<App, static_cast<size_t>(core::AppId::Count)> apps{};
    std::vector<std::wstring> link_sent;     // "key:cmd" or "key:cmd:arg"
    std::vector<std::wstring> shell_opened;  // "open:<path>" / "url:<url>"
    int launch_calls = 0;
    int show_requests = 0;
    int close_calls = 0;
    int terminate_calls = 0;
    int hide_calls = 0;
    int iconify_calls = 0;
    int background_launch_calls = 0;
    int autostart_calls = 0;
    bool autostart_value = false;
    int save_settings_calls = 0;
    core::Settings saved_settings{};
    int runtime_calls = 0;
    int link_reads = 0;
    bool launch_ok = true;
    bool close_ok = true;
    bool autostart_ok = true;
    bool job_ok = true;
    bool job_canceled = false;
    std::wstring job_message;
    int self_update_calls = 0;
    bool suite_all_users = true;
    bool suite_uninstaller = true;
    bool suite_data_ready = true;
    void reset() { *this = State{}; }
};
inline State& state()
{
    static State s;
    return s;
}
} // namespace fakes

int fake_lightlink_read_state(const char* key, LightLinkState* out);
int fake_lightlink_send_command(const char* key, const char* cmd, const char* arg);
BOOL fake_invalidate_rect(HWND hwnd, const RECT* rect, BOOL erase);

namespace platform {
std::wstring fake_render_data_dir();
core::Settings fake_load_settings();
bool fake_autostart_enabled();
InstalledInfo fake_detect_installed(const core::AppInfo& app);
std::vector<AppRuntimeState> fake_apps_runtime_states();
int fake_app_background_caps(const core::AppInfo& app, const InstalledInfo& info);
bool fake_launch_app(const core::AppInfo& app, const InstalledInfo& info);
bool fake_launch_app_background(const core::AppInfo& app, const InstalledInfo& info);
void fake_app_request_show(const core::AppInfo& app);
bool fake_close_app(const core::AppInfo& app);
bool fake_terminate_app(const core::AppInfo& app);
bool fake_app_hide_window(const core::AppInfo& app);
bool fake_app_iconify_window(const core::AppInfo& app);
bool fake_app_window_iconic(const core::AppInfo& app);
bool fake_shell_open(const std::wstring& path);
bool fake_shell_open_url(const std::wstring& url);
bool fake_set_autostart(bool enabled);
bool fake_save_settings(const core::Settings& settings);
bool fake_save_settings_async(const core::Settings& settings);
bool fake_read_release_cache(const std::wstring& repo, int max_age_seconds, std::string& out);
void fake_write_release_cache(const std::wstring& repo, const std::string& json);
bool fake_http_get_text(const std::wstring& url, std::string& out, std::wstring& error);
JobResult fake_install_release(const core::AppInfo& app, const core::ReleaseAsset& asset, JobCallbacks callbacks);
JobResult fake_uninstall_app(const core::AppInfo& app, const InstalledInfo& info, JobCallbacks callbacks);
JobResult fake_install_self_update(const core::ReleaseAsset& asset, JobCallbacks callbacks);
SuiteReadiness fake_inspect_suite_readiness();
} // namespace platform

#define suite_data_dir fake_render_data_dir
#define load_settings fake_load_settings
#define autostart_enabled fake_autostart_enabled
#define detect_installed fake_detect_installed
#define apps_runtime_states fake_apps_runtime_states
#define app_background_caps fake_app_background_caps
#define launch_app fake_launch_app
#define launch_app_background fake_launch_app_background
#define app_request_show fake_app_request_show
#define close_app fake_close_app
#define terminate_app fake_terminate_app
#define app_hide_window fake_app_hide_window
#define app_iconify_window fake_app_iconify_window
#define app_window_iconic fake_app_window_iconic
#define shell_open fake_shell_open
#define shell_open_url fake_shell_open_url
#define set_autostart fake_set_autostart
#define save_settings fake_save_settings
#define save_settings_async fake_save_settings_async
#define read_release_cache fake_read_release_cache
#define write_release_cache fake_write_release_cache
#define http_get_text fake_http_get_text
#define install_release fake_install_release
#define uninstall_app fake_uninstall_app
#define install_self_update fake_install_self_update
#define inspect_suite_readiness fake_inspect_suite_readiness
#define lightlink_read_state fake_lightlink_read_state
#define lightlink_send_command fake_lightlink_send_command
#define InvalidateRect fake_invalidate_rect
#include "../ui/main_window.cpp"
#undef InvalidateRect
#undef suite_data_dir
#undef load_settings
#undef autostart_enabled
#undef detect_installed
#undef apps_runtime_states
#undef app_background_caps
#undef launch_app
#undef launch_app_background
#undef app_request_show
#undef close_app
#undef terminate_app
#undef app_hide_window
#undef app_iconify_window
#undef app_window_iconic
#undef shell_open
#undef shell_open_url
#undef set_autostart
#undef save_settings_async
#undef save_settings
#undef read_release_cache
#undef write_release_cache
#undef http_get_text
#undef install_release
#undef uninstall_app
#undef install_self_update
#undef inspect_suite_readiness
#undef lightlink_read_state
#undef lightlink_send_command

BOOL fake_invalidate_rect(HWND hwnd, const RECT* rect, BOOL erase)
{
    // Windowless harness: there is no HWND to invalidate (never touch the desktop).
    (void)hwnd;
    (void)rect;
    (void)erase;
    return TRUE;
}

bool g_fake_fresh_link = false; // fake fresh LightLink state files (taskmgr + explorer)

int fake_lightlink_read_state(const char* key, LightLinkState* out)
{
    ++fakes::state().link_reads;
    // Windowless harness: never read the user's real LightLink mailbox/state
    // files. Opt-in fake fresh state for the stale-state and Explorer flows.
    if (g_fake_fresh_link && key && out) {
        lightlink_state_clear(out);
        if (std::strcmp(key, "taskmgr") == 0) {
            lightlink_state_set_int(out, "cpu_percent", 55);
        } else if (std::strcmp(key, "explorer") == 0) {
            lightlink_state_set_int(out, "visible", 1);
            lightlink_state_set(out, "folder_name", "Documents");
            lightlink_state_set_int(out, "item_count", 24);
            lightlink_state_set_int(out, "selected_count", 2);
            lightlink_state_set(out, "view", "Details");
            lightlink_state_set_int(out, "dark", 0);
        } else {
            return 0;
        }
        // "updated" is a reserved key (only lightlink_publish writes it), so
        // append it directly to mimic a just-published fresh state file.
        if (out->count < LIGHTLINK_MAX_FIELDS) {
            LightLinkField& f = out->fields[out->count++];
            std::snprintf(f.key, sizeof(f.key), "updated");
            std::snprintf(f.value, sizeof(f.value), "%lld", lightlink_now_ms());
        }
        return 1;
    }
    (void)key;
    (void)out;
    return 0;
}

int fake_lightlink_send_command(const char* key, const char* cmd, const char* arg)
{
    // Narrow command strings are ASCII; widen so the recorded text stays
    // comparable with the expected wide constants in the flows.
    std::wstring k, c, a;
    for (const char* p = key; p && *p; ++p) k.push_back(static_cast<wchar_t>(*p));
    for (const char* p = cmd; p && *p; ++p) c.push_back(static_cast<wchar_t>(*p));
    for (const char* p = arg; p && *p; ++p) a.push_back(static_cast<wchar_t>(*p));
    const std::wstring line = k + L":" + c + (arg && *arg ? L":" + a : L"");
    fakes::state().link_sent.push_back(line);
    return 1;
}

namespace platform {
std::wstring fake_render_data_dir()
{
    return L"C:\\Fake\\LightSuiteRender\\data";
}
core::Settings fake_load_settings() { return core::Settings{}; }
bool fake_autostart_enabled() { return fakes::state().autostart_value; }
InstalledInfo fake_detect_installed(const core::AppInfo& app)
{
    InstalledInfo info;
    const fakes::App& fa = fakes::state().apps[static_cast<size_t>(app.id)];
    info.installed = fa.installed;
    info.portable = fa.portable;
    info.running = fa.running;
    info.version = fa.version;
    info.install_dir = fa.install_dir;
    info.exe_path = fa.exe_path;
    return info;
}
std::vector<AppRuntimeState> fake_apps_runtime_states()
{
    ++fakes::state().runtime_calls;
    std::vector<AppRuntimeState> out(static_cast<size_t>(core::app_count()));
    for (int i = 0; i < core::app_count(); ++i) {
        out[static_cast<size_t>(i)].running = fakes::state().apps[static_cast<size_t>(i)].running;
        out[static_cast<size_t>(i)].window_visible =
            fakes::state().apps[static_cast<size_t>(i)].window_visible;
    }
    return out;
}
int fake_app_background_caps(const core::AppInfo& app, const InstalledInfo&)
{
    return fakes::state().apps[static_cast<size_t>(app.id)].caps;
}
bool fake_launch_app(const core::AppInfo& app, const InstalledInfo&)
{
    fakes::State& s = fakes::state();
    s.launch_calls++;
    if (!s.launch_ok)
        return false;
    s.apps[static_cast<size_t>(app.id)].running = true;
    return true;
}
bool fake_launch_app_background(const core::AppInfo& app, const InstalledInfo&)
{
    fakes::State& s = fakes::state();
    s.background_launch_calls++;
    s.apps[static_cast<size_t>(app.id)].running = true;
    return s.launch_ok;
}
void fake_app_request_show(const core::AppInfo& app)
{
    (void)app;
    fakes::state().show_requests++;
}
bool fake_close_app(const core::AppInfo& app)
{
    fakes::State& s = fakes::state();
    s.close_calls++;
    if (!s.close_ok)
        return false;
    s.apps[static_cast<size_t>(app.id)].window_visible = false;
    return true;
}
bool fake_terminate_app(const core::AppInfo& app)
{
    fakes::State& s = fakes::state();
    s.terminate_calls++;
    s.apps[static_cast<size_t>(app.id)].running = false;
    s.apps[static_cast<size_t>(app.id)].window_visible = false;
    return true;
}
bool fake_app_hide_window(const core::AppInfo& app)
{
    fakes::State& s = fakes::state();
    s.hide_calls++;
    s.apps[static_cast<size_t>(app.id)].window_visible = false;
    return true;
}
bool fake_app_iconify_window(const core::AppInfo& app)
{
    fakes::state().iconify_calls++;
    (void)app;
    return true;
}
bool fake_app_window_iconic(const core::AppInfo&) { return false; }
bool fake_shell_open(const std::wstring& path)
{
    fakes::state().shell_opened.push_back(L"open:" + path);
    return true;
}
bool fake_shell_open_url(const std::wstring& url)
{
    fakes::state().shell_opened.push_back(L"url:" + url);
    return true;
}
bool fake_set_autostart(bool enabled)
{
    fakes::State& s = fakes::state();
    s.autostart_calls++;
    if (!s.autostart_ok)
        return false; // injected failure: Run value left unchanged
    s.autostart_value = enabled;
    return true; // prod behavior under fake state: Run key is never touched
}
bool fake_save_settings(const core::Settings& settings)
{
    fakes::State& s = fakes::state();
    s.save_settings_calls++;
    s.saved_settings = settings;
    return true;
}
bool fake_save_settings_async(const core::Settings& settings)
{
    // Windowless harness: record the enqueue synchronously so flows can
    // assert persistence without a real background writer thread.
    return fake_save_settings(settings);
}
bool fake_read_release_cache(const std::wstring& repo, int max_age_seconds, std::string& out)
{
    (void)repo;
    (void)max_age_seconds;
    out.clear();
    return false;
}
void fake_write_release_cache(const std::wstring& repo, const std::string& json)
{
    (void)repo;
    (void)json;
}
bool fake_http_get_text(const std::wstring& url, std::string& out, std::wstring& error)
{
    (void)url;
    out.clear();
    error = L"Fake network disabled in harness.";
    return false;
}
JobResult fake_install_release(const core::AppInfo& app, const core::ReleaseAsset& asset,
                               JobCallbacks callbacks)
{
    JobResult r;
    fakes::State& s = fakes::state();
    if (callbacks.progress)
        callbacks.progress(L"Downloading " + asset.name, 42);
    if (!s.job_ok) {
        r.ok = false;
        r.canceled = s.job_canceled;
        r.message = s.job_message.empty() ? L"Fake job failed." : s.job_message;
        return r;
    }
    fakes::App& fa = s.apps[static_cast<size_t>(app.id)];
    fa.installed = true;
    if (!fa.latest_version.empty())
        fa.version = fa.latest_version;
    r.ok = true;
    return r;
}
JobResult fake_uninstall_app(const core::AppInfo& app, const InstalledInfo& info,
                             JobCallbacks callbacks)
{
    (void)info;
    JobResult r;
    fakes::State& s = fakes::state();
    if (callbacks.progress)
        callbacks.progress(L"Uninstalling " + std::wstring(app.name) + L"...", -1);
    if (!s.job_ok) {
        r.ok = false;
        r.message = s.job_message.empty() ? L"Fake uninstall failed." : s.job_message;
        return r;
    }
    fakes::App& fa = s.apps[static_cast<size_t>(app.id)];
    fa = fakes::App{};
    r.ok = true;
    return r;
}
JobResult fake_install_self_update(const core::ReleaseAsset& asset, JobCallbacks callbacks)
{
    JobResult r;
    fakes::State& s = fakes::state();
    s.self_update_calls++;
    if (callbacks.progress) {
        callbacks.progress(L"Downloading " + asset.name, 55);
        callbacks.progress(L"Verifying " + asset.name, -1);
        callbacks.progress(L"Installing LightSuite update", -1);
    }
    if (!s.job_ok) {
        r.ok = false;
        r.canceled = s.job_canceled;
        r.message = s.job_message.empty() ? L"Fake update failed." : s.job_message;
        return r;
    }
    r.ok = true;
    return r;
}
SuiteReadiness fake_inspect_suite_readiness()
{
    SuiteReadiness r;
    const fakes::State& s = fakes::state();
    r.installed_for_all_users = s.suite_all_users;
    r.uninstaller_present = s.suite_uninstaller;
    r.data_dir_exists = s.suite_data_ready;
    r.version = LIGHTSUITE_VERSION_WIDE;
    r.exe_dir = r.installed_for_all_users ? L"C:\\Program Files\\LightSuite"
                                          : L"C:\\Fake\\LightSuiteRender\\portable";
    r.data_dir = L"C:\\Fake\\LightSuiteRender\\data";
    return r;
}
} // namespace platform

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <unordered_set>

namespace {

struct ScreenCase {
    const wchar_t* screen;
    const wchar_t* name;
};

alignas(MainWindow) unsigned char g_storage[sizeof(MainWindow)];
MainWindow* g_win = nullptr;
const wchar_t* g_dock_case = L"1080";
int g_render_client_w = 0;
int g_render_client_h = 0;
ULONG_PTR g_gdiplus_token = 0;

template <typename T>
void place_new(T* p)
{
    new (p) T();
}

void set_installed(int idx, const wchar_t* version, bool running, bool window_visible)
{
    auto& st = g_win->apps_[static_cast<size_t>(idx)];
    st.installed.installed = true;
    st.installed.portable = false;
    st.installed.running = running;
    st.installed.version = version;
    st.installed.install_dir = std::wstring(L"C:\\Fake\\LightSuiteRender\\") + core::app_at(idx).name;
    st.installed.exe_path = st.installed.install_dir + L"\\" + core::app_at(idx).exe_name;
    st.window_visible = window_visible;
}

void set_release(int idx, const wchar_t* installed_ver, const wchar_t* latest_ver, long long asset_size)
{
    auto& st = g_win->apps_[static_cast<size_t>(idx)];
    st.release_ok = true;
    st.release_error = false;
    st.release.tag = std::wstring(L"v") + latest_ver;
    st.release.valid = true;
    core::parse_version(latest_ver, st.release.version);
    core::ReleaseAsset asset;
    asset.name = std::wstring(core::app_at(idx).name) + L"-v" + latest_ver + L"-win64-setup.exe";
    asset.url = L"https://example.invalid/fake";
    asset.size = asset_size;
    st.release.assets.clear();
    st.release.assets.push_back(asset);
    fakes::state().apps[static_cast<size_t>(idx)].latest_version = latest_ver;
    (void)installed_ver;
}

void set_suite_release(const wchar_t* latest_ver)
{
    auto& w = *g_win;
    w.suite_release_ = core::ReleaseInfo{};
    w.suite_release_.tag = std::wstring(L"v") + latest_ver;
    w.suite_release_.valid = true;
    core::parse_version(latest_ver, w.suite_release_.version);
    core::ReleaseAsset asset;
    asset.name = std::wstring(L"LightSuite-v") + latest_ver + L"-win64-setup.exe";
    asset.url = std::wstring(L"https://github.com/LightSuite/LightSuite/releases/download/v") + latest_ver +
                L"/LightSuite-v" + latest_ver + L"-win64-setup.exe";
    asset.size = 6400000;
    w.suite_release_.assets.push_back(asset);
    w.suite_release_ok_ = true;
    w.suite_release_error_ = false;
    w.suite_checked_ = true;
}

void link_begin(int idx)
{
    auto& st = g_win->apps_[static_cast<size_t>(idx)];
    st.link.linked = true;
    lightlink_state_clear(&st.link.state);
}

void link_int(int idx, const char* key, long long value)
{
    lightlink_state_set_int(&g_win->apps_[static_cast<size_t>(idx)].link.state, key, value);
}

void link_str(int idx, const char* key, const char* value)
{
    lightlink_state_set(&g_win->apps_[static_cast<size_t>(idx)].link.state, key, value);
}

void reset_state()
{
    auto& w = *g_win;
    g_fake_fresh_link = false;
    for (auto& app : w.apps_)
        app = MainWindow::AppState{};
    w.page_ = MainWindow::Page::Home;
    w.page_app_ = 0;
    w.confirm_uninstall_ = false;
    w.confirm_mon_reset_ = false;
    w.confirm_apm_reset_ = false;
    w.confirm_apo_discard_ = false;
    w.confirm_cleaner_boost_ = false;
    w.checking_ = false;
    w.job_active_ = false;
    w.batch_active_ = false;
    w.job_type_ = MainWindow::JobType::None;
    w.job_status_.clear();
    w.job_percent_ = -1;
    w.job_cancel_.store(false);
    w.notice_.clear();
    w.notice_error_ = false;
    w.notice_visible_ = false;
    w.settings_ = core::Settings{};
    w.settings_.start_with_windows = true;
    w.settings_.check_updates_on_start = false;
    w.settings_.start_mode = core::StartMode::Minimized;
    w.settings_.app_start_mode[0] = -1; // Auto
    w.settings_.app_start_mode[1] = 0;  // Silent
    w.settings_.app_start_mode[2] = 1;  // Minimized
    w.settings_.app_start_mode[3] = 2;  // Off
    w.settings_.app_start_mode[4] = -1; // Auto
    w.settings_.app_start_mode[5] = -1; // Auto
    w.settings_.app_start_mode[6] = -1; // Auto
    w.settings_.app_start_mode[7] = -1; // Auto
    w.splash_apps_.fill(false);
    w.startup_wait_.fill(false);
    w.hover_ = MainWindow::Key{};
    w.pressed_ = MainWindow::Key{};
    w.dropdown_open_app_ = -1;
    w.dropdown_active_ = 0;
    w.settings_focus_app_ = -1;
    w.settings_expander_open_ = false;
    w.settings_scroll_ = 0;
    w.settings_scroll_drag_ = false;
    w.settings_scroll_drag_offset_ = 0;
    w.settings_tip_hwnd_ = nullptr;
    w.settings_tips_added_ = 0;
    w.quick_hover_ = MainWindow::Key{};
    w.quick_pressed_ = MainWindow::Key{};
    w.drag_slider_ = -1;
    w.cached_controls_app_ = -1;
    w.cached_controls_ = MainWindow::CtrlLayout{};
    w.quick_visible_ = false;
    w.tray_click_pending_ = false;
    w.tray_last_dblclick_tick_ = 0;
    w.job_index_ = -1;
    w.job_was_update_ = false;
    w.suite_release_ = core::ReleaseInfo{};
    w.suite_release_ok_ = false;
    w.suite_release_error_ = false;
    w.suite_checked_ = false;
    w.suite_release_message_.clear();
    w.suite_install_error_.clear();
    w.job_queue_.clear();
    w.batch_updating_ = false;
    w.batch_total_ = 0;
    w.batch_done_ = 0;
    w.auto_silent_tried_.fill(false);
    w.background_caps_.fill(0);
    w.silent_running_.fill(false);
    w.minimize_phase_.fill(0);
    w.pressed_ = MainWindow::Key{};
    w.in_size_move_ = false;
    w.runtime_cache_.clear();
    w.runtime_cache_valid_ = false;
    w.runtime_refresh_tick_ = 0;
    w.link_next_read_tick_.fill(0);
    w.link_force_read_.fill(false);
    w.hidden_idle_ticks_ = 0;
    w.poll_timer_ms_ = 0;
    w.dock_enabled_ = false;
    w.dock_last_toggle_ms_ = 0.0;
    w.dock_last_toggle_save_ms_ = 0.0;
    w.dock_last_toggle_sync_ms_ = 0.0;
    w.dock_last_toggle_ui_ms_ = 0.0;
}

// Suite Dock render cases: physical monitor/taskbar environments mirroring
// the measured Windows 11 taskbar slot at each resolution class.
core::DockEnv dock_render_env(const wchar_t* name, int ui_dpi)
{
    core::DockEnv env;
    env.enabled = true;
    env.taskbar_edge = 0;
    env.taskbar_valid = true;
    env.dock_count = core::kDockDefaultDockCount;
    const bool overflow_case = wcscmp(name, L"overflow") == 0 ||
                               wcscmp(name, L"overflow-open") == 0 ||
                               wcscmp(name, L"drag-folder") == 0;
    if (overflow_case)
        env.dock_count = 4; // keep 5 hidden apps to render the folder popup/badge
    if (wcscmp(name, L"1080") == 0 || wcscmp(name, L"no-background") == 0 ||
        wcscmp(name, L"drag") == 0 || wcscmp(name, L"drag-folder") == 0 ||
        wcscmp(name, L"subtle") == 0 || wcscmp(name, L"solid") == 0 ||
        wcscmp(name, L"overflow") == 0 || wcscmp(name, L"overflow-open") == 0 ||
        wcscmp(name, L"six") == 0 || wcscmp(name, L"hover-reset") == 0 ||
        wcscmp(name, L"few-icons") == 0 || wcscmp(name, L"many-icons") == 0 ||
        wcscmp(name, L"floating") == 0 || wcscmp(name, L"floating-mode") == 0) {
        const int dpi = ui_dpi; // 96 in the lean render, 144 in the full matrix
        const double sc = dpi / 96.0;
        const int tb_h = static_cast<int>(std::lround(48 * sc));
        env.dpi = dpi;
        env.icon_metric = static_cast<int>(std::lround(24 * sc));
        env.monitor = core::DockRect{ 0, 0, 1920, 1080 };
        env.taskbar = core::DockRect{ 0, 1080 - tb_h, 1920, 1080 };
        env.work = core::DockRect{ 0, 0, 1920, 1080 - tb_h };
        env.widgets_measured = true;
        env.widgets_right = static_cast<int>(std::lround(220 * sc));
        env.center_left = static_cast<int>(std::lround(760 * sc));
        if (wcscmp(name, L"six") == 0)
            env.dock_count = core::kDockMaxVisible;
        if (wcscmp(name, L"many-icons") == 0)
            env.center_left = static_cast<int>(std::lround(430 * sc));
        if (wcscmp(name, L"floating") == 0)
            env.center_left = static_cast<int>(std::lround(300 * sc));
        if (wcscmp(name, L"floating-mode") == 0)
            env.dock_mode = static_cast<int>(core::DockMode::Floating);
    } else if (wcscmp(name, L"2k") == 0) {
        env.dpi = 96;
        env.icon_metric = 24;
        env.monitor = core::DockRect{ 0, 0, 2560, 1440 };
        env.taskbar = core::DockRect{ 0, 1392, 2560, 1440 };
        env.work = core::DockRect{ 0, 0, 2560, 1392 };
        env.widgets_measured = true;
        env.widgets_right = 220;
        env.center_left = 1080;
    } else if (wcscmp(name, L"4k") == 0) {
        const int dpi = ui_dpi * 2; // 200% scaling on a 4K panel (192 dpi)
        const double sc = dpi / 96.0;
        const int tb_h = static_cast<int>(std::lround(48 * sc));
        env.dpi = dpi;
        env.icon_metric = static_cast<int>(std::lround(24 * sc));
        env.monitor = core::DockRect{ 0, 0, 3840, 2160 };
        env.taskbar = core::DockRect{ 0, 2160 - tb_h, 3840, 2160 };
        env.work = core::DockRect{ 0, 0, 3840, 2160 - tb_h };
        env.widgets_measured = true;
        env.widgets_right = static_cast<int>(std::lround(220 * sc));
        env.center_left = static_cast<int>(std::lround(760 * sc));
    } else { // notebook: 1366x768 @ 150% -> adaptive 3 visible icons + overflow folder
        env.dpi = 144;
        env.icon_metric = 36;
        env.monitor = core::DockRect{ 0, 0, 1366, 768 };
        env.taskbar = core::DockRect{ 0, 696, 1366, 768 };
        env.work = core::DockRect{ 0, 0, 1366, 696 };
        env.widgets_measured = true;
        env.widgets_right = 255;
        env.center_left = 533;
    }
    return env;
}

DockPaintState dock_render_state(const wchar_t* name, int ui_dpi)
{
    DockPaintState st;
    st.layout = core::compute_dock_layout(dock_render_env(name, ui_dpi));
    const core::DockArrangement arr = core::dock_default_arrangement();
    const int visible = st.layout.visible_count;
    const int overflow_count = core::kDockItemCount - visible;
    auto fill_item = [](DockPaintItem& pi, int item) {
        if (item == 0) {
            pi.resource_id = AppIcons::kSuite;
            pi.installed = true;
            pi.running = false;
        } else {
            const int app = item - 1;
            const auto& a = g_win->apps_[static_cast<size_t>(app)];
            pi.resource_id = AppIcons::app_resource(app);
            pi.installed = a.installed.installed;
            pi.running = a.installed.running;
            pi.window_visible = a.window_visible;
        }
    };
    for (int slot = 0; slot < visible; ++slot)
        fill_item(st.items[slot], arr.order[static_cast<size_t>(slot)]);
    for (int i = 0; i < overflow_count; ++i)
        fill_item(st.overflow_items[i], arr.order[static_cast<size_t>(visible + i)]);
    st.overflow_count = overflow_count;
    st.background = 0; // default: transparent over the taskbar
    if (wcscmp(name, L"subtle") == 0)
        st.background = 1;
    else if (wcscmp(name, L"solid") == 0)
        st.background = 2;
    if (wcscmp(name, L"overflow") == 0) {
        st.folder_open = true;
        st.overflow_t = 0.55; // mid upward-slide/fade animation frame
        st.hover_overflow = 1;
    } else if (wcscmp(name, L"overflow-open") == 0) {
        st.folder_open = true;
        st.overflow_t = 1.0;
        st.hover_overflow = 1;
    } else if (wcscmp(name, L"drag") == 0) {
        st.dragging = true;
        st.drag_slot = 2; // drop target highlight between icons
        st.drag_ghost = true;
        st.drag_ghost_item = st.items[1];
    } else if (wcscmp(name, L"drag-folder") == 0) {
        // Dragging an overflow item downward onto dock slot 2: live ghost +
        // exact insertion slot highlight while the popup stays open.
        st.dragging = true;
        st.drag_slot = 2;
        st.folder_open = true;
        st.overflow_t = 1.0;
        st.overflow_count = overflow_count;
        st.drag_ghost = true;
        st.drag_ghost_item = st.overflow_items[0];
        st.drag_ghost_x = 0;
        st.drag_ghost_y = 0;
    } else if (wcscmp(name, L"hover-reset") == 0) {
        st.hover_slot = -1; // post-context-menu hover reset frame (no magnification)
        st.hover_t = 0.0;
    } else if (wcscmp(name, L"notebook") != 0) {
        st.hover_slot = 1; // dock hover magnification (1.3x ease-out)
        st.hover_t = 1.0;
    }
    st.paint_rect = core::dock_paint_rect(
        st.layout, st.overflow_t > 0.0 ? st.overflow_count : 0, st.overflow_t);
    if (st.dragging && st.drag_ghost) {
        const int ox = st.layout.window.left - st.paint_rect.left;
        const int oy = st.layout.window.top - st.paint_rect.top;
        if (wcscmp(name, L"drag-folder") == 0) {
            st.drag_ghost_x = ox + st.layout.slot_x[2] + st.layout.sizes.icon / 2 + 6;
            st.drag_ghost_y = oy + st.layout.height - 8;
        } else {
            st.drag_ghost_x = ox + st.layout.slot_x[2] + st.layout.sizes.icon / 2 + 6;
            st.drag_ghost_y = oy + st.layout.height - 8;
        }
    }
    return st;
}

void fake_install(int idx, const wchar_t* version, bool running, bool window_visible, int caps = 2);

void base_mixed()
{
    // APM installed+running (window open), APO installed idle with an update,
    // Monitor installed+running hidden, Music/Cleaner not installed (releases ready).
    set_installed(0, L"1.4.2", true, true);
    fake_install(0, L"1.4.2", true, true);
    set_installed(1, L"2.0.1", false, false);
    fake_install(1, L"2.0.1", false, false);
    set_installed(2, L"0.9.0", true, false);
    fake_install(2, L"0.9.0", true, false);
    set_release(0, L"1.4.2", L"1.4.2", 4200000);
    set_release(1, L"2.0.1", L"2.1.0", 9800000);
    set_release(2, L"0.9.0", L"0.9.0", 3100000);
    set_release(3, L"", L"1.7.3", 5600000);
    set_release(4, L"", L"0.4.0", 2900000);
    set_release(5, L"", L"1.2.1", 3800000);
    set_release(6, L"", L"0.1.8", 3500000);
    set_release(7, L"", L"0.2.1", 4300000);
}

bool apply_case(const wchar_t* screen, const wchar_t* name)
{
    reset_state();
    auto& w = *g_win;

    auto set_resize = [&](int width, int height) {
        w.client_w_ = width;
        w.client_h_ = height;
        g_render_client_w = width;
        g_render_client_h = height;
    };
    if (wcscmp(screen, L"home") == 0) {
        if (wcscmp(name, L"small") == 0) {
            set_resize(800, 640);
            base_mixed();
        } else if (wcscmp(name, L"laptop") == 0) {
            set_resize(1366, 768);
            base_mixed();
        } else if (wcscmp(name, L"fhd") == 0) {
            set_resize(1600, 900);
            base_mixed();
        } else if (wcscmp(name, L"large") == 0) {
            set_resize(1920, 1080);
            base_mixed();
        } else if (wcscmp(name, L"normal") == 0) {
            base_mixed();
        } else if (wcscmp(name, L"empty") == 0) {
            // Nothing installed, no release data: hero offers "Retry check".
        } else if (wcscmp(name, L"updates") == 0) {
            for (int i = 0; i < static_cast<int>(core::AppId::Count); ++i) {
                set_installed(i, L"1.0.0", i == 0, i == 0);
                set_release(i, L"1.0.0", i < 2 ? L"1.1.0" : L"1.0.0", 5000000);
            }
        } else if (wcscmp(name, L"checking") == 0) {
            set_installed(0, L"1.4.2", true, false);
            w.checking_ = true;
        } else if (wcscmp(name, L"progress") == 0) {
            base_mixed();
            w.job_active_ = true;
            w.job_type_ = MainWindow::JobType::Install;
            w.job_status_ = L"Downloading LightCleaner v0.4.0...";
            w.job_percent_ = 42;
        } else if (wcscmp(name, L"progress-extreme") == 0) {
            base_mixed();
            w.job_active_ = true;
            w.job_type_ = MainWindow::JobType::Install;
            w.job_status_ = L"Downloading LightAPO v2.1.0...";
            w.job_percent_ = 100;
        } else if (wcscmp(name, L"progress-indeterminate") == 0) {
            base_mixed();
            w.job_active_ = true;
            w.job_type_ = MainWindow::JobType::Uninstall;
            w.job_status_ = L"Uninstalling LightAPO...";
            w.job_percent_ = -1;
        } else if (wcscmp(name, L"error") == 0) {
            base_mixed();
            w.notice_ = L"Could not check for updates. Check your connection and try again.";
            w.notice_error_ = true;
            w.notice_visible_ = true;
        } else if (wcscmp(name, L"long") == 0) {
            set_installed(0, L"12.345.6789", true, true);
            set_release(0, L"12.345.6789", L"13.0.0", 123456789);
            set_installed(1, L"2026.12.27.1", false, false);
            set_release(1, L"2026.12.27.1", L"2027.1.1.9999", 987654321);
            set_release(2, L"", L"0.9.0", 3100000);
            w.notice_ = L"Installed LightAPM v12.345.6789 and updated LightAPO successfully.";
            w.notice_error_ = false;
            w.notice_visible_ = true;
        } else {
            return false;
        }
        w.recompute_update_flags();
        w.rebuild_hot();
        return true;
    }

    if (wcscmp(screen, L"app") == 0) {
        if (wcscmp(name, L"small") == 0 || wcscmp(name, L"large") == 0) {
            set_resize(wcscmp(name, L"small") == 0 ? 800 : 1600,
                       wcscmp(name, L"small") == 0 ? 640 : 900);
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 0;
            set_installed(0, L"1.4.2", true, true);
            set_release(0, L"1.4.2", L"1.4.2", 4200000);
            link_begin(0);
            link_int(0, "apm", 8421);
            link_int(0, "session", 1);
            link_int(0, "paused", 0);
            link_int(0, "overlay", 1);
            link_int(0, "cpu_temp_deci", 575);
            link_int(0, "gpu_temp_deci", -1);
            link_int(0, "sensor_state", 1);
            link_int(0, "elevated", 0);
        } else if (wcscmp(name, L"apm-linked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 0;
            set_installed(0, L"1.4.2", true, true);
            set_release(0, L"1.4.2", L"1.4.2", 4200000);
            link_begin(0);
            link_int(0, "apm", 8421);
            link_int(0, "session", 1);
            link_int(0, "paused", 0);
            link_int(0, "overlay", 1);
            link_int(0, "session_seconds", 754);
            link_int(0, "keys", 12345);
            link_int(0, "clicks", 6789);
            link_int(0, "cpu_temp_deci", 575);
            link_int(0, "gpu_temp_deci", -1);
            link_int(0, "sensor_state", 1);
            link_int(0, "elevated", 0);
        } else if (wcscmp(name, L"apo-linked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 1;
            set_installed(1, L"2.0.1", true, true);
            set_release(1, L"2.0.1", L"2.1.0", 9800000);
            link_begin(1);
            link_int(1, "enabled", 1);
            link_str(1, "preset", "Gaming");
            link_int(1, "preset_count", 4);
            link_int(1, "preset_index", 1);
            link_int(1, "dirty", 1);
            link_int(1, "auto_clip", 1);
            link_int(1, "recording", 1);
            link_int(1, "recording_paused", 1);
            link_int(1, "preamp_x100", -625);
            link_int(1, "bass_gain_x100", 1250);
            link_int(1, "bass_freq", 80);
        } else if (wcscmp(name, L"monitor-linked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 2;
            set_installed(2, L"0.9.0", true, false);
            set_release(2, L"0.9.0", L"0.9.0", 3100000);
            link_begin(2);
            link_str(2, "monitor", "DELL U2724DE (DisplayPort)");
            link_int(2, "brightness", 0);   // extreme low
            link_int(2, "contrast", 100);   // extreme high
        } else if (wcscmp(name, L"music-linked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 3;
            set_installed(3, L"1.7.3", true, true);
            set_release(3, L"1.7.3", L"1.7.3", 5600000);
            link_begin(3);
            link_int(3, "playing", 1);
            link_int(3, "paused", 0);
            link_str(3, "track", "A Very Long Track Title That Far Exceeds The Now Playing Card Width 2026");
            link_str(3, "artist", "Fake Artist With A Long Name For Ellipsis Testing Purposes");
            link_int(3, "position", 3723);
            link_int(3, "duration", 7541);
            link_int(3, "volume", 65);
            link_int(3, "log_volume", 1);
            link_int(3, "replaygain_enabled", 0);
        } else if (wcscmp(name, L"cleaner-linked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 4;
            set_installed(4, L"0.4.0", true, false);
            set_release(4, L"0.4.0", L"0.4.0", 2900000);
            link_begin(4);
            link_int(4, "busy", 0);
            link_str(4, "status", "Ready");
            link_int(4, "boost_mem_pct", 87);
            link_int(4, "boost_temp_bytes", 4294967296LL);
        } else if (wcscmp(name, L"taskmgr-linked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 5;
            set_installed(5, L"1.2.0", true, false);
            set_release(5, L"1.2.0", L"1.2.1", 3800000);
            link_begin(5);
            link_int(5, "cpu_percent", 37);
            link_int(5, "mem_percent", 62);
            link_str(5, "top_process", "LightTaskMgr.exe");
            link_int(5, "top_process_cpu", 14);
            link_int(5, "uptime_ms", 11220000LL);
            link_int(5, "process_count", 214);
        } else if (wcscmp(name, L"taskmgr-unlinked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 5;
            set_installed(5, L"1.2.0", true, false);
            set_release(5, L"1.2.0", L"1.2.1", 3800000);
        } else if (wcscmp(name, L"explorer-linked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 6;
            set_installed(6, L"0.1.5", true, true);
            set_release(6, L"0.1.5", L"0.1.8", 3500000);
            link_begin(6);
            link_int(6, "visible", 1);
            link_str(6, "folder_name", "Documents");
            link_int(6, "item_count", 24);
            link_int(6, "selected_count", 2);
            link_str(6, "view", "Details");
            link_int(6, "dark", 0);
        } else if (wcscmp(name, L"explorer-unlinked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 6;
            set_installed(6, L"0.1.5", true, false);
            set_release(6, L"0.1.5", L"0.1.8", 3500000);
        } else if (wcscmp(name, L"compressor") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 7;
            set_installed(7, L"0.2.1", true, false);
            set_release(7, L"0.2.1", L"0.2.1", 4300000);
        } else if (wcscmp(name, L"notinstalled") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 2;
            set_release(2, L"", L"0.9.0", 3100000);
        } else if (wcscmp(name, L"confirm-uninstall") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 1;
            set_installed(1, L"2.0.1", false, false);
            set_release(1, L"2.0.1", L"2.0.1", 9800000);
            w.confirm_uninstall_ = true;
        } else if (wcscmp(name, L"error") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 0;
            set_installed(0, L"1.4.2", false, false);
            // release_ok stays false and checking_ false: "Could not check" + Retry.
            w.apps_[0].release_error = true;
            w.apps_[0].release_message = L"Fake network error";
        } else if (wcscmp(name, L"long") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 1;
            set_installed(1, L"2026.12.27.1", true, false);
            w.apps_[1].installed.install_dir =
                L"C:\\Fake\\A Very Long Installation Directory Name That Exceeds The Row Width\\LightAPO";
            set_release(1, L"2026.12.27.1", L"2027.1.1.9999", 987654321);
        } else if (wcscmp(name, L"confirm-reset") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 2;
            set_installed(2, L"0.9.0", true, false);
            set_release(2, L"0.9.0", L"0.9.0", 3100000);
            link_begin(2);
            link_str(2, "monitor", "DELL U2724DE");
            link_int(2, "brightness", 46);
            link_int(2, "contrast", 50);
            w.confirm_mon_reset_ = true;
        } else if (wcscmp(name, L"confirm-apm-reset") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 0;
            set_installed(0, L"1.4.2", true, true);
            set_release(0, L"1.4.2", L"1.4.2", 4200000);
            link_begin(0);
            link_int(0, "apm", 8421);
            link_int(0, "session", 1);
            link_int(0, "overlay", 1);
            link_int(0, "session_seconds", 754);
            link_int(0, "keys", 12345);
            link_int(0, "clicks", 6789);
            link_int(0, "cpu_temp_deci", 575);
            link_int(0, "gpu_temp_deci", -1);
            link_int(0, "sensor_state", 1);
            link_int(0, "elevated", 0);
            w.confirm_apm_reset_ = true;
        } else if (wcscmp(name, L"apm-install-pill") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 0;
            set_installed(0, L"1.4.2", true, false);
            set_release(0, L"1.4.2", L"1.4.2", 4200000);
            link_begin(0);
            link_int(0, "apm", 0);
            link_int(0, "session", 0);
            link_int(0, "overlay", 0);
            link_int(0, "keys", 0);
            link_int(0, "clicks", 0);
            link_int(0, "cpu_temp_deci", -1);
            link_int(0, "gpu_temp_deci", -1);
            link_int(0, "sensor_state", 3);
            link_int(0, "elevated", 0);
        } else if (wcscmp(name, L"confirm-apo-discard") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 1;
            set_installed(1, L"2.0.1", true, true);
            set_release(1, L"2.0.1", L"2.1.0", 9800000);
            link_begin(1);
            link_int(1, "enabled", 1);
            link_str(1, "preset", "Gaming");
            link_int(1, "preset_count", 4);
            link_int(1, "preset_index", 1);
            link_int(1, "dirty", 1);
            link_int(1, "auto_clip", 1);
            link_int(1, "recording", 0);
            link_int(1, "recording_paused", 0);
            link_int(1, "preamp_x100", -625);
            link_int(1, "bass_gain_x100", 1250);
            link_int(1, "bass_freq", 80);
            w.confirm_apo_discard_ = true;
        } else if (wcscmp(name, L"apo-unlinked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 1;
            set_installed(1, L"2.0.1", true, false);
            set_release(1, L"2.0.1", L"2.1.0", 9800000);
        } else if (wcscmp(name, L"confirm-cleaner-boost") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 4;
            set_installed(4, L"0.4.0", true, false);
            set_release(4, L"0.4.0", L"0.4.0", 2900000);
            link_begin(4);
            link_int(4, "busy", 0);
            link_str(4, "status", "Ready");
            link_int(4, "boost_mem_pct", 87);
            link_int(4, "boost_temp_bytes", 4294967296LL);
            w.confirm_cleaner_boost_ = true;
        } else if (wcscmp(name, L"cleaner-busy") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 4;
            set_installed(4, L"0.4.0", true, false);
            set_release(4, L"0.4.0", L"0.4.0", 2900000);
            link_begin(4);
            link_int(4, "busy", 1);
            link_str(4, "status", "Cleaning temporary files...");
            link_int(4, "boost_mem_pct", 87);
            link_int(4, "boost_temp_bytes", 4294967296LL);
        } else if (wcscmp(name, L"music-unlinked") == 0) {
            w.page_ = MainWindow::Page::App;
            w.page_app_ = 3;
            set_installed(3, L"1.7.3", true, false);
            set_release(3, L"1.7.3", L"1.7.3", 5600000);
        } else {
            return false;
        }
        w.recompute_update_flags();
        w.rebuild_hot();
        return true;
    }

    if (wcscmp(screen, L"settings") == 0) {
        if (wcscmp(name, L"small") == 0 || wcscmp(name, L"large") == 0) {
            set_resize(wcscmp(name, L"small") == 0 ? 800 : 1600,
                       wcscmp(name, L"small") == 0 ? 640 : 900);
            w.page_ = MainWindow::Page::Settings;
            base_mixed();
            set_suite_release(LIGHTSUITE_VERSION_WIDE);
        } else if (wcscmp(name, L"normal") == 0) {
            w.page_ = MainWindow::Page::Settings;
            base_mixed();
            set_suite_release(LIGHTSUITE_VERSION_WIDE);
        } else if (wcscmp(name, L"update") == 0) {
            w.page_ = MainWindow::Page::Settings;
            base_mixed();
            set_suite_release(L"9.9.9");
        } else if (wcscmp(name, L"portable") == 0) {
            w.page_ = MainWindow::Page::Settings;
            base_mixed();
            fakes::state().suite_all_users = false;
            fakes::state().suite_data_ready = false;
            set_suite_release(LIGHTSUITE_VERSION_WIDE);
        } else if (wcscmp(name, L"mode-menu") == 0) {
            w.page_ = MainWindow::Page::Settings;
            base_mixed();
            set_suite_release(LIGHTSUITE_VERSION_WIDE);
            w.settings_expander_open_ = true;
            w.dropdown_open_app_ = 0;
            w.dropdown_active_ = 0;
            w.settings_focus_app_ = 0;
        } else {
            return false;
        }
        w.recompute_update_flags();
        w.rebuild_hot();
        return true;
    }

    if (wcscmp(screen, L"quick") == 0) {
        if (wcscmp(name, L"normal") == 0) {
            base_mixed();
        } else if (wcscmp(name, L"progress") == 0) {
            base_mixed();
            w.job_active_ = true;
            w.job_type_ = MainWindow::JobType::Install;
            w.job_status_ = L"Downloading LightCleaner v0.4.0...";
            w.job_percent_ = 100;
        } else if (wcscmp(name, L"empty") == 0) {
            // Nothing installed, no releases: header refresh glyph only.
        } else {
            return false;
        }
        w.recompute_update_flags();
        return true;
    }

    if (wcscmp(screen, L"splash") == 0) {
        if (wcscmp(name, L"normal") != 0)
            return false;
        w.splash_apps_ = { true, true, true, false, false, false };
        w.startup_wait_ = { false, true, false, false, false, false };
        return true;
    }

    if (wcscmp(screen, L"dock") == 0) {
        if (wcscmp(name, L"1080") != 0 && wcscmp(name, L"no-background") != 0 &&
            wcscmp(name, L"2k") != 0 && wcscmp(name, L"4k") != 0 &&
            wcscmp(name, L"notebook") != 0 && wcscmp(name, L"overflow") != 0 &&
            wcscmp(name, L"overflow-open") != 0 && wcscmp(name, L"drag") != 0 &&
            wcscmp(name, L"drag-folder") != 0 && wcscmp(name, L"subtle") != 0 &&
            wcscmp(name, L"solid") != 0 && wcscmp(name, L"six") != 0 &&
            wcscmp(name, L"hover-reset") != 0 && wcscmp(name, L"few-icons") != 0 &&
            wcscmp(name, L"many-icons") != 0 && wcscmp(name, L"floating") != 0 &&
            wcscmp(name, L"floating-mode") != 0)
            return false;
        g_dock_case = name;
        base_mixed();
        w.settings_.show_dock = true;
        w.recompute_update_flags();
        w.rebuild_hot();
        return true;
    }

    return false;
}

int screen_w(const wchar_t* screen)
{
    const int scale = g_win->S(1);
    (void)scale;
    if (wcscmp(screen, L"quick") == 0)
        return g_win->S(348);
    if (wcscmp(screen, L"splash") == 0)
        return g_win->S(420);
    if (wcscmp(screen, L"dock") == 0) {
        const DockPaintState st = dock_render_state(g_dock_case, g_win->dpi_);
        return std::max(1, core::dock_rect_w(st.paint_rect));
    }
    return g_win->S(g_win->client_w_);
}

int screen_h(const wchar_t* screen)
{
    if (wcscmp(screen, L"quick") == 0) {
        const bool has_job = g_win->job_active_ || g_win->batch_active_;
        return g_win->S(quick_height(core::app_count(), has_job));
    }
    if (wcscmp(screen, L"splash") == 0)
        return g_win->S(156);
    if (wcscmp(screen, L"dock") == 0) {
        const DockPaintState st = dock_render_state(g_dock_case, g_win->dpi_);
        return std::max(1, core::dock_rect_h(st.paint_rect));
    }
    return g_win->S(g_win->client_h_);
}

void paint_screen(HDC dc, const wchar_t* screen, int w, int h)
{
    if (wcscmp(screen, L"quick") == 0) {
        g_win->paint_quick(dc, w, h, nullptr);
        return;
    }
    if (wcscmp(screen, L"splash") == 0) {
        g_win->paint_splash(dc, w, h, nullptr);
        return;
    }
    if (wcscmp(screen, L"dock") == 0) {
        const DockPaintState st = dock_render_state(g_dock_case, g_win->dpi_);
        if (st.layout.placement == core::DockPlacement::Hidden ||
            core::dock_rect_w(st.paint_rect) <= 0)
            return;
        Canvas c;
        if (!c.begin(dc, w, h, g_win->theme_.bg, st.layout.sizes.dpi))
            return;
        // Native Windows 11 taskbar mock behind the dock: default background
        // is None (transparent), so the taskbar itself must show through with
        // only icons/hover/drag highlights visible; subtle/solid paint a tint.
        const COLORREF taskbar_mock =
            blend_color(g_win->theme_.taskbar, g_win->theme_.accent, 0.06);
        c.fill_rect(0, 0, w, h, taskbar_mock);
        // Taskbar top hairline (the dock row sits inside the taskbar band).
        c.fill_rect(0, 0, w, 1, blend_color(taskbar_mock, g_win->theme_.text, 0.10));
        paint_dock_canvas(c, st, g_win->theme_, g_win->icons_, 0, 0);
        c.end(0, 0);
        return;
    }
    g_win->paint(dc, w, h, nullptr);
}

// Lossless PNG writer (GDI+ PNG encoder): real DEFLATE compression in a valid
// PNG, same RGB pixels as the old stored-block writer. Input BGRA, top-down.
bool write_png_bgra(const std::wstring& path, int w, int h, const uint8_t* bgra, int stride)
{
    if (w <= 0 || h <= 0 || !bgra || stride < w * 4)
        return false;
    static const bool gdi_ok = [] {
        Gdiplus::GdiplusStartupInput input;
        ULONG_PTR token = 0;
        return Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok;
    }();
    if (!gdi_ok)
        return false;
    std::vector<uint8_t> argb(static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
    for (int y = 0; y < h; ++y) {
        const uint8_t* src = bgra + static_cast<size_t>(y) * stride;
        uint8_t* dst = argb.data() + static_cast<size_t>(y) * w * 4;
        for (int x = 0; x < w; ++x) {
            dst[x * 4 + 0] = src[x * 4 + 0];
            dst[x * 4 + 1] = src[x * 4 + 1];
            dst[x * 4 + 2] = src[x * 4 + 2];
            dst[x * 4 + 3] = 255; // opaque: the old PNG was 24-bit RGB
        }
    }
    Gdiplus::Bitmap bmp(w, h, w * 4, PixelFormat32bppARGB, argb.data());
    if (bmp.GetLastStatus() != Gdiplus::Ok)
        return false;
    static const CLSID png_clsid = { 0x557cf406, 0x1a04, 0x11d3,
                                     { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
    return bmp.Save(path.c_str(), &png_clsid, nullptr) == Gdiplus::Ok;
}

struct DibDC {
    HDC mem = nullptr;
    HBITMAP dib = nullptr;
    HGDIOBJ old = nullptr;
    uint8_t* bits = nullptr;
    int w = 0;
    int h = 0;
    bool create(int width, int height, COLORREF fill)
    {
        w = width;
        h = height;
        mem = CreateCompatibleDC(nullptr);
        if (!mem)
            return false;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        dib = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&bits), nullptr, 0);
        if (!dib || !bits)
            return false;
        old = SelectObject(mem, dib);
        HBRUSH bg = CreateSolidBrush(fill);
        RECT rc = { 0, 0, w, h };
        FillRect(mem, &rc, bg);
        DeleteObject(bg);
        return true;
    }
    void destroy()
    {
        if (mem) {
            Canvas::release_thread_cache();
            if (old)
                SelectObject(mem, old);
            if (dib)
                DeleteObject(dib);
            DeleteDC(mem);
        }
        mem = nullptr;
    }
    uint32_t at(int x, int y) const
    {
        const uint32_t* row = reinterpret_cast<const uint32_t*>(bits) + static_cast<size_t>(y) * w;
        return row[x];
    }
};

bool probe_text_renders()
{
    auto& w = *g_win;
    DibDC d;
    if (!d.create(w.S(360), w.S(48), w.theme_.bg))
        return false;
    Canvas c;
    if (!c.begin(d.mem, d.w, d.h, w.theme_.bg, w.dpi_))
        return false;
    RECT rc = { w.S(4), w.S(4), w.S(356), w.S(44) };
    c.text(w.fonts_.body, L"LightSuite render probe", rc, DT_LEFT | DT_SINGLELINE, w.theme_.text);
    c.end(0, 0);
    const uint32_t bg = d.at(0, 0);
    size_t changed = 0;
    for (int y = 0; y < d.h; ++y)
        for (int x = 0; x < d.w; ++x)
            if (d.at(x, y) != bg)
                ++changed;
    d.destroy();
    return changed >= 40;
}

bool init_fake_state(int dark, int dpi)
{
    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&g_gdiplus_token, &input, nullptr) != Gdiplus::Ok)
        return false;
    if (!text_init()) {
        std::printf("RENDER_FAIL text_init (DirectWrite)\n");
        return false;
    }
    std::memset(g_storage, 0, sizeof(g_storage));
    g_win = reinterpret_cast<MainWindow*>(g_storage);
    auto& w = *g_win;
    HINSTANCE instance = GetModuleHandleW(nullptr);
    w.instance_ = instance;
    new (&w.icons_) AppIcons(instance);
    place_new(&w.fonts_);
    place_new(&w.apps_);
    place_new(&w.settings_);
    place_new(&w.hots_);
    place_new(&w.quick_hots_);
    place_new(&w.job_thread_);
    place_new(&w.job_status_);
    place_new(&w.job_queue_);
    place_new(&w.job_cancel_);
    place_new(&w.job_mutex_);
    place_new(&w.shared_status_);
    place_new(&w.shared_outcome_);
    place_new(&w.notice_);
    place_new(&w.suite_release_);
    place_new(&w.suite_release_message_);
    place_new(&w.suite_install_error_);
    place_new(&w.cached_controls_);
    place_new(&w.settings_tip_texts_);
    w.theme_ = load_theme(dark ? 2 : 1);
    w.dpi_ = dpi;
    w.client_w_ = 960;
    w.client_h_ = 698;
    g_render_client_w = 0;
    g_render_client_h = 0;
    w.fonts_ = make_suite_fonts(dpi);
    if (w.fonts_.body.face.empty() || w.fonts_.page_title.face.empty() || w.fonts_.icons.face.empty()) {
        std::printf("RENDER_FAIL fonts\n");
        return false;
    }
    return true;
}

int run_one(const std::wstring& out_dir, const wchar_t* screen, const wchar_t* name, int dark, int dpi)
{
    if (!init_fake_state(dark, dpi)) {
        std::printf("RENDER_FAIL init\n");
        return 1;
    }
    if (!probe_text_renders()) {
        std::printf("RENDER_FAIL text probe: no glyphs drawn (DirectWrite/font init)\n");
        return 1;
    }
    if (!apply_case(screen, name)) {
        std::printf("RENDER_FAIL unknown case %ls/%ls\n", screen, name);
        return 1;
    }
    const int wpx = screen_w(screen);
    const int hpx = screen_h(screen);
    if (wpx <= 0 || hpx <= 0) {
        std::printf("RENDER_FAIL bad size %ls\n", screen);
        return 1;
    }
    DibDC d;
    if (!d.create(wpx, hpx, g_win->theme_.bg)) {
        std::printf("RENDER_FAIL dib\n");
        return 1;
    }
    paint_screen(d.mem, screen, wpx, hpx);

    const uint32_t bg = d.at(0, 0);
    std::unordered_set<uint32_t> colors;
    size_t changed = 0;
    const size_t total = static_cast<size_t>(wpx) * static_cast<size_t>(hpx);
    for (int y = 0; y < hpx; ++y) {
        for (int x = 0; x < wpx; ++x) {
            const uint32_t c = d.at(x, y);
            colors.insert(c);
            if (c != bg)
                ++changed;
        }
    }
    if (colors.size() < 16 || changed * 50 < total) {
        std::printf("RENDER_FAIL blank/poor image colors=%zu changed=%zu/%zu\n", colors.size(), changed, total);
        d.destroy();
        return 1;
    }
    const wchar_t* theme_name = dark ? L"dark" : L"light";
    const std::wstring path = out_dir + L"\\" + screen + L"_" + name + L"_" + theme_name +
                              (dpi == 144 ? L"-144.png" : L"-96.png");
    const bool ok = write_png_bgra(path, wpx, hpx, d.bits, wpx * 4);
    d.destroy();
    std::printf(ok ? "RENDER_OK %ls\n" : "RENDER_FAIL write %ls\n", path.c_str());
    return ok ? 0 : 1;
}

std::wstring quoted(const std::wstring& s)
{
    return L"\"" + s + L"\"";
}

int spawn_one(const wchar_t* screen, const wchar_t* name, int dark, int dpi, const std::wstring& out_dir)
{
    wchar_t exe[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, exe, MAX_PATH))
        return 1;
    std::wstring cmd = quoted(exe) + L" --render-one " + quoted(out_dir) + L" " + screen + L" " + name + L" " +
                       std::to_wstring(dark) + L" " + std::to_wstring(dpi);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        std::printf("RENDER_FAIL spawn %ls/%ls err=%lu\n", screen, name, GetLastError());
        return 1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code == 0 ? 0 : 1;
}

const ScreenCase kCases[] = {
    { L"home", L"normal" },     { L"home", L"empty" },       { L"home", L"updates" },
    { L"home", L"checking" },   { L"home", L"progress" },    { L"home", L"progress-extreme" },
    { L"home", L"progress-indeterminate" },                  { L"home", L"error" },
    { L"home", L"long" },       { L"home", L"small" },       { L"home", L"laptop" },
    { L"home", L"fhd" },        { L"home", L"large" },
    { L"app", L"apm-linked" },  { L"app", L"apo-linked" },   { L"app", L"monitor-linked" },
    { L"app", L"music-linked" }, { L"app", L"cleaner-linked" },
    { L"app", L"taskmgr-linked" }, { L"app", L"taskmgr-unlinked" },
    { L"app", L"explorer-linked" }, { L"app", L"explorer-unlinked" }, { L"app", L"compressor" },
    { L"app", L"notinstalled" },
    { L"app", L"confirm-uninstall" }, { L"app", L"confirm-reset" }, { L"app", L"error" },
    { L"app", L"long" },
    { L"app", L"confirm-apm-reset" }, { L"app", L"apm-install-pill" },
    { L"app", L"small" }, { L"app", L"large" },
    { L"app", L"confirm-apo-discard" }, { L"app", L"apo-unlinked" },
    { L"app", L"confirm-cleaner-boost" }, { L"app", L"cleaner-busy" },
    { L"app", L"music-unlinked" },
    { L"settings", L"normal" }, { L"settings", L"update" }, { L"settings", L"portable" },
    { L"settings", L"mode-menu" }, { L"settings", L"small" }, { L"settings", L"large" },
    { L"quick", L"normal" },    { L"quick", L"progress" },   { L"quick", L"empty" },
    { L"splash", L"normal" },
    { L"dock", L"1080" },       { L"dock", L"no-background" }, { L"dock", L"2k" },
    { L"dock", L"4k" },         { L"dock", L"notebook" },      { L"dock", L"overflow" },
    { L"dock", L"overflow-open" }, { L"dock", L"drag" },       { L"dock", L"drag-folder" },
    { L"dock", L"subtle" },     { L"dock", L"solid" },         { L"dock", L"six" },
    { L"dock", L"hover-reset" }, { L"dock", L"few-icons" },     { L"dock", L"many-icons" },
    { L"dock", L"floating" },   { L"dock", L"floating-mode" },
};

int run_all(const std::wstring& out_dir, const wchar_t* only_screen, bool full)
{
    std::error_code ec;
    std::filesystem::create_directories(out_dir, ec);
    int failures = 0;
    int written = 0;
    // Default = one light-96 pass (fast gate); `all` = full matrix.
    const int darks = full ? 2 : 1;
    const int dpis[2] = { 96, 144 };
    const int n_dpi = full ? 2 : 1;
    for (const ScreenCase& c : kCases) {
        if (only_screen && wcscmp(c.screen, only_screen) != 0)
            continue;
        for (int dark = 0; dark < darks; ++dark) {
            for (int di = 0; di < n_dpi; ++di) {
                if (spawn_one(c.screen, c.name, dark, dpis[di], out_dir) == 0)
                    ++written;
                else
                    ++failures;
            }
        }
    }
    std::printf("RENDER_DONE written=%d failures=%d\n", written, failures);
    return failures == 0 ? 0 : 1;
}

// ------------------------------------------------------------- flow harness --
// Drives the real hit-test + action handlers (MainWindow::find_hot/find_quick_hot,
// activate/quick_activate, real list/confirm/job-done handlers) with fake state.
// Windowless: no HWND, no OS input, no jobs, no network; the platform and
// LightLink boundaries are the in-memory fakes at the top of this file.

std::wstring g_flow_dir;
int g_flow_dark = 0;
int g_flow_dpi = 96;
int g_flow_pngs = 0;
int g_flow_pass = 0;
int g_flow_fail = 0;

const wchar_t* flow_theme()
{
    return g_flow_dark ? L"dark" : L"light";
}

void flow_assert(const wchar_t* flow, const std::wstring& id, bool cond, const std::wstring& detail)
{
    if (cond)
        ++g_flow_pass;
    else
        ++g_flow_fail;
    std::printf("ASSERT %ls.%ls %s %ls\n", flow, id.c_str(), cond ? "PASS" : "FAIL", detail.c_str());
}

void flow_png(const wchar_t* flow, const wchar_t* step, const wchar_t* screen)
{
    const int wpx = screen_w(screen);
    const int hpx = screen_h(screen);
    DibDC d;
    bool ok = false;
    std::wstring detail = L"ok";
    if (wpx <= 0 || hpx <= 0 || !d.create(wpx, hpx, g_win->theme_.bg)) {
        detail = L"dib failed";
    } else {
        paint_screen(d.mem, screen, wpx, hpx);
        const uint32_t bg = d.at(0, 0);
        std::unordered_set<uint32_t> colors;
        size_t changed = 0;
        const size_t total = static_cast<size_t>(wpx) * static_cast<size_t>(hpx);
        for (int y = 0; y < hpx; ++y) {
            for (int x = 0; x < wpx; ++x) {
                const uint32_t c = d.at(x, y);
                colors.insert(c);
                if (c != bg)
                    ++changed;
            }
        }
        if (colors.size() < 16 || changed * 50 < total) {
            detail = L"blank/poor image";
        } else {
            const std::wstring path = g_flow_dir + L"\\" + flow + L"_" + step + L"_" + flow_theme() +
                                      (g_flow_dpi == 144 ? L"-144.png" : L"-96.png");
            ok = write_png_bgra(path, wpx, hpx, d.bits, wpx * 4);
            detail = ok ? path : (L"write failed " + path);
            if (ok)
                ++g_flow_pngs;
        }
        d.destroy();
    }
    flow_assert(flow, std::wstring(L"png.") + step, ok, detail);
}

void flow_begin()
{
    fakes::state().reset();
    reset_state();
}

void fake_install(int idx, const wchar_t* version, bool running, bool window_visible, int caps)
{
    auto& fa = fakes::state().apps[static_cast<size_t>(idx)];
    const std::wstring keep_latest = fa.latest_version;
    fa = fakes::App{};
    fa.latest_version = keep_latest;
    fa.installed = true;
    fa.running = running;
    fa.window_visible = window_visible;
    fa.caps = caps;
    fa.version = version;
    fa.install_dir = std::wstring(L"C:\\Fake\\LightSuiteRender\\") + core::app_at(idx).name;
    fa.exe_path = fa.install_dir + L"\\" + core::app_at(idx).exe_name;
}

void fake_uninstalled(int idx)
{
    fakes::state().apps[static_cast<size_t>(idx)] = fakes::App{};
    g_win->apps_[static_cast<size_t>(idx)].installed = platform::InstalledInfo{};
    g_win->apps_[static_cast<size_t>(idx)].window_visible = false;
    g_win->apps_[static_cast<size_t>(idx)].link.linked = false;
    lightlink_state_clear(&g_win->apps_[static_cast<size_t>(idx)].link.state);
}

void sync_state()
{
    g_win->refresh_installed();
    for (int i = 0; i < MainWindow::kAppCount; ++i) {
        const fakes::App& fa = fakes::state().apps[static_cast<size_t>(i)];
        g_win->apps_[static_cast<size_t>(i)].window_visible = fa.installed && fa.window_visible;
    }
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
}

void set_window_visible(int idx, bool visible)
{
    fakes::state().apps[static_cast<size_t>(idx)].window_visible = visible;
    g_win->apps_[static_cast<size_t>(idx)].window_visible = visible;
    g_win->rebuild_hot();
}

struct HotRect {
    RECT r{};
    bool found = false;
};

HotRect find_hot_rect(MainWindow::Action action, int arg)
{
    HotRect out;
    for (auto it = g_win->hots_.rbegin(); it != g_win->hots_.rend(); ++it) {
        if (it->action == action && it->arg == arg) {
            out.r = it->r;
            out.found = true;
            break;
        }
    }
    return out;
}

bool has_hot(MainWindow::Action a, int arg = 0)
{
    return find_hot_rect(a, arg).found;
}

bool click_hot(MainWindow::Action action, int arg, const wchar_t* flow, const std::wstring& id)
{
    const HotRect hr = find_hot_rect(action, arg);
    if (!hr.found) {
        flow_assert(flow, id + L".hot", false, L"hot not registered");
        return false;
    }
    const int lx = (hr.r.left + hr.r.right) / 2;
    const int ly = (hr.r.top + hr.r.bottom) / 2;
    const MainWindow::Key k = g_win->find_hot(g_win->S(lx), g_win->S(ly));
    const bool hit = (k.action == action && k.arg == arg);
    flow_assert(flow, id + L".hit", hit, L"find_hot(center) == key");
    if (!hit)
        return false;
    // Mirror WM_LBUTTONDOWN -> WM_LBUTTONUP: same key at press and release.
    g_win->hover_ = k;
    g_win->pressed_ = k;
    const MainWindow::Key up = g_win->find_hot(g_win->S(lx), g_win->S(ly));
    MainWindow::Hot copy{};
    bool found = false;
    for (auto it = g_win->hots_.rbegin(); it != g_win->hots_.rend(); ++it) {
        if (it->action == k.action && it->arg == k.arg) {
            copy = *it;
            found = true;
            break;
        }
    }
    g_win->pressed_ = MainWindow::Key{};
    if (found && up == k)
        g_win->activate(copy);
    return found && up == k;
}

// Click at exact logical client coordinates through the real Open-dropdown
// click precheck (settings_menu_press) + hot hit-test + activate path.
bool click_logical_at(int lx, int ly, const wchar_t* flow, const std::wstring& id)
{
    if (g_win->settings_menu_press(lx, ly)) {
        flow_assert(flow, id + L".dismiss_consumed", true,
                    L"outside click closed dropdown and was consumed");
        return true;
    }
    const MainWindow::Key k = g_win->find_hot(g_win->S(lx), g_win->S(ly));
    if (!k.valid()) {
        flow_assert(flow, id + L".hit", false, L"no hot at click coords");
        return false;
    }
    g_win->hover_ = k;
    g_win->pressed_ = k;
    const MainWindow::Key up = g_win->find_hot(g_win->S(lx), g_win->S(ly));
    MainWindow::Hot copy{};
    bool found = false;
    for (auto it = g_win->hots_.rbegin(); it != g_win->hots_.rend(); ++it) {
        if (it->action == k.action && it->arg == k.arg) {
            copy = *it;
            found = true;
            break;
        }
    }
    g_win->pressed_ = MainWindow::Key{};
    if (found && up == k)
        g_win->activate(copy);
    return found && up == k;
}

HotRect find_quick_rect(MainWindow::Action action, int arg)
{
    HotRect out;
    for (auto it = g_win->quick_hots_.rbegin(); it != g_win->quick_hots_.rend(); ++it) {
        if (it->action == action && it->arg == arg) {
            out.r = it->r;
            out.found = true;
            break;
        }
    }
    return out;
}

bool has_quick(MainWindow::Action a, int arg = 0)
{
    return find_quick_rect(a, arg).found;
}

bool click_quick(MainWindow::Action action, int arg, const wchar_t* flow, const std::wstring& id)
{
    const HotRect hr = find_quick_rect(action, arg);
    if (!hr.found) {
        flow_assert(flow, id + L".hot", false, L"quick hot not registered");
        return false;
    }
    const int lx = (hr.r.left + hr.r.right) / 2;
    const int ly = (hr.r.top + hr.r.bottom) / 2;
    const MainWindow::Key k = g_win->find_quick_hot(g_win->S(lx), g_win->S(ly));
    const bool hit = (k.action == action && k.arg == arg);
    flow_assert(flow, id + L".hit", hit, L"find_quick_hot(center) == key");
    if (!hit)
        return false;
    MainWindow::Hot copy{};
    bool found = false;
    for (auto it = g_win->quick_hots_.rbegin(); it != g_win->quick_hots_.rend(); ++it) {
        if (it->action == k.action && it->arg == k.arg) {
            copy = *it;
            found = true;
            break;
        }
    }
    if (found)
        g_win->quick_activate(copy);
    return found;
}

bool link_last_is(const std::wstring& expected)
{
    const auto& v = fakes::state().link_sent;
    return !v.empty() && v.back() == expected;
}

bool link_has_sent(const std::wstring& expected)
{
    for (const std::wstring& s : fakes::state().link_sent)
        if (s == expected)
            return true;
    return false;
}

std::wstring link_int_cmd(const wchar_t* prefix, int value)
{
    return std::wstring(prefix) + std::to_wstring(value);
}

void finish_job()
{
    // The fake worker only posts to hwnd_ (null here); call the real
    // WM_APP_JOB_DONE handler, which joins the worker and applies the outcome.
    g_win->on_job_done_message();
}

void print_not_covered()
{
    static const wchar_t* const kNotCovered[] = {
        L"window.create_message_loop (windowless: no HWND, no WM_* dispatch/paint)",
        L"tray.right_click_menu (modal TrackPopupMenuEx needs HWND)",
        L"tray.single_click_panel_toggle (SetTimer/WM_TIMER + panel placement/capture)",
        L"quick.show_hide_placement (SetWindowPos/SetCapture/foreground need HWND)",
        L"splash.window_and_startup_wait (CreateWindowEx + timer)",
        L"release_check_worker (async thread posts WM_APP_RELEASE/CHECK_DONE to HWND)",
        L"notice_auto_dismiss_timer (WM_TIMER 1)",
        L"keyboard_escape_confirm (WM_KEYDOWN needs HWND message loop)",
        L"window_theme_dpi_live_change (WM_SETTINGCHANGE/WM_DPICHANGED)",
        L"real_install_download_uac (walled in DEV; never exercised by harness)",
    };
    for (const wchar_t* s : kNotCovered)
        std::printf("FLOW_NOT_COVERED %ls\n", s);
}

// -- Home ---------------------------------------------------------------------

void flow_home_nav()
{
    const wchar_t* f = L"home_nav";
    flow_begin();
    base_mixed();
    sync_state();
    flow_assert(f, L"start.home", g_win->page_ == MainWindow::Page::Home, L"starts on Home");
    flow_assert(f, L"sidebar.hots", has_hot(MainWindow::Action::NavHome) && has_hot(MainWindow::Action::NavSettings) &&
                                       has_hot(MainWindow::Action::NavApp, 0) && has_hot(MainWindow::Action::NavApp, 4) &&
                                       has_hot(MainWindow::Action::NavApp, 5) && has_hot(MainWindow::Action::NavApp, 6) &&
                                       has_hot(MainWindow::Action::NavApp, 7),
                L"sidebar Home + 8 app icons + Settings");
    const HotRect last_sidebar = find_hot_rect(MainWindow::Action::NavApp, 7);
    const HotRect settings_sidebar = find_hot_rect(MainWindow::Action::NavSettings, 0);
    flow_assert(f, L"sidebar.extended", last_sidebar.found && settings_sidebar.found &&
                                           last_sidebar.r.bottom <= settings_sidebar.r.top &&
                                           settings_sidebar.r.bottom <= kClientH,
                L"8 app icons fit above Settings inside the taller client height");
    flow_png(f, L"01_home", L"main");
    click_hot(MainWindow::Action::CardOpen, 1, f, L"card_open_apo");
    flow_assert(f, L"card.opens_app", g_win->page_ == MainWindow::Page::App && g_win->page_app_ == 1,
                L"card body opens LightAPO page");
    flow_assert(f, L"card.distinct_from_action", !has_hot(MainWindow::Action::CardOpen, 1) &&
                                                    (has_hot(MainWindow::Action::OpenApp, 1) || has_hot(MainWindow::Action::CloseApp, 1)),
                L"CardOpen never merged with card action");
    flow_png(f, L"02_app_apo", L"main");
    click_hot(MainWindow::Action::NavHome, 0, f, L"nav_home");
    flow_assert(f, L"nav.home", g_win->page_ == MainWindow::Page::Home, L"sidebar Home");
    click_hot(MainWindow::Action::NavApp, 3, f, L"nav_app_music");
    flow_assert(f, L"nav.app_icon", g_win->page_ == MainWindow::Page::App && g_win->page_app_ == 3,
                L"sidebar app icon opens even when installed state varied");
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav_settings");
    flow_assert(f, L"nav.settings", g_win->page_ == MainWindow::Page::Settings, L"sidebar Settings");
}

void flow_home_card_actions()
{
    const wchar_t* f = L"home_card_actions";
    flow_begin();
    fake_install(0, L"1.0.0", true, true);    // Close
    fake_install(1, L"1.0.0", false, false);  // Open
    fake_uninstalled(2);                      // Install (release below)
    fake_install(3, L"1.0.0", false, false);  // Update
    fake_uninstalled(4);                      // no release -> disabled
    fake_uninstalled(5);                      // no release -> disabled
    sync_state();
    set_release(0, L"1.0.0", L"1.0.0", 1000);
    set_release(1, L"1.0.0", L"1.0.0", 1000);
    set_release(2, L"", L"1.0.0", 1000);
    set_release(3, L"1.0.0", L"1.1.0", 1000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    flow_assert(f, L"cards.enabled", has_hot(MainWindow::Action::CardAction, 0) && has_hot(MainWindow::Action::CardAction, 1) &&
                                         has_hot(MainWindow::Action::CardAction, 2) && has_hot(MainWindow::Action::CardAction, 3),
                L"Close/Open/Install/Update cards expose action");
    flow_assert(f, L"cards.disabled_no_release", !has_hot(MainWindow::Action::CardAction, 4) &&
                                                  !has_hot(MainWindow::Action::CardAction, 5),
                L"missing release disables card action");
    click_hot(MainWindow::Action::CardAction, 0, f, L"card_close");
    flow_assert(f, L"card.close_called", fakes::state().close_calls == 1 && !fakes::state().apps[0].window_visible,
                L"Close routes to platform close_app");
    click_hot(MainWindow::Action::CardAction, 1, f, L"card_open");
    flow_assert(f, L"card.open_called", fakes::state().launch_calls == 1 && fakes::state().apps[1].running,
                L"Open routes to platform launch_app");
    click_hot(MainWindow::Action::CardAction, 3, f, L"card_update");
    flow_assert(f, L"update.job_started", g_win->job_active_ && g_win->job_type_ == MainWindow::JobType::Install,
                L"Update starts install job");
    flow_assert(f, L"update.busy_disables_cards", !has_hot(MainWindow::Action::CardAction, 0) &&
                                                      !has_hot(MainWindow::Action::CardAction, 1),
                L"busy hides mutating card hots");
    finish_job();
    flow_assert(f, L"update.notice", g_win->notice_visible_ && !g_win->notice_error_ &&
                                         g_win->notice_ == L"1 app updated.",
                L"notice: 1 app updated.");
    flow_assert(f, L"update.version", g_win->apps_[3].installed.version == L"1.1.0" && !g_win->apps_[3].update_available,
                L"installed version refreshed after update");
    click_hot(MainWindow::Action::CardAction, 2, f, L"card_install");
    finish_job();
    flow_assert(f, L"install.notice", g_win->notice_visible_ && !g_win->notice_error_ &&
                                          g_win->notice_ == L"1 app installed.",
                L"notice: 1 app installed.");
    flow_png(f, L"01_after_actions", L"main");
}

void flow_home_hero_update_all()
{
    const wchar_t* f = L"home_hero_update_all";
    flow_begin();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        fake_install(i, L"1.0.0", false, false);
    sync_state();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        set_release(i, L"1.0.0", i < 2 ? L"1.1.0" : L"1.0.0", 1000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    bool enabled = false, is_check = false;
    const std::wstring label = g_win->hero_primary_label(enabled, is_check);
    flow_assert(f, L"hero.label", label == L"Update all" && enabled && !is_check, L"primary = Update all");
    flow_assert(f, L"hero.secondary", has_hot(MainWindow::Action::HeroPrimary) && has_hot(MainWindow::Action::CheckUpdates),
                L"Update all + Check");
    flow_png(f, L"01_before", L"main");
    click_hot(MainWindow::Action::HeroPrimary, 0, f, L"hero_click");
    flow_assert(f, L"batch.started", g_win->batch_active_ && g_win->batch_total_ == 2 && g_win->job_active_,
                L"batch of 2 updates started");
    finish_job();
    flow_assert(f, L"batch.second_queued", g_win->batch_active_ && g_win->batch_done_ == 1 && g_win->job_active_,
                L"second update starts after first finishes");
    finish_job();
    flow_assert(f, L"batch.notice", g_win->notice_visible_ && !g_win->notice_error_ &&
                                        g_win->notice_ == L"2 apps updated.",
                L"notice: 2 apps updated.");
    flow_assert(f, L"batch.versions", g_win->apps_[0].installed.version == L"1.1.0" &&
                                          g_win->apps_[1].installed.version == L"1.1.0" && !g_win->busy(),
                L"both apps updated, batch finished");
    flow_png(f, L"02_after", L"main");
}

void flow_home_hero_install_missing()
{
    const wchar_t* f = L"home_hero_install_missing";
    flow_begin();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        fake_uninstalled(i);
    sync_state();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        set_release(i, L"", L"1.0.0", 1000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    bool enabled = false, is_check = false;
    flow_assert(f, L"hero.label", g_win->hero_primary_label(enabled, is_check) == L"Install missing" && enabled && !is_check,
                L"primary = Install missing");
    flow_png(f, L"01_before", L"main");
    click_hot(MainWindow::Action::HeroPrimary, 0, f, L"hero_click");
    flow_assert(f, L"batch.started", g_win->batch_active_ && g_win->batch_total_ == MainWindow::kAppCount,
                L"batch of 8 installs");
    for (int n = 0; n < MainWindow::kAppCount; ++n)
        finish_job();
    flow_assert(f, L"batch.notice", g_win->notice_visible_ && !g_win->notice_error_ &&
                                        g_win->notice_ == L"8 apps installed.",
                L"notice: 8 apps installed.");
    flow_assert(f, L"batch.installed_all", g_win->installed_count() == MainWindow::kAppCount && !g_win->busy(),
                L"all 8 installed, batch finished");
    flow_png(f, L"02_after", L"main");
}

void flow_home_hero_retry_and_checking()
{
    const wchar_t* f = L"home_hero_retry_check";
    flow_begin();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        fake_uninstalled(i);
    sync_state();
    bool enabled = false, is_check = false;
    flow_assert(f, L"hero.label", g_win->hero_primary_label(enabled, is_check) == L"Retry check" && enabled && is_check,
                L"empty catalog primary = Retry check");
    flow_assert(f, L"hero.no_secondary", has_hot(MainWindow::Action::HeroPrimary) && !has_hot(MainWindow::Action::CheckUpdates),
                L"Retry check has no secondary Check");
    flow_assert(f, L"cards.no_actions", !has_hot(MainWindow::Action::CardAction, 0) && !has_hot(MainWindow::Action::CardAction, 4) &&
                                            has_hot(MainWindow::Action::CardOpen, 4),
                L"cards disabled but still open the page");
    flow_png(f, L"01_retry_check", L"main");
    std::printf("FLOW_NOT_COVERED home.hero_retry_click (async check worker needs HWND)\n");

    const wchar_t* f2 = L"home_checking";
    flow_begin();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        fake_install(i, L"1.0.0", false, false);
    sync_state();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        set_release(i, L"1.0.0", L"1.0.0", 1000);
    g_win->recompute_update_flags();
    g_win->checking_ = true;
    g_win->rebuild_hot();
    flow_assert(f2, L"hero.disabled", g_win->hero_primary_label(enabled, is_check) == L"Checking\u2026" && !enabled &&
                                          !has_hot(MainWindow::Action::HeroPrimary) && !has_hot(MainWindow::Action::CheckUpdates),
                L"checking disables hero primary + secondary");
    flow_png(f2, L"01_checking", L"main");
}

void flow_home_busy()
{
    const wchar_t* f = L"home_busy_cancel";
    flow_begin();
    base_mixed();
    sync_state();
    g_win->job_active_ = true;
    g_win->job_type_ = MainWindow::JobType::Install;
    g_win->job_percent_ = 42;
    g_win->job_status_ = L"Downloading LightCleaner v0.4.0...";
    g_win->rebuild_hot();
    flow_assert(f, L"busy.no_mutations", !has_hot(MainWindow::Action::CardAction, 0) && !has_hot(MainWindow::Action::HeroPrimary) &&
                                             !has_hot(MainWindow::Action::CheckUpdates),
                L"busy hides card/hero/check handles");
    flow_assert(f, L"busy.nav_kept", has_hot(MainWindow::Action::NavApp, 2) && has_hot(MainWindow::Action::CancelJob),
                L"navigation + Cancel stay available");
    flow_png(f, L"01_busy_home", L"main");
    click_hot(MainWindow::Action::NavApp, 2, f, L"busy_nav");
    flow_assert(f, L"busy.nav_works", g_win->page_ == MainWindow::Page::App && g_win->page_app_ == 2,
                L"navigation works while busy");
    click_hot(MainWindow::Action::CancelJob, 0, f, L"cancel");
    flow_assert(f, L"cancel.flag", g_win->job_cancel_.load(), L"Cancel sets job_cancel_");
}

// -- App pages ----------------------------------------------------------------

void flow_app_lifecycle()
{
    const wchar_t* f = L"app_lifecycle";
    flow_begin();
    fake_install(1, L"2.0.1", false, false); // LightAPO installed, idle
    sync_state();
    set_release(1, L"2.0.1", L"2.0.1", 9800000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 1, f, L"open_page");
    flow_assert(f, L"header.open_hot", has_hot(MainWindow::Action::OpenApp, 1), L"header action Open");
    click_hot(MainWindow::Action::OpenApp, 1, f, L"open_app");
    flow_assert(f, L"open.launched", fakes::state().launch_calls == 1, L"Open -> launch_app");
    set_window_visible(1, true);
    flow_assert(f, L"header.close_hot", has_hot(MainWindow::Action::CloseApp, 1) && !has_hot(MainWindow::Action::OpenApp, 1),
                L"visible window swaps header to Close");
    click_hot(MainWindow::Action::CloseApp, 1, f, L"close_app");
    flow_assert(f, L"close.called", fakes::state().close_calls == 1, L"Close -> close_app");
    set_window_visible(1, false);
    click_hot(MainWindow::Action::OpenFolder, 1, f, L"open_folder");
    flow_assert(f, L"folder.opened", !fakes::state().shell_opened.empty() &&
                                         fakes::state().shell_opened.back() == L"open:C:\\Fake\\LightSuiteRender\\LightAPO",
                L"Open folder -> shell_open(install_dir)");
    click_hot(MainWindow::Action::AskUninstall, 1, f, L"ask_uninstall");
    flow_assert(f, L"confirm.shown", g_win->confirm_uninstall_ && has_hot(MainWindow::Action::ConfirmUninstall, 1) &&
                                         has_hot(MainWindow::Action::CancelUninstall, 1),
                L"inline confirm with Yes/No hots");
    flow_png(f, L"01_confirm_uninstall", L"main");
    click_hot(MainWindow::Action::CancelUninstall, 1, f, L"cancel_uninstall");
    flow_assert(f, L"confirm.cancelled", !g_win->confirm_uninstall_ && !has_hot(MainWindow::Action::ConfirmUninstall, 1),
                L"Cancel restores AskUninstall");
    click_hot(MainWindow::Action::AskUninstall, 1, f, L"ask_again");
    click_hot(MainWindow::Action::ConfirmUninstall, 1, f, L"confirm_uninstall");
    flow_assert(f, L"job.started", g_win->job_active_ && g_win->job_type_ == MainWindow::JobType::Uninstall,
                L"Confirm starts uninstall job");
    finish_job();
    flow_assert(f, L"uninstall.notice", g_win->notice_visible_ && !g_win->notice_error_ &&
                                            g_win->notice_ == L"LightAPO was uninstalled.",
                L"notice: LightAPO was uninstalled.");
    flow_assert(f, L"uninstall.state", !g_win->apps_[1].installed.installed && !g_win->busy(),
                L"app state refreshed to not installed");
    flow_png(f, L"02_after_uninstall", L"main");
}

void flow_app_install_update()
{
    const wchar_t* f = L"app_install_update";
    flow_begin();
    fake_uninstalled(1);
    sync_state();
    set_release(1, L"", L"2.1.0", 9800000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 1, f, L"open_page");
    flow_assert(f, L"header.install_hot", has_hot(MainWindow::Action::InstallApp, 1) &&
                                              !has_hot(MainWindow::Action::OpenApp, 1),
                L"missing app exposes Install");
    click_hot(MainWindow::Action::InstallApp, 1, f, L"install");
    flow_assert(f, L"install.job", g_win->job_active_ && g_win->job_type_ == MainWindow::JobType::Install,
                L"Install starts install job");
    finish_job();
    flow_assert(f, L"install.notice", g_win->notice_visible_ && !g_win->notice_error_ &&
                                          g_win->notice_ == L"1 app installed.",
                L"notice: 1 app installed.");
    flow_assert(f, L"install.state", g_win->apps_[1].installed.installed &&
                                         g_win->apps_[1].installed.version == L"2.1.0",
                L"installed state refreshed");
    // Now seed an available update (installed 2.0.1, latest 2.1.0).
    fake_install(1, L"2.0.1", false, false);
    sync_state();
    flow_assert(f, L"update.available", g_win->apps_[1].update_available && has_hot(MainWindow::Action::UpdateApp, 1),
                L"Updates row exposes Update");
    click_hot(MainWindow::Action::UpdateApp, 1, f, L"update");
    finish_job();
    flow_assert(f, L"update.notice", g_win->notice_visible_ && !g_win->notice_error_ &&
                                         g_win->notice_ == L"1 app updated.",
                L"notice: 1 app updated.");
    flow_assert(f, L"update.version", g_win->apps_[1].installed.version == L"2.1.0" && !g_win->apps_[1].update_available,
                L"version refreshed after update");
    flow_png(f, L"01_after_update", L"main");
}

void flow_app_rows_edges()
{
    const wchar_t* f = L"app_rows_edges";
    flow_begin();
    fake_install(0, L"1.0.0", false, false); // installed, release check failed -> Retry
    fake_install(4, L"1.0.0", false, false); // installed, release check failed -> Retry
    fake_uninstalled(2);                     // missing with release -> Release button
    fake_uninstalled(3);                     // missing, no release -> Retry, no header action
    sync_state();
    set_release(2, L"", L"0.9.0", 3100000);
    g_win->apps_[0].release_ok = false;
    g_win->apps_[0].release_error = true;
    g_win->apps_[4].release_ok = false;
    g_win->apps_[4].release_error = true;
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 2, f, L"nav_missing_ready");
    flow_assert(f, L"release.hot", has_hot(MainWindow::Action::OpenRelease, 2), L"Release row button for missing app");
    click_hot(MainWindow::Action::OpenRelease, 2, f, L"release_click");
    flow_assert(f, L"release.opened", !fakes::state().shell_opened.empty() &&
                                          fakes::state().shell_opened.back() ==
                                              L"url:https://github.com/LightSuite/LightMonitor/releases/latest",
                L"Release opens the GitHub releases URL");
    click_hot(MainWindow::Action::NavApp, 0, f, L"nav_installed_error");
    flow_assert(f, L"retry.hot", has_hot(MainWindow::Action::CheckUpdates, 0) && !has_hot(MainWindow::Action::UpdateApp, 0) &&
                                     has_hot(MainWindow::Action::OpenApp, 0),
                L"installed + failed check shows Retry, keeps Open");
    flow_png(f, L"01_retry_row", L"main");
    click_hot(MainWindow::Action::NavApp, 3, f, L"nav_missing_no_release");
    flow_assert(f, L"missing.no_release", !has_hot(MainWindow::Action::InstallApp, 3) &&
                                              has_hot(MainWindow::Action::CheckUpdates, 3) &&
                                              !has_hot(MainWindow::Action::OpenRelease, 3),
                L"missing without release: Retry only, no Install/Release");
}

void flow_app_apm_replica()
{
    const wchar_t* f = L"app_apm_replica";
    flow_begin();
    fake_install(0, L"1.4.2", true, true);
    sync_state();
    set_release(0, L"1.4.2", L"1.4.2", 4200000);
    link_begin(0);
    link_int(0, "apm", 8421);
    link_int(0, "session", 1);
    link_int(0, "paused", 0);
    link_int(0, "overlay", 1);
    link_int(0, "session_seconds", 754);
    link_int(0, "keys", 12345);
    link_int(0, "clicks", 6789);
    link_int(0, "cpu_temp_deci", 575);
    link_int(0, "gpu_temp_deci", -1);
    link_int(0, "sensor_state", 1);
    link_int(0, "elevated", 0);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 0, f, L"nav");
    flow_assert(f, L"replica.visible", has_hot(MainWindow::Action::ApmOverlay, 0) && has_hot(MainWindow::Action::ApmRefresh, 0) &&
                                           has_hot(MainWindow::Action::ApmRunAdmin, 0) &&
                                           has_hot(MainWindow::Action::ApmEndSession, 0) &&
                                           has_hot(MainWindow::Action::OpenApp, 0),
                L"APM replica hots registered");
    flow_assert(f, L"header.close", has_hot(MainWindow::Action::CloseApp, 0), L"header Close while window visible");
    flow_png(f, L"01_linked", L"main");
    click_hot(MainWindow::Action::ApmOverlay, 0, f, L"overlay");
    flow_assert(f, L"cmd.overlay", link_last_is(L"apm:toggle_overlay"), L"toggle_overlay sent");
    click_hot(MainWindow::Action::ApmRefresh, 0, f, L"refresh");
    flow_assert(f, L"cmd.refresh", link_last_is(L"apm:refresh"), L"refresh sent");
    click_hot(MainWindow::Action::ApmRunAdmin, 0, f, L"admin");
    flow_assert(f, L"cmd.admin", link_last_is(L"apm:run_admin"), L"run_admin sent");
    click_hot(MainWindow::Action::ApmEndSession, 0, f, L"end_session");
    flow_assert(f, L"confirm.shown", g_win->confirm_apm_reset_ && has_hot(MainWindow::Action::ApmResetYes, 0) &&
                                         has_hot(MainWindow::Action::ApmResetNo, 0),
                L"inline Reset session confirm");
    flow_png(f, L"02_confirm_reset", L"main");
    click_hot(MainWindow::Action::ApmResetNo, 0, f, L"reset_no");
    flow_assert(f, L"confirm.no", !g_win->confirm_apm_reset_ && !link_has_sent(L"apm:end_session"),
                L"No cancels without command");
    click_hot(MainWindow::Action::ApmEndSession, 0, f, L"end_session_again");
    click_hot(MainWindow::Action::ApmResetYes, 0, f, L"reset_yes");
    flow_assert(f, L"confirm.yes", !g_win->confirm_apm_reset_ && link_last_is(L"apm:end_session"),
                L"Yes clears confirm and sends end_session");
    const int launches_before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 0, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == launches_before + 1, L"Open LightAPM row launches");
    link_int(0, "sensor_state", 3);
    g_win->rebuild_hot();
    flow_assert(f, L"sensor.pill_hot", has_hot(MainWindow::Action::ApmInstallSensor, 0), L"Install sensor pill");
    click_hot(MainWindow::Action::ApmInstallSensor, 0, f, L"sensor_install");
    flow_assert(f, L"cmd.sensor", link_last_is(L"apm:install_sensor"), L"install_sensor sent");
    click_hot(MainWindow::Action::CloseApp, 0, f, L"header_close");
    flow_assert(f, L"close.called", fakes::state().close_calls == 1, L"header Close -> close_app");
}

void flow_app_apo_replica()
{
    const wchar_t* f = L"app_apo_replica";
    flow_begin();
    fake_install(1, L"2.0.1", true, false);
    sync_state();
    set_release(1, L"2.0.1", L"2.1.0", 9800000);
    link_begin(1);
    link_int(1, "enabled", 1);
    link_str(1, "preset", "Gaming");
    link_int(1, "preset_count", 4);
    link_int(1, "preset_index", 1);
    link_int(1, "dirty", 1);
    link_int(1, "auto_clip", 1);
    link_int(1, "recording", 1);
    link_int(1, "recording_paused", 1);
    link_int(1, "preamp_x100", -625);
    link_int(1, "bass_gain_x100", 1250);
    link_int(1, "bass_freq", 80);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 1, f, L"nav");
    flow_assert(f, L"replica.hots", has_hot(MainWindow::Action::ApoToggleEq, 1) && has_hot(MainWindow::Action::ApoPresetPrev, 1) &&
                                         has_hot(MainWindow::Action::ApoPresetNext, 1) &&
                                         has_hot(MainWindow::Action::ApoToggleAutoClip, 1) &&
                                         has_hot(MainWindow::Action::ApoRecord, 1) &&
                                         has_hot(MainWindow::Action::ApoRecordPause, 1) &&
                                         has_hot(MainWindow::Action::ApoDiscard, 1) &&
                                         has_hot(MainWindow::Action::ApoRefresh, 1) &&
                                         has_hot(MainWindow::Action::OpenApp, 1),
                L"APO replica hots registered");
    flow_assert(f, L"sliders.active", g_win->slider_active_[4] && g_win->slider_active_[5] && g_win->slider_active_[6],
                L"Preamp/Bass gain/Bass freq sliders active");
    flow_png(f, L"01_linked", L"main");
    click_hot(MainWindow::Action::ApoToggleEq, 1, f, L"eq");
    flow_assert(f, L"cmd.eq", link_last_is(L"apo:toggle_eq"), L"toggle_eq");
    click_hot(MainWindow::Action::ApoPresetPrev, 1, f, L"preset_prev");
    flow_assert(f, L"cmd.preset_prev", link_last_is(L"apo:preset_prev"), L"preset_prev");
    click_hot(MainWindow::Action::ApoPresetNext, 1, f, L"preset_next");
    flow_assert(f, L"cmd.preset_next", link_last_is(L"apo:preset_next"), L"preset_next");
    click_hot(MainWindow::Action::ApoToggleAutoClip, 1, f, L"auto_clip");
    flow_assert(f, L"cmd.auto_clip", link_last_is(L"apo:toggle_auto_clip"), L"toggle_auto_clip");
    click_hot(MainWindow::Action::ApoRecord, 1, f, L"record");
    flow_assert(f, L"cmd.record", link_last_is(L"apo:record_toggle"), L"record_toggle");
    click_hot(MainWindow::Action::ApoRecordPause, 1, f, L"record_pause");
    flow_assert(f, L"cmd.record_pause", link_last_is(L"apo:record_pause_toggle"), L"record_pause_toggle");
    click_hot(MainWindow::Action::ApoRefresh, 1, f, L"refresh");
    flow_assert(f, L"cmd.refresh", link_last_is(L"apo:refresh"), L"refresh");
    click_hot(MainWindow::Action::ApoDiscard, 1, f, L"discard");
    flow_assert(f, L"confirm.shown", g_win->confirm_apo_discard_ && has_hot(MainWindow::Action::ApoDiscardYes, 1) &&
                                         has_hot(MainWindow::Action::ApoDiscardNo, 1),
                L"inline Discard confirm");
    flow_png(f, L"02_confirm_discard", L"main");
    click_hot(MainWindow::Action::ApoDiscardNo, 1, f, L"discard_no");
    flow_assert(f, L"confirm.no", !g_win->confirm_apo_discard_ && !link_has_sent(L"apo:discard_changes"),
                L"No cancels without command");
    click_hot(MainWindow::Action::ApoDiscard, 1, f, L"discard_again");
    click_hot(MainWindow::Action::ApoDiscardYes, 1, f, L"discard_yes");
    flow_assert(f, L"confirm.yes", !g_win->confirm_apo_discard_ && link_last_is(L"apo:discard_changes"),
                L"Yes sends discard_changes");
    // Tone sliders: hit-test the track, drag, command on release with offset.
    for (int id : { 4, 5, 6 }) {
        const RECT sr = g_win->slider_rect_[id];
        const int lx = (sr.left + sr.right) / 2;
        const int ly = (sr.top + sr.bottom) / 2;
        const MainWindow::Key k = g_win->find_hot(g_win->S(lx), g_win->S(ly));
        flow_assert(f, L"slider." + std::to_wstring(id) + L".hit",
                    k.action == MainWindow::Action::Slider && k.arg == id, L"slider hit-test");
        g_win->begin_slider_drag(id, lx);
        const int value = g_win->slider_value_from_x(id, lx);
        flow_assert(f, L"slider." + std::to_wstring(id) + L".drag",
                    g_win->drag_slider_ == id && g_win->drag_value_ == value, L"drag value tracked");
        if (id == 4)
            flow_png(f, L"03_slider_drag", L"main");
        g_win->finish_slider_drag();
        const int arg = id == 4 ? value - 3000 : (id == 5 ? value - 2000 : value + 20);
        const wchar_t* cmd = id == 4 ? L"apo:preamp_set:" : (id == 5 ? L"apo:bass_gain_set:" : L"apo:bass_freq_set:");
        flow_assert(f, L"slider." + std::to_wstring(id) + L".cmd", link_last_is(link_int_cmd(cmd, arg)),
                    L"command on release");
        if (id == 4) {
            // The replica keeps the chosen value until the app's state echoes
            // it instead of snapping back to the old published value.
            MainWindow::CtrlSlider old;
            old.id = id;
            old.value = 0;
            flow_assert(f, L"slider.hold", g_win->slider_display_value(old) == value,
                        L"chosen value held until app state echoes");
        }
    }
    const int before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 1, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == before + 1, L"Open LightAPO launches");
}

void flow_app_monitor_replica()
{
    const wchar_t* f = L"app_monitor_replica";
    flow_begin();
    fake_install(2, L"0.9.0", true, false);
    sync_state();
    set_release(2, L"0.9.0", L"0.9.0", 3100000);
    link_begin(2);
    link_str(2, "monitor", "DELL U2724DE (DisplayPort)");
    link_int(2, "brightness", 46);
    link_int(2, "contrast", 50);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 2, f, L"nav");
    flow_assert(f, L"replica.hots", has_hot(MainWindow::Action::MonReset, 2) && has_hot(MainWindow::Action::MonRefresh, 2) &&
                                         has_hot(MainWindow::Action::OpenApp, 2),
                L"Monitor replica hots registered");
    flow_png(f, L"01_linked", L"main");
    click_hot(MainWindow::Action::MonReset, 2, f, L"reset");
    flow_assert(f, L"confirm.shown", g_win->confirm_mon_reset_ && has_hot(MainWindow::Action::MonResetYes, 2) &&
                                         has_hot(MainWindow::Action::MonResetNo, 2),
                L"inline Reset confirm");
    flow_png(f, L"02_confirm_reset", L"main");
    click_hot(MainWindow::Action::MonResetNo, 2, f, L"reset_no");
    flow_assert(f, L"confirm.no", !g_win->confirm_mon_reset_ && !link_has_sent(L"monitor:brightness_set:50"),
                L"No cancels without commands");
    click_hot(MainWindow::Action::MonReset, 2, f, L"reset_again");
    click_hot(MainWindow::Action::MonResetYes, 2, f, L"reset_yes");
    flow_assert(f, L"confirm.yes", !g_win->confirm_mon_reset_ &&
                                        link_has_sent(L"monitor:brightness_set:50") &&
                                        link_has_sent(L"monitor:contrast_set:50"),
                L"Yes sends brightness_set + contrast_set 50");
    const RECT sr = g_win->slider_rect_[0];
    const int lx = sr.left + (sr.right - sr.left) * 30 / 100;
    const int ly = (sr.top + sr.bottom) / 2;
    const MainWindow::Key k = g_win->find_hot(g_win->S(lx), g_win->S(ly));
    flow_assert(f, L"slider.hit", k.action == MainWindow::Action::Slider && k.arg == 0, L"Brightness slider hit-test");
    g_win->begin_slider_drag(0, lx);
    const int value = g_win->slider_value_from_x(0, lx);
    g_win->finish_slider_drag();
    flow_assert(f, L"slider.value", value >= 28 && value <= 32, L"drag at 30% -> ~30");
    flow_assert(f, L"slider.cmd", link_last_is(link_int_cmd(L"monitor:brightness_set:", value)),
                L"brightness_set on release");
    click_hot(MainWindow::Action::MonRefresh, 2, f, L"refresh");
    flow_assert(f, L"cmd.refresh", link_last_is(L"monitor:refresh"), L"refresh sent");
    const int before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 2, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == before + 1, L"Open LightMonitor launches");
}

void flow_app_music_replica()
{
    const wchar_t* f = L"app_music_replica";
    flow_begin();
    fake_install(3, L"1.7.3", true, true);
    sync_state();
    set_release(3, L"1.7.3", L"1.7.3", 5600000);
    link_begin(3);
    link_int(3, "playing", 1);
    link_int(3, "paused", 0);
    link_str(3, "track", "Fake Track");
    link_str(3, "artist", "Fake Artist");
    link_int(3, "position", 3723);
    link_int(3, "duration", 7541);
    link_int(3, "volume", 65);
    link_int(3, "log_volume", 1);
    link_int(3, "replaygain_enabled", 0);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 3, f, L"nav");
    flow_assert(f, L"replica.hots", has_hot(MainWindow::Action::MusPrev, 3) && has_hot(MainWindow::Action::MusPlayPause, 3) &&
                                         has_hot(MainWindow::Action::MusNext, 3) &&
                                         has_hot(MainWindow::Action::MusToggleLogVolume, 3) &&
                                         has_hot(MainWindow::Action::MusToggleReplayGain, 3) &&
                                         has_hot(MainWindow::Action::OpenApp, 3),
                L"Music replica hots registered");
    flow_png(f, L"01_linked", L"main");
    click_hot(MainWindow::Action::MusPrev, 3, f, L"prev");
    flow_assert(f, L"cmd.prev", link_last_is(L"music:prev"), L"prev");
    click_hot(MainWindow::Action::MusPlayPause, 3, f, L"play_pause");
    flow_assert(f, L"cmd.play_pause", link_last_is(L"music:play_pause"), L"play_pause");
    click_hot(MainWindow::Action::MusNext, 3, f, L"next");
    flow_assert(f, L"cmd.next", link_last_is(L"music:next"), L"next");
    click_hot(MainWindow::Action::MusToggleLogVolume, 3, f, L"log_volume");
    flow_assert(f, L"cmd.log_volume", link_last_is(L"music:toggle_log_volume"), L"toggle_log_volume");
    click_hot(MainWindow::Action::MusToggleReplayGain, 3, f, L"replaygain");
    flow_assert(f, L"cmd.replaygain", link_last_is(L"music:toggle_replaygain"), L"toggle_replaygain");
    const RECT sr = g_win->slider_rect_[2];
    const int lx = (sr.left + sr.right) / 2;
    const int ly = (sr.top + sr.bottom) / 2;
    const MainWindow::Key k = g_win->find_hot(g_win->S(lx), g_win->S(ly));
    flow_assert(f, L"slider.hit", k.action == MainWindow::Action::Slider && k.arg == 2, L"Volume slider hit-test");
    g_win->begin_slider_drag(2, lx);
    const int value = g_win->slider_value_from_x(2, lx);
    g_win->finish_slider_drag();
    flow_assert(f, L"slider.cmd", link_last_is(link_int_cmd(L"music:volume_set:", value)), L"volume_set on release");
    const int before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 3, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == before + 1, L"Open LightMusic launches");
}

void flow_app_cleaner_replica()
{
    const wchar_t* f = L"app_cleaner_replica";
    flow_begin();
    fake_install(4, L"0.4.0", true, false);
    sync_state();
    set_release(4, L"0.4.0", L"0.4.0", 2900000);
    link_begin(4);
    link_int(4, "busy", 0);
    link_str(4, "status", "Ready");
    link_int(4, "boost_mem_pct", 87);
    link_int(4, "boost_temp_bytes", 4294967296LL);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 4, f, L"nav");
    flow_assert(f, L"replica.hots", has_hot(MainWindow::Action::CleanerAnalyze, 4) &&
                                         has_hot(MainWindow::Action::CleanerBoost, 4) &&
                                         has_hot(MainWindow::Action::OpenApp, 4),
                L"Cleaner replica hots registered");
    flow_png(f, L"01_linked", L"main");
    click_hot(MainWindow::Action::CleanerAnalyze, 4, f, L"analyze");
    flow_assert(f, L"cmd.analyze", link_last_is(L"cleaner:analyze"), L"analyze sent");
    click_hot(MainWindow::Action::CleanerBoost, 4, f, L"boost");
    flow_assert(f, L"confirm.shown", g_win->confirm_cleaner_boost_ && has_hot(MainWindow::Action::CleanerBoostYes, 4) &&
                                         has_hot(MainWindow::Action::CleanerBoostNo, 4),
                L"inline Boost confirm");
    flow_png(f, L"02_confirm_boost", L"main");
    click_hot(MainWindow::Action::CleanerBoostNo, 4, f, L"boost_no");
    flow_assert(f, L"confirm.no", !g_win->confirm_cleaner_boost_ && !link_has_sent(L"cleaner:boost"),
                L"No cancels without command");
    click_hot(MainWindow::Action::CleanerBoost, 4, f, L"boost_again");
    click_hot(MainWindow::Action::CleanerBoostYes, 4, f, L"boost_yes");
    flow_assert(f, L"confirm.yes", !g_win->confirm_cleaner_boost_ && link_last_is(L"cleaner:boost"),
                L"Yes sends boost");
    link_int(4, "busy", 1);
    g_win->rebuild_hot();
    flow_assert(f, L"busy.disabled", !has_hot(MainWindow::Action::CleanerBoost, 4) &&
                                         !has_hot(MainWindow::Action::CleanerAnalyze, 4) &&
                                         has_hot(MainWindow::Action::OpenApp, 4),
                L"busy cleaner disables Boost/Analyze");
    flow_png(f, L"03_busy", L"main");
    const int before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 4, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == before + 1, L"Open LightCleaner launches");
}

// A freshly exited app leaves its LightLink state file behind for a few
// seconds. poll_links must only honour that state while the process is alive,
// otherwise the app shows as Running (stale replica/quick panel) and commands
// are written into a dead mailbox.
void flow_stale_link_closed_app()
{
    const wchar_t* f = L"app_stale_link_closed";
    flow_begin();
    fake_install(5, L"1.1.0", true, false);
    sync_state();
    g_win->settings_.start_mode = core::StartMode::Off;
    for (int i = 0; i < core::app_count(); ++i)
        g_win->settings_.app_start_mode[static_cast<size_t>(i)] = 2; // Off
    // LightTaskMgr just exited, but its state file still carries a fresh timestamp.
    fakes::state().apps[5].running = false;
    fakes::state().apps[5].window_visible = false;
    g_fake_fresh_link = true;
    g_win->poll_links();
    flow_assert(f, L"stale_state_ignored",
                !g_win->apps_[5].link.linked && !g_win->apps_[5].installed.running,
                L"fresh LightLink state of a dead app must not keep it Running");
    // While the process is alive the same fresh state is accepted.
    fakes::state().apps[5].running = true;
    g_win->poll_links();
    flow_assert(f, L"live_state_linked",
                g_win->apps_[5].link.linked && g_win->apps_[5].installed.running &&
                    g_win->link_int(5, "cpu_percent", 0) == 55,
                L"fresh state accepted while the app process runs");
    g_fake_fresh_link = false;
    flow_assert(f, L"no_commands_sent", fakes::state().link_sent.empty(),
                L"no LightLink commands sent to the dead app");
}

void flow_link_timer_throttle()
{
    const wchar_t* f = L"link_timer_throttle";
    flow_begin();
    fake_install(5, L"1.2.0", true, false);
    fake_install(6, L"0.1.8", true, false);
    sync_state();
    g_win->settings_.start_mode = core::StartMode::Off;
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        g_win->settings_.app_start_mode[static_cast<size_t>(i)] = 2; // Off
    g_fake_fresh_link = true;
    // Direct/forced poll refreshes one runtime snapshot and both running states.
    g_win->poll_links(true);
    const int rt1 = fakes::state().runtime_calls;
    const int reads1 = fakes::state().link_reads;
    flow_assert(f, L"forced.both_linked",
                rt1 == 1 && reads1 == 2 && g_win->apps_[5].link.linked && g_win->apps_[6].link.linked,
                L"forced poll refreshes runtime + all running states");
    // Timer tick keeps the cached runtime snapshot and the cached link states.
    g_win->runtime_refresh_tick_ = GetTickCount();
    g_win->poll_links(false);
    flow_assert(f, L"timer.cached",
                fakes::state().runtime_calls == rt1 && fakes::state().link_reads == reads1 &&
                    g_win->apps_[5].link.linked && g_win->apps_[6].link.linked,
                L"timer tick reuses runtime snapshot and unread link states");
    // A forced app read (command / page switch) refreshes just that app.
    g_win->link_force_read_[5] = true;
    g_win->poll_links(false);
    flow_assert(f, L"timer.one_force_read", fakes::state().link_reads == reads1 + 1 &&
                fakes::state().runtime_calls == rt1,
                L"forced app read refreshes only that app without runtime enumeration");
    // Stale runtime/schedule refresh again when their intervals expire.
    g_win->runtime_refresh_tick_ = GetTickCount() - 5000;
    g_win->link_next_read_tick_[6] = GetTickCount() - 1;
    g_win->poll_links(false);
    flow_assert(f, L"timer.due_refresh",
                fakes::state().runtime_calls == rt1 + 1 && fakes::state().link_reads == reads1 + 2,
                L"expired runtime/link intervals refresh again");
    g_fake_fresh_link = false;
}

void flow_app_taskmgr_replica()
{
    const wchar_t* f = L"app_taskmgr_replica";
    flow_begin();
    fake_install(5, L"1.2.0", true, false);
    sync_state();
    set_release(5, L"1.2.0", L"1.2.1", 3800000);
    link_begin(5);
    link_int(5, "cpu_percent", 37);
    link_int(5, "mem_percent", 62);
    link_str(5, "top_process", "LightTaskMgr.exe");
    link_int(5, "top_process_cpu", 14);
    link_int(5, "uptime_ms", 11220000LL);
    link_int(5, "process_count", 214);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 5, f, L"nav");
    flow_assert(f, L"replica.hots", has_hot(MainWindow::Action::OpenApp, 5) &&
                                         has_hot(MainWindow::Action::UpdateApp, 5),
                L"TaskMgr read-only replica + Update row registered");
    flow_assert(f, L"replica.read_only", fakes::state().link_sent.empty(),
                L"TaskMgr panel sends no LightLink commands");
    flow_png(f, L"01_linked_update", L"main");
    click_hot(MainWindow::Action::UpdateApp, 5, f, L"update");
    finish_job();
    flow_assert(f, L"update.version", g_win->apps_[5].installed.version == L"1.2.1" &&
                                          !g_win->apps_[5].update_available &&
                                          g_win->notice_ == L"1 app updated.",
                L"TaskMgr update finished + version refreshed");
    const int before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 5, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == before + 1,
                L"Open LightTaskMgr launches");
}

void flow_app_explorer_replica()
{
    const wchar_t* f = L"app_explorer_replica";
    flow_begin();
    fake_install(6, L"0.1.5", true, false, 0);
    sync_state();
    set_release(6, L"0.1.5", L"0.1.8", 3500000);
    g_win->settings_.start_mode = core::StartMode::Off;
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        g_win->settings_.app_start_mode[static_cast<size_t>(i)] = 2; // Off
    // Fresh fake LightLink state from the live process (state only).
    g_fake_fresh_link = true;
    g_win->poll_links();
    g_fake_fresh_link = false;
    flow_assert(f, L"link.fresh_fields",
                g_win->apps_[6].link.linked && g_win->apps_[6].installed.running &&
                    g_win->link_str(6, "folder_name") == L"Documents" &&
                    g_win->link_int(6, "item_count", 0) == 24 &&
                    g_win->link_int(6, "selected_count", 0) == 2 &&
                    g_win->link_str(6, "view") == L"Details" &&
                    g_win->link_bool(6, "visible", false) &&
                    !g_win->link_bool(6, "dark", false),
                L"Explorer read-only LightLink state parsed live");
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 6, f, L"nav");
    flow_assert(f, L"replica.hots", has_hot(MainWindow::Action::OpenApp, 6) &&
                                         has_hot(MainWindow::Action::UpdateApp, 6),
                L"Explorer read-only replica + Update row registered");
    flow_assert(f, L"replica.read_only", fakes::state().link_sent.empty(),
                L"Explorer panel sends no LightLink commands");
    flow_png(f, L"01_linked_update", L"main");
    click_hot(MainWindow::Action::UpdateApp, 6, f, L"update");
    finish_job();
    flow_assert(f, L"update.version", g_win->apps_[6].installed.version == L"0.1.8" &&
                                          !g_win->apps_[6].update_available &&
                                          g_win->notice_ == L"1 app updated.",
                L"Explorer update finished + version refreshed");
    const int before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 6, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == before + 1,
                L"Open LightExplorer launches");
    click_hot(MainWindow::Action::AskUninstall, 6, f, L"ask_uninstall");
    click_hot(MainWindow::Action::ConfirmUninstall, 6, f, L"confirm_uninstall");
    finish_job();
    flow_assert(f, L"uninstall.notice", !g_win->apps_[6].installed.installed &&
                                            g_win->notice_ == L"LightExplorer was uninstalled.",
                L"Explorer uninstall finished");
    flow_png(f, L"02_unlinked_after_uninstall", L"main");
    set_release(6, L"", L"0.1.8", 3500000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::InstallApp, 6, f, L"install");
    finish_job();
    flow_assert(f, L"install.notice", g_win->apps_[6].installed.installed &&
                                          g_win->apps_[6].installed.version == L"0.1.8" &&
                                          g_win->notice_ == L"1 app installed.",
                L"Explorer install finished");
}

// -- Settings -----------------------------------------------------------------

void flow_app_compressor_lifecycle()
{
    const wchar_t* f = L"app_compressor_lifecycle";
    flow_begin();
    fake_install(7, L"0.2.0", true, false);
    sync_state();
    set_release(7, L"0.2.0", L"0.2.1", 4300000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 7, f, L"nav");
    flow_assert(f, L"page.compressor",
                g_win->page_ == MainWindow::Page::App && g_win->page_app_ == 7,
                L"sidebar Compressor opens LightCompressor page");
    flow_assert(f, L"entry.hots",
                has_hot(MainWindow::Action::OpenApp, 7) &&
                    has_hot(MainWindow::Action::UpdateApp, 7) &&
                    has_hot(MainWindow::Action::AskUninstall, 7),
                L"LightCompressor Open + Update row + Uninstall registered");
    flow_assert(f, L"entry.read_only", fakes::state().link_sent.empty(),
                L"LightCompressor page sends no LightLink commands");
    flow_png(f, L"01_installed_update", L"main");
    click_hot(MainWindow::Action::UpdateApp, 7, f, L"update");
    finish_job();
    flow_assert(f, L"update.version",
                g_win->apps_[7].installed.version == L"0.2.1" &&
                    !g_win->apps_[7].update_available &&
                    g_win->notice_ == L"1 app updated.",
                L"LightCompressor update finished + version refreshed");
    const int before = fakes::state().launch_calls;
    click_hot(MainWindow::Action::OpenApp, 7, f, L"open_row");
    flow_assert(f, L"open.launch", fakes::state().launch_calls == before + 1,
                L"Open LightCompressor launches");
    click_hot(MainWindow::Action::AskUninstall, 7, f, L"ask_uninstall");
    click_hot(MainWindow::Action::ConfirmUninstall, 7, f, L"confirm_uninstall");
    finish_job();
    flow_assert(f, L"uninstall.notice",
                !g_win->apps_[7].installed.installed &&
                    g_win->notice_ == L"LightCompressor was uninstalled.",
                L"LightCompressor uninstall finished");
    set_release(7, L"", L"0.2.1", 4300000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::InstallApp, 7, f, L"install");
    finish_job();
    flow_assert(f, L"install.notice",
                g_win->apps_[7].installed.installed &&
                    g_win->apps_[7].installed.version == L"0.2.1" &&
                    g_win->notice_ == L"1 app installed.",
                L"LightCompressor install finished");
}

// -- Settings -----------------------------------------------------------------

void flow_settings_toggles_modes()
{
    const wchar_t* f = L"settings_toggles_modes";
    flow_begin();
    fake_install(0, L"1.4.2", true, true);
    sync_state();
    set_release(0, L"1.4.2", L"1.4.2", 4200000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav");
    g_win->settings_.start_with_windows = false;
    g_win->settings_.check_updates_on_start = false;
    g_win->settings_.start_mode = core::StartMode::Minimized;
    g_win->rebuild_hot();
    flow_png(f, L"01_settings", L"main");
    flow_assert(f, L"startup.initial", !g_win->settings_.start_with_windows && g_win->settings_.start_mode == core::StartMode::Minimized,
                L"initial settings from reset_state");
    click_hot(MainWindow::Action::ToggleStartup, 0, f, L"toggle_startup_on");
    flow_assert(f, L"startup.on", fakes::state().autostart_calls == 1 && fakes::state().autostart_value &&
                                     g_win->settings_.start_with_windows && fakes::state().save_settings_calls == 1 &&
                                     fakes::state().saved_settings.start_with_windows,
                L"Start with Windows -> set_autostart(true) + save");
    click_hot(MainWindow::Action::ToggleStartup, 0, f, L"toggle_startup_off");
    flow_assert(f, L"startup.off", fakes::state().autostart_calls == 2 && !fakes::state().autostart_value &&
                                      !g_win->settings_.start_with_windows && fakes::state().save_settings_calls == 2,
                L"Start with Windows -> set_autostart(false) + save");
    click_hot(MainWindow::Action::ToggleStartupChecks, 0, f, L"toggle_checks");
    flow_assert(f, L"checks.on", g_win->settings_.check_updates_on_start && fakes::state().save_settings_calls == 3 &&
                                  fakes::state().saved_settings.check_updates_on_start,
                L"Check for updates on start toggled + saved");
    click_hot(MainWindow::Action::SetStartMode, 0, f, L"mode_silent");
    flow_assert(f, L"mode.silent", g_win->settings_.start_mode == core::StartMode::Silent &&
                                       fakes::state().save_settings_calls == 4 && fakes::state().hide_calls == 1 &&
                                       !fakes::state().apps[0].window_visible,
                L"Silent hides visible app window in place");
    click_hot(MainWindow::Action::SetStartMode, 1, f, L"mode_minimized");
    flow_assert(f, L"mode.minimized", g_win->settings_.start_mode == core::StartMode::Minimized &&
                                          fakes::state().save_settings_calls == 5,
                L"Minimized mode saved");
    click_hot(MainWindow::Action::SetStartMode, 2, f, L"mode_off");
    flow_assert(f, L"mode.off", g_win->settings_.start_mode == core::StartMode::Off &&
                                    fakes::state().save_settings_calls == 6,
                L"Off mode saved");
    click_hot(MainWindow::Action::OpenDataFolder, 0, f, L"open_data_folder");
    flow_assert(f, L"data_folder.opened", !fakes::state().shell_opened.empty() &&
                                              fakes::state().shell_opened.back() == L"open:C:\\Fake\\LightSuiteRender\\data",
                L"Open folder uses the isolated data folder path");
    click_hot(MainWindow::Action::OpenGithub, 0, f, L"open_github");
    flow_assert(f, L"github.opened", !fakes::state().shell_opened.empty() &&
                                         fakes::state().shell_opened.back() == L"url:https://github.com/LightSuite",
                L"GitHub Open -> shell_open_url");
    // Close to tray: explicit toggle in Startup, default off, persisted live.
    const int saves_ct = fakes::state().save_settings_calls;
    flow_assert(f, L"close_tray.default_off",
                !g_win->settings_.close_to_tray &&
                    has_hot(MainWindow::Action::ToggleCloseToTray, 0),
                L"Close to tray defaults off and lives in the Startup card");
    click_hot(MainWindow::Action::ToggleCloseToTray, 0, f, L"close_tray_on");
    flow_assert(f, L"close_tray.on",
                g_win->settings_.close_to_tray && fakes::state().saved_settings.close_to_tray &&
                    fakes::state().save_settings_calls == saves_ct + 1,
                L"Close to tray on -> persisted close_to_tray=1");
    flow_png(f, L"02_close_tray_on", L"main");
    click_hot(MainWindow::Action::ToggleCloseToTray, 0, f, L"close_tray_off");
    flow_assert(f, L"close_tray.off",
                !g_win->settings_.close_to_tray && !fakes::state().saved_settings.close_to_tray &&
                    fakes::state().save_settings_calls == saves_ct + 2,
                L"Close to tray off -> persisted close_to_tray=0");
    flow_png(f, L"03_after", L"main");
}

void flow_settings_overrides()
{
    const wchar_t* f = L"settings_overrides";
    flow_begin();
    for (int app = 0; app < MainWindow::kAppCount; ++app) {
        fake_install(app, L"1.0.0", false, false);
        g_win->settings_.app_start_mode[static_cast<size_t>(app)] = -1;
    }
    g_win->settings_.start_mode = core::StartMode::Off;
    sync_state();
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav");
    // Expander is collapsed by default; only installed apps appear when open.
    MainWindow::SettingsLayout lay = g_win->settings_layout();
    flow_assert(f, L"expander.collapsed_default",
                !g_win->settings_expander_open_ && lay.installed_count == 8 &&
                    lay.customized_count == 0 && has_hot(MainWindow::Action::ToggleCustomizeApps, 0) &&
                    !has_hot(MainWindow::Action::OpenAppStartMode, 0) &&
                    !has_hot(MainWindow::Action::SetAppStartMode, 0),
                L"8 installed apps, expander closed, summary all default, no dropdown hots");
    click_hot(MainWindow::Action::ToggleCustomizeApps, 0, f, L"expander_open");
    bool all_rows = g_win->settings_expander_open_;
    for (int app = 0; app < MainWindow::kAppCount; ++app)
        all_rows = all_rows && has_hot(MainWindow::Action::OpenAppStartMode, app);
    flow_assert(f, L"expander.rows_installed_scroll",
                all_rows && !has_hot(MainWindow::Action::OpenAppStartMode, 8) &&
                    !has_hot(MainWindow::Action::ResetAppStartModes, 0) &&
                    g_win->settings_scroll_ > 0,
                L"one row per installed app, Reset all hidden until customized, auto-scrolls");
    // Queue tap opens the one-line popup to the RIGHT and ensures it is visible.
    click_hot(MainWindow::Action::OpenAppStartMode, 0, f, L"app0_open_menu");
    lay = g_win->settings_layout();
    const int scr = g_win->settings_scroll_;
    flow_assert(f, L"dropdown.popup_open",
                g_win->dropdown_open_app_ == 0 && lay.menu_open &&
                    lay.menu.left >= lay.app_ctl[0].right &&
                    static_cast<int>(lay.menu.top) - scr >= lay.viewport_top &&
                    static_cast<int>(lay.menu.bottom) - scr <= lay.viewport_bottom &&
                    has_hot(MainWindow::Action::SetAppStartMode, 0) &&
                    has_hot(MainWindow::Action::SetAppStartMode, 1) &&
                    has_hot(MainWindow::Action::SetAppStartMode, 2) &&
                    has_hot(MainWindow::Action::SetAppStartMode, 3) &&
                    !has_hot(MainWindow::Action::SetAppStartMode, 4),
                L"popup opens to the right of the control, fully on-screen, 4 one-line items");
    flow_png(f, L"00_dropdown_open", L"main");
    // Clicking the open dropdown again toggles it closed without changing the mode.
    const int saves_menu = fakes::state().save_settings_calls;
    click_hot(MainWindow::Action::OpenAppStartMode, 0, f, L"app0_toggle_closed");
    flow_assert(f, L"dropdown.toggle_closed",
                g_win->dropdown_open_app_ == -1 && fakes::state().save_settings_calls == saves_menu &&
                    g_win->settings_.app_start_mode[0] == -1 && !has_hot(MainWindow::Action::SetAppStartMode, 0),
                L"second click on the control closes the popup without saving");
    // Default (global) + Silent / Minimized / Off cycles.
    const int expected[4] = { -1, 0, 1, 2 }; // 0=Default(-1), 1=Silent, 2=Minimized, 3=Off
    for (int choice : { 1, 2, 3, 0 }) {
        click_hot(MainWindow::Action::OpenAppStartMode, 0, f,
                  L"app0_open_" + std::to_wstring(choice));
        click_hot(MainWindow::Action::SetAppStartMode, choice, f, L"app0_choice" + std::to_wstring(choice));
        flow_assert(f, L"app0.choice" + std::to_wstring(choice),
                    g_win->settings_.app_start_mode[0] == expected[choice] &&
                        g_win->dropdown_open_app_ == -1,
                    L"per-app override stored, popup closed");
    }
    flow_assert(f, L"reset.hidden_when_default", !has_hot(MainWindow::Action::ResetAppStartModes, 0),
                L"Reset all only appears when an app is customized");
    click_hot(MainWindow::Action::OpenAppStartMode, 1, f, L"app1_open");
    click_hot(MainWindow::Action::SetAppStartMode, 1 * 4 + 3, f, L"app1_off");
    flow_assert(f, L"app1.off", g_win->settings_.app_start_mode[1] == 2, L"app 1 override Off");
    click_hot(MainWindow::Action::OpenAppStartMode, 2, f, L"app2_open");
    click_hot(MainWindow::Action::SetAppStartMode, 2 * 4 + 3, f, L"app2_off");
    flow_assert(f, L"app2.off", g_win->settings_.app_start_mode[2] == 2 &&
                                    has_hot(MainWindow::Action::ResetAppStartModes, 0),
                L"app 2 override Off; Reset all appears");
    flow_assert(f, L"settings.saved", fakes::state().save_settings_calls == 6, L"every override saved");
    flow_png(f, L"01_overrides", L"main");
    click_hot(MainWindow::Action::ResetAppStartModes, 0, f, L"reset_all");
    bool all_default = true;
    for (int app = 0; app < MainWindow::kAppCount; ++app)
        all_default = all_default && g_win->settings_.app_start_mode[app] == -1;
    flow_assert(f, L"reset.all_default",
                all_default && fakes::state().saved_settings.app_start_mode[1] == -1 &&
                    fakes::state().save_settings_calls == 7 &&
                    !has_hot(MainWindow::Action::ResetAppStartModes, 0),
                L"Reset all clears every override, persists once, hides Reset");
}

void flow_settings_dropdowns()
{
    const wchar_t* f = L"settings_dropdowns";
    flow_begin();
    for (int app = 0; app < MainWindow::kAppCount; ++app) {
        fake_install(app, L"1.0.0", false, false);
        g_win->settings_.app_start_mode[static_cast<size_t>(app)] = -1;
    }
    g_win->settings_.start_mode = core::StartMode::Silent;
    sync_state();
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav");
    click_hot(MainWindow::Action::ToggleCustomizeApps, 0, f, L"expander");

    const int expected[4] = { -1, 0, 1, 2 };
    const wchar_t* expected_label[4] = { L"Default (Silent)", L"Silent", L"Minimized", L"Off" };
    std::unordered_set<int> scrolls_seen;
    bool all_ok = true;
    bool all_menu_geom = true;
    bool all_labels = true;
    bool all_effective = true;
    int saves_before_loop = fakes::state().save_settings_calls;
    for (int app = 0; app < MainWindow::kAppCount; ++app) {
        for (int choice = 0; choice < 4; ++choice) {
            // Vary the scroll offset before opening each app/option dropdown.
            g_win->set_settings_scroll((app * 41 + choice * 97) % 420);
            MainWindow::SettingsLayout pre = g_win->settings_layout();
            g_win->ensure_settings_visible(pre.app_row[static_cast<size_t>(app)].top,
                                          pre.app_row[static_cast<size_t>(app)].bottom);
            scrolls_seen.insert(g_win->settings_scroll_);
            pre = g_win->settings_layout();
            const RECT ctlv = g_win->settings_viewport_rect(
                pre.app_ctl[static_cast<size_t>(app)]);
            const int ox = (ctlv.left + ctlv.right) / 2;
            const int oy = (ctlv.top + ctlv.bottom) / 2;
            const std::wstring open_id =
                L"app" + std::to_wstring(app) + L"_open" + std::to_wstring(choice);
            click_logical_at(ox, oy, f, open_id);
            const MainWindow::SettingsLayout ml = g_win->settings_layout();
            const int scroll = g_win->settings_scroll_;
            const bool opened = g_win->dropdown_open_app_ == app && ml.menu_open &&
                                ml.menu_app == app;
            const bool geom = ml.menu.left >= ml.app_ctl[static_cast<size_t>(app)].right &&
                              static_cast<int>(ml.menu.top) - scroll >= ml.viewport_top &&
                              static_cast<int>(ml.menu.bottom) - scroll <= ml.viewport_bottom;
            const std::wstring option_id =
                L"app" + std::to_wstring(app) + L"_choice" + std::to_wstring(choice);
            if (!opened || !geom) {
                flow_assert(f, option_id + L".open", false,
                            L"dropdown did not open visible to the right of control");
            }
            const int cx = (ml.item[choice].left + ml.item[choice].right) / 2;
            const int cy = (ml.item[choice].top + ml.item[choice].bottom) / 2 - scroll;
            const bool contains = g_win->settings_menu_contains_logical(cx, cy);
            const MainWindow::Key key_at = g_win->find_hot(g_win->S(cx), g_win->S(cy));
            const bool hit = key_at.action == MainWindow::Action::SetAppStartMode &&
                             key_at.arg == app * 4 + choice;
            click_logical_at(cx, cy, f, option_id);
            const wchar_t* label = expected_label[choice];
            const core::StartMode eff =
                expected[choice] < 0 ? core::StartMode::Silent
                                     : static_cast<core::StartMode>(expected[choice]);
            const bool applied =
                g_win->settings_.app_start_mode[static_cast<size_t>(app)] == expected[choice] &&
                fakes::state().saved_settings.app_start_mode[static_cast<size_t>(app)] ==
                    expected[choice] &&
                g_win->dropdown_open_app_ == -1 &&
                !g_win->settings_menu_contains_logical(cx, cy) &&
                !has_hot(MainWindow::Action::SetAppStartMode, app * 4 + choice);
            const std::wstring label_text =
                app_mode_control_label(g_win->settings_, app);
            const bool label_ok = label_text == label;
            const bool eff_ok =
                core::effective_start_mode(g_win->settings_, static_cast<core::AppId>(app)) == eff;
            all_ok = all_ok && opened && geom && contains && hit && applied;
            all_menu_geom = all_menu_geom && geom && contains && hit;
            all_labels = all_labels && label_ok;
            all_effective = all_effective && eff_ok;
        }
    }
    flow_assert(f, L"dropdown.all_apps_all_options", all_ok && scrolls_seen.size() >= 4 &&
                                                        fakes::state().save_settings_calls > saves_before_loop,
                L"all 8 apps x 4 options at varied scroll offsets open at layout coords, apply/persist, close");
    flow_assert(f, L"dropdown.geometry_scroll_single_source", all_menu_geom,
                L"painted menu rect, scrolled viewport hit-test and click precheck use one geometry");
    flow_assert(f, L"dropdown.labels_effective_mode", all_labels && all_effective,
                L"control label and effective start mode update immediately per app override");
    // Global vs override distinction: Default follows the global Silent mode;
    // Silent/Minimized/Off override it without touching the global setting.
    {
        for (int app = 0; app < MainWindow::kAppCount; ++app)
            g_win->settings_.app_start_mode[static_cast<size_t>(app)] = -1;
        g_win->rebuild_hot();
        g_win->settings_.start_mode = core::StartMode::Silent;
        g_win->set_settings_scroll(80);
        auto open_app0_menu = [&](const std::wstring& id) {
            MainWindow::SettingsLayout p = g_win->settings_layout();
            g_win->ensure_settings_visible(p.app_row[0].top, p.app_row[0].bottom);
            p = g_win->settings_layout();
            const RECT c = g_win->settings_viewport_rect(p.app_ctl[0]);
            click_logical_at((c.left + c.right) / 2, (c.top + c.bottom) / 2, f, id);
        };
        auto click_option = [&](int choice, const std::wstring& id) {
            const MainWindow::SettingsLayout ml = g_win->settings_layout();
            const int scroll = g_win->settings_scroll_;
            const int cx = (ml.item[choice].left + ml.item[choice].right) / 2;
            const int cy = (ml.item[choice].top + ml.item[choice].bottom) / 2 - scroll;
            click_logical_at(cx, cy, f, id);
        };
        open_app0_menu(L"global_open");
        click_option(0, L"global_default");
        const bool d0 = g_win->settings_.app_start_mode[0] == -1 &&
                        g_win->settings_.start_mode == core::StartMode::Silent &&
                        app_mode_control_label(g_win->settings_, 0) == L"Default (Silent)";
        // Reopen and override Off; global stays Silent.
        open_app0_menu(L"override_open");
        click_option(3, L"override_off");
        const bool d1 = g_win->settings_.app_start_mode[0] == 2 &&
                        g_win->settings_.start_mode == core::StartMode::Silent &&
                        app_mode_control_label(g_win->settings_, 0) == L"Off" &&
                        core::effective_start_mode(g_win->settings_, core::AppId::Apm) ==
                            core::StartMode::Off &&
                        app_mode_control_label(g_win->settings_, 1) == L"Default (Silent)";
        flow_assert(f, L"dropdown.global_vs_override", d0 && d1,
                    L"Default follows global Silent; per-app Off overrides only that app");
    }
    // Outside clicks: empty/header, other row, same control, client right-click,
    // Esc, wheel, focus loss and page/tab change all close with no command fired.
    {
        for (int app = 0; app < MainWindow::kAppCount; ++app)
            g_win->settings_.app_start_mode[static_cast<size_t>(app)] = -1;
        g_win->rebuild_hot();
        for (int app : { 2, 5 }) {
            g_win->set_settings_scroll(app == 2 ? 0 : 180);
            MainWindow::SettingsLayout pre = g_win->settings_layout();
            g_win->ensure_settings_visible(pre.app_row[static_cast<size_t>(app)].top,
                                          pre.app_row[static_cast<size_t>(app)].bottom);
            pre = g_win->settings_layout();
            (void)pre;
            auto open_menu = [&]() {
                MainWindow::SettingsLayout lc = g_win->settings_layout();
                g_win->ensure_settings_visible(lc.app_row[static_cast<size_t>(app)].top,
                                              lc.app_row[static_cast<size_t>(app)].bottom);
                lc = g_win->settings_layout();
                const RECT ctlv =
                    g_win->settings_viewport_rect(lc.app_ctl[static_cast<size_t>(app)]);
                click_logical_at((ctlv.left + ctlv.right) / 2, (ctlv.top + ctlv.bottom) / 2, f,
                                 L"outside_open" + std::to_wstring(app));
                return g_win->dropdown_open_app_ == app;
            };
                       // 1) Empty/header point outside menu.
            const int saves0 = fakes::state().save_settings_calls;
            const int mode0 = g_win->settings_.app_start_mode[static_cast<size_t>(app)];
            bool ok_out = open_menu();
            const int scroll0 = g_win->settings_scroll_;
            MainWindow::SettingsLayout ml = g_win->settings_layout();
            const int out_x = static_cast<int>(ml.menu.right) + 12;
            const int out_y = 24;
            const bool clicked_out = click_logical_at(out_x, out_y, f, L"outside_empty");
            ok_out = ok_out && clicked_out && g_win->dropdown_open_app_ == -1 &&
                     g_win->settings_.app_start_mode[static_cast<size_t>(app)] == mode0 &&
                     fakes::state().save_settings_calls == saves0 &&
                     g_win->settings_scroll_ == scroll0 &&
                     g_win->page_ == MainWindow::Page::Settings &&
                     !has_hot(MainWindow::Action::SetAppStartMode, app * 4);
            // 2) Click another app row: closes and is consumed (does not open
            // or apply anything); a second click opens that other dropdown.
            const int other = app == 2 ? 5 : 2;
            auto other_row_point = [&]() {
                MainWindow::SettingsLayout p = g_win->settings_layout();
                g_win->ensure_settings_visible(p.app_row[static_cast<size_t>(other)].top,
                                               p.app_row[static_cast<size_t>(other)].bottom);
                p = g_win->settings_layout();
                const RECT r =
                    g_win->settings_viewport_rect(p.app_row[static_cast<size_t>(other)]);
                return POINT{ static_cast<int>(r.left) + 24, (r.top + r.bottom) / 2 };
            };
            const bool opened2 = open_menu();
            ok_out = ok_out && opened2;
            POINT other_pt = other_row_point();
            click_logical_at(other_pt.x, other_pt.y, f, L"outside_other_row");
            ok_out = ok_out && g_win->dropdown_open_app_ == -1 &&
                     g_win->settings_.app_start_mode[static_cast<size_t>(other)] == -1 &&
                     !has_hot(MainWindow::Action::SetAppStartMode, other * 4);
            // Open the other dropdown with a fresh click, then same-button
            // toggle closes it without saving.
            other_pt = other_row_point();
            click_logical_at(other_pt.x, other_pt.y, f, L"other_row_open");
            ok_out = ok_out && g_win->dropdown_open_app_ == other;
            const MainWindow::SettingsLayout cur_lay = g_win->settings_layout();
            const RECT octl = g_win->settings_viewport_rect(
                cur_lay.app_ctl[static_cast<size_t>(other)]);
            click_logical_at((octl.left + octl.right) / 2, (octl.top + octl.bottom) / 2, f,
                             L"same_button_toggle");
            ok_out = ok_out && g_win->dropdown_open_app_ == -1 &&
                     fakes::state().save_settings_calls == saves0;
            // 3) Client right-click closes and is consumed.
            const bool opened3 = open_menu();
            ok_out = ok_out && opened3;
            g_win->wnd_proc(WM_RBUTTONDOWN, 0, 0);
            ok_out = ok_out && g_win->dropdown_open_app_ == -1 &&
                     g_win->settings_.app_start_mode[static_cast<size_t>(app)] == mode0;
            // 4) Esc closes.
            const bool opened4 = open_menu();
            ok_out = ok_out && opened4;
            g_win->wnd_proc(WM_KEYDOWN, VK_ESCAPE, 0);
            ok_out = ok_out && g_win->dropdown_open_app_ == -1 &&
                     g_win->settings_.app_start_mode[static_cast<size_t>(app)] == mode0;
            // 5) Wheel closes without scrolling.
            const bool opened5 = open_menu();
            ok_out = ok_out && opened5;
            const int scroll_before_wheel = g_win->settings_scroll_;
            g_win->wnd_proc(WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA), 0);
            ok_out = ok_out && g_win->dropdown_open_app_ == -1 &&
                     g_win->settings_scroll_ == scroll_before_wheel;
            // 6) Focus loss / window switch closes.
            const bool opened6 = open_menu();
            ok_out = ok_out && opened6;
            g_win->wnd_proc(WM_ACTIVATE, MAKEWPARAM(WA_INACTIVE, 0), 0);
            ok_out = ok_out && g_win->dropdown_open_app_ == -1 &&
                     g_win->settings_.app_start_mode[static_cast<size_t>(app)] == mode0;
            // 7) Tab/page change closes.
            const bool opened7 = open_menu();
            ok_out = ok_out && opened7;
            click_hot(MainWindow::Action::NavHome, 0, f, L"tab_close");
            ok_out = ok_out && g_win->dropdown_open_app_ == -1;
            click_hot(MainWindow::Action::NavSettings, 0, f, L"tab_back");
            // Re-open expander after tab return (state persists, but re-assert).
            if (!g_win->settings_expander_open_)
                click_hot(MainWindow::Action::ToggleCustomizeApps, 0, f, L"expander_reopen");
            flow_assert(f, L"outside.close_variants_" + std::to_wstring(app), ok_out,
                        L"empty/other-row/same-button/right-click/Esc/wheel/focus/tab close with no command");
        }
    }
    // Reset all: visible after overrides, outside click while a menu is open
    // does not trigger Reset (menu closes only), second click resets all once.
    {
        g_win->settings_.app_start_mode[3] = 2;
        g_win->settings_.app_start_mode[5] = 0;
        g_win->rebuild_hot();
        MainWindow::SettingsLayout lay = g_win->settings_layout();
        // Open a dropdown first (last installed row near Reset); click on
        // Reset only dismisses the dropdown, no Reset command fires.
        const int last_app = lay.installed_count > 0
                                 ? lay.installed[static_cast<size_t>(lay.installed_count - 1)]
                                 : 0;
        g_win->ensure_settings_visible(lay.app_row[static_cast<size_t>(last_app)].top,
                                       lay.reset_button.bottom);
        lay = g_win->settings_layout();
        const RECT ctl = g_win->settings_viewport_rect(
            lay.app_ctl[static_cast<size_t>(last_app)]);
        click_logical_at((ctl.left + ctl.right) / 2, (ctl.top + ctl.bottom) / 2, f,
                         L"reset_open_menu");
        const bool menu_was_open = g_win->dropdown_open_app_ == last_app;
        const int saves_before_reset = fakes::state().save_settings_calls;
        lay = g_win->settings_layout();
        const RECT reset_now = g_win->settings_viewport_rect(lay.reset_button);
        click_logical_at((reset_now.left + reset_now.right) / 2,
                         (reset_now.top + reset_now.bottom) / 2, f, L"reset_while_menu");
        const bool not_reset_yet =
            g_win->dropdown_open_app_ == -1 && g_win->settings_.app_start_mode[3] == 2 &&
            g_win->settings_.app_start_mode[5] == 0 &&
            fakes::state().save_settings_calls == saves_before_reset;
        // Now click Reset all with no menu open: clears all + persists once.
        g_win->ensure_settings_visible(lay.reset_button.top, lay.reset_button.bottom);
        lay = g_win->settings_layout();
        const RECT reset2 = g_win->settings_viewport_rect(lay.reset_button);
        click_logical_at((reset2.left + reset2.right) / 2, (reset2.top + reset2.bottom) / 2, f,
                         L"reset_click");
        bool all_default = true;
        for (int app = 0; app < MainWindow::kAppCount; ++app)
            all_default = all_default && g_win->settings_.app_start_mode[app] == -1 &&
                           fakes::state().saved_settings.app_start_mode[app] == -1;
        flow_assert(f, L"reset.all_via_layout",
                    menu_was_open && not_reset_yet && all_default &&
                        fakes::state().save_settings_calls == saves_before_reset + 1 &&
                        !has_hot(MainWindow::Action::ResetAppStartModes, 0),
                    L"Reset all requires a real click, clears every override, persists once, hides");
    }
    flow_png(f, L"01_after_dropdowns", L"main");
}

void flow_responsive_resize()
{
    const wchar_t* f = L"responsive_resize";
    flow_begin();
    for (int app = 0; app < MainWindow::kAppCount; ++app)
        fake_install(app, L"1.0.0", false, false);
    sync_state();
    int dbg_reason = 0;
    (void)dbg_reason;
    auto bounds_ok = [&]() -> bool {
        const int cx = g_win->content_x();
        const int cw = g_win->content_w();
        const int right = cx + cw;
        bool ok = g_win->client_w_ >= 800 && g_win->client_h_ >= 620;
        if (!ok) dbg_reason = 1;
        bool sb = g_win->sidebar_settings_bottom() <= g_win->client_h_;
        if (!sb && !dbg_reason) dbg_reason = 2;
        ok = ok && sb;
        for (int i = 0; i < MainWindow::kAppCount; ++i) {
            const HotRect nav = find_hot_rect(MainWindow::Action::NavApp, i);
            const bool nok = nav.found && nav.r.bottom <= g_win->client_h_;
            if (!nok && !dbg_reason) dbg_reason = 3;
            ok = ok && nok;
        }
        if (g_win->page_ == MainWindow::Page::Home) {
            const int cols = g_win->home_columns();
            const bool cok = cols >= 2 && g_win->home_card_w() >= 200;
            if (!cok && !dbg_reason) dbg_reason = 4;
            ok = ok && cok;
            for (int i = 0; i < MainWindow::kAppCount; ++i) {
                const HotRect r = find_hot_rect(MainWindow::Action::CardOpen, i);
                const bool rok = r.found && r.r.left >= cx && r.r.right <= right &&
                                 r.r.bottom <= g_win->strip_top();
                if (!rok && !dbg_reason) dbg_reason = 5 + i;
                ok = ok && rok;
            }
            const HotRect r0 = find_hot_rect(MainWindow::Action::CardOpen, 0);
            const HotRect r1 = find_hot_rect(MainWindow::Action::CardOpen, 1);
            const HotRect r2 = find_hot_rect(MainWindow::Action::CardOpen, 2);
            const bool rowok = std::abs(r0.r.top - r1.r.top) <= 1 &&
                (cols >= 3 ? std::abs(r0.r.top - r2.r.top) <= 1 : r2.r.top > r0.r.top);
            if (!rowok && !dbg_reason) dbg_reason = 20;
            ok = ok && rowok;
            const int lx = (r0.r.left + r0.r.right) / 2;
            const int ly = (r0.r.top + r0.r.bottom) / 2;
            const MainWindow::Key k = g_win->find_hot(g_win->S(lx), g_win->S(ly));
            const bool hitok = k.action == MainWindow::Action::CardOpen && k.arg == 0;
            if (!hitok && !dbg_reason) dbg_reason = 21;
            ok = ok && hitok;
        } else if (g_win->page_ == MainWindow::Page::Settings) {
            const MainWindow::SettingsLayout L = g_win->settings_layout();
            bool sok = L.startup_card.left == cx && L.startup_card.right <= right;
            sok = sok && L.appearance_card.right <= right && L.github_card.right <= right &&
                  L.update_card.right <= right && L.ready_card.right <= right &&
                  L.data_card.right <= right;
            sok = sok && L.viewport_bottom == g_win->strip_top() - 8;
            if (g_win->set_right_x() == cx)
                sok = sok && L.update_card.top >= L.appearance_card.bottom;
            else
                sok = sok && L.update_card.left >= L.startup_card.right + 15;
            if (L.scrollbar_visible)
                sok = sok && L.scrollbar_x + 8 <= g_win->client_w_;
            if (!sok && !dbg_reason) dbg_reason = 30;
            ok = ok && sok;
        } else if (g_win->page_ == MainWindow::Page::App) {
            const MainWindow::CtrlLayout cl = g_win->compute_controls(0);
            bool aok = !cl.visible || cl.top > 0;
            for (const auto& b : cl.btns)
                aok = aok && b.r.right <= cx + 324 && b.r.left >= cx;
            const HotRect ask = find_hot_rect(MainWindow::Action::AskUninstall, 0);
            aok = aok && ask.found && ask.r.left >= cx && ask.r.right <= right;
            const HotRect open = find_hot_rect(MainWindow::Action::OpenApp, 0);
            aok = aok && open.found && open.r.left >= cx && open.r.right <= right;
            ok = ok && aok;
        }
        return ok;
    };

    g_win->set_client_layout_size(800, 640);
    click_hot(MainWindow::Action::NavHome, 0, f, L"nav_home");
    const bool home_small = bounds_ok() && g_win->home_columns() == 2;
    g_win->set_client_layout_size(1366, 768);
    const bool home_laptop = bounds_ok() && g_win->home_columns() == 3;
    g_win->set_client_layout_size(1600, 900);
    const bool home_fhd = bounds_ok() && g_win->home_columns() == 3;
    g_win->set_client_layout_size(1920, 1080);
    const bool home_large = bounds_ok() && g_win->home_columns() == 3;
    flow_assert(f, L"resize.home_reflow",
                home_small && home_laptop && home_fhd && home_large,
                L"Home grid keeps 2/3 columns inside content above strip at 800x640, 1366x768, 1600x900, 1920x1080");

    g_win->set_client_layout_size(800, 640);
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav_settings_small");
    MainWindow::SettingsLayout Lsmall = g_win->settings_layout();
    const bool stacked = g_win->set_right_x() == g_win->content_x();
    const bool settings_small =
        bounds_ok() && stacked && Lsmall.max_scroll > 0 &&
        Lsmall.update_card.top >= Lsmall.appearance_card.bottom;
    // Dropdown still opens to the right and stays inside the small client.
    click_hot(MainWindow::Action::ToggleCustomizeApps, 0, f, L"expander_small");
    g_win->ensure_settings_visible(Lsmall.expander_row.top, Lsmall.expander_row.bottom);
    MainWindow::SettingsLayout pre = g_win->settings_layout();
    g_win->ensure_settings_visible(pre.app_row[0].top, pre.app_row[0].bottom);
    click_hot(MainWindow::Action::OpenAppStartMode, 0, f, L"open_menu_small");
    const MainWindow::SettingsLayout ml = g_win->settings_layout();
    const bool menu_small_ok =
        ml.menu_open && ml.menu.right <= g_win->content_x() + g_win->content_w() - 8 &&
        ml.menu.left >= g_win->content_x() + 8 &&
        static_cast<int>(ml.menu.bottom) - g_win->settings_scroll_ <= g_win->set_view_bottom();
    g_win->settings_menu_press(static_cast<int>(ml.menu.right) + 4, 70);
    const bool menu_closed = g_win->dropdown_open_app_ == -1;
    g_win->set_client_layout_size(1600, 900);
    const MainWindow::SettingsLayout Llarge = g_win->settings_layout();
    const bool stacked_large = g_win->set_right_x() == g_win->content_x();
    const bool settings_large =
        bounds_ok() && !stacked_large && Llarge.update_card.left >= Llarge.startup_card.right + 15 &&
        Llarge.startup_card.right < Llarge.update_card.right;
    flow_assert(f, L"resize.settings_adaptive",
                settings_small && menu_small_ok && menu_closed && settings_large,
                L"Settings stacks/scrolls at 800x640 and returns to two responsive columns at 1600x900");

    g_win->set_client_layout_size(800, 640);
    click_hot(MainWindow::Action::NavApp, 0, f, L"nav_app_small");
    const bool app_small = bounds_ok();
    g_win->set_client_layout_size(1600, 900);
    const bool app_large = bounds_ok();
    flow_assert(f, L"resize.app_adaptive", app_small && app_large,
                L"App page controls/rows/hots stay inside content at small and large sizes");

    g_win->set_client_layout_size(1920, 1080);
    click_hot(MainWindow::Action::NavHome, 0, f, L"nav_home_max");
    const bool max_ok = bounds_ok();
    g_win->set_client_layout_size(960, 698);
    const bool restore_ok = bounds_ok() && g_win->home_columns() == 2;
    const int old_dpi = g_win->dpi_;
    g_win->dpi_ = 144;
    g_win->fonts_ = make_suite_fonts(144);
    g_win->set_client_layout_size(800, 640);
    const bool dpi_ok = bounds_ok();
    g_win->dpi_ = old_dpi;
    g_win->fonts_ = make_suite_fonts(old_dpi);
    g_win->set_client_layout_size(960, 698);
    flow_assert(f, L"resize.maximize_restore_dpi", max_ok && restore_ok && dpi_ok,
                L"hit-test/layout stay valid after maximize, restore to 960x698 and DPI scale change");

    // Status strip band is reserved only while a notice/job strip is shown;
    // otherwise Settings/content uses the full height with no blank band.
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav_settings_strip");
    g_win->clear_notice();
    const MainWindow::SettingsLayout Ln = g_win->settings_layout();
    const bool strip_hidden_ok =
        g_win->strip_top() == g_win->client_h_ - 16 &&
        Ln.viewport_bottom == g_win->client_h_ - 24 &&
        (!Ln.scrollbar_visible ||
         Ln.scrollbar_track_y + Ln.scrollbar_track_h == Ln.viewport_bottom);
    g_win->set_notice(L"Test notice", false);
    const MainWindow::SettingsLayout Ls = g_win->settings_layout();
    const bool strip_shown_ok =
        g_win->strip_top() == g_win->client_h_ - 66 &&
        Ls.viewport_bottom == g_win->client_h_ - 74;
    g_win->clear_notice();
    const MainWindow::SettingsLayout Lr = g_win->settings_layout();
    const bool strip_restored_ok =
        g_win->strip_top() == g_win->client_h_ - 16 &&
        Lr.viewport_bottom == g_win->client_h_ - 24;
    flow_assert(f, L"resize.strip_reclaimed",
                strip_hidden_ok && strip_shown_ok && strip_restored_ok,
                L"no blank bottom strip band when idle; strip reserves space only while notice/job active");
}

void flow_settings_suite_update()
{
    const wchar_t* f = L"settings_suite_update";
    flow_begin();
    sync_state();
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav");
    set_suite_release(L"9.9.9");
    g_win->rebuild_hot();
    flow_assert(f, L"update.available_hot", has_hot(MainWindow::Action::SuiteUpdateAction) &&
                                                g_win->suite_update_available() && g_win->suite_update_ready() &&
                                                g_win->suite_update_label() == L"Download & Install",
                L"Settings shows Download & Install for a newer LightSuite release");
    flow_png(f, L"01_update_available", L"main");
    click_hot(MainWindow::Action::SuiteUpdateAction, 0, f, L"click_install");
    flow_assert(f, L"job.started", g_win->job_active_ && g_win->job_type_ == MainWindow::JobType::SelfUpdate &&
                                       g_win->job_index_ == MainWindow::kAppCount,
                L"self-update job started");
    flow_png(f, L"02_update_running", L"main");
    finish_job();
    flow_assert(f, L"job.installed", fakes::state().self_update_calls == 1 && g_win->notice_visible_ &&
                                         !g_win->notice_error_ && g_win->notice_ == L"LightSuite update installed." &&
                                         g_win->suite_install_error_.empty(),
                L"self-update finished with success notice");
    fakes::state().job_ok = false;
    fakes::state().job_message = L"Elevation was canceled.";
    click_hot(MainWindow::Action::SuiteUpdateAction, 0, f, L"click_fail");
    finish_job();
    flow_assert(f, L"job.error", fakes::state().self_update_calls == 2 && g_win->notice_visible_ &&
                                     g_win->notice_error_ && g_win->notice_ == L"Elevation was canceled." &&
                                     g_win->suite_install_error_ == L"Elevation was canceled.",
                L"self-update failure goes verbatim to strip and Settings error");
    flow_png(f, L"03_update_error", L"main");
    fakes::state().job_ok = true;
    fakes::state().job_message.clear();
}

// -- Quick panel / tray -------------------------------------------------------

void flow_quick_rows()
{
    const wchar_t* f = L"quick_rows";
    flow_begin();
    base_mixed();
    sync_state();
    g_win->quick_rebuild_hot();
    flow_assert(f, L"hots.header_rows_footer", has_quick(MainWindow::Action::CheckUpdates) &&
                                                   has_quick(MainWindow::Action::NavApp, 0) &&
                                                   has_quick(MainWindow::Action::NavApp, 4) &&
                                                   has_quick(MainWindow::Action::NavApp, 5) &&
                                                   has_quick(MainWindow::Action::NavApp, 6) &&
                                                   has_quick(MainWindow::Action::NavApp, 7) &&
                                                   has_quick(MainWindow::Action::PanelOpenMain),
                L"refresh + 8 rows + footer registered");
    flow_assert(f, L"hots.actions", has_quick(MainWindow::Action::CardAction, 0) &&
                                       has_quick(MainWindow::Action::CardAction, 4) &&
                                       has_quick(MainWindow::Action::CardAction, 6) &&
                                       has_quick(MainWindow::Action::CardAction, 7),
                L"trailing actions registered");
    flow_png(f, L"01_quick", L"quick");
    click_quick(MainWindow::Action::NavApp, 1, f, L"row_apo");
    flow_assert(f, L"row.opens_page", g_win->page_ == MainWindow::Page::App && g_win->page_app_ == 1,
                L"row click opens app page");
    flow_png(f, L"02_after_row_click", L"main");
}

void flow_quick_actions()
{
    const wchar_t* f = L"quick_actions";
    flow_begin();
    fake_uninstalled(0);
    fake_install(1, L"2.0.1", true, false);  // Open
    fake_install(2, L"2.0.1", false, false); // Update (release below)
    fake_uninstalled(3);                     // Install (release below)
    fake_install(4, L"0.4.0", true, true);   // Close
    sync_state();
    set_release(1, L"2.0.1", L"2.0.1", 1000);
    set_release(2, L"2.0.1", L"2.1.0", 1000);
    set_release(3, L"", L"1.7.3", 1000);
    set_release(4, L"0.4.0", L"0.4.0", 1000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    g_win->quick_rebuild_hot();
    flow_png(f, L"01_quick_actions", L"quick");
    click_quick(MainWindow::Action::CardAction, 1, f, L"open");
    flow_assert(f, L"open.launched", fakes::state().launch_calls == 1, L"row Open launches");
    click_quick(MainWindow::Action::CardAction, 2, f, L"update");
    flow_assert(f, L"update.job", g_win->job_active_ && g_win->job_type_ == MainWindow::JobType::Install,
                L"row Update starts job");
    finish_job();
    g_win->quick_rebuild_hot();
    flow_assert(f, L"update.notice", g_win->notice_ == L"1 app updated." &&
                                         g_win->apps_[2].installed.version == L"2.1.0",
                L"update finished + notice");
    flow_png(f, L"02_quick_after_update", L"quick");
    click_quick(MainWindow::Action::CardAction, 3, f, L"install");
    finish_job();
    g_win->quick_rebuild_hot();
    flow_assert(f, L"install.notice", g_win->notice_ == L"1 app installed." &&
                                         g_win->apps_[3].installed.installed,
                L"install finished + notice");
    click_quick(MainWindow::Action::CardAction, 4, f, L"close");
    flow_assert(f, L"close.called", fakes::state().close_calls == 1, L"row Close -> close_app");
    click_quick(MainWindow::Action::PanelOpenMain, 0, f, L"footer");
    flow_assert(f, L"footer.home", g_win->page_ == MainWindow::Page::Home, L"footer opens main (stays Home)");
    flow_assert(f, L"refresh.available", has_quick(MainWindow::Action::CheckUpdates), L"refresh glyph hot");
}

void flow_quick_busy()
{
    const wchar_t* f = L"quick_progress";
    flow_begin();
    base_mixed();
    sync_state();
    g_win->job_active_ = true;
    g_win->job_type_ = MainWindow::JobType::Install;
    g_win->job_status_ = L"Downloading LightCleaner v0.4.0...";
    g_win->job_percent_ = 100;
    g_win->rebuild_hot();
    g_win->quick_rebuild_hot();
    flow_assert(f, L"busy.hots", !has_quick(MainWindow::Action::CheckUpdates) &&
                                     !has_quick(MainWindow::Action::CardAction, 0) &&
                                     has_quick(MainWindow::Action::NavApp, 0) &&
                                     has_quick(MainWindow::Action::PanelOpenMain),
                L"job line: no refresh/actions, rows + footer kept");
    flow_png(f, L"01_quick_progress", L"quick");
    click_quick(MainWindow::Action::PanelOpenMain, 0, f, L"footer_busy");
    flow_assert(f, L"footer.click", g_win->page_ == MainWindow::Page::Home, L"footer click works while busy");
}

void flow_tray_hits()
{
    const wchar_t* f = L"tray_hits";
    flow_begin();
    base_mixed();
    sync_state();
    click_hot(MainWindow::Action::NavSettings, 0, f, L"go_settings");
    g_win->on_tray_message(0, WM_LBUTTONUP);
    flow_assert(f, L"single.arms_pending", g_win->tray_click_pending_, L"single click arms the panel timer");
    g_win->on_tray_message(0, WM_LBUTTONDBLCLK);
    flow_assert(f, L"double.opens_main", !g_win->tray_click_pending_ && g_win->page_ == MainWindow::Page::Settings,
                L"double click opens main (page preserved)");
    flow_png(f, L"01_after_dblclick", L"main");
    std::printf("FLOW_NOT_COVERED tray.modal_menu (TrackPopupMenuEx needs HWND)\n");
    std::printf("FLOW_NOT_COVERED tray.panel_toggle_timer (WM_TIMER 2 + quick HWND)\n");
}

// -- Strip / notices / edges --------------------------------------------------

void flow_strip_states()
{
    const wchar_t* f = L"strip_notices";
    flow_begin();
    base_mixed();
    sync_state();
    g_win->notice_ = L"Installed LightAPM v12.345.6789 and updated LightAPO successfully.";
    g_win->notice_error_ = false;
    g_win->notice_visible_ = true;
    g_win->rebuild_hot();
    flow_png(f, L"01_notice_success", L"main");
    g_win->notice_visible_ = false;
    g_win->job_active_ = true;
    g_win->job_type_ = MainWindow::JobType::Install;
    g_win->job_status_ = L"Downloading LightAPO v2.1.0...";
    g_win->job_percent_ = 42;
    g_win->rebuild_hot();
    flow_assert(f, L"progress.cancel_hot", has_hot(MainWindow::Action::CancelJob), L"Cancel shown while downloading");
    flow_png(f, L"02_progress", L"main");
    g_win->job_type_ = MainWindow::JobType::Uninstall;
    g_win->job_status_ = L"Uninstalling LightAPO...";
    g_win->job_percent_ = -1;
    g_win->rebuild_hot();
    flow_assert(f, L"indeterminate.no_cancel", !has_hot(MainWindow::Action::CancelJob),
                L"Cancel hidden for indeterminate uninstall");
    flow_png(f, L"03_indeterminate", L"main");
    g_win->job_active_ = false;
    g_win->job_type_ = MainWindow::JobType::None;
    g_win->notice_ = L"Could not check for updates. Check your connection and try again.";
    g_win->notice_error_ = true;
    g_win->notice_visible_ = true;
    g_win->rebuild_hot();
    flow_png(f, L"04_notice_error", L"main");
}

void flow_edges()
{
    const wchar_t* f = L"edges";
    flow_begin();
    for (int i = 0; i < MainWindow::kAppCount; ++i)
        fake_uninstalled(i);
    sync_state();
    g_win->notice_ = L"Could not check for updates. Check your connection and try again.";
    g_win->notice_error_ = true;
    g_win->notice_visible_ = true;
    g_win->rebuild_hot();
    bool enabled = false, is_check = false;
    flow_assert(f, L"empty.offline", g_win->hero_primary_label(enabled, is_check) == L"Retry check" &&
                                         has_hot(MainWindow::Action::HeroPrimary) &&
                                         !has_hot(MainWindow::Action::CheckUpdates),
                L"empty + offline error -> Retry check only");
    flow_png(f, L"01_empty_offline", L"main");

    fake_install(0, L"1.0.0", false, false);
    sync_state();
    g_win->apps_[0].release_ok = false;
    g_win->apps_[0].release_error = true;
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 0, f, L"nav_offline_app");
    flow_assert(f, L"offline.row_retry", has_hot(MainWindow::Action::CheckUpdates, 0), L"app page Retry row");
    flow_png(f, L"02_app_offline_retry", L"main");

    fake_install(1, L"2026.12.27.1", true, false);
    sync_state();
    set_release(1, L"2026.12.27.1", L"2027.1.1.9999", 987654321);
    g_win->apps_[1].installed.install_dir =
        L"C:\\Fake\\A Very Long Installation Directory Name That Exceeds The Row Width\\LightAPO";
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 1, f, L"nav_long");
    flow_assert(f, L"long.version_update", g_win->apps_[1].update_available && has_hot(MainWindow::Action::UpdateApp, 1),
                L"long versions still detect + expose Update");
    flow_png(f, L"03_long_versions", L"main");

    fake_uninstalled(2);
    sync_state();
    set_release(2, L"", L"0.9.0", 3100000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();
    click_hot(MainWindow::Action::NavApp, 2, f, L"nav_notinstalled");
    flow_assert(f, L"notinstalled.hots", has_hot(MainWindow::Action::InstallApp, 2) &&
                                             !has_hot(MainWindow::Action::AskUninstall, 2) &&
                                             !has_hot(MainWindow::Action::OpenApp, 2) &&
                                             !has_hot(MainWindow::Action::OpenFolder, 2),
                L"not installed: Install header only, no uninstall/folder/open");
    flow_png(f, L"04_notinstalled", L"main");
}

// Failure / refusal edges: error notices are verbatim, state is not mutated,
// controls come back, and quitting is refused while a job is active.
void flow_suite_dock()
{
    const wchar_t* f = L"suite_dock";
    flow_begin();
    fake_install(0, L"1.4.2", true, true);   // APM installed + running
    fake_install(1, L"2.0.1", false, false); // APO installed, stopped
    sync_state();
    set_release(0, L"1.4.2", L"1.4.2", 4200000);
    g_win->recompute_update_flags();
    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav_settings");
    const MainWindow::SettingsLayout sl0 = g_win->settings_layout();
    const HotRect dock_row = find_hot_rect(MainWindow::Action::ToggleDock, 0);
    flow_assert(f, L"toggle.hot_in_card",
                dock_row.found && dock_row.r.top == sl0.dock_row.top - g_win->settings_scroll_ &&
                    dock_row.r.bottom == sl0.dock_row.bottom - g_win->settings_scroll_ &&
                    sl0.appearance_card.top > sl0.startup_card.bottom,
                L"Show suite dock lives in the Appearance card below Startup");
    flow_assert(f, L"default.off",
                !g_win->settings_.show_dock && g_win->settings_.dock_mode == 0 &&
                    g_win->settings_.dock_count == core::kDockDefaultDockCount &&
                    !has_hot(MainWindow::Action::SetDockMode, 0) &&
                    !has_hot(MainWindow::Action::SetDockMode, 1) &&
                    !has_hot(MainWindow::Action::SetDockBackground, 0) &&
                    !has_hot(MainWindow::Action::SetDockBackground, 1) &&
                    !has_hot(MainWindow::Action::SetDockBackground, 2),
                L"dock defaults off (Taskbar mode, 5 icons + folder); dock controls disabled when off");
    const int saves0 = fakes::state().save_settings_calls;
    const int runtime0 = fakes::state().runtime_calls;
    const int launches_before_toggle = fakes::state().launch_calls;
    const auto t_on0 = std::chrono::steady_clock::now();
    click_hot(MainWindow::Action::ToggleDock, 0, f, L"toggle_dock_on");
    const double toggle_on_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_on0).count();
    flow_assert(f, L"toggle.on", g_win->settings_.show_dock && fakes::state().saved_settings.show_dock &&
                                      fakes::state().save_settings_calls == saves0 + 1 &&
                                      g_win->dock_enabled_,
                L"Show suite dock on -> persisted show_dock=1 and dock host desired");
    wchar_t timing_on[160];
    std::swprintf(timing_on, 160,
                  L"toggle on: no scans; save %.3fms sync %.3fms ui %.3fms total %.3fms "
                  L"(headless < 50ms)",
                  g_win->dock_last_toggle_save_ms_, g_win->dock_last_toggle_sync_ms_,
                  g_win->dock_last_toggle_ui_ms_, g_win->dock_last_toggle_ms_);
    flow_assert(f, L"toggle.on_fast_no_scans",
                fakes::state().runtime_calls == runtime0 &&
                    fakes::state().launch_calls == launches_before_toggle && toggle_on_ms < 50.0 &&
                    g_win->dock_last_toggle_ms_ < 50.0 &&
                    g_win->dock_last_toggle_save_ms_ < 10.0 &&
                    g_win->dock_last_toggle_ui_ms_ < 25.0 &&
                    g_win->dock_last_toggle_sync_ms_ < 25.0,
                timing_on);
    {
        const MainWindow::SettingsLayout sl = g_win->settings_layout();
        g_win->ensure_settings_visible(sl.dock_mode_row.top, sl.dock_bg_row.bottom);
    }
    flow_png(f, L"01_settings_dock_on", L"main");
    // Dock background selector (Clear default, Subtle/Solid persisted live).
    flow_assert(f, L"background.enabled_hots",
                has_hot(MainWindow::Action::SetDockMode, 0) &&
                    has_hot(MainWindow::Action::SetDockMode, 1) &&
                    has_hot(MainWindow::Action::SetDockBackground, 0) &&
                    has_hot(MainWindow::Action::SetDockBackground, 1) &&
                    has_hot(MainWindow::Action::SetDockBackground, 2),
                L"dock position and background segment hots appear once the dock is enabled");
    click_hot(MainWindow::Action::SetDockMode, 1, f, L"dock_mode_floating");
    flow_assert(f, L"mode.floating_persisted",
                g_win->settings_.dock_mode == 1 &&
                    fakes::state().saved_settings.dock_mode == 1,
                L"Dock position Floating persists dock_mode=floating");
    click_hot(MainWindow::Action::SetDockMode, 0, f, L"dock_mode_taskbar");
    flow_assert(f, L"mode.taskbar_persisted",
                g_win->settings_.dock_mode == 0 &&
                    fakes::state().saved_settings.dock_mode == 0,
                L"Dock position Taskbar persists default dock_mode");
    click_hot(MainWindow::Action::SetDockBackground, 1, f, L"dock_bg_subtle");
    flow_assert(f, L"background.subtle",
                g_win->settings_.dock_background == 1 &&
                    fakes::state().saved_settings.dock_background == 1,
                L"Subtle dock background persists dock_background=subtle");
    click_hot(MainWindow::Action::SetDockBackground, 2, f, L"dock_bg_solid");
    flow_assert(f, L"background.solid",
                g_win->settings_.dock_background == 2 &&
                    fakes::state().saved_settings.dock_background == 2,
                L"Solid dock background persists dock_background=solid");
    flow_png(f, L"01b_settings_dock_solid", L"main");
    click_hot(MainWindow::Action::SetDockBackground, 0, f, L"dock_bg_clear");
    flow_assert(f, L"background.clear",
                g_win->settings_.dock_background == 0 &&
                    fakes::state().saved_settings.dock_background == 0,
                L"Clear dock background persists dock_background=none");
    const auto t_off0 = std::chrono::steady_clock::now();
    click_hot(MainWindow::Action::ToggleDock, 0, f, L"toggle_dock_off");
    const double toggle_off_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_off0).count();
    flow_assert(f, L"toggle.off", !g_win->settings_.show_dock && !fakes::state().saved_settings.show_dock &&
                                       !g_win->dock_enabled_,
                L"Show suite dock off -> persisted show_dock=0, host stop desired");
    wchar_t timing_off[160];
    std::swprintf(timing_off, 160,
                  L"toggle off: no scans; save %.3fms sync %.3fms ui %.3fms total %.3fms "
                  L"(headless < 50ms)",
                  g_win->dock_last_toggle_save_ms_, g_win->dock_last_toggle_sync_ms_,
                  g_win->dock_last_toggle_ui_ms_, g_win->dock_last_toggle_ms_);
    flow_assert(f, L"toggle.off_fast_no_scans",
                fakes::state().runtime_calls == runtime0 && toggle_off_ms < 50.0 &&
                    g_win->dock_last_toggle_ms_ < 50.0 &&
                    g_win->dock_last_toggle_save_ms_ < 10.0,
                timing_off);
    // Windowless harness: dock_sync must never create a window/helper.
    g_win->dock_sync();
    flow_assert(f, L"no_real_window", fakes::state().launch_calls == launches_before_toggle,
                L"windowless harness never spawns a real dock host process");

    // Pure layout + visibility decisions. The dock host runs independently;
    // its UI reuse of core layout/state is verified here without creating real
    // windows in the windowless harness.
    const core::DockEnv env = dock_render_env(L"1080", 96);
    const core::DockLayout lay = core::compute_dock_layout(env);
    const core::DockArrangement all = core::dock_default_arrangement();
    const core::DockArrangement base = core::dock_arrange_validate(all.order, 4);
    flow_assert(f, L"layout.default_split",
                all.dock_count == 5 && lay.placement == core::DockPlacement::Docked &&
                    lay.visible_count == 5 && lay.folder_slot == 5 &&
                    lay.sizes.icon == 24 && lay.sizes.gap == 16 &&
                    lay.sizes.pill_h == 40 && lay.width == 244 &&
                    lay.window.right == 752 && lay.window.left == 508 &&
                    core::kDockItemCount - lay.visible_count == 4,
                L"1080p@96: default 5 icons + folder right-aligned to the centered taskbar group");
    {
        const core::DockLayout notebook = core::compute_dock_layout(dock_render_env(L"notebook", 96));
        const core::DockLayout fhd = core::compute_dock_layout(dock_render_env(L"1080", 96));
        const core::DockLayout qhd = core::compute_dock_layout(dock_render_env(L"2k", 96));
        const core::DockLayout uhd = core::compute_dock_layout(dock_render_env(L"4k", 96));
        const bool margins_ok =
            notebook.window.right == 521 && notebook.window.left >= 267 &&
            fhd.window.right == 752 && fhd.window.left >= 228 &&
            qhd.window.right == 1072 && qhd.window.left >= 228 &&
            uhd.window.right == 1504 && uhd.window.left >= 456;
        bool selector_ok = true;
        for (int c = 1; c <= core::kDockMaxVisible; ++c) {
            core::DockEnv e = env;
            e.dock_count = c;
            const core::DockLayout lc = core::compute_dock_layout(e);
            selector_ok = selector_ok && lc.visible_count == c &&
                          lc.width == (c + 1) * 24 + c * 16 + 20 &&
                          lc.window.right == 752 && lc.window.left == 752 - lc.width;
        }
        core::DockEnv many = env;
        many.center_left = 430;
        const core::DockLayout many_lay = core::compute_dock_layout(many);
        core::DockEnv tiny = env;
        tiny.center_left = 300;
        const core::DockLayout float_lay = core::compute_dock_layout(tiny);
        const bool many_float_ok =
            many_lay.placement == core::DockPlacement::Docked && many_lay.visible_count == 3 &&
            many_lay.window.right == 422 && many_lay.window.left == 258 &&
            float_lay.placement == core::DockPlacement::Floating && float_lay.visible_count == 5 &&
            float_lay.window.right == 1912 && float_lay.window.left == 1668 &&
            float_lay.window.bottom == 1024 &&
            !core::dock_uses_topmost_layer(float_lay.placement) &&
            core::dock_uses_topmost_layer(many_lay.placement);
        core::DockEnv fmode = env;
        fmode.dock_mode = static_cast<int>(core::DockMode::Floating);
        const core::DockLayout fmode_lay = core::compute_dock_layout(fmode);
        const bool explicit_float_ok =
            fmode_lay.placement == core::DockPlacement::Floating &&
            fmode_lay.window.right == 1912 && fmode_lay.visible_count == 5 &&
            !core::dock_uses_topmost_layer(fmode_lay.placement);
        // Fullscreen/borderless monitor cover and hidden taskbar still hide
        // floating; a normal window elsewhere/covering is natural z-order
        // occlusion (no layout hide/foreground gating).
        core::DockEnv fl_fs = fmode;
        fl_fs.fullscreen = true;
        core::DockEnv fl_tb = fmode;
        fl_tb.taskbar_visible = false;
        const bool floating_rules_ok =
            core::compute_dock_layout(fl_fs).hide_reason == core::DockHideReason::Fullscreen &&
            core::compute_dock_layout(fl_tb).hide_reason == core::DockHideReason::TaskbarNotVisible &&
            core::compute_dock_layout(fmode).placement == core::DockPlacement::Floating;
        flow_assert(f, L"layout.adaptive_capacity",
                    notebook.visible_count == 3 && core::kDockItemCount - notebook.visible_count == 6 &&
                        fhd.visible_count == 5 && qhd.visible_count == 5 && uhd.visible_count == 5 &&
                        margins_ok && selector_ok && many_float_ok && explicit_float_ok &&
                        floating_rules_ok,
                    L"docked right-aligned topmost; tiny gap floats bottom-right non-topmost desktop layer; fullscreen/taskbar hide floating");
    }

    // Visibility rule: taskbar clicks/shell overlays never hide; only a
    // taskbar that is hidden/auto-hidden off-monitor or a genuine full-monitor
    // non-shell foreground app hides the dock.
    {
        const core::DockRect monitor{ 0, 0, 1920, 1080 };
        const core::DockRect taskbar{ 0, 1032, 1920, 1080 };
        const core::DockRect borderless{ 0, 0, 1920, 1080 };
        const core::DockRect work_max{ 0, 0, 1920, 1032 };
        const bool game_hides =
            core::dock_window_hides_dock(true, false, false, false, false, borderless, monitor);
        const bool taskbar_strip_shows =
            !core::dock_window_hides_dock(true, false, false, false, false,
                                          core::DockRect{ 0, 1032, 1920, 1080 }, monitor);
        const bool own_shows =
            !core::dock_window_hides_dock(true, false, false, true, false, borderless, monitor);
        const bool shell_shows =
            !core::dock_window_hides_dock(true, false, false, false, true, borderless, monitor);
        const bool cloaked_shows =
            !core::dock_window_hides_dock(true, false, true, false, false, borderless, monitor);
        const bool normal_max_shows =
            !core::dock_window_hides_dock(true, false, false, false, false, work_max, monitor);
        const bool shell_classes =
            core::dock_class_is_shell_overlay(L"Shell_TrayWnd") &&
            core::dock_class_is_shell_overlay(L"#32768") &&
            core::dock_class_is_shell_overlay(L"Windows.UI.Core.CoreWindow") &&
            core::dock_class_is_shell_overlay(L"XamlExplorerHostIslandWindow") &&
            core::dock_class_is_shell_overlay(L"StartMenuExperienceHost") &&
            core::dock_class_is_shell_overlay(L"NotifyIconOverflowWindow") &&
            !core::dock_class_is_shell_overlay(L"UnityWndClass");
        flow_assert(f, L"visibility.fullscreen_decision",
                    game_hides && taskbar_strip_shows && own_shows && shell_shows &&
                        cloaked_shows && normal_max_shows && shell_classes,
                    L"full-monitor non-shell foreground app hides; taskbar-only/own/shell/normal max keep dock");
        // Shell overlay / desk peek (Start, Search, taskbar menus, Win+D /
        // Show desktop): QUNS_APP + shell classes never hide; taskbar stays
        // considered visible during shell overlays; fullscreen still hides.
        const bool overlay_visible =
            core::dock_quns_is_shell_overlay_state(core::kDockQunsApp) &&
            core::dock_taskbar_is_visible(true, false, false, taskbar, monitor, true) &&
            !core::dock_fullscreen_should_hide(true, false, core::kDockQunsApp) &&
            !core::dock_fullscreen_should_hide(true, true, core::kDockQunsBusy) &&
            core::dock_fullscreen_should_hide(true, false, core::kDockQunsBusy) &&
            core::dock_fullscreen_should_hide(false, false, core::kDockQunsRunningD3dFullScreen);
        core::DockEnv peek_env = env;
        peek_env.shell_overlay = true;
        peek_env.desktop_active = true;
        core::DockEnv peek_float = peek_env;
        peek_float.dock_mode = static_cast<int>(core::DockMode::Floating);
        core::DockEnv peek_fs = peek_env;
        peek_fs.shell_overlay = false;
        peek_fs.desktop_active = false;
        peek_fs.fullscreen = true;
        flow_assert(f, L"visibility.shell_and_desk_peek",
                    overlay_visible &&
                        core::compute_dock_layout(peek_env).placement == core::DockPlacement::Docked &&
                        core::compute_dock_layout(peek_float).placement ==
                            core::DockPlacement::Floating &&
                        core::compute_dock_layout(peek_fs).hide_reason ==
                            core::DockHideReason::Fullscreen,
                    L"Start/Search shell overlays and Show desktop keep docked/floating dock visible; fullscreen still hides");
        core::DockEnv fl = env;
        fl.dock_mode = static_cast<int>(core::DockMode::Floating);
        core::DockEnv fl_fs = fl;
        fl_fs.fullscreen = true;
        core::DockEnv fl_tb = fl;
        fl_tb.taskbar_visible = false;
        flow_assert(f, L"visibility.floating_desktop_layer",
                    !core::dock_uses_topmost_layer(core::DockPlacement::Floating) &&
                        core::dock_uses_topmost_layer(core::DockPlacement::Docked) &&
                        core::compute_dock_layout(fl).placement == core::DockPlacement::Floating &&
                        core::compute_dock_layout(fl_fs).hide_reason == core::DockHideReason::Fullscreen &&
                        core::compute_dock_layout(fl_tb).hide_reason == core::DockHideReason::TaskbarNotVisible,
                    L"floating is non-topmost desktop layer (normal windows occlude naturally, no foreground hide); fullscreen/taskbar rules still apply");
        const bool tb_visible = core::dock_taskbar_is_visible(true, true, false, taskbar, monitor);
        const bool tb_hidden = !core::dock_taskbar_is_visible(true, false, false, taskbar, monitor);
        const bool tb_missing = !core::dock_taskbar_is_visible(false, true, false, taskbar, monitor);
        const bool tb_autohide_off =
            !core::dock_taskbar_is_visible(true, true, true, core::DockRect{ 0, 1080, 1920, 1120 },
                                           monitor);
        const bool tb_autohide_sliver =
            !core::dock_taskbar_is_visible(true, true, true, core::DockRect{ 0, 1074, 1920, 1122 },
                                           monitor);
        const bool tb_autohide_hover =
            core::dock_taskbar_is_visible(true, true, true, taskbar, monitor);
        flow_assert(f, L"visibility.taskbar_states",
                    tb_visible && tb_hidden && tb_missing && tb_autohide_off && tb_autohide_sliver &&
                        tb_autohide_hover,
                    L"taskbar visible/hidden/missing/auto-hide off+sliver+hover state transitions");
        core::DockEnv auto_hide = env;
        auto_hide.taskbar_auto_hide = true;
        auto_hide.taskbar_visible = false;
        const core::DockLayout ah_hidden = core::compute_dock_layout(auto_hide);
        auto_hide.taskbar_visible = true;
        const core::DockLayout ah_hover = core::compute_dock_layout(auto_hide);
        flow_assert(f, L"visibility.auto_hide_restore",
                    ah_hidden.placement == core::DockPlacement::Hidden &&
                        ah_hidden.hide_reason == core::DockHideReason::AutoHideTaskbar &&
                        ah_hover.placement == core::DockPlacement::Docked,
                    L"auto-hide taskbar hides dock while slid away and shows it when hovered");
        core::DockEnv hidden_tb = env;
        hidden_tb.taskbar_visible = false;
        const core::DockLayout tb_gone = core::compute_dock_layout(hidden_tb);
        hidden_tb.taskbar_visible = true;
        const core::DockLayout tb_back = core::compute_dock_layout(hidden_tb);
        flow_assert(f, L"visibility.taskbar_hidden_restore",
                    tb_gone.placement == core::DockPlacement::Hidden &&
                        tb_gone.hide_reason == core::DockHideReason::TaskbarNotVisible &&
                        tb_back.placement == core::DockPlacement::Docked,
                    L"taskbar hidden hides dock and returning to desktop restores it");
        core::DockEnv good = env;
        core::DockLayout shown = core::compute_dock_layout(good);
        core::DockEnv bad = good;
        bad.taskbar_valid = false;
        bad.taskbar = core::DockRect{};
        bad.work = core::DockRect{};
        const core::DockEnv stable = core::stabilize_dock_env(bad, &good);
        const core::DockLayout held = core::compute_dock_layout(stable);
        flow_assert(f, L"visibility.transient_taskbar_retained",
                    shown.placement == core::DockPlacement::Docked &&
                        held.placement == core::DockPlacement::Docked &&
                        held.window.left == shown.window.left &&
                        held.window.top == shown.window.top,
                    L"transient invalid taskbar query keeps last good docked rect");
        core::DockEnv fs = good;
        fs.fullscreen = true;
        const core::DockLayout hidden_fs = core::compute_dock_layout(fs);
        core::DockEnv back = good;
        back.fullscreen = false;
        const core::DockLayout restored = core::compute_dock_layout(core::stabilize_dock_env(back, &fs));
        flow_assert(f, L"visibility.fullscreen_reshow",
                    hidden_fs.placement == core::DockPlacement::Hidden &&
                        hidden_fs.hide_reason == core::DockHideReason::Fullscreen &&
                        restored.placement == core::DockPlacement::Docked,
                    L"hides for fullscreen and restores the docked slot afterwards");
        flow_assert(f, L"visibility.settings_untouched",
                    g_win->settings_.show_dock == fakes::state().saved_settings.show_dock,
                    L"visibility decisions never auto-flip persisted show_dock");
        // Helper lifecycle: hub starts/stops the independent dock host only
        // from the setting; DEV never spawns; disabled/running stops.
        const bool lifecycle =
            core::dock_host_action(true, false, false) == core::DockHostAction::Start &&
            core::dock_host_action(true, false, true) == core::DockHostAction::None &&
            core::dock_host_action(false, false, true) == core::DockHostAction::Stop &&
            core::dock_host_action(false, false, false) == core::DockHostAction::None &&
            core::dock_host_action(true, true, false) == core::DockHostAction::None &&
            core::dock_host_command_line(L"C:\\Apps\\LightSuite.exe", false) ==
                std::wstring(L"\"C:\\Apps\\LightSuite.exe\" --dock-host");
        flow_assert(f, L"host.lifecycle", lifecycle,
                    L"dock host starts when enabled, stays single-instance, stops when disabled, never in DEV");
    }
    // Background rendering: None leaves the pill area fully transparent so the
    // real taskbar shows through; Solid paints it opaque; Subtle in between.
    {
        DockPaintState ps = dock_render_state(L"1080", 96);
        ps.hover_slot = -1;
        ps.hover_t = 0.0;
        const int w = core::dock_rect_w(ps.paint_rect);
        const int h = core::dock_rect_h(ps.paint_rect);
        const int px = 2;
        const int py = h / 2;
        ps.background = 0;
        std::vector<uint32_t> argb0;
        const bool ok0 = dock_compose(ps, g_win->theme_, g_win->icons_, argb0);
        const uint32_t a0 = ok0 ? (argb0[static_cast<size_t>(py) * w + px] >> 24) : 255u;
        ps.background = 1;
        std::vector<uint32_t> argb1;
        const bool ok1 = dock_compose(ps, g_win->theme_, g_win->icons_, argb1);
        const uint32_t a1 = ok1 ? (argb1[static_cast<size_t>(py) * w + px] >> 24) : 0u;
        ps.background = 2;
        std::vector<uint32_t> argb2;
        const bool ok2 = dock_compose(ps, g_win->theme_, g_win->icons_, argb2);
        const uint32_t a2 = ok2 ? (argb2[static_cast<size_t>(py) * w + px] >> 24) : 0u;
        flow_assert(f, L"background.render_transparent_default",
                    ok0 && a0 == 0 && a1 > 0 && a1 < 200 && a2 > 200,
                    L"None = transparent pill area, Subtle = translucent, Solid = opaque");
        // Hover tile is visible in None mode (taskbar-style highlight).
        ps.background = 0;
        ps.hover_slot = 3;
        ps.hover_t = 1.0;
        std::vector<uint32_t> argbh;
        const bool okh = dock_compose(ps, g_win->theme_, g_win->icons_, argbh);
        const uint32_t ah =
            okh ? (argbh[static_cast<size_t>(py) * w + (lay.slot_x[3] - lay.sizes.gap / 2 + 2)] >> 24) : 0u;
        flow_assert(f, L"background.hover_highlight", okh && ah > 0 && ah < 80,
                    L"None mode still shows a subtle native-style hover tile");
    }

    // Pure drag/drop arrangement operations and settings round-trip.
    const core::DockArrangement reordered = core::dock_drop_in_dock(base, lay, 2, 0);
    flow_assert(f, L"drag.reorder", reordered.order[0] == 2 && reordered.order[2] == 1 &&
                                          reordered.dock_count == 4,
                L"dock drag reorder keeps 4 visible icons");
    const core::DockArrangement to_folder = core::dock_drop_to_folder(reordered, lay, 2);
    flow_assert(f, L"drag.to_folder_persisted", to_folder.order[8] == 1 && to_folder.dock_count == 3,
                L"drag into folder shrinks dock prefix");
    const core::DockLayout lay3 = core::compute_dock_layout(
        [&] { core::DockEnv e = env; e.dock_count = 3; return e; }());
    const core::DockArrangement from_folder = core::dock_drop_to_dock(to_folder, lay3, 0, 2);
    flow_assert(f, L"drag.from_folder_persisted",
                from_folder.dock_count == 4 && from_folder.order[2] == 4,
                L"drag from folder into dock grows dock prefix within adaptive capacity");
    // Use a 4-visible layout to exercise overflow reorder with several folder items.
    const core::DockLayout lay4 = core::compute_dock_layout(
        [&] { core::DockEnv e = env; e.dock_count = 4; return e; }());
    const core::DockArrangement in_folder = core::dock_drop_in_overflow(base, lay4, 0, 1);
    flow_assert(f, L"drag.overflow_reorder_persisted",
                in_folder.order[4] == 5 && in_folder.order[5] == 4,
                L"overflow folder drag reorder keeps dock prefix");
    core::Settings persisted{};
    persisted.show_dock = true;
    persisted.dock_background = 2;
    persisted.dock_count = to_folder.dock_count;
    for (int i = 0; i < core::kDockItemCount; ++i)
        persisted.dock_order[i] = to_folder.order[static_cast<size_t>(i)];
    const core::Settings parsed = core::parse_settings(core::serialize_settings(persisted));
    flow_assert(f, L"arrangement.round_trip",
                parsed.show_dock && parsed.dock_background == 2 && parsed.dock_count == 3 &&
                    parsed.dock_order[8] == 1,
                L"dock arrangement/background persist through settings.ini");
    const core::DockLayout lay_c4 = core::compute_dock_layout(
        [&] { core::DockEnv e = env; e.widgets_right = 300; e.center_left = 536; return e; }());
    const core::DockArrangement menu_to_dock = core::dock_toggle_folder(base, lay_c4, true, 0);
    flow_assert(f, L"menu.move_to_dock",
                lay_c4.fit_capacity == 4 && menu_to_dock.dock_count == 4 &&
                    menu_to_dock.order[3] == 4 && menu_to_dock.order[4] == 3,
                L"context-menu move to dock replaces last visible icon when capacity is full");
    const core::DockArrangement menu_to_folder = core::dock_toggle_folder(base, lay_c4, false, 0);
    flow_assert(f, L"menu.move_to_folder", menu_to_folder.dock_count == 3 && menu_to_folder.order[8] == 0,
                L"context-menu move to folder persists");
    const core::DockArrangement reset = core::dock_default_arrangement();
    flow_assert(f, L"order.reset",
                reset.dock_count == core::kDockDefaultDockCount && reset.order[0] == 0 &&
                    reset.order[8] == 8,
                L"reset order restores the adaptive default arrangement");
    // Pure drag preview target for overflow -> dock insertion + folder hover.
    const core::DockArrangement drop_preview =
        core::dock_drop_to_dock(base, lay4, 0, 2);
    const core::DockArrangement folder_preview =
        core::dock_drop_to_folder(all, lay, 3);
    flow_assert(f, L"drag.preview_targets",
                core::dock_drag_target(lay4, lay4.slot_x[2] + 12) == 2 &&
                    drop_preview.dock_count == 5 && drop_preview.order[2] == 4 &&
                    folder_preview.dock_count == 4 && folder_preview.order[8] == 3,
                L"overflow drag preview targets exact insertion slot; dock drag over folder highlights folder drop");

    // Overflow popup animation frames stay above the dock and on-screen.
    const core::DockOverflowLayout mid = core::compute_dock_overflow(lay, 5, 0.5);
    const core::DockOverflowLayout done = core::compute_dock_overflow(lay, 5, 1.0);
    flow_assert(f, L"overflow.upward_animation",
                mid.valid && mid.slide_offset > 0 && mid.fade == 0.5 && done.slide_offset == 0 &&
                    done.fade == 1.0 && done.panel.bottom <= lay.window.top &&
                    done.panel.top >= env.work.top + 8,
                L"folder stack slides/fades upward from the dock and stays on-screen");
    flow_assert(f, L"overflow.hit_frames",
                core::dock_overflow_hit_test(done, done.item[1].left + 4, done.item[1].top + 4) == 1 &&
                    core::dock_overflow_hit_test(mid, mid.item[1].left + 4,
                                                 mid.item[1].top + mid.slide_offset + 4) == 1,
                L"popup hit-test follows the slide offset");

    // Hub close-to-tray vs exit never stops an enabled independent dock host;
    // only disabling the setting (or the dock's own Exit dock) does.
    {
        g_win->settings_.show_dock = true;
        g_win->dock_sync();
        g_win->settings_.close_to_tray = true;
        g_win->close_requested();
        const bool tray_kept = !g_win->shutting_down_ && g_win->dock_enabled_ &&
                               g_win->settings_.show_dock;
        g_win->settings_.close_to_tray = false;
        g_win->close_requested();
        const bool exit_keeps_dock = g_win->shutting_down_ && g_win->dock_enabled_ &&
                                     g_win->settings_.show_dock;
        g_win->shutting_down_ = false;
        flow_assert(f, L"close.tray_vs_exit", tray_kept && exit_keeps_dock,
                    L"Close to tray and hub exit both keep the enabled dock host running");
        g_win->settings_.show_dock = false;
        g_win->dock_sync();
    }

    // Bounded hover/overflow icon cache (deprecated in-process dock removed;
    // dock_art still used by the dock host so keep the cache bounded).
    {
        DockPaintState ps = dock_render_state(L"1080", 96);
        const size_t cache0 = g_win->icons_.cache_size();
        size_t cache_pass0 = 0;
        size_t cache_pass1 = 0;
        for (int pass = 0; pass < 2; ++pass) {
            for (int slot = 0; slot < ps.layout.visible_count; ++slot) {
                ps.hover_slot = slot;
                for (int step = 0; step <= 20; ++step) {
                    ps.hover_t = step / 20.0;
                    std::vector<uint32_t> argb;
                    dock_compose(ps, g_win->theme_, g_win->icons_, argb);
                }
            }
            ps.hover_slot = -1;
            ps.folder_open = true;
            for (int step = 0; step <= 20; ++step) {
                ps.overflow_t = step / 20.0;
                ps.hover_overflow = step % 2;
                ps.paint_rect = core::dock_paint_rect(ps.layout, ps.overflow_count, ps.overflow_t);
                std::vector<uint32_t> argb;
                dock_compose(ps, g_win->theme_, g_win->icons_, argb);
            }
            if (pass == 0)
                cache_pass0 = g_win->icons_.cache_size();
            else
                cache_pass1 = g_win->icons_.cache_size();
        }
        flow_assert(f, L"cache.bounded_animation",
                    cache_pass1 == cache_pass0 && cache_pass1 <= cache0 + 90,
                    L"hover/overflow animation cache is bounded and stops growing on repeat");
    }
}

void flow_failure_edges()
{
    const wchar_t* f = L"failure_edges";
    flow_begin();
    fake_install(0, L"1.0.0", false, false); // installed, stopped, Open action
    fake_install(1, L"1.0.0", true, true);   // installed, window visible, Close action
    fake_install(2, L"1.0.0", false, false); // installed with an update available
    sync_state();
    set_release(0, L"1.0.0", L"1.0.0", 1000);
    set_release(1, L"1.0.0", L"1.0.0", 1000);
    set_release(2, L"1.0.0", L"1.1.0", 1000);
    g_win->recompute_update_flags();
    g_win->rebuild_hot();

    fakes::state().launch_ok = false;
    click_hot(MainWindow::Action::CardAction, 0, f, L"card_open_fail");
    flow_assert(f, L"open.failure_notice", g_win->notice_visible_ && g_win->notice_error_ &&
                g_win->notice_ == L"Could not open LightAPM." && !fakes::state().apps[0].running,
                L"launch failure -> error notice, app stays stopped");
    flow_png(f, L"01_open_failure", L"main");
    fakes::state().launch_ok = true;

    fakes::state().close_ok = false;
    click_hot(MainWindow::Action::CardAction, 1, f, L"card_close_fail");
    flow_assert(f, L"close.failure_notice", g_win->notice_visible_ && g_win->notice_error_ &&
                g_win->notice_ == L"Could not close LightAPO." && fakes::state().apps[1].window_visible,
                L"close failure -> error notice, window stays open");
    fakes::state().close_ok = true;

    click_hot(MainWindow::Action::NavApp, 2, f, L"nav_update_fail");
    fakes::state().job_ok = false;
    fakes::state().job_message = L"Checksum mismatch (fake).";
    click_hot(MainWindow::Action::UpdateApp, 2, f, L"update_fail");
    flow_assert(f, L"update.fail_queued", g_win->job_active_ && g_win->batch_active_, L"update job started");
    finish_job();
    flow_assert(f, L"update.failure_notice", !g_win->busy() && g_win->notice_visible_ &&
                g_win->notice_error_ && g_win->notice_ == L"Checksum mismatch (fake)." &&
                g_win->apps_[2].installed.version == L"1.0.0" && g_win->apps_[2].update_available,
                L"failed update: verbatim error notice, version/update unchanged");
    flow_png(f, L"02_update_failure", L"main");
    fakes::state().job_ok = true;
    fakes::state().job_message.clear();

    click_hot(MainWindow::Action::AskUninstall, 2, f, L"ask_uninstall_fail");
    fakes::state().job_ok = false;
    fakes::state().job_message = L"Uninstaller exit code 5 (fake).";
    click_hot(MainWindow::Action::ConfirmUninstall, 2, f, L"confirm_uninstall_fail");
    finish_job();
    flow_assert(f, L"uninstall.failure_notice", !g_win->busy() && !g_win->confirm_uninstall_ &&
                g_win->notice_visible_ && g_win->notice_error_ &&
                g_win->notice_ == L"Uninstaller exit code 5 (fake)." &&
                g_win->apps_[2].installed.installed,
                L"failed uninstall: verbatim error notice, app still installed");
    fakes::state().job_ok = true;
    fakes::state().job_message.clear();

    g_win->job_active_ = true;
    g_win->job_type_ = MainWindow::JobType::Install;
    g_win->rebuild_hot();
    g_win->quit_app();
    flow_assert(f, L"quit.busy_refused", !g_win->shutting_down_ && g_win->notice_visible_ &&
                g_win->notice_error_ &&
                g_win->notice_ == L"Wait for the current task to finish before quitting." &&
                g_win->page_ == MainWindow::Page::App && g_win->page_app_ == 2,
                L"quit refused while busy with error notice, current page kept");
    flow_png(f, L"03_quit_busy", L"main");
    g_win->job_active_ = false;
    g_win->job_type_ = MainWindow::JobType::None;
    g_win->rebuild_hot();

    click_hot(MainWindow::Action::NavSettings, 0, f, L"nav_settings_fail");
    g_win->settings_.start_with_windows = true;
    g_win->rebuild_hot();
    const int saves_before = fakes::state().save_settings_calls;
    fakes::state().autostart_ok = false;
    click_hot(MainWindow::Action::ToggleStartup, 0, f, L"toggle_startup_fail");
    flow_assert(f, L"startup.failure_notice", g_win->settings_.start_with_windows &&
                g_win->notice_visible_ && g_win->notice_error_ &&
                g_win->notice_ == L"Could not update the Windows startup entry." &&
                fakes::state().save_settings_calls == saves_before && !fakes::state().autostart_value,
                L"autostart failure: error notice, setting kept, nothing saved");
    fakes::state().autostart_ok = true;
}

void run_flow_suite()
{
    flow_home_nav();
    flow_home_card_actions();
    flow_home_hero_update_all();
    flow_home_hero_install_missing();
    flow_home_hero_retry_and_checking();
    flow_home_busy();
    flow_app_lifecycle();
    flow_app_install_update();
    flow_app_rows_edges();
    flow_app_apm_replica();
    flow_app_apo_replica();
    flow_app_monitor_replica();
    flow_app_music_replica();
    flow_app_cleaner_replica();
    flow_stale_link_closed_app();
    flow_link_timer_throttle();
    flow_app_taskmgr_replica();
    flow_app_explorer_replica();
    flow_app_compressor_lifecycle();
    flow_settings_toggles_modes();
    flow_settings_overrides();
    flow_settings_dropdowns();
    flow_responsive_resize();
    flow_settings_suite_update();
    flow_quick_rows();
    flow_quick_actions();
    flow_quick_busy();
    flow_tray_hits();
    flow_strip_states();
    flow_edges();
    flow_suite_dock();
    flow_failure_edges();
}

int run_flows_one(const std::wstring& out_dir, int dark, int dpi)
{
    std::error_code ec;
    std::filesystem::create_directories(out_dir, ec);
    if (!init_fake_state(dark, dpi)) {
        std::printf("FLOWS_FAIL init\n");
        return 1;
    }
    if (!probe_text_renders()) {
        std::printf("FLOWS_FAIL text probe: no glyphs drawn\n");
        return 1;
    }
    g_flow_dir = out_dir;
    g_flow_dark = dark;
    g_flow_dpi = dpi;
    g_flow_pngs = 0;
    g_flow_pass = 0;
    g_flow_fail = 0;
    std::printf("FLOWS_BEGIN theme=%ls dpi=%d\n", flow_theme(), dpi);
    print_not_covered();
    run_flow_suite();
    std::printf("FLOWS_DONE theme=%ls dpi=%d pass=%d fail=%d png=%d\n", flow_theme(), dpi, g_flow_pass,
                g_flow_fail, g_flow_pngs);
    return g_flow_fail == 0 ? 0 : 1;
}

int spawn_flows_one(int dark, int dpi, const std::wstring& out_dir)
{
    wchar_t exe[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, exe, MAX_PATH))
        return 1;
    std::wstring cmd = quoted(exe) + L" --flows-one " + quoted(out_dir) + L" " + std::to_wstring(dark) + L" " +
                       std::to_wstring(dpi);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        std::printf("FLOWS_FAIL spawn dark=%d dpi=%d err=%lu\n", dark, dpi, GetLastError());
        return 1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code == 0 ? 0 : 1;
}

int run_flows(const std::wstring& out_dir, bool full)
{
    std::error_code ec;
    std::filesystem::create_directories(out_dir, ec);
    int failed_variants = 0;
    int variants = 0;
    // Default = light-96 only (fast gate); `all` = light/dark x 96/144.
    const int darks = full ? 2 : 1;
    const int dpis[2] = { 96, 144 };
    const int n_dpi = full ? 2 : 1;
    for (int dark = 0; dark < darks; ++dark)
        for (int di = 0; di < n_dpi; ++di) {
            ++variants;
            if (spawn_flows_one(dark, dpis[di], out_dir) != 0)
                ++failed_variants;
        }
    std::printf("FLOWS_DONE variants=%d failed_variants=%d\n", variants, failed_variants);
    return failed_variants == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char** argv)
{
    auto wide = [](const char* s) {
        std::wstring r;
        for (const char* p = s; *p; ++p)
            r.push_back(static_cast<wchar_t>(*p));
        return r;
    };
    if (argc >= 3 && std::string(argv[1]) == "--render-one") {
        if (argc < 7)
            return 1;
        const std::wstring dir = wide(argv[2]);
        const std::wstring screen = wide(argv[3]);
        const std::wstring name = wide(argv[4]);
        return run_one(dir, screen.c_str(), name.c_str(), std::atoi(argv[5]), std::atoi(argv[6]));
    }
    if (argc >= 3 && std::string(argv[1]) == "--render") {
        const std::wstring dir = wide(argv[2]);
        std::wstring only = argc >= 4 ? wide(argv[3]) : std::wstring();
        bool full = false;
        if (only == L"all") { only.clear(); full = true; }
        return run_all(dir, only.empty() ? nullptr : only.c_str(), full);
    }
    if (argc >= 3 && std::string(argv[1]) == "--flows-one") {
        if (argc < 5)
            return 1;
        return run_flows_one(wide(argv[2]), std::atoi(argv[3]), std::atoi(argv[4]));
    }
    if (argc >= 3 && std::string(argv[1]) == "--flows") {
        bool full = argc >= 4 && std::string(argv[3]) == "all";
        return run_flows(wide(argv[2]), full);
    }
    std::printf("usage: LightSuiteRender.exe --render <out_dir> [screen]\n"
                "       LightSuiteRender.exe --flows <out_dir>\n");
    return 1;
}
