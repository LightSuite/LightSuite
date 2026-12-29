#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#include <cctype>
#include <cwctype>
#include <string>
#include <vector>

#include "platform/internal.h"
#include "platform/platform.h"

namespace platform {
namespace {

enum class LaunchFailure { None, Cancelled, Other };

bool is_canceled(const JobCallbacks& callbacks) {
    return callbacks.canceled && callbacks.canceled();
}

void report(const JobCallbacks& callbacks, const std::wstring& status, int percent) {
    detail::emit_progress(callbacks.progress, status, percent);
}

void delete_file_quiet(const std::wstring& path) {
    if (path.empty()) return;
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileW(path.c_str());
}

bool parse_sha256_sidecar(const std::string& text, std::string& out) {
    out.clear();
    size_t i = 0;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' ||
                               text[i] == '\n')) {
        ++i;
    }
    while (i < text.size() && out.size() < 64) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (!std::isxdigit(c)) return false;
        out.push_back(static_cast<char>(std::tolower(c)));
        ++i;
    }
    return out.size() == 64;
}

// Runs exe elevated (runas, hidden window), waits for it to exit and stores its
// exit code. On failure fills error and returns Cancelled or Other.
LaunchFailure run_elevated_and_wait(const std::wstring& exe, const std::wstring& params,
                                    const std::wstring& working_dir,
                                    const std::wstring& error_prefix, std::wstring& error,
                                    DWORD& exit_code) {
    error.clear();
    exit_code = 0;
    SHELLEXECUTEINFOW sei;
    ZeroMemory(&sei, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = L"runas";
    sei.lpFile = exe.c_str();
    sei.lpParameters = params.empty() ? nullptr : params.c_str();
    sei.lpDirectory = working_dir.empty() ? nullptr : working_dir.c_str();
    sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei)) {
        DWORD e = GetLastError();
        if (e == ERROR_CANCELLED) {
            error = L"Elevation was canceled.";
            return LaunchFailure::Cancelled;
        }
        error = error_prefix + L": " + detail::format_win32_error(e) + L".";
        return LaunchFailure::Other;
    }
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, INFINITE);
        DWORD code = 1;
        if (!GetExitCodeProcess(sei.hProcess, &code)) code = 1;
        CloseHandle(sei.hProcess);
        exit_code = code;
    }
    return LaunchFailure::None;
}

void remove_app_shortcuts(const core::AppInfo& app) {
    if (!app.name) return;
    std::wstring name = std::wstring(app.name) + L".lnk";
    std::wstring desktop = detail::desktop_dir();
    if (!desktop.empty()) detail::remove_shortcut(join_path(desktop, name));
    std::wstring programs = detail::start_menu_programs_dir();
    if (!programs.empty()) {
        detail::remove_shortcut(join_path(programs, name));
        // LightExplorer setup also creates ON/OFF Start Menu shortcuts.
        if (app.key && std::wstring(app.key) == L"explorer") {
            detail::remove_shortcut(join_path(programs, L"LightExplorer (ON).lnk"));
            detail::remove_shortcut(join_path(programs, L"LightExplorer (OFF).lnk"));
        }
    }
}

// Runs exe unelevated (hidden window, no UAC), waits for it to exit and
// stores its exit code. Used by per-user asInvoker setups/uninstallers.
LaunchFailure run_user_and_wait(const std::wstring& exe, const std::wstring& params,
                                const std::wstring& working_dir,
                                const std::wstring& error_prefix, std::wstring& error,
                                DWORD& exit_code) {
    error.clear();
    exit_code = 0;
    std::wstring command = L"\"" + exe + L"\"";
    if (!params.empty())
        command += L" " + params;
    std::vector<wchar_t> buffer(command.begin(), command.end());
    buffer.push_back(L'\0');
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessW(exe.c_str(), buffer.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, working_dir.empty() ? nullptr : working_dir.c_str(), &si,
                        &pi)) {
        error = error_prefix + L": " + detail::format_win32_error(GetLastError()) + L".";
        return LaunchFailure::Other;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    if (!GetExitCodeProcess(pi.hProcess, &code)) code = 1;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    exit_code = code;
    return LaunchFailure::None;
}

