#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <winver.h>

#include <algorithm>
#include <cctype>
#include <condition_variable>
#include <cwctype>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core/identity.h"
#include "core/lightlink.h"
#include "platform/internal.h"
#include "platform/platform.h"

namespace platform {
static bool g_suite_dev_mode = false;
void suite_set_dev_mode(bool dev) { g_suite_dev_mode = dev; }
bool suite_dev_mode() { return g_suite_dev_mode; }
const wchar_t* suite_data_dir_name() { return core::suite_identity(g_suite_dev_mode).data_dir_name; }
bool suite_can_mutate() { return !g_suite_dev_mode; }

namespace detail {

std::wstring widen(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                                nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                        &out[0], n);
    return out;
}

std::string narrow(const std::wstring& wide) {
    if (wide.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                                nullptr, 0, nullptr, nullptr);
    if (n <= 0) return std::string();
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                        &out[0], n, nullptr, nullptr);
    return out;
}

std::wstring trim(const std::wstring& text) {
    size_t begin = 0;
    size_t end = text.size();
    while (begin < end && (text[begin] == L' ' || text[begin] == L'\t' ||
                           text[begin] == L'\r' || text[begin] == L'\n')) {
        ++begin;
    }
    while (end > begin && (text[end - 1] == L' ' || text[end - 1] == L'\t' ||
                           text[end - 1] == L'\r' || text[end - 1] == L'\n')) {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool iequals(const std::wstring& a, const std::wstring& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (towlower(a[i]) != towlower(b[i])) return false;
    }
    return true;
}

bool iends_with(const std::wstring& text, const std::wstring& suffix) {
    if (text.size() < suffix.size()) return false;
    return iequals(text.substr(text.size() - suffix.size()), suffix);
}

std::wstring format_win32_error(unsigned long code) {
    wchar_t* buffer = nullptr;
    DWORD n = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);
    std::wstring text;
    if (n > 0 && buffer) {
        text.assign(buffer, n);
        while (!text.empty() &&
               (text.back() == L'\r' || text.back() == L'\n' ||
                text.back() == L' ' || text.back() == L'.')) {
            text.pop_back();
        }
    }
    if (buffer) LocalFree(buffer);
    std::wstring result = L"Win32 error " + std::to_wstring(code);
    if (!text.empty()) result += L" (" + text + L")";
    return result;
}

std::wstring known_folder(REFKNOWNFOLDERID id, const wchar_t* env_fallback) {
    PWSTR raw = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_DEFAULT, nullptr, &raw)) && raw) {
        std::wstring path(raw);
        CoTaskMemFree(raw);
        if (!path.empty()) return path;
    } else if (raw) {
        CoTaskMemFree(raw);
    }
    if (env_fallback) {
        wchar_t buffer[1024];
        DWORD n = GetEnvironmentVariableW(env_fallback, buffer, 1024);
        if (n > 0 && n < 1024) return std::wstring(buffer, n);
    }
    return std::wstring();
}

std::wstring desktop_dir() {
    std::wstring dir = known_folder(FOLDERID_Desktop, nullptr);
    if (!dir.empty()) return dir;
    std::wstring profile = known_folder(FOLDERID_Profile, L"USERPROFILE");
    return join_path(profile, L"Desktop");
}

std::wstring start_menu_programs_dir() {
    std::wstring dir = known_folder(FOLDERID_Programs, nullptr);
    if (!dir.empty()) return dir;
    wchar_t buffer[1024];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buffer, 1024);
    std::wstring appdata = (n > 0 && n < 1024) ? std::wstring(buffer, n) : L"";
    return join_path(appdata, L"Microsoft\\Windows\\Start Menu\\Programs");
}

bool create_shortcut(const std::wstring& lnk_path, const std::wstring& target,
                     const std::wstring& working_dir, const std::wstring& description,
                     const std::wstring& icon_path, const std::wstring& arguments) {
    if (lnk_path.empty() || target.empty()) return false;
    std::wstring parent = parent_path(lnk_path);
    if (!parent.empty() && !ensure_dir(parent)) return false;

    HRESULT hr_init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool uninit = SUCCEEDED(hr_init);
    bool ok = false;
    IShellLinkW* link = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_IShellLinkW, reinterpret_cast<void**>(&link));
    if (SUCCEEDED(hr) && link) {
        link->SetPath(target.c_str());
        if (!working_dir.empty()) link->SetWorkingDirectory(working_dir.c_str());
        if (!description.empty()) link->SetDescription(description.c_str());
        link->SetIconLocation(icon_path.empty() ? target.c_str() : icon_path.c_str(), 0);
        link->SetArguments(arguments.c_str());
        IPersistFile* file = nullptr;
        hr = link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file));
        if (SUCCEEDED(hr) && file) {
            hr = file->Save(lnk_path.c_str(), TRUE);
            ok = SUCCEEDED(hr);
            file->Release();
        }
        link->Release();
    }
    if (uninit) CoUninitialize();
    return ok;
}

bool remove_shortcut(const std::wstring& lnk_path) {
    if (lnk_path.empty()) return true;
    if (!file_exists(lnk_path)) return true;
    SetFileAttributesW(lnk_path.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (DeleteFileW(lnk_path.c_str())) return true;
    return GetLastError() == ERROR_FILE_NOT_FOUND;
}

void parse_command_line(const std::wstring& command, std::wstring& exe,
                        std::wstring& args) {
    exe.clear();
    args.clear();
    std::wstring s = trim(command);
    if (s.empty()) return;
    if (s[0] == L'"') {
        size_t close = s.find(L'"', 1);
        if (close == std::wstring::npos) {
            exe = trim(s.substr(1));
        } else {
            exe = s.substr(1, close - 1);
            args = trim(s.substr(close + 1));
        }
        return;
    }
    if (file_exists(s)) {
        exe = s;
        return;
    }
    // Unquoted path with spaces: look for the first ".exe" boundary that
    // names an existing file.
    for (size_t i = 0; i + 4 <= s.size(); ++i) {
        if (_wcsnicmp(s.c_str() + i, L".exe", 4) == 0 &&
            (i + 4 == s.size() || s[i + 4] == L' ' || s[i + 4] == L'\t')) {
            std::wstring candidate = s.substr(0, i + 4);
            if (file_exists(candidate)) {
                exe = candidate;
                args = trim(s.substr(i + 4));
                return;
            }
        }
    }
    size_t space = s.find_first_of(L" \t");
    if (space == std::wstring::npos) {
        exe = s;
    } else {
        exe = s.substr(0, space);
        args = trim(s.substr(space + 1));
    }
}

bool copy_tree(const std::wstring& src, const std::wstring& dst, std::wstring& error) {
    if (!dir_exists(src)) {
        error = L"Source folder not found: " + src;
        return false;
    }
    if (!ensure_dir(dst)) {
        error = L"Could not create folder: " + dst;
        return false;
    }
    WIN32_FIND_DATAW data;
    std::wstring pattern = join_path(src, L"*");
    HANDLE find = FindFirstFileW(pattern.c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
        DWORD e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND) return true;
        error = L"Could not read folder " + src + L": " + format_win32_error(e) + L".";
        return false;
    }
    bool ok = true;
    do {
        std::wstring name(data.cFileName);
        if (name == L"." || name == L"..") continue;
        std::wstring from = join_path(src, name);
        std::wstring to = join_path(dst, name);
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!copy_tree(from, to, error)) {
                ok = false;
                break;
            }
        } else {
            if (!CopyFileW(from.c_str(), to.c_str(), FALSE)) {
                error = L"Could not copy " + from + L": " +
                        format_win32_error(GetLastError()) + L".";
                ok = false;
                break;
            }
        }
    } while (FindNextFileW(find, &data));
    FindClose(find);
    return ok;
}

