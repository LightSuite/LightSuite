#pragma once

#include <string>
#include <vector>

// Pure, Win32-free catalogue logic: app metadata, version comparison, release
// JSON parsing and asset selection, plus settings (de)serialization.
namespace core {

enum class AppId { Apm = 0, Apo, Monitor, Music, Cleaner, TaskMgr, Explorer, Compressor, Count };

struct AppInfo {
    AppId id;
    const wchar_t* key;              // lowercase stable id: "apm"
    const wchar_t* name;             // "LightAPM"
    const wchar_t* short_name;       // "APM"
    const wchar_t* repo;             // GitHub repository name
    const wchar_t* exe_name;         // "LightAPM.exe"
    const wchar_t* uninstall_key;    // HKCU/HKLM Uninstall subkey
    const wchar_t* category;         // "Performance"
    const wchar_t* tagline;          // one-line summary for cards
    const wchar_t* description;      // longer paragraph for the app page
    const wchar_t* setup_args;       // silent flags passed to the setup exe
    const wchar_t* uninstall_args;   // fallback flags after --uninstall
    const wchar_t* launch_args;      // extra flags for a normal launch ("" or "--window")
    bool per_user = false;           // per-user asInvoker setup/uninstall (no UAC)
    bool background_launch = true;   // exe can start hidden in background (tray/silent)
    bool link_read_only = false;     // publishes LightLink state only (no commands)
};

const AppInfo& app_info(AppId id);
int app_count();
const AppInfo& app_at(int index);
AppId app_from_key(const std::wstring& key);

// Versions
struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
};

bool parse_version(const std::wstring& text, Version& out);
int compare_versions(const Version& a, const Version& b);
std::wstring format_version(const Version& v);

// Releases
struct ReleaseAsset {
    std::wstring name;
    std::wstring url;
    long long size = 0;
};

struct ReleaseInfo {
    std::wstring tag;
    Version version;
    std::vector<ReleaseAsset> assets;
    bool valid = false;
};

// Parses the subset of the GitHub "latest release" JSON the suite needs:
// tag_name and the assets array (name, browser_download_url, size).
ReleaseInfo parse_release_json(const std::string& utf8);

bool is_zip_asset(const std::wstring& name);
bool is_checksum_asset(const std::wstring& name);
// Prefers a setup executable asset (*.exe, excluding *.sha256); falls back to
// the portable win64 zip. Returns nullptr when no suitable asset exists.
const ReleaseAsset* pick_install_asset(const ReleaseInfo& release);
// Returns the asset whose name is install_asset.name + ".sha256", if present.
const ReleaseAsset* find_checksum_asset(const ReleaseInfo& release,
                                        const ReleaseAsset& install_asset);

// Settings (key=value text)
enum class StartMode { Silent = 0, Minimized, Off };
struct Settings {
    bool start_with_windows = false;
    bool check_updates_on_start = true;
    // How the suite starts installed apps on its own:
    //   Silent    - in the system tray only (launched --minimized/--tray,
    //               fallback --silent when the exe cannot do tray)
    //   Minimized - in the system tray plus a taskbar button (window
    //               minimized to the taskbar, never shown in front)
    //   Off       - launcher only; nothing starts until the user clicks Open
    // Default is Off: the suite starts no apps by itself.
    StartMode start_mode = StartMode::Off;
    // Per-app start-mode override indexed by AppId (same StartMode values);
    // -1 follows the global start_mode. Set from the app page, e.g. to keep
    // one app (LightMusic) off while the rest follow the global mode.
    int app_start_mode[static_cast<size_t>(AppId::Count)] = { -1, -1, -1, -1, -1, -1, -1, -1 };
};

// The mode that actually applies to an app: its per-app override when set,
// otherwise the global start_mode.
StartMode effective_start_mode(const Settings& settings, AppId id);

Settings parse_settings(const std::string& text);
std::string serialize_settings(const Settings& settings);

// True when an exe image embeds the given command-line switch literal (narrow
// or wide UTF-16LE), e.g. "--silent" or "--minimized".
bool binary_has_switch(const std::string& bytes, const char* flag);

std::wstring format_bytes(long long bytes);

} // namespace core
