#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "platform/internal.h"
#include "platform/platform.h"

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3 0x00002000
#endif
#ifndef WINHTTP_QUERY_FLAG_NUMBER64
#define WINHTTP_QUERY_FLAG_NUMBER64 0x10000000
#endif

namespace platform {
namespace {

struct ParsedUrl {
    std::wstring scheme;
    std::wstring authority;
    std::wstring host;
    std::wstring path;
    INTERNET_PORT port = 0;
    bool secure = false;
};

bool crack_url(const std::wstring& url, ParsedUrl& out) {
    URL_COMPONENTS uc;
    ZeroMemory(&uc, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.dwSchemeLength = static_cast<DWORD>(-1);
    uc.dwHostNameLength = static_cast<DWORD>(-1);
    uc.dwUrlPathLength = static_cast<DWORD>(-1);
    uc.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &uc)) {
        return false;
    }
    out.scheme.assign(uc.lpszScheme, uc.dwSchemeLength);
    out.host.assign(uc.lpszHostName, uc.dwHostNameLength);
    out.secure = uc.nScheme == INTERNET_SCHEME_HTTPS;
    out.port = uc.nPort;
    out.authority = out.host;
    INTERNET_PORT default_port = out.secure ? INTERNET_DEFAULT_HTTPS_PORT
                                            : INTERNET_DEFAULT_HTTP_PORT;
    if (out.port != 0 && out.port != default_port) {
        out.authority += L":" + std::to_wstring(out.port);
    }
    std::wstring path;
    if (uc.dwUrlPathLength > 0) path.assign(uc.lpszUrlPath, uc.dwUrlPathLength);
    if (uc.dwExtraInfoLength > 0) path.append(uc.lpszExtraInfo, uc.dwExtraInfoLength);
    if (path.empty()) path = L"/";
    out.path = path;
    return !out.host.empty();
}

bool starts_with_i(const std::wstring& text, const wchar_t* prefix) {
    size_t n = wcslen(prefix);
    if (text.size() < n) return false;
    return _wcsnicmp(text.c_str(), prefix, n) == 0;
}

std::wstring resolve_redirect(const std::wstring& base_url, const std::wstring& location) {
    std::wstring loc = detail::trim(location);
    if (loc.empty()) return base_url;
    if (starts_with_i(loc, L"http://") || starts_with_i(loc, L"https://")) return loc;
    ParsedUrl base;
    if (!crack_url(base_url, base)) return loc;
    if (loc.size() >= 2 && loc[0] == L'/' && loc[1] == L'/') {
        return base.scheme + L":" + loc;
    }
    if (loc[0] == L'/') {
        return base.scheme + L"://" + base.authority + loc;
    }
    std::wstring dir;
    size_t slash = base.path.find_last_of(L'/');
    if (slash != std::wstring::npos) dir = base.path.substr(0, slash + 1);
    return base.scheme + L"://" + base.authority + dir + loc;
}

struct WinHttpHandles {
    HINTERNET session = nullptr;
    HINTERNET connect = nullptr;
    HINTERNET request = nullptr;

    ~WinHttpHandles() {
        if (request) WinHttpCloseHandle(request);
        if (connect) WinHttpCloseHandle(connect);
        if (session) WinHttpCloseHandle(session);
    }

    void close_request() {
        if (request) {
            WinHttpCloseHandle(request);
            request = nullptr;
        }
        if (connect) {
            WinHttpCloseHandle(connect);
            connect = nullptr;
        }
    }
};

bool query_status(HINTERNET request, DWORD& status) {
    status = 0;
    DWORD size = sizeof(status);
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &size,
                             WINHTTP_NO_HEADER_INDEX)) {
        return false;
    }
    return true;
}

