#pragma once

#include <functional>
#include <string>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "core/catalog.h"
#include "core/dock.h"

// Posted by the dock host to the hub window after a dock-side settings change
// (e.g. "Exit dock" persisted show_dock=0) so the hub reloads settings live.
constexpr UINT WM_APP_DOCK_SETTINGS_CHANGED = WM_APP + 10;

// Win32 integration for LightSuite: storage, registry, processes, HTTP,
// checksums, shortcuts and the install/uninstall job steps. Blocking calls
// (HTTP and install_release/uninstall_app) run on worker threads; callbacks
// fire on the calling worker thread.
namespace platform {

// ---------------------------------------------------------------- dev mode
// DEV sandbox (read-only observer): detected in wWinMain before any other
// init (exe name "-DEV." and/or --dev). In dev the suite may observe and
// render, but installing/updating/uninstalling/launching/closing/
// terminating any real app, LightLink sends, autostart writes and network
// update checks are walled off at the lowest layer (suite_can_mutate()).
void suite_set_dev_mode(bool dev);
bool suite_dev_mode();
const wchar_t* suite_data_dir_name(); // "LightSuite" or "LightSuite-DEV"
bool suite_can_mutate();              // false in dev; guards every hard wall

// ---------------------------------------------------------------- paths/files
std::wstring suite_data_dir();      // %LOCALAPPDATA%\LightSuite[-DEV]
std::wstring downloads_dir();       // suite_data_dir()\downloads
std::wstring cache_dir();           // suite_data_dir()\cache
std::wstring settings_path();       // suite_data_dir()\settings.ini
std::wstring programs_dir();        // %LOCALAPPDATA%\Programs
std::wstring exe_path();            // full path of the running LightSuite.exe
std::wstring exe_dir();
std::wstring join_path(const std::wstring& a, const std::wstring& b);
std::wstring parent_path(const std::wstring& path);
std::wstring file_name(const std::wstring& path);

bool file_exists(const std::wstring& path);
bool dir_exists(const std::wstring& path);
bool ensure_dir(const std::wstring& path);
bool write_text_file(const std::wstring& path, const std::string& bytes);
bool read_text_file(const std::wstring& path, std::string& out);
bool remove_tree(const std::wstring& path);
// "1.7.0" from the exe version resource, or empty when unavailable.
std::wstring file_version(const std::wstring& path);

// ----------------------------------------------------------------- settings
core::Settings load_settings();     // defaults when missing/invalid
bool save_settings(const core::Settings& settings);
bool autostart_enabled();
bool set_autostart(bool enabled);   // HKCU Run "LightSuite" = "<exe>" --minimized

// ------------------------------------------------------------ release cache
// Raw GitHub "latest release" JSON cached as cache_dir()\release_<repo>.json.
bool read_release_cache(const std::wstring& repo, int max_age_seconds, std::string& out);
void write_release_cache(const std::wstring& repo, const std::string& json);

// -------------------------------------------------------------------- HTTP
bool http_get_text(const std::wstring& url, std::string& out, std::wstring& error);
// Streams url into path (creating parent dirs). percent is 0..100 or -1 when
// total is unknown. canceled() is polled; a cancelled download removes the
// partial file and sets was_canceled.
bool http_download_file(const std::wstring& url, const std::wstring& path,
                        const std::function<void(int percent)>& on_progress,
                        const std::function<bool()>& canceled,
                        std::wstring& error, bool& was_canceled);

// Lowercase hex SHA-256 of a file.
bool sha256_file(const std::wstring& path, std::string& hex_lower, std::wstring& error);

// ------------------------------------------------------------------ installed
struct InstalledInfo {
    bool installed = false;
    bool portable = false;          // per-user zip install (LightMonitor)
    bool running = false;
    std::wstring version;           // "1.7.0" or empty
    std::wstring install_dir;
    std::wstring exe_path;
    // Quiet uninstall command line (exe + arguments), may be empty.
    std::wstring uninstall_command;
};

// Registry detection (HKLM/HKCU, 64- and 32-bit views) with the per-user
// portable fallback for apps that have no published setup exe. Safe on the
// UI thread (no network, no blocking waits).
InstalledInfo detect_installed(const core::AppInfo& app);
bool process_running(const std::wstring& exe_name);
// True when the app's interactive instance is alive. LightMonitor keeps a
// hidden --service color helper after its UI closes, so its UI mutex
// (Local\LightMonitor.UI) decides instead of the process name alone.
bool app_instance_running(const core::AppInfo& app);
// Runtime state for every catalog app from ONE Toolhelp snapshot (plus one
// EnumWindows pass over the collected PIDs), so a poll tick costs a single
// snapshot instead of two per app. `running` follows app_instance_running
// (LightMonitor UI mutex included); `window_visible` is true when the app
// has a visible main window (open or minimized to the taskbar).
struct AppRuntimeState {
    bool running = false;
    bool window_visible = false;
};
std::vector<AppRuntimeState> apps_runtime_states();
bool launch_app(const core::AppInfo& app, const InstalledInfo& info);
// Background launch capability bits, detected from the installed exe itself
// (switch literals embedded in the binary, never version numbers):
//   1 = --silent (invisible: no window/taskbar/tray, LightLink only)
//   2 = legacy --minimized/--tray (hidden in the tray, LightLink live)
//   0 = none (starting it would open a window)
int app_background_caps(const core::AppInfo& app, const InstalledInfo& info);
// Starts the app in the tray in the background (--minimized/--tray when
// supported, else --silent). If the app is already running (background or
// visible) this is a no-op success: never spawns a second process. False
// when caps are 0.
bool launch_app_background(const core::AppInfo& app, const InstalledInfo& info);
// True when the app has a visible main window (open or minimized to taskbar).
bool app_window_visible(const core::AppInfo& app);
// Minimizes the app's visible main window. False when there is none.
bool app_minimize_window(const core::AppInfo& app);
// True when the app's main window is minimized and visible (a taskbar
// button is present; a hidden iconic window has none).
bool app_window_iconic(const core::AppInfo& app);
// Minimizes the app's main window in place (visible or tray-hidden, never
// activated/shown in front): lands it as a taskbar button. False when there
// is no main window.
bool app_iconify_window(const core::AppInfo& app);
// Hides the app's main window (visible or iconic) back into the tray without
// closing the app. False when there is no main window or it stays visible
// (e.g. an elevated instance the caller cannot drive).
bool app_hide_window(const core::AppInfo& app);
// Asks the running app to surface (LightLink show_window + foreground grant).
void app_request_show(const core::AppInfo& app);
// Closes the app's main window (WM_CLOSE; apps normally hide to tray). False
// when no window was found.
bool close_app(const core::AppInfo& app);
bool terminate_app(const core::AppInfo& app);
bool shell_open(const std::wstring& path);
bool shell_open_url(const std::wstring& url);

// ---------------------------------------------------------------- job engine
struct JobCallbacks {
    // status is a short English progress line ("Downloading LightAPO...");
    // percent is 0..100, or -1 for an indeterminate step.
    std::function<void(const std::wstring& status, int percent)> progress;
    std::function<bool()> canceled;
};

struct JobResult {
    bool ok = false;
    bool canceled = false;
    bool restart_self = false;      // portable self-update spawned its relaunch
    std::wstring message;           // empty on success
};

// Downloads the asset into downloads_dir(), verifies its .sha256 sidecar
// (asset.url + ".sha256"), then either runs the setup exe elevated with
// app.setup_args or extracts a portable zip into %LOCALAPPDATA%\Programs\<name>
// with shortcuts. Blocks until done.
JobResult install_release(const core::AppInfo& app, const core::ReleaseAsset& asset,
                          JobCallbacks callbacks);
// Portable: terminates the app, removes its per-user folder, shortcuts and
// matching Run entry. Setup-based: runs the quiet uninstall command elevated
// and waits for the uninstall to finish.
JobResult uninstall_app(const core::AppInfo& app, const InstalledInfo& info,
                        JobCallbacks callbacks);

// ------------------------------------------------------------------ self update
// Downloads the LightSuite release asset, verifies its .sha256 sidecar, then
// runs the setup elevated/unattended (which closes and relaunches the hub) or
// installs the portable zip fallback and schedules a relaunch. Blocks until
// the download/verify/install attempt finishes. Walled off in DEV.
JobResult install_self_update(const core::ReleaseAsset& asset, JobCallbacks callbacks);
// Starts a new LightSuite executable that waits for this process to exit.
bool start_self_relaunch(const std::wstring& exe_path);

// ---------------------------------------------------------------- Suite Dock
// Writes settings.ini on a background worker (latest state wins, flushed at
// normal process exit). The UI never blocks on disk/AV/flush latency for a
// toggle: enqueue is a tiny serialization + condition-variable signal.
bool save_settings_async(const core::Settings& settings);
// Blocks until the background settings writer has flushed the latest queued
// payload (used before spawning the dock host so it reads show_dock=1).
void flush_settings();

// Read-only snapshot of the taskbar slot used by the optional Suite Dock
// overlay: monitor/work/taskbar rects, auto-hide, DPI, shell-overlay/desktop
// state and the combined SHQueryUserNotificationState + fullscreen foreground
// detection, plus the structurally measured widgets/centered-icons bounds.
// Walled off in DEV (returns an empty, disabled snapshot). Safe on UI thread.
core::DockEnv query_dock_env(HWND ignore_window);

// Dedicated dock-host process lifecycle (taskbar-like lifetime independent
// from the hub window/tray). Walled off in DEV. Single instance per session.
bool dock_host_running();
bool start_dock_host();
void stop_dock_host();
// Opens the hub on a page (or brings the running hub forward, same instance
// handshake as launching LightSuite.exe from the shell). Walled off in DEV.
bool launch_suite_page(const std::wstring& page_key, bool dev_mode);

// Hub installation/readiness snapshot shown in Settings (read-only).
struct SuiteReadiness {
    bool dev_mode = false;
    bool installed_for_all_users = false;
    bool uninstaller_present = false;
    bool data_dir_exists = false;
    std::wstring version;
    std::wstring exe_dir;
    std::wstring data_dir;
};
SuiteReadiness inspect_suite_readiness();

} // namespace platform