bool extract_zip(const std::wstring& zip_path, const std::wstring& dest_dir,
                 std::wstring& error) {
    wchar_t sysdir[MAX_PATH];
    UINT n = GetSystemDirectoryW(sysdir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        error = L"Could not locate the Windows system folder.";
        return false;
    }
    std::wstring tar = join_path(std::wstring(sysdir, n), L"tar.exe");
    if (!file_exists(tar)) {
        error = L"Windows tar.exe was not found.";
        return false;
    }
    if (!ensure_dir(dest_dir)) {
        error = L"Could not create the staging folder.";
        return false;
    }

    std::wstring cmd = L"\"" + tar + L"\" -xf \"" + zip_path + L"\" -C \"" + dest_dir + L"\"";
    std::vector<wchar_t> cmdline(cmd.begin(), cmd.end());
    cmdline.push_back(L'\0');

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessW(tar.c_str(), cmdline.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        error = L"Could not start tar.exe: " + format_win32_error(GetLastError()) + L".";
        return false;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (exit_code != 0) {
        error = L"Could not extract the archive (tar exit code " +
                std::to_wstring(exit_code) + L").";
        return false;
    }
    return true;
}

void emit_progress(const std::function<void(const std::wstring&, int)>& cb,
                   const std::wstring& status, int percent) {
    if (cb) cb(status, percent);
}

} // namespace detail

namespace {

std::wstring query_known_folder_or_env(REFKNOWNFOLDERID id, const wchar_t* env_name) {
    std::wstring path = detail::known_folder(id, nullptr);
    if (!path.empty()) return path;
    wchar_t buffer[1024];
    DWORD n = GetEnvironmentVariableW(env_name, buffer, 1024);
    if (n > 0 && n < 1024) return std::wstring(buffer, n);
    return std::wstring();
}

bool write_all(HANDLE file, const char* data, size_t size) {
    size_t written_total = 0;
    while (written_total < size) {
        DWORD chunk = static_cast<DWORD>(
            std::min<size_t>(size - written_total, 1u << 20));
        DWORD written = 0;
        if (!WriteFile(file, data + written_total, chunk, &written, nullptr)) {
            return false;
        }
        if (written == 0) return false;
        written_total += written;
    }
    return true;
}

} // namespace

// ---------------------------------------------------------------- paths

std::wstring suite_data_dir() {
    std::wstring local = query_known_folder_or_env(FOLDERID_LocalAppData, L"LOCALAPPDATA");
    return join_path(local, suite_data_dir_name());
}

std::wstring downloads_dir() {
    return join_path(suite_data_dir(), L"downloads");
}

std::wstring cache_dir() {
    return join_path(suite_data_dir(), L"cache");
}

std::wstring settings_path() {
    return join_path(suite_data_dir(), L"settings.ini");
}

std::wstring programs_dir() {
    std::wstring local = query_known_folder_or_env(FOLDERID_LocalAppData, L"LOCALAPPDATA");
    return join_path(local, L"Programs");
}

std::wstring exe_path() {
    std::vector<wchar_t> buffer(MAX_PATH);
    for (;;) {
        DWORD n = GetModuleFileNameW(nullptr, buffer.data(),
                                     static_cast<DWORD>(buffer.size()));
        if (n == 0) return std::wstring();
        if (n < buffer.size() - 1) {
            return std::wstring(buffer.data(), n);
        }
        if (buffer.size() >= 32768) {
            return std::wstring(buffer.data(), n);
        }
        buffer.resize(buffer.size() * 2);
    }
}

std::wstring exe_dir() {
    return parent_path(exe_path());
}

std::wstring join_path(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (b.size() >= 2 && b[1] == L':') return b;
    if (b.size() >= 2 && b[0] == L'\\' && b[1] == L'\\') return b;

    std::wstring left = a;
    while (left.size() > 1) {
        if (left.size() == 3 && left[1] == L':') break;
        wchar_t last = left.back();
        if (last == L'\\' || last == L'/') {
            left.pop_back();
        } else {
            break;
        }
    }
    size_t start = 0;
    while (start < b.size() && (b[start] == L'\\' || b[start] == L'/')) ++start;
    if (start == b.size()) return left;
    if (!left.empty() && left.back() != L'\\' && left.back() != L'/') {
        left.push_back(L'\\');
    }
    return left + b.substr(start);
}

std::wstring parent_path(const std::wstring& path) {
    if (path.empty()) return std::wstring();
    size_t end = path.size();
    while (end > 1) {
        if (end == 3 && path[1] == L':') break;
        wchar_t last = path[end - 1];
        if (last == L'\\' || last == L'/') {
            --end;
        } else {
            break;
        }
    }
    size_t pos = path.find_last_of(L"\\/", end - 1);
    if (pos == std::wstring::npos) return std::wstring();
    if (pos == 0) return std::wstring(1, path[0]);
    if (pos == 2 && path[1] == L':') return path.substr(0, 3);
    return path.substr(0, pos);
}

std::wstring file_name(const std::wstring& path) {
    if (path.empty()) return std::wstring();
    size_t end = path.size();
    while (end > 1) {
        if (end == 3 && path[1] == L':') break;
        wchar_t last = path[end - 1];
        if (last == L'\\' || last == L'/') {
            --end;
        } else {
            break;
        }
    }
    size_t pos = path.find_last_of(L"\\/", end - 1);
    if (pos == std::wstring::npos) return path.substr(0, end);
    return path.substr(pos + 1, end - pos - 1);
}

bool file_exists(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) return false;
    return (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool dir_exists(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) return false;
    return (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool ensure_dir(const std::wstring& path) {
    if (path.empty()) return false;
    if (dir_exists(path)) return true;
    if (file_exists(path)) return false;

    DWORD needed = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
    if (needed == 0) return false;
    std::vector<wchar_t> buffer(static_cast<size_t>(needed) + 1);
    DWORD n = GetFullPathNameW(path.c_str(), static_cast<DWORD>(buffer.size()),
                               buffer.data(), nullptr);
    if (n == 0 || n >= buffer.size()) return false;
    std::wstring full(buffer.data(), n);

    size_t start = 0;
    bool drive = full.size() >= 2 && full[1] == L':';
    if (drive) {
        start = 2;
    } else if (full.size() >= 2 && full[0] == L'\\' && full[1] == L'\\') {
        size_t p1 = full.find(L'\\', 2);
        if (p1 == std::wstring::npos) return false;
        size_t p2 = full.find(L'\\', p1 + 1);
        start = (p2 == std::wstring::npos) ? full.size() : p2;
    }

    for (size_t i = start; i <= full.size(); ++i) {
        if (i != full.size() && full[i] != L'\\' && full[i] != L'/') continue;
        if (i == 0) continue;
        std::wstring sub = full.substr(0, i);
        if (drive && sub.size() <= 3 && sub.find(L':') != std::wstring::npos) {
            continue;
        }
        if (!CreateDirectoryW(sub.c_str(), nullptr)) {
            DWORD e = GetLastError();
            if (e != ERROR_ALREADY_EXISTS) return false;
            if (!dir_exists(sub)) return false;
        }
    }
    return dir_exists(full);
}

bool write_text_file(const std::wstring& path, const std::string& bytes) {
    if (path.empty()) return false;
    std::wstring parent = parent_path(path);
    if (!parent.empty() && !ensure_dir(parent)) return false;

    std::wstring temp = path + L".tmp" + std::to_wstring(GetCurrentProcessId()) +
                        L"_" + std::to_wstring(GetTickCount64());
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;

    bool ok = write_all(file, bytes.data(), bytes.size());
    if (ok) FlushFileBuffers(file);
    DWORD write_error = ok ? 0 : GetLastError();
    CloseHandle(file);
    if (!ok) {
        DeleteFileW(temp.c_str());
        SetLastError(write_error);
        return false;
    }
    if (!MoveFileExW(temp.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DWORD e = GetLastError();
        DeleteFileW(temp.c_str());
        SetLastError(e);
        return false;
    }
    return true;
}

bool read_text_file(const std::wstring& path, std::string& out) {
    out.clear();
    if (path.empty()) return false;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;

    LARGE_INTEGER size;
    if (!GetFileSizeEx(file, &size)) {
        CloseHandle(file);
        return false;
    }
    if (size.QuadPart > 0) {
        if (size.QuadPart > (64LL << 20)) {
            CloseHandle(file);
            return false;
        }
        out.resize(static_cast<size_t>(size.QuadPart));
    }
    size_t total = 0;
    char buffer[65536];
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(file, buffer, sizeof(buffer), &got, nullptr)) {
            CloseHandle(file);
            out.clear();
            return false;
        }
        if (got == 0) break;
        if (out.size() < total + got) out.resize(total + got);
        memcpy(&out[total], buffer, got);
        total += got;
    }
    CloseHandle(file);
    out.resize(total);
    return true;
}

bool remove_tree(const std::wstring& path) {
    if (path.empty()) return true;
    DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        DWORD e = GetLastError();
        return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
    }
    if ((attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        if ((attrs & FILE_ATTRIBUTE_READONLY) != 0) {
            SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
        }
        if (DeleteFileW(path.c_str())) return true;
        DWORD e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND) return true;
        SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
        if (DeleteFileW(path.c_str())) return true;
        return GetLastError() == ERROR_FILE_NOT_FOUND;
    }

    bool ok = true;
    WIN32_FIND_DATAW data;
    std::wstring pattern = path;
    if (pattern.back() != L'\\' && pattern.back() != L'/') pattern.push_back(L'\\');
    pattern += L"*";
    HANDLE find = FindFirstFileW(pattern.c_str(), &data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            std::wstring name(data.cFileName);
            if (name == L"." || name == L"..") continue;
            std::wstring child = join_path(path, name);
            if (!remove_tree(child)) ok = false;
        } while (FindNextFileW(find, &data));
        FindClose(find);
    }
    if ((attrs & FILE_ATTRIBUTE_READONLY) != 0) {
        SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    }
    if (!RemoveDirectoryW(path.c_str())) {
        DWORD e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) return ok;
        SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
        if (!RemoveDirectoryW(path.c_str())) {
            e = GetLastError();
            if (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND) ok = false;
        }
    }
    return ok;
}