// Opens a GET request for url, following up to 8 redirects. On success the
// response headers have been received and status holds the final HTTP status.
bool http_open_get(WinHttpHandles& h, const std::wstring& url, std::wstring& error,
                   DWORD& status) {
    h.session = WinHttpOpen(L"LightSuite", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!h.session) {
        h.session = WinHttpOpen(L"LightSuite", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (!h.session) {
        error = L"Could not initialize HTTP: " +
                detail::format_win32_error(GetLastError()) + L".";
        return false;
    }
    WinHttpSetTimeouts(h.session, 15000, 15000, 15000, 15000);
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
    if (!WinHttpSetOption(h.session, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols,
                          sizeof(protocols))) {
        DWORD tls12 = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
        WinHttpSetOption(h.session, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls12,
                         sizeof(tls12));
    }

    std::wstring current = url;
    for (int hop = 0; hop < 8; ++hop) {
        ParsedUrl parsed;
        if (!crack_url(current, parsed)) {
            error = L"Invalid URL: " + current;
            return false;
        }
        h.connect = WinHttpConnect(h.session, parsed.host.c_str(), parsed.port, 0);
        if (!h.connect) {
            error = L"Could not connect to " + parsed.host + L": " +
                    detail::format_win32_error(GetLastError()) + L".";
            return false;
        }
        h.request = WinHttpOpenRequest(
            h.connect, L"GET", parsed.path.c_str(), nullptr, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, parsed.secure ? WINHTTP_FLAG_SECURE : 0);
        if (!h.request) {
            error = L"Could not create the HTTP request: " +
                    detail::format_win32_error(GetLastError()) + L".";
            return false;
        }
        const wchar_t* headers =
            L"User-Agent: LightSuite\r\nAccept: application/vnd.github+json\r\n";
        WinHttpAddRequestHeaders(h.request, headers, static_cast<DWORD>(-1),
                                 WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
        if (!WinHttpSendRequest(h.request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
            error = L"HTTP request failed: " +
                    detail::format_win32_error(GetLastError()) + L".";
            return false;
        }
        if (!WinHttpReceiveResponse(h.request, nullptr)) {
            error = L"HTTP response failed: " +
                    detail::format_win32_error(GetLastError()) + L".";
            return false;
        }
        if (!query_status(h.request, status)) {
            error = L"Could not read the HTTP status: " +
                    detail::format_win32_error(GetLastError()) + L".";
            return false;
        }
        if (status == 301 || status == 302 || status == 303 || status == 307 ||
            status == 308) {
            std::vector<wchar_t> buffer(4096, L'\0');
            DWORD size = static_cast<DWORD>(buffer.size() * sizeof(wchar_t));
            if (!WinHttpQueryHeaders(h.request, WINHTTP_QUERY_LOCATION,
                                     WINHTTP_HEADER_NAME_BY_INDEX, buffer.data(), &size,
                                     WINHTTP_NO_HEADER_INDEX)) {
                error = L"HTTP redirect without a usable Location header.";
                return false;
            }
            buffer.back() = L'\0';
            std::wstring location(buffer.data());
            if (detail::trim(location).empty()) {
                error = L"HTTP redirect with an empty Location header.";
                return false;
            }
            std::wstring next = resolve_redirect(current, location);
            h.close_request();
            current = next;
            continue;
        }
        return true;
    }
    error = L"Too many HTTP redirects.";
    return false;
}

std::string format_digest(const unsigned char* digest, size_t len) {
    static const char hex[] = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out.push_back(hex[(digest[i] >> 4) & 0xF]);
        out.push_back(hex[digest[i] & 0xF]);
    }
    return out;
}

std::wstring format_ntstatus(LONG status) {
    wchar_t buffer[32];
    swprintf(buffer, 32, L"0x%08lX", static_cast<unsigned long>(status));
    return std::wstring(buffer);
}

} // namespace

// -------------------------------------------------------------------- HTTP

bool http_get_text(const std::wstring& url, std::string& out, std::wstring& error) {
    out.clear();
    error.clear();
    if (!suite_can_mutate()) {
        error = L"DEV build: network is disabled.";
        return false;
    }
    WinHttpHandles h;
    DWORD status = 0;
    if (!http_open_get(h, url, error, status)) return false;
    if (status != 200) {
        error = L"HTTP request failed with status " + std::to_wstring(status) + L".";
        return false;
    }
    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(h.request, &available)) {
            error = L"Could not read the HTTP response: " +
                    detail::format_win32_error(GetLastError()) + L".";
            out.clear();
            return false;
        }
        if (available == 0) break;
        DWORD chunk = static_cast<DWORD>(std::min<DWORD>(available, 65536));
        size_t old_size = out.size();
        out.resize(old_size + chunk);
        DWORD got = 0;
        if (!WinHttpReadData(h.request, &out[old_size], chunk, &got)) {
            error = L"Could not read the HTTP response: " +
                    detail::format_win32_error(GetLastError()) + L".";
            out.clear();
            return false;
        }
        out.resize(old_size + got);
        if (got == 0) break;
    }
    return true;
}