void remove_run_entries_containing(const std::wstring& needle) {
    if (needle.empty()) return;
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                      KEY_READ | KEY_SET_VALUE, &key) != ERROR_SUCCESS) {
        return;
    }
    std::wstring lower_needle = needle;
    for (wchar_t& c : lower_needle) c = static_cast<wchar_t>(towlower(c));

    DWORD index = 0;
    for (;;) {
        wchar_t name[16384];
        DWORD name_len = 16384;
        BYTE data[65536];
        DWORD data_len = sizeof(data);
        DWORD type = 0;
        LONG rc = RegEnumValueW(key, index, name, &name_len, nullptr, &type, data,
                                &data_len);
        if (rc == ERROR_NO_MORE_ITEMS) break;
        if (rc == ERROR_MORE_DATA) {
            ++index;
            continue;
        }
        if (rc != ERROR_SUCCESS) break;
        bool remove = false;
        if (type == REG_SZ || type == REG_EXPAND_SZ) {
            std::wstring value(reinterpret_cast<const wchar_t*>(data),
                               data_len / sizeof(wchar_t));
            while (!value.empty() && value.back() == L'\0') value.pop_back();
            std::wstring lower = value;
            for (wchar_t& c : lower) c = static_cast<wchar_t>(towlower(c));
            if (lower.find(lower_needle) != std::wstring::npos) remove = true;
        }
        if (remove) {
            if (RegDeleteValueW(key, name) == ERROR_SUCCESS) {
                // The next value shifts into this index; retry it.
                continue;
            }
        }
        ++index;
    }
    RegCloseKey(key);
}

bool download_and_verify(const core::ReleaseAsset& asset, const JobCallbacks& callbacks,
                         std::wstring& download_path, JobResult& result) {
    download_path.clear();
    std::wstring local_name = file_name(asset.name);
    if (local_name.empty()) {
        result.message = L"The release asset has no name.";
        return false;
    }
    download_path = join_path(downloads_dir(), local_name);

    // 1. Download
    std::wstring download_status = L"Downloading " + asset.name;
    report(callbacks, download_status, 0);
    if (is_canceled(callbacks)) {
        result.canceled = true;
        return false;
    }
    std::wstring error;
    bool was_canceled = false;
    bool downloaded = http_download_file(
        asset.url, download_path,
        [&](int percent) { report(callbacks, download_status, percent); },
        callbacks.canceled, error, was_canceled);
    if (was_canceled || is_canceled(callbacks)) {
        if (downloaded) delete_file_quiet(download_path);
        download_path.clear();
        result.canceled = true;
        result.message.clear();
        return false;
    }
    if (!downloaded) {
        download_path.clear();
        result.message = error.empty() ? L"The download failed." : error;
        return false;
    }

    // 2. Verify the SHA-256 sidecar
    report(callbacks, L"Verifying " + asset.name, -1);
    std::string sidecar;
    std::wstring sidecar_error;
    std::string expected;
    if (!http_get_text(asset.url + L".sha256", sidecar, sidecar_error) ||
        !parse_sha256_sidecar(sidecar, expected)) {
        delete_file_quiet(download_path);
        download_path.clear();
        result.message = L"Could not verify the download.";
        return false;
    }
    if (is_canceled(callbacks)) {
        delete_file_quiet(download_path);
        download_path.clear();
        result.canceled = true;
        return false;
    }
    std::string actual;
    std::wstring hash_error;
    if (!sha256_file(download_path, actual, hash_error) ||
        !detail::iequals(detail::widen(actual), detail::widen(expected))) {
        delete_file_quiet(download_path);
        download_path.clear();
        result.message = L"The download is corrupt (SHA-256 mismatch).";
        return false;
    }
    return true;
}

bool is_allowed_self_url(const std::wstring& url) {
    static const std::wstring prefix = L"https://github.com/LightSuite/LightSuite/releases/download/";
    return url.rfind(prefix, 0) == 0 && url.find(L"..") == std::wstring::npos;
}