std::wstring file_version(const std::wstring& path) {
    if (path.empty()) return std::wstring();
    DWORD handle = 0;
    DWORD size = GetFileVersionInfoSizeW(path.c_str(), &handle);
    if (size == 0) return std::wstring();
    std::vector<BYTE> buffer(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, buffer.data())) {
        return std::wstring();
    }
    VS_FIXEDFILEINFO* fixed = nullptr;
    UINT fixed_len = 0;
    if (!VerQueryValueW(buffer.data(), L"\\", reinterpret_cast<void**>(&fixed),
                        &fixed_len)) {
        return std::wstring();
    }
    if (!fixed || fixed_len < sizeof(VS_FIXEDFILEINFO) ||
        fixed->dwSignature != 0xFEEF04BD) {
        return std::wstring();
    }
    DWORD major = HIWORD(fixed->dwFileVersionMS);
    DWORD minor = LOWORD(fixed->dwFileVersionMS);
    DWORD build = HIWORD(fixed->dwFileVersionLS);
    return std::to_wstring(major) + L"." + std::to_wstring(minor) + L"." +
           std::to_wstring(build);
}

// ---------------------------------------------------------------- settings

core::Settings load_settings() {
    core::Settings settings;
    std::string text;
    if (!read_text_file(settings_path(), text)) return settings;
    return core::parse_settings(text);
}

bool save_settings(const core::Settings& settings) {
    std::wstring path = settings_path();
    std::wstring parent = parent_path(path);
    if (!parent.empty() && !ensure_dir(parent)) return false;
    return write_text_file(path, core::serialize_settings(settings));
}

namespace {
// Coalescing background writer: at most one write in flight and only the
// latest payload is kept, so rapid toggles never queue up disk flushes.
class SettingsWriter {
public:
    ~SettingsWriter() {
        {
            std::lock_guard<std::mutex> lock(mu_);
            stop_ = true;
        }
        cv_.notify_one();
        if (thread_.joinable())
            thread_.join();
    }
    bool enqueue(const core::Settings& settings) {
        {
            std::lock_guard<std::mutex> lock(mu_);
            pending_ = settings;
            has_pending_ = true;
            if (!thread_.joinable())
                thread_ = std::thread([this] { run(); });
        }
        cv_.notify_all();
        return true;
    }
    void flush() {
        std::unique_lock<std::mutex> lock(mu_);
        cv_.wait(lock, [this] { return !has_pending_ && !writing_; });
    }
private:
    void run() {
        for (;;) {
            core::Settings settings;
            {
                std::unique_lock<std::mutex> lock(mu_);
                cv_.wait(lock, [this] { return stop_ || has_pending_; });
                if (!has_pending_ && stop_)
                    return;
                settings = pending_;
                has_pending_ = false;
                writing_ = true;
            }
            const std::wstring path = settings_path();
            const std::wstring parent = parent_path(path);
            // The dock host owns dock_order/dock_count. Preserve whatever it
            // last persisted so hub saves (toggle/background/etc.) never
            // clobber a dock arrangement changed while the hub was open.
            std::string disk_text;
            if (read_text_file(path, disk_text)) {
                const core::Settings disk = core::parse_settings(disk_text);
                settings.dock_count = disk.dock_count;
                for (int i = 0; i < 9; ++i)
                    settings.dock_order[i] = disk.dock_order[i];
            }
            if (!parent.empty() && ensure_dir(parent))
                write_text_file(path, core::serialize_settings(settings));
            {
                std::lock_guard<std::mutex> lock(mu_);
                writing_ = false;
            }
            cv_.notify_all();
        }
    }
    std::mutex mu_;
    std::condition_variable cv_;
    std::thread thread_;
    core::Settings pending_{};
    bool has_pending_ = false;
    bool writing_ = false;
    bool stop_ = false;
};
SettingsWriter& settings_writer() {
    static SettingsWriter writer;
    return writer;
}
} // namespace

bool save_settings_async(const core::Settings& settings) {
    return settings_writer().enqueue(settings);
}

void flush_settings() {
    settings_writer().flush();
}

bool autostart_enabled() {
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                      KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    LONG rc = RegQueryValueExW(key, L"LightSuite", nullptr, &type, nullptr, &size);
    RegCloseKey(key);
    return rc == ERROR_SUCCESS;
}

bool set_autostart(bool enabled) {
    if (!suite_can_mutate()) return false; // DEV: refuse, never touch the Run key
    const wchar_t* run_key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    if (enabled) {
        std::wstring exe = exe_path();
        if (exe.empty()) return false;
        std::wstring command = L"\"" + exe + L"\" --minimized";
        HKEY key = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, run_key, 0, nullptr, 0, KEY_SET_VALUE,
                            nullptr, &key, nullptr) != ERROR_SUCCESS) {
            return false;
        }
        DWORD bytes = static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t));
        LONG rc = RegSetValueExW(key, L"LightSuite", 0, REG_SZ,
                                 reinterpret_cast<const BYTE*>(command.c_str()), bytes);
        RegCloseKey(key);
        return rc == ERROR_SUCCESS;
    }
    HKEY key = nullptr;
    LONG rc = RegOpenKeyExW(HKEY_CURRENT_USER, run_key, 0, KEY_SET_VALUE, &key);
    if (rc == ERROR_FILE_NOT_FOUND) return true;
    if (rc != ERROR_SUCCESS) return false;
    rc = RegDeleteValueW(key, L"LightSuite");
    RegCloseKey(key);
    return rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND;
}

// ------------------------------------------------------------ release cache