bool http_download_file(const std::wstring& url, const std::wstring& path,
                        const std::function<void(int percent)>& on_progress,
                        const std::function<bool()>& canceled,
                        std::wstring& error, bool& was_canceled) {
    was_canceled = false;
    error.clear();
    if (!suite_can_mutate()) {
        error = L"DEV build: downloads are disabled.";
        return false;
    }
    if (path.empty()) {
        error = L"No download path was provided.";
        return false;
    }
    if (canceled && canceled()) {
        was_canceled = true;
        return false;
    }

    WinHttpHandles h;
    DWORD status = 0;
    if (!http_open_get(h, url, error, status)) return false;
    if (status != 200) {
        error = L"HTTP request failed with status " + std::to_wstring(status) + L".";
        return false;
    }
    if (canceled && canceled()) {
        was_canceled = true;
        return false;
    }

    long long total = -1;
    {
        unsigned long long length64 = 0;
        DWORD size = sizeof(length64);
        if (WinHttpQueryHeaders(h.request,
                                WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER64,
                                WINHTTP_HEADER_NAME_BY_INDEX, &length64, &size,
                                WINHTTP_NO_HEADER_INDEX)) {
            if (length64 <= 0x7FFFFFFFFFFFFFFFULL) total = static_cast<long long>(length64);
        } else {
            DWORD length32 = 0;
            size = sizeof(length32);
            if (WinHttpQueryHeaders(h.request,
                                    WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
                                    WINHTTP_HEADER_NAME_BY_INDEX, &length32, &size,
                                    WINHTTP_NO_HEADER_INDEX)) {
                total = static_cast<long long>(length32);
            }
        }
    }

    std::wstring parent = parent_path(path);
    if (!parent.empty() && !ensure_dir(parent)) {
        error = L"Could not create the download folder: " + parent;
        return false;
    }
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        error = L"Could not create " + path + L": " +
                detail::format_win32_error(GetLastError()) + L".";
        return false;
    }

    auto fail_and_cleanup = [&]() {
        CloseHandle(file);
        file = INVALID_HANDLE_VALUE;
        SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
        DeleteFileW(path.c_str());
    };

    std::vector<char> buffer(64 * 1024);
    unsigned long long received = 0;
    int last_percent = -2;
    unsigned long long last_report_bytes = 0;
    bool first = true;

    if (on_progress) {
        int initial = total > 0 ? 0 : -1;
        on_progress(initial);
        last_percent = initial;
    }

    for (;;) {
        if (canceled && canceled()) {
            fail_and_cleanup();
            was_canceled = true;
            return false;
        }
        DWORD got = 0;
        if (!WinHttpReadData(h.request, buffer.data(),
                             static_cast<DWORD>(buffer.size()), &got)) {
            error = L"Download failed: " +
                    detail::format_win32_error(GetLastError()) + L".";
            fail_and_cleanup();
            return false;
        }
        if (got == 0) break;

        DWORD offset = 0;
        while (offset < got) {
            DWORD written = 0;
            if (!WriteFile(file, buffer.data() + offset, got - offset, &written,
                           nullptr) ||
                written == 0) {
                error = L"Could not write " + path + L": " +
                        detail::format_win32_error(GetLastError()) + L".";
                fail_and_cleanup();
                return false;
            }
            offset += written;
        }
        received += got;

        if (canceled && canceled()) {
            fail_and_cleanup();
            was_canceled = true;
            return false;
        }

        int percent = -1;
        if (total > 0) {
            unsigned long long value =
                (received * 100ULL) / static_cast<unsigned long long>(total);
            if (value > 100) value = 100;
            percent = static_cast<int>(value);
        }
        bool report = false;
        if (total > 0) {
            if (percent != last_percent) report = true;
        } else {
            if (first || received - last_report_bytes >= 200ULL * 1024ULL) report = true;
        }
        if (report) {
            if (on_progress) on_progress(percent);
            last_percent = percent;
            last_report_bytes = received;
            first = false;
        }
    }

    FlushFileBuffers(file);
    CloseHandle(file);
    if (on_progress && last_percent != 100) on_progress(100);
    return true;
}