bool install_self_portable(const std::wstring& download_path, const JobCallbacks& callbacks,
                           JobResult& result) {
    report(callbacks, L"Installing LightSuite", -1);
    std::wstring target = join_path(programs_dir(), L"LightSuite");
    std::wstring staging_parent = join_path(suite_data_dir(), L"staging");
    std::wstring stage = join_path(staging_parent, L"suite");
    remove_tree(stage);
    if (is_canceled(callbacks)) {
        delete_file_quiet(download_path);
        result.canceled = true;
        return false;
    }
    std::wstring error;
    if (!detail::extract_zip(download_path, stage, error)) {
        remove_tree(stage);
        delete_file_quiet(download_path);
        result.message = error;
        return false;
    }
    const std::wstring target_parent = parent_path(target);
    if (!target_parent.empty() && !ensure_dir(target_parent)) {
        remove_tree(stage);
        delete_file_quiet(download_path);
        result.message = L"Could not create the install folder.";
        return false;
    }
    if (dir_exists(target) || file_exists(target)) {
        if (!remove_tree(target)) {
            remove_tree(stage);
            delete_file_quiet(download_path);
            result.message = L"Could not replace the existing installation.";
            return false;
        }
    }
    bool moved = MoveFileExW(stage.c_str(), target.c_str(), 0) != FALSE;
    if (!moved) {
        error.clear();
        if (!detail::copy_tree(stage, target, error)) {
            remove_tree(target);
            remove_tree(stage);
            delete_file_quiet(download_path);
            result.message = error.empty() ? L"Could not install files to the target folder." : error;
            return false;
        }
        remove_tree(stage);
    }
    const std::wstring exe = join_path(target, L"LightSuite.exe");
    const std::wstring desc = L"Hub for the Light apps";
    const std::wstring desktop = detail::desktop_dir();
    if (!desktop.empty())
        detail::create_shortcut(join_path(desktop, L"LightSuite.lnk"), exe, target, desc, exe, L"");
    const std::wstring programs = detail::start_menu_programs_dir();
    if (!programs.empty())
        detail::create_shortcut(join_path(programs, L"LightSuite.lnk"), exe, target, desc, exe, L"");
    delete_file_quiet(download_path);
    result.ok = true;
    result.message.clear();
    result.restart_self = start_self_relaunch(exe);
    return true;
}

bool install_setup(const core::AppInfo& app, const std::wstring& download_path,
                   const JobCallbacks& callbacks, JobResult& result) {
    report(callbacks, L"Installing " + std::wstring(app.name ? app.name : L""), -1);
    if (app.per_user)
        terminate_app(app); // per-user setup cannot overwrite a running exe
    std::wstring params = app.setup_args ? app.setup_args : L"";
    std::wstring error;
    DWORD exit_code = 0;
    LaunchFailure failure = app.per_user
        ? run_user_and_wait(download_path, params, parent_path(download_path),
                            L"Could not start setup", error, exit_code)
        : run_elevated_and_wait(download_path, params, parent_path(download_path),
                                L"Could not start setup", error, exit_code);
    if (failure == LaunchFailure::Cancelled) {
        result.message = L"Elevation was canceled.";
        delete_file_quiet(download_path);
        return false;
    }
    if (failure == LaunchFailure::Other) {
        result.message = error;
        delete_file_quiet(download_path);
        return false;
    }
    if (exit_code == 0) {
        // Per-user setups record their own path as the uninstaller, so the
        // verified setup stays in the suite downloads folder for uninstall.
        if (!app.per_user)
            delete_file_quiet(download_path);
        result.ok = true;
        result.message.clear();
        return true;
    }
    delete_file_quiet(download_path);
    result.message = L"Setup failed (exit code " + std::to_wstring(exit_code) + L").";
    return false;
}

bool install_portable(const core::AppInfo& app, const std::wstring& download_path,
                      const JobCallbacks& callbacks, JobResult& result) {
    std::wstring app_name = app.name ? app.name : L"";
    std::wstring app_key = app.key ? app.key : L"app";
    std::wstring exe_name = app.exe_name ? app.exe_name : L"";
    report(callbacks, L"Installing " + app_name, -1);

    terminate_app(app);

    std::wstring target = join_path(programs_dir(), app_name);
    std::wstring staging_parent = join_path(suite_data_dir(), L"staging");
    std::wstring stage = join_path(staging_parent, app_key);
    remove_tree(stage);

    if (is_canceled(callbacks)) {
        delete_file_quiet(download_path);
        result.canceled = true;
        return false;
    }

    std::wstring error;
    if (!detail::extract_zip(download_path, stage, error)) {
        remove_tree(stage);
        delete_file_quiet(download_path);
        result.message = error;
        return false;
    }

    std::wstring target_parent = parent_path(target);
    if (!target_parent.empty() && !ensure_dir(target_parent)) {
        remove_tree(stage);
        delete_file_quiet(download_path);
        result.message = L"Could not create the install folder.";
        return false;
    }
    if (dir_exists(target) || file_exists(target)) {
        if (!remove_tree(target)) {
            remove_tree(stage);
            delete_file_quiet(download_path);
            result.message = L"Could not replace the existing installation.";
            return false;
        }
    }
    bool moved = MoveFileExW(stage.c_str(), target.c_str(), 0) != FALSE;
    if (!moved) {
        // Cross-volume fallback: copy the staged tree into place.
        error.clear();
        if (!detail::copy_tree(stage, target, error)) {
            remove_tree(target);
            remove_tree(stage);
            delete_file_quiet(download_path);
            result.message = error.empty() ? L"Could not install files to the target folder."
                                           : error;
            return false;
        }
        remove_tree(stage);
    }

    if (!exe_name.empty()) {
        std::wstring exe = join_path(target, exe_name);
        std::wstring description = app.tagline ? app.tagline : L"";
        std::wstring lnk_name = app_name + L".lnk";
        // Shortcuts carry the app's normal launch flags (LightMonitor needs
        // --window; its default startup hides in the tray).
        std::wstring arguments = app.launch_args ? app.launch_args : L"";
        std::wstring desktop = detail::desktop_dir();
        if (!desktop.empty()) {
            detail::create_shortcut(join_path(desktop, lnk_name), exe, target, description,
                                    exe, arguments);
        }
        std::wstring programs = detail::start_menu_programs_dir();
        if (!programs.empty()) {
            detail::create_shortcut(join_path(programs, lnk_name), exe, target, description,
                                    exe, arguments);
        }
    }

    delete_file_quiet(download_path);
    result.ok = true;
    result.message.clear();
    return true;
}