bool read_release_cache(const std::wstring& repo, int max_age_seconds,
                        std::string& out) {
    out.clear();
    if (repo.empty()) return false;
    std::wstring path = join_path(cache_dir(), L"release_" + repo + L".json");

    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) {
        return false;
    }
    if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return false;
    if (max_age_seconds > 0) {
        FILETIME now;
        GetSystemTimeAsFileTime(&now);
        ULARGE_INTEGER now_u, write_u;
        now_u.LowPart = now.dwLowDateTime;
        now_u.HighPart = now.dwHighDateTime;
        write_u.LowPart = data.ftLastWriteTime.dwLowDateTime;
        write_u.HighPart = data.ftLastWriteTime.dwHighDateTime;
        unsigned long long now_sec = now_u.QuadPart / 10000000ULL;
        unsigned long long write_sec = write_u.QuadPart / 10000000ULL;
        unsigned long long age = now_sec > write_sec ? now_sec - write_sec : 0;
        if (age > static_cast<unsigned long long>(max_age_seconds)) return false;
    }
    return read_text_file(path, out);
}

void write_release_cache(const std::wstring& repo, const std::string& json) {
    if (repo.empty()) return;
    std::wstring dir = cache_dir();
    ensure_dir(dir);
    std::wstring path = join_path(dir, L"release_" + repo + L".json");
    write_text_file(path, json);
}

// ------------------------------------------------------- processes / shell

bool process_running(const std::wstring& exe_name) {
    if (!suite_can_mutate()) return false; // DEV: no real app state enumeration
    std::wstring target = file_name(exe_name);
    if (target.empty()) return false;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W entry;
    ZeroMemory(&entry, sizeof(entry));
    entry.dwSize = sizeof(entry);
    bool found = false;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, target.c_str()) == 0) {
                found = true;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return found;
}

namespace {

struct WindowSearch {
    const core::AppInfo* app = nullptr;
    std::vector<DWORD> pids;
    HWND visible = nullptr;
    HWND hidden = nullptr;
};

BOOL CALLBACK collect_app_windows(HWND hwnd, LPARAM lp)
{
    auto* search = reinterpret_cast<WindowSearch*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (std::find(search->pids.begin(), search->pids.end(), pid) == search->pids.end())
        return TRUE;
    const LONG_PTR ex_style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex_style & WS_EX_TOOLWINDOW)
        return TRUE; // overlays, tray flyouts and other helper windows
    if (GetWindow(hwnd, GW_OWNER) != nullptr)
        return TRUE; // owned dialogs belong to the main window
    wchar_t title[256] = {};
    const int len = GetWindowTextW(hwnd, title, 255);
    if (len <= 0)
        return TRUE;
    const std::wstring prefix = search->app->name;
    const std::wstring text = title;
    if (text.size() < prefix.size() || _wcsnicmp(text.c_str(), prefix.c_str(), prefix.size()) != 0)
        return TRUE;
    if (IsWindowVisible(hwnd)) {
        if (!search->visible)
            search->visible = hwnd;
    } else if (!search->hidden) {
        search->hidden = hwnd;
    }
    return TRUE;
}

HWND find_app_main_window(const core::AppInfo& app)
{
    if (!app.exe_name)
        return nullptr;
    WindowSearch search;
    search.app = &app;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return nullptr;
    PROCESSENTRY32W entry;
    ZeroMemory(&entry, sizeof(entry));
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, app.exe_name) == 0)
                search.pids.push_back(entry.th32ProcessID);
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    if (search.pids.empty())
        return nullptr;
    EnumWindows(collect_app_windows, reinterpret_cast<LPARAM>(&search));
    return search.visible ? search.visible : search.hidden;
}

// Batch variant of collect_app_windows: pids/window_visible are parallel to
// the catalog (index = core::AppId). Same main-window filters as above.
struct AppWindowsSearch {
    const std::vector<std::vector<DWORD>>* pids = nullptr;
    std::vector<char>* window_visible = nullptr;
};

BOOL CALLBACK collect_app_windows_batch(HWND hwnd, LPARAM lp)
{
    auto* search = reinterpret_cast<AppWindowsSearch*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    int app_index = -1;
    for (size_t i = 0; i < search->pids->size(); ++i) {
        const std::vector<DWORD>& app_pids = (*search->pids)[i];
        if (std::find(app_pids.begin(), app_pids.end(), pid) != app_pids.end()) {
            app_index = static_cast<int>(i);
            break;
        }
    }
    if (app_index < 0)
        return TRUE;
    const LONG_PTR ex_style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex_style & WS_EX_TOOLWINDOW)
        return TRUE;
    if (GetWindow(hwnd, GW_OWNER) != nullptr)
        return TRUE;
    wchar_t title[256] = {};
    const int len = GetWindowTextW(hwnd, title, 255);
    if (len <= 0)
        return TRUE;
    const wchar_t* name = core::app_at(app_index).name;
    if (!name)
        return TRUE;
    const std::wstring prefix = name;
    const std::wstring text = title;
    if (text.size() < prefix.size() || _wcsnicmp(text.c_str(), prefix.c_str(), prefix.size()) != 0)
        return TRUE;
    if (IsWindowVisible(hwnd))
        (*search->window_visible)[static_cast<size_t>(app_index)] = 1;
    return TRUE;
}

void force_window_foreground(HWND hwnd)
{
    if (!hwnd || !IsWindow(hwnd))
        return;
    if (IsIconic(hwnd))
        ShowWindow(hwnd, SW_RESTORE);
    else
        ShowWindow(hwnd, SW_SHOW);

    const HWND foreground = GetForegroundWindow();
    const DWORD foreground_tid = foreground ? GetWindowThreadProcessId(foreground, nullptr) : 0;
    const DWORD current_tid = GetCurrentThreadId();
    bool attached = false;
    if (foreground_tid && foreground_tid != current_tid)
        attached = AttachThreadInput(current_tid, foreground_tid, TRUE) != FALSE;
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    if (attached)
        AttachThreadInput(current_tid, foreground_tid, FALSE);

    if (GetForegroundWindow() != hwnd) {
        using SwitchToThisWindowFn = void(WINAPI*)(HWND, BOOL);
        static SwitchToThisWindowFn switch_fn = []() -> SwitchToThisWindowFn {
            HMODULE user32 = GetModuleHandleW(L"user32.dll");
            if (!user32)
                return nullptr;
            return reinterpret_cast<SwitchToThisWindowFn>(
                reinterpret_cast<void*>(GetProcAddress(user32, "SwitchToThisWindow")));
        }();
        if (switch_fn)
            switch_fn(hwnd, TRUE);
    }
}

bool bring_existing_to_front(const core::AppInfo& app, int wait_ms)
{
    if (!suite_can_mutate()) return false;
    const DWORD start = GetTickCount();
    for (;;) {
        HWND hwnd = find_app_main_window(app);
        if (hwnd) {
            force_window_foreground(hwnd);
            return IsWindow(hwnd) && IsWindowVisible(hwnd);
        }
        if (static_cast<int>(GetTickCount() - start) >= wait_ms)
            break;
        Sleep(60);
    }
    return false;
}

// Asks a running app to surface its own main window through LightLink. Works
// even when the process is elevated (LightAPM) or hides in the tray.
bool request_show_window(const core::AppInfo& app, int wait_ms)
{
    if (suite_dev_mode()) return false;
    if (!app.key)
        return false;
    // Read-only LightLink publishers (state only) never receive commands.
    if (app.link_read_only)
        return false;
    const std::string key = detail::narrow(app.key);
    // The hub just handled a click, so it can temporarily grant foreground
    // activation to the app (needed for elevated LightAPM).
    AllowSetForegroundWindow(ASFW_ANY);
    if (!lightlink_send_command(key.c_str(), "show_window", nullptr))
        return false;
    const DWORD start = GetTickCount();
    for (;;) {
        HWND hwnd = find_app_main_window(app);
        if (hwnd && IsWindowVisible(hwnd)) {
            force_window_foreground(hwnd);
            return true;
        }
        if (static_cast<int>(GetTickCount() - start) >= wait_ms)
            break;
        Sleep(40);
    }
    return false;
}

} // namespace