// ---------------------------------------------------------------- SHA-256

bool sha256_file(const std::wstring& path, std::string& hex_lower, std::wstring& error) {
    hex_lower.clear();
    error.clear();
    if (path.empty()) {
        error = L"No file path was provided.";
        return false;
    }
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        error = L"Could not open " + path + L": " +
                detail::format_win32_error(GetLastError()) + L".";
        return false;
    }

    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = false;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    if (status < 0 || !alg) {
        error = L"Could not start SHA-256 (status " + format_ntstatus(status) + L").";
        CloseHandle(file);
        return false;
    }
    DWORD object_length = 0;
    DWORD result_length = 0;
    DWORD cb = 0;
    status = BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH,
                               reinterpret_cast<PUCHAR>(&object_length),
                               sizeof(object_length), &cb, 0);
    if (status < 0) {
        error = L"Could not start SHA-256 (status " + format_ntstatus(status) + L").";
        BCryptCloseAlgorithmProvider(alg, 0);
        CloseHandle(file);
        return false;
    }
    status = BCryptGetProperty(alg, BCRYPT_HASH_LENGTH,
                               reinterpret_cast<PUCHAR>(&result_length),
                               sizeof(result_length), &cb, 0);
    if (status < 0 || result_length == 0) {
        error = L"Could not start SHA-256 (status " + format_ntstatus(status) + L").";
        BCryptCloseAlgorithmProvider(alg, 0);
        CloseHandle(file);
        return false;
    }
    std::vector<UCHAR> object_buffer(object_length);
    status = BCryptCreateHash(alg, &hash, object_buffer.data(), object_length, nullptr, 0, 0);
    if (status < 0 || !hash) {
        error = L"Could not start SHA-256 (status " + format_ntstatus(status) + L").";
        BCryptCloseAlgorithmProvider(alg, 0);
        CloseHandle(file);
        return false;
    }

    std::vector<unsigned char> buffer(64 * 1024);
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &got,
                      nullptr)) {
            error = L"Could not read " + path + L": " +
                    detail::format_win32_error(GetLastError()) + L".";
            break;
        }
        if (got == 0) {
            std::vector<UCHAR> digest(result_length);
            status = BCryptFinishHash(hash, digest.data(), result_length, 0);
            if (status < 0) {
                error = L"SHA-256 failed (status " + format_ntstatus(status) + L").";
            } else {
                hex_lower = format_digest(digest.data(), digest.size());
                ok = true;
            }
            break;
        }
        status = BCryptHashData(hash, buffer.data(), got, 0);
        if (status < 0) {
            error = L"SHA-256 failed (status " + format_ntstatus(status) + L").";
            break;
        }
    }

    BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(file);
    return ok;
}

} // namespace platform