JobResult uninstall_portable(const core::AppInfo& app, const InstalledInfo& info,
                             const JobCallbacks& callbacks, JobResult& result) {
    std::wstring app_name = app.name ? app.name : L"";
    report(callbacks, L"Uninstalling " + app_name, -1);
    terminate_app(app);

    std::wstring dir = info.install_dir;
    if (dir.empty() && !info.exe_path.empty()) dir = parent_path(info.exe_path);
    if (dir.empty() && app.name) dir = join_path(programs_dir(), app.name);

    bool removed = true;
    if (!dir.empty()) removed = remove_tree(dir);
    remove_app_shortcuts(app);
    remove_run_entries_containing(dir);
    if (!removed) {
        result.message = L"Could not remove " + dir + L".";
        return result;
    }
    result.ok = true;
    result.message.clear();
    return result;
}

JobResult uninstall_setup(const core::AppInfo& app, const InstalledInfo& info,
                          const JobCallbacks& callbacks, JobResult& result) {
    std::wstring app_name = app.name ? app.name : L"";
    report(callbacks, L"Uninstalling " + app_name, -1);

    std::wstring command = detail::trim(info.uninstall_command);
    if (command.empty()) {
        std::wstring dir = info.install_dir;
        if (dir.empty() && !info.exe_path.empty()) dir = parent_path(info.exe_path);
        if (!dir.empty()) {
            std::wstring exe = join_path(dir, L"Uninstall.exe");
            command = L"\"" + exe + L"\"";
            std::wstring args = detail::trim(app.uninstall_args ? app.uninstall_args : L"");
            if (!args.empty()) command += L" " + args;
        }
    }
    if (command.empty()) {
        result.message = L"No uninstall command is available.";
        return result;
    }

    std::wstring exe;
    std::wstring args;
    detail::parse_command_line(command, exe, args);
    if (exe.empty()) {
        result.message = L"No uninstall command is available.";
        return result;
    }
    std::wstring dir = parent_path(exe);
    if (!dir.empty() && !dir_exists(dir)) dir = info.install_dir;

    if (app.per_user && !file_exists(exe)) {
        // The recorded setup moved away: try the per-user uninstall args on
        // the installed folder's uninstaller/exe location before failing.
        std::wstring dir_exe = join_path(info.install_dir, L"Uninstall.exe");
        if (!dir_exe.empty() && file_exists(dir_exe)) {
            exe = dir_exe;
            args = detail::trim(app.uninstall_args ? app.uninstall_args : L"");
        } else {
            result.message = L"The uninstaller was not found. Reinstall the app and try again.";
            return result;
        }
    }

    if (app.per_user)
        terminate_app(app); // per-user uninstaller deletes the exe in place
    std::wstring error;
    DWORD exit_code = 0;
    LaunchFailure failure = app.per_user
        ? run_user_and_wait(exe, args, dir, L"Could not start the uninstaller", error,
                            exit_code)
        : run_elevated_and_wait(exe, args, dir, L"Could not start the uninstaller", error,
                                exit_code);
    if (failure == LaunchFailure::Cancelled) {
        result.message = L"Elevation was canceled.";
        return result;
    }
    if (failure == LaunchFailure::Other) {
        result.message = error;
        return result;
    }

    ULONGLONG start = GetTickCount64();
    for (;;) {
        if (!detect_installed(app).installed) {
            result.ok = true;
            result.message.clear();
            return result;
        }
        if (is_canceled(callbacks)) {
            result.canceled = true;
            return result;
        }
        if (GetTickCount64() - start >= 120000ULL) break;
        Sleep(250);
    }
    if (!detect_installed(app).installed) {
        result.ok = true;
        result.message.clear();
    } else {
        result.message = L"The uninstaller did not finish in time.";
    }
    return result;
}

} // namespace