bool app_instance_running(const core::AppInfo& app) {
    if (!suite_can_mutate()) return false; // DEV: no real app state enumeration
    if (!app.exe_name)
        return false;
    if (app.key && wcscmp(app.key, L"monitor") == 0) {
        HANDLE ui = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\LightMonitor.UI");
        if (ui) {
            CloseHandle(ui);
            return true;
        }
        if (GetLastError() == ERROR_FILE_NOT_FOUND)
            return false;
    }
    return process_running(app.exe_name);
}

bool app_window_visible(const core::AppInfo& app) {
    if (!suite_can_mutate()) return false;
    HWND hwnd = find_app_main_window(app);
    return hwnd && IsWindowVisible(hwnd);
}

std::vector<AppRuntimeState> apps_runtime_states() {
    const int count = core::app_count();
    if (!suite_can_mutate())
        return std::vector<AppRuntimeState>(static_cast<size_t>(count)); // DEV: no enumeration
    std::vector<AppRuntimeState> out(static_cast<size_t>(count));
    std::vector<std::vector<DWORD>> pids(static_cast<size_t>(count));
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W entry;
        ZeroMemory(&entry, sizeof(entry));
        entry.dwSize = sizeof(entry);
        if (Process32FirstW(snapshot, &entry)) {
            do {
                for (int i = 0; i < count; ++i) {
                    const wchar_t* exe_name = core::app_at(i).exe_name;
                    if (exe_name && _wcsicmp(entry.szExeFile, exe_name) == 0) {
                        out[static_cast<size_t>(i)].running = true;
                        pids[static_cast<size_t>(i)].push_back(entry.th32ProcessID);
                        break;
                    }
                }
            } while (Process32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
    }
    // LightMonitor: the UI mutex decides (same rule as app_instance_running);
    // any error other than FILE_NOT_FOUND keeps the process presence above.
    for (int i = 0; i < count; ++i) {
        const core::AppInfo& app = core::app_at(i);
        if (!app.key || wcscmp(app.key, L"monitor") != 0)
            continue;
        HANDLE ui = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\LightMonitor.UI");
        if (ui) {
            CloseHandle(ui);
            out[static_cast<size_t>(i)].running = true;
        } else if (GetLastError() == ERROR_FILE_NOT_FOUND) {
            out[static_cast<size_t>(i)].running = false;
        }
    }
    bool any_pids = false;
    for (const std::vector<DWORD>& app_pids : pids)
        any_pids = any_pids || !app_pids.empty();
    if (any_pids) {
        std::vector<char> visible(static_cast<size_t>(count), 0);
        AppWindowsSearch search;
        search.pids = &pids;
        search.window_visible = &visible;
        EnumWindows(collect_app_windows_batch, reinterpret_cast<LPARAM>(&search));
        for (int i = 0; i < count; ++i)
            out[static_cast<size_t>(i)].window_visible = visible[static_cast<size_t>(i)] != 0;
    }
    return out;
}

bool app_minimize_window(const core::AppInfo& app) {
    if (!suite_can_mutate()) return false;
    HWND hwnd = find_app_main_window(app);
    if (!hwnd || !IsWindowVisible(hwnd))
        return false;
    ShowWindow(hwnd, SW_MINIMIZE);
    return true;
}

bool app_window_iconic(const core::AppInfo& app) {
    if (!suite_can_mutate()) return false;
    HWND hwnd = find_app_main_window(app);
    // A taskbar button needs minimized AND visible: SW_MINIMIZE on a hidden
    // window sets the iconic flag but leaves it hidden (no taskbar button).
    return hwnd && IsIconic(hwnd) && IsWindowVisible(hwnd);
}

bool app_iconify_window(const core::AppInfo& app) {
    if (suite_dev_mode()) return false;
    HWND hwnd = find_app_main_window(app);
    if (!hwnd)
        return false;
    if (IsIconic(hwnd) && IsWindowVisible(hwnd))
        return true;
    if (IsWindowVisible(hwnd)) {
        // Visible window: minimize in place, activation untouched.
        ShowWindow(hwnd, SW_MINIMIZE);
    } else {
        // Tray-hidden window: SW_MINIMIZE would only set the iconic flag
        // while staying hidden; SW_SHOWMINNOACTIVE surfaces a taskbar
        // button without activating or showing the window in front.
        ShowWindow(hwnd, SW_SHOWMINNOACTIVE);
    }
    return true;
}

bool app_hide_window(const core::AppInfo& app) {
    if (suite_dev_mode()) return false;
    HWND hwnd = find_app_main_window(app);
    if (!hwnd)
        return false;
    ShowWindow(hwnd, SW_HIDE);
    return !IsWindowVisible(hwnd);
}

void app_request_show(const core::AppInfo& app) {
    if (suite_dev_mode()) return;
    if (!app.key || app.link_read_only)
        return;
    AllowSetForegroundWindow(ASFW_ANY);
    const std::string key = detail::narrow(app.key);
    lightlink_send_command(key.c_str(), "show_window", nullptr);
}

bool close_app(const core::AppInfo& app) {
    if (suite_dev_mode()) return false;
    HWND hwnd = find_app_main_window(app);
    if (!hwnd)
        return false;
    PostMessageW(hwnd, WM_CLOSE, 0, 0);
    return true;
}

bool launch_app(const core::AppInfo& app, const InstalledInfo& info) {
    if (suite_dev_mode()) return false;
    std::wstring exe = info.exe_path;
    if (exe.empty() && !info.install_dir.empty() && app.exe_name) {
        exe = join_path(info.install_dir, app.exe_name);
    }
    if (exe.empty()) return false;

    // Already open: bring its main window to the front instead of spawning
    // another copy. Try the app's own show command first (works when elevated
    // or hidden in the tray), then a direct window lookup.
    if (app_instance_running(app)) {
        if (request_show_window(app, 700))
            return true;
        if (bring_existing_to_front(app, 0))
            return true;
    }

    std::wstring dir = info.install_dir.empty() ? parent_path(exe) : info.install_dir;
    if (!dir_exists(dir)) dir = parent_path(exe);

    SHELLEXECUTEINFOW sei;
    ZeroMemory(&sei, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"open";
    sei.lpFile = exe.c_str();
    sei.lpParameters = (app.launch_args && app.launch_args[0]) ? app.launch_args : nullptr;
    sei.lpDirectory = dir.empty() ? nullptr : dir.c_str();
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&sei)) return false;
    if (sei.hProcess) CloseHandle(sei.hProcess);
    AllowSetForegroundWindow(ASFW_ANY);

    // Wait briefly for the main window (new or restored by the app's own
    // single-instance logic) and bring it to the foreground.
    bring_existing_to_front(app, 3000);
    return true;
}

static std::string read_exe_bytes(const std::wstring& path) {
    std::string bytes;
    if (path.empty())
        return bytes;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return bytes;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart <= 64ll * 1024 * 1024) {
        bytes.resize(static_cast<size_t>(size.QuadPart));
        DWORD got = 0;
        if (!ReadFile(file, &bytes[0], static_cast<DWORD>(bytes.size()), &got, nullptr))
            bytes.clear();
        else
            bytes.resize(got);
    }
    CloseHandle(file);
    return bytes;
}

static std::wstring app_exe_path(const core::AppInfo& app, const InstalledInfo& info) {
    std::wstring exe = info.exe_path;
    if (exe.empty() && !info.install_dir.empty() && app.exe_name)
        exe = join_path(info.install_dir, app.exe_name);
    return exe;
}

