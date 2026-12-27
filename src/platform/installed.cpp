#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cwctype>
#include <string>

#include "platform/internal.h"
#include "platform/platform.h"

namespace platform {
namespace {

struct RegStrings {
    std::wstring display_version;
    std::wstring install_location;
    std::wstring display_icon;
    std::wstring quiet_uninstall;
    std::wstring uninstall;
    bool any = false;
};

std::wstring query_string(HKEY key, const wchar_t* name) {
    DWORD type = 0;
    DWORD size = 0;
    if (RegQueryValueExW(key, name, nullptr, &type, nullptr, &size) != ERROR_SUCCESS) {
        return std::wstring();
    }
    if (type != REG_SZ && type != REG_EXPAND_SZ) return std::wstring();
    if (size > 16 * 1024 * 1024) return std::wstring();
    if (size == 0) return std::wstring();
    std::wstring buffer(size / sizeof(wchar_t) + 1, L'\0');
    DWORD bytes = static_cast<DWORD>(buffer.size() * sizeof(wchar_t));
    if (RegQueryValueExW(key, name, nullptr, &type,
                         reinterpret_cast<BYTE*>(&buffer[0]), &bytes) != ERROR_SUCCESS) {
        return std::wstring();
    }
    size_t length = bytes / sizeof(wchar_t);
    while (length > 0 && buffer[length - 1] == L'\0') --length;
    std::wstring value = buffer.substr(0, length);
    if (type == REG_EXPAND_SZ) {
        DWORD needed = ExpandEnvironmentStringsW(value.c_str(), nullptr, 0);
        if (needed > 0) {
            std::wstring expanded(needed, L'\0');
            DWORD n = ExpandEnvironmentStringsW(value.c_str(), &expanded[0], needed);
            if (n > 0 && n <= needed) {
                while (!expanded.empty() && expanded.back() == L'\0') expanded.pop_back();
                value = expanded;
            }
        }
    }
    return value;
}

bool read_uninstall_key(HKEY root, REGSAM view, const std::wstring& subkey,
                        RegStrings& out) {
    HKEY key = nullptr;
    if (RegOpenKeyExW(root, subkey.c_str(), 0, KEY_READ | view, &key) != ERROR_SUCCESS) {
        return false;
    }
    out.display_version = query_string(key, L"DisplayVersion");
    out.install_location = query_string(key, L"InstallLocation");
    out.display_icon = query_string(key, L"DisplayIcon");
    out.quiet_uninstall = query_string(key, L"QuietUninstallString");
    out.uninstall = query_string(key, L"UninstallString");
    RegCloseKey(key);
    out.any = !out.display_version.empty() || !out.install_location.empty() ||
              !out.display_icon.empty() || !out.quiet_uninstall.empty() ||
              !out.uninstall.empty();
    return true;
}

std::wstring unquote(std::wstring text) {
    text = detail::trim(text);
    if (text.size() >= 2 && text.front() == L'"' && text.back() == L'"') {
        text = text.substr(1, text.size() - 2);
    } else if (!text.empty() && text.front() == L'"') {
        text.erase(text.begin());
        if (!text.empty() && text.back() == L'"') text.pop_back();
    }
    return detail::trim(text);
}

std::wstring display_icon_to_path(const std::wstring& raw) {
    std::wstring text = detail::trim(raw);
    if (text.empty()) return std::wstring();
    if (text.front() == L'"') {
        size_t close = text.find(L'"', 1);
        if (close != std::wstring::npos) return text.substr(1, close - 1);
        return detail::trim(text.substr(1));
    }
    // Strip a trailing ",<index>" or ",-<resource id>" suffix.
    size_t comma = text.rfind(L',');
    if (comma != std::wstring::npos) {
        std::wstring rest = detail::trim(text.substr(comma + 1));
        bool numeric = !rest.empty();
        size_t i = 0;
        if (numeric && rest[0] == L'-') i = 1;
        if (i >= rest.size()) numeric = false;
        for (; numeric && i < rest.size(); ++i) {
            if (!iswdigit(rest[i])) numeric = false;
        }
        if (numeric) text = detail::trim(text.substr(0, comma));
    }
    return unquote(text);
}

} // namespace

InstalledInfo detect_installed(const core::AppInfo& app) {
    InstalledInfo info;
    // DEV sandbox: never enumerate real installs (registry/portable folders);
    // the windowless harness drives fake catalog state instead.
    if (!suite_can_mutate())
        return info;
    const std::wstring exe_name = app.exe_name ? app.exe_name : L"";
    const std::wstring uninstall_key = app.uninstall_key ? app.uninstall_key : L"";
    const std::wstring subkey =
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" + uninstall_key;

    struct Root {
        HKEY root;
        REGSAM view;
    };
    const Root roots[4] = {
        {HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY},
        {HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY},
        {HKEY_CURRENT_USER, KEY_WOW64_64KEY},
        {HKEY_CURRENT_USER, KEY_WOW64_32KEY},
    };

    if (!uninstall_key.empty()) {
        for (const Root& r : roots) {
            RegStrings values;
            if (!read_uninstall_key(r.root, r.view, subkey, values)) continue;
            if (!values.any) continue;

            std::wstring exe;

            // 1. InstallLocation\<exe_name>
            std::wstring location = unquote(values.install_location);
            if (!location.empty() && !exe_name.empty()) {
                std::wstring candidate = join_path(location, exe_name);
                if (file_exists(candidate)) exe = candidate;
            }

            // 2. DisplayIcon path
            if (exe.empty()) {
                std::wstring icon = display_icon_to_path(values.display_icon);
                if (!icon.empty() && file_exists(icon)) exe = icon;
            }

            // 3. Parent of the UninstallString executable
            if (exe.empty() && !values.uninstall.empty()) {
                std::wstring uninstall_exe;
                std::wstring uninstall_args;
                detail::parse_command_line(values.uninstall, uninstall_exe, uninstall_args);
                if (!uninstall_exe.empty()) {
                    std::wstring dir = parent_path(uninstall_exe);
                    if (!dir.empty() && !exe_name.empty()) {
                        std::wstring candidate = join_path(dir, exe_name);
                        if (file_exists(candidate)) exe = candidate;
                    }
                }
            }

            if (exe.empty()) continue;

            info.installed = true;
            info.portable = false;
            info.exe_path = exe;
            info.install_dir = parent_path(exe);
            info.version = detail::trim(values.display_version);
            if (info.version.empty()) info.version = file_version(exe);

            std::wstring quiet = detail::trim(values.quiet_uninstall);
            if (!quiet.empty()) {
                info.uninstall_command = quiet;
            } else {
                std::wstring uninstall_exe = join_path(info.install_dir, L"Uninstall.exe");
                if (file_exists(uninstall_exe)) {
                    info.uninstall_command = L"\"" + uninstall_exe + L"\"";
                    std::wstring args = detail::trim(app.uninstall_args ? app.uninstall_args : L"");
                    if (!args.empty()) info.uninstall_command += L" " + args;
                } else {
                    info.uninstall_command = detail::trim(values.uninstall);
                }
            }
            break;
        }
    }

    // Per-user portable fallback: %LOCALAPPDATA%\Programs\<app.name>\<exe_name>
    if (!info.installed && app.name && !exe_name.empty()) {
        std::wstring local = detail::known_folder(FOLDERID_LocalAppData, L"LOCALAPPDATA");
        if (!local.empty()) {
            std::wstring dir = join_path(join_path(local, L"Programs"), app.name);
            std::wstring exe = join_path(dir, exe_name);
            if (file_exists(exe)) {
                info.installed = true;
                info.portable = true;
                info.exe_path = exe;
                info.install_dir = dir;
                info.version = file_version(exe);
            }
        }
    }

    info.running = app_instance_running(app);
    return info;
}

} // namespace platform