JobResult install_release(const core::AppInfo& app, const core::ReleaseAsset& asset,
                          JobCallbacks callbacks) {
    JobResult result;
    if (platform::suite_dev_mode()) {
        result.message = L"DEV build: install/update is disabled.";
        return result;
    }
    std::wstring download_path;
    try {
        if (!download_and_verify(asset, callbacks, download_path, result))
            return result;
        // 3. Install
        if (detail::iends_with(asset.name, L".exe")) {
            install_setup(app, download_path, callbacks, result);
        } else if (detail::iends_with(asset.name, L".zip")) {
            install_portable(app, download_path, callbacks, result);
        } else {
            delete_file_quiet(download_path);
            result.message = L"Unsupported release asset type.";
        }
    } catch (...) {
        if (!download_path.empty()) delete_file_quiet(download_path);
        result.ok = false;
        result.canceled = false;
        result.message = L"An unexpected error occurred during installation.";
    }
    return result;
}

JobResult install_self_update(const core::ReleaseAsset& asset, JobCallbacks callbacks) {
    JobResult result;
    if (platform::suite_dev_mode()) {
        result.message = L"DEV build: updates are disabled.";
        return result;
    }
    if (!is_allowed_self_url(asset.url)) {
        result.message = L"Invalid update URL.";
        return result;
    }
    const bool is_exe = detail::iends_with(asset.name, L".exe");
    const bool is_zip = detail::iends_with(asset.name, L".zip");
    if (!is_exe && !is_zip) {
        result.message = L"Unsupported release asset type.";
        return result;
    }
    std::wstring download_path;
    try {
        if (!download_and_verify(asset, callbacks, download_path, result))
            return result;
        if (is_canceled(callbacks)) {
            delete_file_quiet(download_path);
            result.canceled = true;
            return result;
        }
        if (is_exe) {
            report(callbacks, L"Installing LightSuite update", -1);
            std::wstring error;
            DWORD exit_code = 0;
            LaunchFailure failure = run_elevated_and_wait(
                download_path, L"--unattended --no-launch --relaunch", parent_path(download_path),
                L"Could not start LightSuite Setup", error, exit_code);
            if (failure == LaunchFailure::Cancelled) {
                result.message = L"Elevation was canceled.";
                delete_file_quiet(download_path);
                return result;
            }
            if (failure == LaunchFailure::Other) {
                result.message = error;
                delete_file_quiet(download_path);
                return result;
            }
            delete_file_quiet(download_path);
            if (exit_code == 0) {
                result.ok = true;
                result.message.clear();
                // If the hub survived the setup close (e.g. it is running from
                // a path the setup did not replace), relaunch it explicitly.
                const std::wstring program_files =
                    detail::known_folder(FOLDERID_ProgramFiles, L"ProgramFiles");
                if (!program_files.empty()) {
                    const std::wstring target =
                        join_path(join_path(program_files, L"LightSuite"), L"LightSuite.exe");
                    if (file_exists(target))
                        result.restart_self = start_self_relaunch(target);
                }
                return result;
            }
            if (exit_code == 2) {
                result.message = L"Elevation was canceled.";
                return result;
            }
            result.message = L"Setup failed (exit code " + std::to_wstring(exit_code) + L").";
            return result;
        }
        install_self_portable(download_path, callbacks, result);
    } catch (...) {
        if (!download_path.empty()) delete_file_quiet(download_path);
        result.ok = false;
        result.canceled = false;
        result.restart_self = false;
        result.message = L"An unexpected error occurred during the update.";
    }
    return result;
}

JobResult uninstall_app(const core::AppInfo& app, const InstalledInfo& info,
                        JobCallbacks callbacks) {
    JobResult result;
    if (platform::suite_dev_mode()) {
        result.message = L"DEV build: uninstall is disabled.";
        return result;
    }
    try {
        if (info.portable) {
            return uninstall_portable(app, info, callbacks, result);
        }
        return uninstall_setup(app, info, callbacks, result);
    } catch (...) {
        result.ok = false;
        result.canceled = false;
        result.message = L"An unexpected error occurred during uninstallation.";
        return result;
    }
}

} // namespace platform