int app_background_caps(const core::AppInfo& app, const InstalledInfo& info) {
    if (!suite_can_mutate()) return 0; // DEV: never read another app's exe
    if (!app.exe_name)
        return 0;
    // Some apps carry switch literals (e.g. --silent for a CLI toggle) but
    // have no hidden background mode; they always open their window.
    if (!app.background_launch)
        return 0;
    const std::string bytes = read_exe_bytes(app_exe_path(app, info));
    if (bytes.empty())
        return 0;
    int caps = 0;
    if (core::binary_has_switch(bytes, "--silent"))
        caps |= 1;
    if (core::binary_has_switch(bytes, "--minimized") || core::binary_has_switch(bytes, "--tray"))
        caps |= 2;
    return caps;
}

bool launch_app_background(const core::AppInfo& app, const InstalledInfo& info) {
    if (suite_dev_mode()) return false;
    // Anti-collision rule: a running instance (background or visible) is left
    // untouched; the single-instance mutex in each app is the backstop.
    if (app_instance_running(app))
        return true;
    const int caps = app_background_caps(app, info);
    if (caps == 0)
        return false;
    const std::wstring exe = app_exe_path(app, info);
    if (exe.empty())
        return false;

    std::wstring dir = info.install_dir.empty() ? parent_path(exe) : info.install_dir;
    if (!dir_exists(dir)) dir = parent_path(exe);

    // Tray first: --minimized/--tray lands the app in the system tray (the
    // Silent-mode background style, and the starting point the Minimized
    // sweep turns into a taskbar button). --silent (fully invisible) is the
    // fallback for exes without a tray switch. Never pass an unsupported
    // switch: the app would ignore it and open its window.
    const bool use_silent = !(caps & 2) && (caps & 1);
    SHELLEXECUTEINFOW sei;
    ZeroMemory(&sei, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"open";
    sei.lpFile = exe.c_str();
    sei.lpParameters = use_silent ? L"--silent" : L"--minimized";
    sei.lpDirectory = dir.empty() ? nullptr : dir.c_str();
    sei.nShow = SW_SHOWNOACTIVATE;
    if (!ShellExecuteExW(&sei)) return false;
    if (sei.hProcess) CloseHandle(sei.hProcess);
    return true;
}

bool terminate_app(const core::AppInfo& app) {
    if (suite_dev_mode()) return false;
    if (!app.exe_name) return false;
    std::wstring target = file_name(app.exe_name);
    if (target.empty()) return false;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return false;
    DWORD self = GetCurrentProcessId();
    std::vector<HANDLE> handles;
    PROCESSENTRY32W entry;
    ZeroMemory(&entry, sizeof(entry));
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (entry.th32ProcessID == self) continue;
            if (_wcsicmp(entry.szExeFile, target.c_str()) != 0) continue;
            HANDLE process = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE,
                                         entry.th32ProcessID);
            if (!process) continue;
            TerminateProcess(process, 0);
            handles.push_back(process);
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);

    if (!handles.empty()) {
        if (handles.size() <= MAXIMUM_WAIT_OBJECTS) {
            WaitForMultipleObjects(static_cast<DWORD>(handles.size()), handles.data(),
                                   TRUE, 3000);
        } else {
            for (HANDLE h : handles) WaitForSingleObject(h, 3000);
        }
        for (HANDLE h : handles) CloseHandle(h);
    }
    return true;
}

bool shell_open(const std::wstring& path) {
    if (!suite_can_mutate()) return false; // DEV: never launch Explorer/shell targets
    if (path.empty()) return false;
    HINSTANCE rc = ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr,
                                 SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(rc) > 32;
}

bool shell_open_url(const std::wstring& url) {
    if (!suite_can_mutate()) return false; // DEV: never open a browser/URL
    if (url.empty()) return false;
    HINSTANCE rc = ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr,
                                 SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(rc) > 32;
}

SuiteReadiness inspect_suite_readiness() {
    SuiteReadiness r;
    r.dev_mode = suite_dev_mode();
    r.exe_dir = exe_dir();
    r.data_dir = suite_data_dir();
    r.data_dir_exists = dir_exists(r.data_dir);
    const std::wstring ver = file_version(exe_path());
    r.version = ver.empty() ? std::wstring(LIGHTSUITE_VERSION_WIDE) : ver;
    const std::wstring program_files = detail::known_folder(FOLDERID_ProgramFiles, L"ProgramFiles");
    if (!program_files.empty() && !r.exe_dir.empty()) {
        const std::wstring expected = join_path(program_files, L"LightSuite");
        r.installed_for_all_users = detail::iequals(r.exe_dir, expected);
    }
    r.uninstaller_present = file_exists(join_path(r.exe_dir, L"Uninstall.exe"));
    return r;
}

bool start_self_relaunch(const std::wstring& exe_path) {
    if (!suite_can_mutate()) return false; // DEV: never spawn replacement binaries
    if (exe_path.empty() || !file_exists(exe_path)) return false;
    std::wstring cmd = L"\"" + exe_path + L"\" --wait-pid " + std::to_wstring(GetCurrentProcessId());
    std::vector<wchar_t> mutable_cmd(cmd.begin(), cmd.end());
    mutable_cmd.push_back(L'\0');
    const std::wstring workdir = parent_path(exe_path);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe_path.c_str(), mutable_cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                        workdir.empty() ? nullptr : workdir.c_str(), &si, &pi))
        return false;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

namespace {

bool class_has_ci(const wchar_t* text, const wchar_t* needle)
{
    if (!text || !needle || !*needle) return false;
    for (const wchar_t* p = text; *p; ++p) {
        size_t i = 0;
        while (needle[i] && towlower(p[i]) == towlower(needle[i])) ++i;
        if (!needle[i]) return true;
    }
    return false;
}

bool class_equals_ci(const wchar_t* text, const wchar_t* exact)
{
    if (!text || !exact) return false;
    while (*text && *exact) {
        if (towlower(*text) != towlower(*exact)) return false;
        ++text;
        ++exact;
    }
    return *text == L'\0' && *exact == L'\0';
}

struct DockMeasureCtx {
    bool has_widgets = false;
    RECT widgets{};
    bool has_center = false;
    RECT center{};
};

BOOL CALLBACK dock_measure_child(HWND child, LPARAM lp)
{
    auto* ctx = reinterpret_cast<DockMeasureCtx*>(lp);
    const LONG_PTR style = GetWindowLongPtrW(child, GWL_STYLE);
    if ((style & WS_VISIBLE) == 0)
        return TRUE;
    wchar_t cls[128] = {};
    if (!GetClassNameW(child, cls, 128))
        return TRUE;
    const bool is_widget = class_has_ci(cls, L"Widgets") || class_has_ci(cls, L"Weather");
    const bool is_center = class_equals_ci(cls, L"Start") || class_equals_ci(cls, L"SearchBox") ||
                           class_equals_ci(cls, L"TaskView") || class_equals_ci(cls, L"MSTaskSwWClass") ||
                           class_has_ci(cls, L"TaskListButton") ||
                           class_has_ci(cls, L"RunningApplications");
    if (!is_widget && !is_center)
        return TRUE;
    RECT r{};
    if (!GetWindowRect(child, &r) || r.right <= r.left || r.bottom <= r.top)
        return TRUE;
    if (is_widget) {
        if (!ctx->has_widgets) {
            ctx->widgets = r;
            ctx->has_widgets = true;
        } else {
            ctx->widgets.left = std::min(ctx->widgets.left, r.left);
            ctx->widgets.top = std::min(ctx->widgets.top, r.top);
            ctx->widgets.right = std::max(ctx->widgets.right, r.right);
            ctx->widgets.bottom = std::max(ctx->widgets.bottom, r.bottom);
        }
    }
    if (is_center) {
        if (!ctx->has_center) {
            ctx->center = r;
            ctx->has_center = true;
        } else {
            ctx->center.left = std::min(ctx->center.left, r.left);
            ctx->center.top = std::min(ctx->center.top, r.top);
            ctx->center.right = std::max(ctx->center.right, r.right);
            ctx->center.bottom = std::max(ctx->center.bottom, r.bottom);
        }
    }
    return TRUE;
}

bool dock_window_cloaked(HWND hwnd)
{
    if (!hwnd) return false;
    using DwmGetWindowAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, PVOID, DWORD);
    static DwmGetWindowAttributeFn fn = []() -> DwmGetWindowAttributeFn {
        HMODULE module = LoadLibraryW(L"dwmapi.dll");
        if (!module) return nullptr;
        return reinterpret_cast<DwmGetWindowAttributeFn>(
            reinterpret_cast<void*>(GetProcAddress(module, "DwmGetWindowAttribute")));
    }();
    if (!fn) return false;
    DWORD cloaked = 0;
    return SUCCEEDED(fn(hwnd, 14 /*DWMWA_CLOAKED*/, &cloaked, sizeof(cloaked))) && cloaked != 0;
}

