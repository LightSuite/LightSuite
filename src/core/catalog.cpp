#include "catalog.h"

#include "json.h"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstring>

namespace core {

namespace {

const AppInfo kApps[] = {
    {
        AppId::Apm,
        L"apm",
        L"LightAPM",
        L"APM",
        L"LightAPM",
        L"LightAPM.exe",
        L"LightAPM",
        L"Performance",
        L"APM, FPS and hardware overlay for gaming.",
        L"Tracks your actions per minute with a live overlay, an optional ETW FPS counter and CPU, GPU, RAM and VRAM readings. Keeps session history so you can compare your best runs.",
        L"--unattended --no-launch",
        L"--uninstall --unattended",
        L"",
    },
    {
        AppId::Apo,
        L"apo",
        L"LightAPO",
        L"APO",
        L"LightAPO",
        L"LightAPO.exe",
        L"LightAPO",
        L"Audio",
        L"System-wide EQ, mixer and audio recorder.",
        L"Adds a graphic equalizer, preamp, limiter and per-app mixer to all Windows audio, and records your microphone and stereo mix with presets, auto level and MP3 or MP4 output.",
        L"--quiet --no-launch",
        L"--uninstall --quiet",
        L"",
    },
    {
        AppId::Monitor,
        L"monitor",
        L"LightMonitor",
        L"Monitor",
        L"LightMonitor",
        L"LightMonitor.exe",
        L"LightMonitor",
        L"Display",
        L"Monitor brightness, contrast and colors over DDC/CI.",
        L"Controls physical monitor settings over DDC/CI: brightness, contrast, RGB, color presets and input, with a compact tray panel and optional software color that follows your saved values.",
        L"--unattended --no-launch",
        L"--uninstall --unattended",
        L"--window",
    },
    {
        AppId::Music,
        L"music",
        L"LightMusic",
        L"Music",
        L"LightMusic",
        L"LightMusic.exe",
        L"LightMusic",
        L"Music",
        L"Local library player with radio and YouTube.",
        L"Fast native music player for your local library with playlists, smart views, cover art, internet radio, YouTube playlist imports and optional read-only LightAPO status.",
        L"--unattended --no-launch",
        L"--uninstall --unattended",
        L"",
    },
    {
        AppId::Cleaner,
        L"cleaner",
        L"LightCleaner",
        L"Cleaner",
        L"LightCleaner",
        L"LightCleaner.exe",
        L"LightCleaner",
        L"Maintenance",
        L"Cleaner, startup manager and scheduler.",
        L"Cleans temporary files, browser leftovers and remnants of uninstalled apps with built-in rules, manages startup entries, schedules deep cleans and helps remove programs.",
        L"--unattended --no-launch",
        L"--uninstall --unattended",
        L"",
    },
    {
        AppId::TaskMgr,
        L"taskmgr",
        L"LightTaskMgr",
        L"TaskMgr",
        L"LightTaskMgr",
        L"LightTaskMgr.exe",
        L"LightTaskMgr",
        L"System",
        L"Task manager with LightCleaner tools.",
        L"Monitors processes and performance, manages startup apps and services, shows users and app history, and includes LightCleaner tools in one native window.",
        L"--unattended --no-launch",
        L"--uninstall --unattended",
        L"",
        false,
        true,
        true,
    },
    {
        AppId::Explorer,
        L"explorer",
        L"LightExplorer",
        L"Explorer",
        L"LightExplorer",
        L"LightExplorer.exe",
        L"LightExplorer",
        L"Files",
        L"Fast native file manager with Windows 11 look.",
        L"Fast native file manager with tabs, all Explorer views, preview and details panes, search, and real file operations. Optional per-user Explorer integration opens folders or makes it the default file manager.",
        L"--silent --no-launch",
        L"--uninstall --silent --no-launch",
        L"",
        true,
        false,
        true,
    },
    {
        AppId::Compressor,
        L"compressor",
        L"LightCompressor",
        L"Compressor",
        L"LightCompressor",
        L"LightCompressor.exe",
        L"LightCompressor",
        L"Files",
        L"Fast native archiver and archive extractor.",
        L"Compresses files and folders into .lcp, ZIP, 7z and other archives, extracts and browses existing archives in-process, and adds a native Windows 11 shell menu.",
        L"--unattended --no-launch",
        L"--uninstall --unattended",
        L"",
        false,
        false,
        true,
    },
};

wchar_t fold_ascii(wchar_t c) {
    if (c >= L'A' && c <= L'Z') return static_cast<wchar_t>(c - L'A' + L'a');
    return c;
}

bool equals_ci(const std::wstring& a, const std::wstring& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (fold_ascii(a[i]) != fold_ascii(b[i])) return false;
    }
    return true;
}

bool ends_with_ci(const std::wstring& text, const wchar_t* suffix) {
    size_t suffix_len = 0;
    while (suffix[suffix_len] != L'\0') ++suffix_len;
    if (text.size() < suffix_len) return false;
    const size_t offset = text.size() - suffix_len;
    for (size_t i = 0; i < suffix_len; ++i) {
        if (fold_ascii(text[offset + i]) != fold_ascii(suffix[i])) return false;
    }
    return true;
}

bool contains_ci(const std::wstring& text, const wchar_t* needle) {
    size_t needle_len = 0;
    while (needle[needle_len] != L'\0') ++needle_len;
    if (needle_len == 0) return true;
    if (text.size() < needle_len) return false;
    for (size_t start = 0; start + needle_len <= text.size(); ++start) {
        bool match = true;
        for (size_t i = 0; i < needle_len; ++i) {
            if (fold_ascii(text[start + i]) != fold_ascii(needle[i])) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

bool is_exe_asset(const std::wstring& name) {
    return ends_with_ci(name, L".exe");
}

bool is_space(wchar_t c) {
    return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n';
}

std::wstring trim_w(const std::wstring& text) {
    size_t begin = 0;
    size_t end = text.size();
    while (begin < end && is_space(text[begin])) ++begin;
    while (end > begin && is_space(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

std::string trim_a(const std::string& text) {
    size_t begin = 0;
    size_t end = text.size();
    auto space = [](char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    };
    while (begin < end && space(text[begin])) ++begin;
    while (end > begin && space(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

char fold_ascii_char(char c) {
    if (c >= 'A' && c <= 'Z') return static_cast<char>(c - 'A' + 'a');
    return c;
}

bool equals_ci_a(const std::string& a, const char* b) {
    size_t b_len = 0;
    while (b[b_len] != '\0') ++b_len;
    if (a.size() != b_len) return false;
    for (size_t i = 0; i < b_len; ++i) {
        if (fold_ascii_char(a[i]) != fold_ascii_char(b[i])) return false;
    }
    return true;
}

bool parse_bool_text(const std::string& text, bool& out) {
    if (equals_ci_a(text, "1") || equals_ci_a(text, "true")) {
        out = true;
        return true;
    }
    if (equals_ci_a(text, "0") || equals_ci_a(text, "false")) {
        out = false;
        return true;
    }
    return false;
}

// Parses one non-negative integer component, capping at INT_MAX.
bool parse_component(const std::wstring& text, size_t& pos, int& out) {
    int value = 0;
    size_t digits = 0;
    while (pos < text.size() && text[pos] >= L'0' && text[pos] <= L'9') {
        const int digit = static_cast<int>(text[pos] - L'0');
        if (value > (INT_MAX - digit) / 10) {
            value = INT_MAX;
        } else {
            value = value * 10 + digit;
        }
        ++pos;
        ++digits;
    }
    if (digits == 0) return false;
    out = value;
    return true;
}

} // namespace

const AppInfo& app_info(AppId id) {
    const int index = static_cast<int>(id);
    if (index < 0 || index >= app_count()) return kApps[0];
    return kApps[index];
}

int app_count() {
    return static_cast<int>(sizeof(kApps) / sizeof(kApps[0]));
}

const AppInfo& app_at(int index) {
    if (index < 0 || index >= app_count()) return kApps[0];
    return kApps[index];
}

AppId app_from_key(const std::wstring& key) {
    for (int i = 0; i < app_count(); ++i) {
        if (key == kApps[i].key) return kApps[i].id;
    }
    return AppId::Count;
}

bool parse_version(const std::wstring& text, Version& out) {
    const std::wstring trimmed = trim_w(text);
    if (trimmed.empty()) return false;

    size_t pos = 0;
    if (trimmed[pos] == L'v' || trimmed[pos] == L'V') ++pos;

    int major = 0;
    if (!parse_component(trimmed, pos, major)) return false;
    if (pos >= trimmed.size() || trimmed[pos] != L'.') return false;
    ++pos;

    int minor = 0;
    if (!parse_component(trimmed, pos, minor)) return false;
    int patch = 0;
    if (pos < trimmed.size() && trimmed[pos] == L'.') {
        const size_t saved = pos;
        ++pos;
        if (!parse_component(trimmed, pos, patch)) {
            pos = saved;
            patch = 0;
        }
    }

    Version parsed;
    parsed.major = major;
    parsed.minor = minor;
    parsed.patch = patch;
    out = parsed;
    return true;
}

int compare_versions(const Version& a, const Version& b) {
    if (a.major != b.major) return a.major < b.major ? -1 : 1;
    if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
    if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
    return 0;
}

std::wstring format_version(const Version& v) {
    return std::to_wstring(v.major) + L"." + std::to_wstring(v.minor) + L"." +
           std::to_wstring(v.patch);
}

ReleaseInfo parse_release_json(const std::string& utf8) {
    ReleaseInfo info;
    JsonValue root;
    if (!parse_json(utf8, root) || root.type != JsonValue::Type::Object) return info;

    const JsonValue* tag_value = root.find("tag_name");
    if (tag_value == nullptr || tag_value->type != JsonValue::Type::String) return info;
    if (tag_value->string.empty()) return info;

    info.tag = utf8_to_wide(tag_value->string);
    Version version;
    if (!parse_version(info.tag, version)) return info;

    const JsonValue* assets_value = root.find("assets");
    if (assets_value != nullptr) {
        if (assets_value->type != JsonValue::Type::Array) return info;
        for (const JsonValue& item : assets_value->array) {
            if (item.type != JsonValue::Type::Object) continue;
            const JsonValue* name_value = item.find("name");
            if (name_value == nullptr || name_value->type != JsonValue::Type::String) continue;
            if (name_value->string.empty()) continue;

            ReleaseAsset asset;
            asset.name = utf8_to_wide(name_value->string);
            const JsonValue* url_value = item.find("browser_download_url");
            if (url_value != nullptr && url_value->type == JsonValue::Type::String) {
                asset.url = utf8_to_wide(url_value->string);
            }
            const JsonValue* size_value = item.find("size");
            if (size_value != nullptr && size_value->type == JsonValue::Type::Number &&
                size_value->number > 0.0) {
                asset.size = static_cast<long long>(size_value->number);
            }
            info.assets.push_back(std::move(asset));
        }
    }

    info.version = version;
    info.valid = true;
    return info;
}

bool is_checksum_asset(const std::wstring& name) {
    return ends_with_ci(name, L".sha256");
}

bool is_zip_asset(const std::wstring& name) {
    return ends_with_ci(name, L".zip");
}

const ReleaseAsset* pick_install_asset(const ReleaseInfo& release) {
    const ReleaseAsset* first_exe = nullptr;
    const ReleaseAsset* setup_exe = nullptr;
    const ReleaseAsset* first_zip = nullptr;
    const ReleaseAsset* win64_zip = nullptr;

    for (const ReleaseAsset& asset : release.assets) {
        if (is_checksum_asset(asset.name)) continue;
        if (is_exe_asset(asset.name)) {
            if (first_exe == nullptr) first_exe = &asset;
            if (setup_exe == nullptr && contains_ci(asset.name, L"setup")) setup_exe = &asset;
        } else if (is_zip_asset(asset.name)) {
            if (first_zip == nullptr) first_zip = &asset;
            if (win64_zip == nullptr && contains_ci(asset.name, L"win64")) win64_zip = &asset;
        }
    }

    if (setup_exe != nullptr) return setup_exe;
    if (first_exe != nullptr) return first_exe;
    if (win64_zip != nullptr) return win64_zip;
    return first_zip;
}

const ReleaseAsset* find_checksum_asset(const ReleaseInfo& release,
                                        const ReleaseAsset& install_asset) {
    const std::wstring target = install_asset.name + L".sha256";
    for (const ReleaseAsset& asset : release.assets) {
        if (equals_ci(asset.name, target)) return &asset;
    }
    return nullptr;
}

Settings parse_settings(const std::string& text) {
    Settings settings;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        const std::string line = trim_a(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty()) continue;

        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = trim_a(line.substr(0, eq));
        const std::string value = trim_a(line.substr(eq + 1));

        bool parsed = false;
        auto parse_mode = [](const std::string& v, StartMode& mode) -> bool {
            if (v == "silent") { mode = StartMode::Silent; return true; }
            if (v == "minimized") { mode = StartMode::Minimized; return true; }
            if (v == "off" || v == "none") { mode = StartMode::Off; return true; }
            return false;
        };
        auto parse_app_mode = [&](const char* prefix, AppId id) -> bool {
            if (key != prefix) return false;
            StartMode mode;
            if (parse_mode(value, mode))
                settings.app_start_mode[static_cast<size_t>(id)] = static_cast<int>(mode);
            return true;
        };
        if (key == "start_with_windows") {
            if (parse_bool_text(value, parsed)) settings.start_with_windows = parsed;
        } else if (key == "check_updates_on_start") {
            if (parse_bool_text(value, parsed)) settings.check_updates_on_start = parsed;
        } else if (key == "start_mode") {
            parse_mode(value, settings.start_mode);
        } else if (parse_app_mode("start_apm", AppId::Apm) ||
                   parse_app_mode("start_apo", AppId::Apo) ||
                   parse_app_mode("start_monitor", AppId::Monitor) ||
                   parse_app_mode("start_music", AppId::Music) ||
                   parse_app_mode("start_cleaner", AppId::Cleaner) ||
                   parse_app_mode("start_taskmgr", AppId::TaskMgr) ||
                   parse_app_mode("start_explorer", AppId::Explorer) ||
                   parse_app_mode("start_compressor", AppId::Compressor)) {
            // Per-app override key handled above.
        } else if (key == "silent_background") {
            // Legacy boolean written by earlier builds: 0 = launcher only.
            if (parse_bool_text(value, parsed))
                settings.start_mode = parsed ? StartMode::Silent : StartMode::Off;
        } else if (key == "close_to_tray" || key == "minimize_to_tray") {
            // Legacy alias preserved for stored settings files.
            if (parse_bool_text(value, parsed))
                settings.close_to_tray = parsed;
        } else if (key == "show_dock") {
            if (parse_bool_text(value, parsed))
                settings.show_dock = parsed;
        } else if (key == "dock_order") {
            int parsed_order[9] = {};
            bool seen[9] = {};
            int n = 0;
            size_t start = 0;
            bool ok = true;
            while (start <= value.size() && ok) {
                size_t comma = value.find(',', start);
                const std::string part =
                    trim_a(value.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
                if (part.empty() || part.size() > 1 || part[0] < '0' || part[0] > '8') {
                    ok = false;
                    break;
                }
                const int id = part[0] - '0';
                if (n >= 9 || seen[id]) {
                    ok = false;
                    break;
                }
                parsed_order[n++] = id;
                seen[id] = true;
                if (comma == std::string::npos)
                    break;
                start = comma + 1;
            }
            if (ok && n == 9) {
                for (int i = 0; i < 9; ++i)
                    settings.dock_order[i] = parsed_order[i];
            }
        } else if (key == "dock_count") {
            if (value.size() == 1 && value[0] >= '0' && value[0] <= '9') {
                int count = value[0] - '0';
                // v0.3.13's default 8 was indistinguishable from an explicit
                // 8; migrate that old default to the new default 5. Explicit
                // other old values clamp to the new maximum 6.
                if (count == 8)
                    count = kDockDefaultDockCount;
                settings.dock_count = std::clamp(count, 0, kDockMaxVisible);
            }
        } else if (key == "dock_mode") {
            if (value == "floating" || value == "1")
                settings.dock_mode = 1;
            else if (value == "taskbar" || value == "0")
                settings.dock_mode = 0;
        } else if (key == "dock_background") {
            if (value == "subtle" || value == "1")
                settings.dock_background = 1;
            else if (value == "solid" || value == "2")
                settings.dock_background = 2;
            else if (value == "none" || value == "0")
                settings.dock_background = 0;
        }
        if (end == text.size()) break;
    }
    return settings;
}

std::string serialize_settings(const Settings& settings) {
    std::string out;
    out += "start_with_windows=";
    out += settings.start_with_windows ? "1" : "0";
    out += "\n";
    out += "check_updates_on_start=";
    out += settings.check_updates_on_start ? "1" : "0";
    out += "\n";
    out += "start_mode=";
    out += settings.start_mode == StartMode::Minimized ? "minimized"
           : settings.start_mode == StartMode::Off     ? "off"
                                                       : "silent";
    out += "\n";
    // Per-app overrides only when set (-1 follows the global mode).
    static const char* const kModeWords[] = { "silent", "minimized", "off" };
    for (int i = 0; i < static_cast<int>(AppId::Count); ++i) {
        const int override = settings.app_start_mode[static_cast<size_t>(i)];
        if (override < 0 || override > 2)
            continue;
        const AppInfo& info = app_info(static_cast<AppId>(i));
        out += "start_";
        for (const wchar_t* p = info.key; p && *p; ++p)
            out += static_cast<char>(*p);
        out += "=";
        out += kModeWords[override];
        out += "\n";
    }
    if (settings.close_to_tray) {
        out += "close_to_tray=1\n";
    }
    if (settings.show_dock) {
        out += "show_dock=1\n";
    }
    bool custom_order = false;
    for (int i = 0; i < 9; ++i) {
        if (settings.dock_order[i] != i) {
            custom_order = true;
            break;
        }
    }
    if (custom_order) {
        out += "dock_order=";
        for (int i = 0; i < 9; ++i) {
            if (i > 0)
                out += ",";
            out += static_cast<char>('0' + settings.dock_order[i]);
        }
        out += "\n";
    }
    if (settings.dock_count != kDockDefaultDockCount) {
        out += "dock_count=";
        out += static_cast<char>('0' + std::max(0, std::min(kDockMaxVisible, settings.dock_count)));
        out += "\n";
    }
    if (settings.dock_mode == 1)
        out += "dock_mode=floating\n";
    if (settings.dock_background == 1)
        out += "dock_background=subtle\n";
    else if (settings.dock_background == 2)
        out += "dock_background=solid\n";
    return out;
}

StartMode effective_start_mode(const Settings& settings, AppId id) {
    const int override = settings.app_start_mode[static_cast<size_t>(id)];
    if (override >= 0 && override <= 2)
        return static_cast<StartMode>(override);
    return settings.start_mode;
}

bool binary_has_switch(const std::string& bytes, const char* flag) {
    if (!flag || !*flag)
        return false;
    const size_t n = strlen(flag);
    if (bytes.find(std::string(flag, n)) != std::string::npos)
        return true;
    // Wide literal: each ASCII byte followed by a zero byte (UTF-16LE).
    std::string wide;
    wide.reserve(n * 2);
    for (size_t i = 0; i < n; ++i) {
        wide.push_back(flag[i]);
        wide.push_back('\0');
    }
    return bytes.find(wide) != std::string::npos;
}

std::wstring format_bytes(long long bytes) {
    if (bytes <= 0) return L"0 B";
    if (bytes < 1024) return std::to_wstring(bytes) + L" B";

    const wchar_t* units[] = {L"KB", L"MB", L"GB"};
    long long unit = 1024;
    int unit_index = 0;
    while (unit_index < 2 && bytes >= unit * 1024) {
        unit *= 1024;
        ++unit_index;
    }

    long long whole = bytes / unit;
    const long long remainder = bytes % unit;
    long long tenths = (remainder * 10 + unit / 2) / unit;
    if (tenths >= 10) {
        whole += 1;
        tenths -= 10;
    }

    std::wstring out = std::to_wstring(whole);
    if (tenths != 0) {
        out += L'.';
        out += static_cast<wchar_t>(L'0' + tenths);
    }
    out += L' ';
    out += units[unit_index];
    return out;
}

} // namespace core