struct ForegroundProbe {
    bool visible = false;
    bool iconic = false;
    bool cloaked = false;
    bool own_process = false;
    bool shell_window = false;
    core::DockRect rect{};
};

std::wstring process_image_leaf_lower(DWORD pid)
{
    std::wstring name;
    if (pid == 0)
        return name;
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return name;
    wchar_t path[1024] = {};
    DWORD len = static_cast<DWORD>(sizeof(path) / sizeof(path[0]));
    if (QueryFullProcessImageNameW(process, 0, path, &len) && len > 0) {
        name.assign(path, len);
        const size_t slash = name.find_last_of(L"\\/");
        if (slash != std::wstring::npos)
            name = name.substr(slash + 1);
        for (wchar_t& c : name) {
            if (c >= L'A' && c <= L'Z')
                c = static_cast<wchar_t>(c - L'A' + L'a');
        }
    }
    CloseHandle(process);
    return name;
}

bool process_name_is_shell(const std::wstring& name)
{
    static const wchar_t* const kShell[] = {
        L"explorer.exe", L"shellexperiencehost.exe", L"startmenuexperiencehost.exe",
        L"searchhost.exe", L"searchapp.exe", L"shellhost.exe", L"sihost.exe",
        L"textinputhost.exe", L"lockapp.exe", L"dwm.exe", L"widgets.exe",
        L"widgetservice.exe",
    };
    for (const wchar_t* shell : kShell) {
        if (name == shell)
            return true;
    }
    return false;
}

ForegroundProbe probe_foreground_window(HWND fg, HWND ignore_window)
{
    ForegroundProbe p;
    if (!fg || fg == ignore_window)
        return p;
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    wchar_t cls[128] = {};
    GetClassNameW(fg, cls, 128);
    const std::wstring image = process_image_leaf_lower(pid);
    p.shell_window =
        fg == GetShellWindow() || fg == GetDesktopWindow() ||
        core::dock_class_is_shell_overlay(cls) || process_name_is_shell(image);
    // Effective visible rect (RKLauncher fullscreen guard): framed windows use
    // the client rect mapped to screen so DWM borders/shadows and maximized
    // work-area windows never count as covering the whole monitor; borderless
    // / popup windows use the window rect.
    RECT wr{};
    bool have_rect = false;
    const LONG_PTR style = GetWindowLongPtrW(fg, GWL_STYLE);
    if ((style & (WS_CAPTION | WS_THICKFRAME)) == (WS_CAPTION | WS_THICKFRAME)) {
        RECT cr{};
        if (GetClientRect(fg, &cr) && cr.right > cr.left && cr.bottom > cr.top) {
            MapWindowPoints(fg, nullptr, reinterpret_cast<LPPOINT>(&cr), 2);
            wr = cr;
            have_rect = true;
        }
    }
    if (!have_rect && GetWindowRect(fg, &wr))
        have_rect = true;
    if (have_rect)
        p.rect = core::DockRect{ wr.left, wr.top, wr.right, wr.bottom };
    p.visible = IsWindowVisible(fg) != FALSE;
    p.iconic = IsIconic(fg) != FALSE;
    p.cloaked = dock_window_cloaked(fg);
    const std::wstring own_name = file_name(exe_path());
    std::wstring own_lower;
    for (wchar_t c : own_name)
        own_lower.push_back(c >= L'A' && c <= L'Z' ? static_cast<wchar_t>(c - L'A' + L'a') : c);
    p.own_process = pid == GetCurrentProcessId() ||
                    (!own_lower.empty() && image == own_lower);
    return p;
}

bool shell_flyout_process(const std::wstring& name)
{
    static const wchar_t* const kFlyout[] = {
        L"startmenuexperiencehost.exe", L"searchhost.exe", L"searchapp.exe",
        L"shellexperiencehost.exe", L"shellhost.exe",
    };
    for (const wchar_t* shell : kFlyout) {
        if (name == shell)
            return true;
    }
    return false;
}

BOOL CALLBACK shell_flyout_enum(HWND h, LPARAM lp)
{
    if (!IsWindowVisible(h) || dock_window_cloaked(h))
        return TRUE;
    wchar_t cls[128] = {};
    if (!GetClassNameW(h, cls, 128))
        return TRUE;
    if (class_equals_ci(cls, L"Shell_TrayWnd") || class_equals_ci(cls, L"Shell_SecondaryTrayWnd") ||
        class_equals_ci(cls, L"Progman") || class_equals_ci(cls, L"WorkerW"))
        return TRUE;
    RECT r{};
    if (!GetWindowRect(h, &r) || r.right - r.left < 64 || r.bottom - r.top < 64)
        return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    bool hit = shell_flyout_process(process_image_leaf_lower(pid));
    if (!hit) {
        static const wchar_t* const kCls[] = {
            L"MultitaskingViewFrame", L"StartMenuExperienceHost", L"SearchHost",
            L"SearchExperienceHost", L"XamlExplorerHostIslandWindow",
            L"TopLevelWindowForOverflowXamlIsland", L"NotifyIconOverflowWindow",
            L"Windows.UI.Composition.DesktopWindowContentBridge",
        };
        for (const wchar_t* c : kCls) {
            if (class_equals_ci(cls, c)) {
                hit = true;
                break;
            }
        }
    }
    if (!hit)
        return TRUE;
    *reinterpret_cast<bool*>(lp) = true;
    return FALSE;
}

// A visible Start/Search/Quick Settings/notification/task-view flyout window
// keeps the shell overlay state even when the foreground window is not the
// flyout itself (some Start click paths keep the previous app foreground).
bool shell_flyout_window_active()
{
    bool found = false;
    EnumWindows(shell_flyout_enum, reinterpret_cast<LPARAM>(&found));
    return found;
}

bool desktop_shell_raised_topmost()
{
    struct Ctx {
        bool found = false;
    } ctx;
    auto cb = [](HWND h, LPARAM lp) -> BOOL {
        if (!IsWindowVisible(h))
            return TRUE;
        wchar_t cls[64] = {};
        if (!GetClassNameW(h, cls, 64))
            return TRUE;
        if (!class_equals_ci(cls, L"Progman") && !class_equals_ci(cls, L"WorkerW"))
            return TRUE;
        if ((GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0) {
            reinterpret_cast<Ctx*>(lp)->found = true;
            return FALSE;
        }
        return TRUE;
    };
    EnumWindows(cb, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found;
}

} // namespace

core::DockEnv query_dock_env(HWND ignore_window)
{
    core::DockEnv env;
    // DEV sandbox: read-only observer, the dock is inert/hidden and never
    // probes the real shell taskbar.
    if (!suite_can_mutate()) {
        env.enabled = false;
        return env;
    }
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (!tray) {
        // No taskbar (shell restarting / custom shell): the taskbar is not
        // visible, so the dock hides with it instead of floating over apps.
        RECT work{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        env.work = core::DockRect{ work.left, work.top, work.right, work.bottom };
        env.monitor = env.work;
        env.taskbar_valid = false;
        env.taskbar_visible = false;
        const UINT dpi = GetDpiForSystem();
        env.dpi = dpi > 0 ? static_cast<int>(dpi) : 96;
        env.icon_metric = (24 * env.dpi + 48) / 96;
        return env;
    }

    APPBARDATA abd{};
    abd.cbSize = sizeof(abd);
    abd.hWnd = tray;
    if (SHAppBarMessage(ABM_GETTASKBARPOS, &abd)) {
        env.taskbar = core::DockRect{ abd.rc.left, abd.rc.top, abd.rc.right, abd.rc.bottom };
        env.taskbar_valid = env.taskbar.right > env.taskbar.left && env.taskbar.bottom > env.taskbar.top;
        switch (abd.uEdge) {
        case ABE_LEFT: env.taskbar_edge = 1; break;
        case ABE_TOP: env.taskbar_edge = 2; break;
        case ABE_RIGHT: env.taskbar_edge = 3; break;
        default: env.taskbar_edge = 0; break;
        }
    }
    abd.cbSize = sizeof(abd);
    const UINT_PTR ab_state = SHAppBarMessage(ABM_GETSTATE, &abd);
    env.taskbar_auto_hide = (ab_state & ABS_AUTOHIDE) != 0;

    HMONITOR mon = MonitorFromWindow(tray, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (mon && GetMonitorInfoW(mon, &mi)) {
        env.monitor = core::DockRect{ mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right,
                                      mi.rcMonitor.bottom };
        env.work = core::DockRect{ mi.rcWork.left, mi.rcWork.top, mi.rcWork.right, mi.rcWork.bottom };
    } else {
        env.monitor = env.taskbar;
        env.work = env.taskbar;
    }
    UINT dpi = GetDpiForWindow(tray);
    if (dpi == 0)
        dpi = GetDpiForSystem();
    env.dpi = dpi > 0 ? static_cast<int>(dpi) : 96;
    // Taskbar button icon metric derived from the real taskbar thickness
    // (48px taskbar -> 24px icon at 100%, 60->30, 72->36, 96->48).
    const int tb_w = env.taskbar.right - env.taskbar.left;
    const int tb_h = env.taskbar.bottom - env.taskbar.top;
    const int thickness = (env.taskbar_edge == 1 || env.taskbar_edge == 3) ? tb_w : tb_h;
    env.icon_metric = thickness > 0 ? std::max(12, thickness / 2) : (24 * env.dpi + 48) / 96;

    // Follow the real taskbar visibility: hidden Shell_TrayWnd, auto-hide
    // slid off-monitor unless hovered/revealed, or covered by the foreground.
    RECT tray_wr{};
    core::DockRect tray_actual{};
    if (GetWindowRect(tray, &tray_wr))
        tray_actual = core::DockRect{ tray_wr.left, tray_wr.top, tray_wr.right, tray_wr.bottom };
    // Combined shell UI / fullscreen probe: SHQueryUserNotificationState tells
    // whether a fullscreen/D3D app has the shell busy, while the foreground
    // window geometry + class/process exclusions confirm it is a genuine
    // non-shell app covering the monitor. Start/Search/taskbar/Quick Settings/
    // notification center/Task View/desktop overlays are shell windows (and
    // Start reports QUNS_APP) and are never treated as fullscreen.
    const HWND fg = GetForegroundWindow();
    const ForegroundProbe fg_probe = probe_foreground_window(fg, ignore_window);
    const bool fg_covers_monitor =
        core::dock_window_hides_dock(fg_probe.visible, fg_probe.iconic, fg_probe.cloaked,
                                     fg_probe.own_process, fg_probe.shell_window, fg_probe.rect,
                                     env.monitor);
    int quns_state = -1;
    if (SUCCEEDED(SHQueryUserNotificationState(
            reinterpret_cast<QUERY_USER_NOTIFICATION_STATE*>(&quns_state)))) {
        // quns_state filled
    } else {
        quns_state = -1;
    }
    const bool quns_app = core::dock_quns_is_shell_overlay_state(quns_state);
    const bool flyout_active = shell_flyout_window_active();
    env.shell_overlay = fg_probe.shell_window || quns_app || flyout_active;
    env.fullscreen =
        core::dock_fullscreen_should_hide(fg_covers_monitor, env.shell_overlay, quns_state);
    if (env.fullscreen && fg && !fg_probe.shell_window && !fg_probe.own_process)
        env.fullscreen_window = reinterpret_cast<uintptr_t>(fg);
    wchar_t fg_cls[128] = {};
    if (fg)
        GetClassNameW(fg, fg_cls, 128);
    const bool fg_desktop = fg == GetShellWindow() || fg == GetDesktopWindow() ||
                            class_equals_ci(fg_cls, L"Progman") ||
                            class_equals_ci(fg_cls, L"WorkerW");
    env.desktop_active = fg_desktop || desktop_shell_raised_topmost();

    // Clicking anywhere on the taskbar/Start/Search/tray (shell UI) changes the
    // foreground to shell windows/surfaces; that must NEVER hide the dock.
    // The dock follows the taskbar itself: visible whenever Shell_TrayWnd is
    // visible (and on-monitor when auto-hide is enabled), or while a shell
    // overlay is active (Explorer may hide/restyle the tray transiently).
    env.taskbar_visible = core::dock_taskbar_is_visible(
        true, IsWindowVisible(tray) != FALSE, env.taskbar_auto_hide, tray_actual, env.monitor,
        env.shell_overlay);

    // Structural measurement of the left widgets/weather area and the
    // centered taskbar icon group. Anything uncertain leaves the dock to its
    // floating fallback rather than risk covering the centered icons.
    DockMeasureCtx ctx;
    EnumChildWindows(tray, dock_measure_child, reinterpret_cast<LPARAM>(&ctx));
    if (ctx.has_center) {
        env.widgets_measured = true;
        env.center_left = ctx.center.left;
        env.widgets_right = ctx.has_widgets ? ctx.widgets.right : env.taskbar.left;
        if (env.center_left <= env.widgets_right || env.center_left > env.taskbar.right ||
            env.center_left < env.taskbar.left) {
            env.widgets_measured = false;
        }
    }
    return env;
}

bool dock_host_running()
{
    const core::SuiteIdentity id = core::suite_identity(g_suite_dev_mode);
    return FindWindowW(id.dock_class, nullptr) != nullptr;
}

namespace {
bool spawn_detached(const std::wstring& command_line)
{
    if (command_line.empty())
        return false;
    std::wstring mutable_cmd = command_line;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(nullptr, mutable_cmd.data(), nullptr, nullptr, FALSE,
                                   DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr,
                                   &si, &pi);
    if (!ok)
        return false;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}
} // namespace

bool start_dock_host()
{
    if (suite_dev_mode() || !suite_can_mutate())
        return false;
    if (dock_host_running())
        return true;
    const std::wstring cmd = core::dock_host_command_line(exe_path(), false);
    return spawn_detached(cmd);
}

void stop_dock_host()
{
    const core::SuiteIdentity id = core::suite_identity(g_suite_dev_mode);
    HWND host = FindWindowW(id.dock_class, nullptr);
    if (host)
        PostMessageW(host, WM_CLOSE, 0, 0);
}

bool launch_suite_page(const std::wstring& page_key, bool dev_mode)
{
    if (suite_dev_mode() || !suite_can_mutate())
        return false;
    const std::wstring exe = exe_path();
    if (exe.empty())
        return false;
    std::wstring cmd = L"\"" + exe + L"\"";
    if (!page_key.empty())
        cmd += L" --page=" + page_key;
    if (dev_mode)
        cmd += L" --dev";
    return spawn_detached(cmd);
}

} // namespace platform
