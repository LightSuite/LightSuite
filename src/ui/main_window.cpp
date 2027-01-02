#include "main_window.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

#include <objbase.h>
#include <shellapi.h>
#include <windowsx.h>

#include "themed_menu.h"
#include "ui_style.h"
#include "widgets.h"
#include "core/identity.h"
#include "core/ui_scale.h"
#include "platform/platform.h"

namespace {

constexpr wchar_t kGlyphHome[] = L"\uE80F";
constexpr wchar_t kGlyphSettings[] = L"\uE713";
constexpr wchar_t kGlyphApp[] = L"\uE71D";
constexpr wchar_t kGlyphSync[] = L"\uE895";
constexpr wchar_t kGlyphRefresh[] = L"\uE72C";
constexpr wchar_t kGlyphFolder[] = L"\uE8B7";
constexpr wchar_t kGlyphDelete[] = L"\uE74D";
constexpr wchar_t kGlyphCheck[] = L"\uE73E";
constexpr wchar_t kGlyphWarning[] = L"\uE7BA";
constexpr wchar_t kGlyphStartup[] = L"\uE7E8";
constexpr wchar_t kGlyphLink[] = L"\uE71B";
constexpr wchar_t kGlyphInfo[] = L"\uE946";
constexpr wchar_t kGlyphChevronLeft[] = L"\uE76B";
constexpr wchar_t kGlyphChevronRight[] = L"\uE76C";
constexpr wchar_t kGlyphPrev[] = L"\uE892";
constexpr wchar_t kGlyphNext[] = L"\uE893";
constexpr wchar_t kGlyphPlay[] = L"\uE768";
constexpr wchar_t kGlyphPause[] = L"\uE769";
constexpr wchar_t kGlyphMusicNote[] = L"\uE8D6";
constexpr wchar_t kGlyphOpen[] = L"\uE8A7";
constexpr wchar_t kGlyphSearch[] = L"\uE721";
constexpr wchar_t kGlyphVolume[] = L"\uE74F";
constexpr wchar_t kGlyphDisplay[] = L"\uE7F4";

constexpr int kSidebarW = 84;
constexpr int kClientW = 960;
constexpr int kSidebarItemH = 54;
constexpr int kSidebarItemStep = 58;
constexpr int kSidebarAppTop = 136;
constexpr int kSidebarSettingsGap = 30;
constexpr int kSidebarSettingsTop =
    kSidebarAppTop + static_cast<int>(core::AppId::Count) * kSidebarItemStep + kSidebarSettingsGap;
constexpr int kSidebarSettingsBottom = kSidebarSettingsTop + kSidebarItemH;
constexpr int kClientH = 698; // fits every sidebar app plus Settings
constexpr int kStripTop = kClientH - 66;
constexpr int kStripH = 44;
constexpr int kContentX = 108; // sidebar + 24 padding
constexpr int kContentW = 828;

// Home app-card grid shared by paint_home and rebuild_hot (8 apps = 4 rows,
// bottom stays above the status strip at y=kStripTop).
constexpr int kHomeGridTop = 200;
constexpr int kHomeCardW = (kContentW - 12) / 2;
constexpr int kHomeCardH = 84;
constexpr int kHomeCardStep = 92;

// Settings page geometry shared by paint_settings and rebuild_hot.
constexpr int kSetLeftW = 456;
constexpr int kSetColGap = 16;
constexpr int kSetRightX = kContentX + kSetLeftW + kSetColGap; // 580
constexpr int kSetRightW = kContentW - kSetLeftW - kSetColGap; // 356
constexpr int kSetCardY = 100;
constexpr int kSetPrefPad = 14;
constexpr int kSetPrefRowH = 50;
constexpr int kSetPrefsH = kSetPrefPad * 2 + 5 * kSetPrefRowH; // 278
constexpr int kSetAppsY = kSetCardY + kSetPrefsH + 16;        // 394
constexpr int kSetAppsPad = 12;
constexpr int kSetAppRowH = 28;
constexpr int kSetAppsH = kSetAppsPad * 2 + static_cast<int>(core::AppId::Count) * kSetAppRowH; // 248
constexpr int kSetUpdateY = kSetCardY;                        // 100
constexpr int kSetUpdateH = 164;
constexpr int kSetReadyY = kSetUpdateY + kSetUpdateH + 12;    // 276
constexpr int kSetReadyH = 136;
constexpr int kSetLinkY = kSetReadyY + kSetReadyH + 12;       // 424
constexpr int kSetLinkH = 56;
constexpr int kSetAboutY = kSetLinkY + kSetLinkH + 12;        // 492
constexpr int kSetAboutH = 154;
constexpr wchar_t kAboutRepoLabel[] = L"LightSuite on GitHub";
constexpr wchar_t kAboutRepoUrl[] = L"https://github.com/LightSuite/LightSuite";
constexpr int kSetAppSegW = 64;
constexpr int kSetAppSegGap = 5;
constexpr int kSetAppSegH = 24;

// Quick panel geometry shared by paint_quick, show_quick_panel and
// quick_rebuild_hot: one row per catalog app, footer (+ job line) below.
constexpr int kQuickW = 348;
constexpr int kQuickTop = 60;
constexpr int kQuickRowStep = 50;
constexpr int kQuickRowH = 46;
constexpr int kQuickFooterH = 34;
constexpr int kQuickBottomPad = 12;
constexpr int kQuickJobH = 24;
constexpr int kQuickFooterGap = 6;
constexpr int kSplashW = 420;
constexpr int kSplashH = 156;
constexpr int quick_rows_bottom(int count) {
    return kQuickTop + count * kQuickRowStep - (kQuickRowStep - kQuickRowH);
}
constexpr int quick_footer_top(int count, bool has_job) {
    return quick_rows_bottom(count) + kQuickFooterGap + (has_job ? kQuickJobH : 0);
}
constexpr int quick_height(int count, bool has_job) {
    return quick_footer_top(count, has_job) + kQuickFooterH + kQuickBottomPad;
}

COLORREF on_color(COLORREF c)
{
    const double lum = (0.299 * GetRValue(c) + 0.587 * GetGValue(c) + 0.114 * GetBValue(c)) / 255.0;
    return lum > 0.58 ? RGB(20, 16, 12) : RGB(255, 255, 255);
}

std::wstring utf8_to_wide(const char* text)
{
    if (!text || !*text)
        return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
    if (n <= 1)
        return std::wstring();
    std::wstring out(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text, -1, out.data(), n);
    return out;
}

std::string wide_to_utf8(const std::wstring& text)
{
    if (text.empty())
        return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0, nullptr,
                                      nullptr);
    if (n <= 0)
        return std::string();
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), out.data(), n, nullptr, nullptr);
    return out;
}

// Catalog keys are constants: convert wide -> UTF-8 once instead of on every
// poll tick and command send.
const std::string& app_key_utf8(int index)
{
    static const std::array<std::string, static_cast<size_t>(core::AppId::Count)> keys = [] {
        std::array<std::string, static_cast<size_t>(core::AppId::Count)> out;
        for (int i = 0; i < core::app_count(); ++i)
            out[static_cast<size_t>(i)] = wide_to_utf8(core::app_at(i).key);
        return out;
    }();
    static const std::string empty;
    if (index < 0 || index >= core::app_count())
        return empty;
    return keys[static_cast<size_t>(index)];
}

std::wstring format_clock(int seconds)
{
    if (seconds < 0)
        seconds = 0;
    wchar_t buf[32];
    swprintf(buf, 32, L"%d:%02d", seconds / 60, seconds % 60);
    return std::wstring(buf);
}

// dB stored x100 (LightAPO tone state): "-6 dB", "-6.5 dB", "-6.25 dB".
std::wstring format_db_x100(int db_x100)
{
    const int whole = db_x100 / 100;
    const int frac = std::abs(db_x100 % 100);
    std::wstring out = std::to_wstring(whole);
    if (frac != 0) {
        out += L'.';
        if (frac < 10)
            out += L'0';
        out += std::to_wstring(frac);
        while (!out.empty() && out.back() == L'0')
            out.pop_back();
    }
    return out + L" dB";
}

// Milliseconds uptime as "3d 4h", "3h 07m", "12m" or "--".
std::wstring format_uptime_ms(long long ms)
{
    if (ms < 0)
        return L"--";
    const long long minutes = ms / 60000;
    if (minutes < 60)
        return std::to_wstring(minutes) + L"m";
    const long long hours = minutes / 60;
    if (hours < 24) {
        wchar_t buf[32];
        swprintf(buf, 32, L"%lldh %02lldm", hours, minutes % 60);
        return buf;
    }
    return std::to_wstring(hours / 24) + L"d " + std::to_wstring(hours % 24) + L"h";
}

// Temperature in tenths of a degree C (-1 = unavailable): "57°C", "57.5°C", "--".
std::wstring format_temp_deci(int deci)
{
    if (deci < 0)
        return L"--";
    std::wstring out = std::to_wstring(deci / 10);
    const int frac = deci % 10;
    if (frac != 0) {
        out += L'.';
        out += static_cast<wchar_t>(L'0' + frac);
    }
    return out + L"\u00B0C";
}

bool same_link_state(const LightLinkState& a, const LightLinkState& b)
{
    // Reserved envelope fields change on every publish; comparing them would
    // mark every republish (even with identical payload) as a change and
    // repaint the whole window at poll rate.
    auto reserved = [](const char* k) {
        return std::strcmp(k, "updated") == 0 || std::strcmp(k, "version") == 0 ||
               std::strcmp(k, "app") == 0 || std::strcmp(k, "pid") == 0;
    };
    int ia = 0, ib = 0;
    for (;;) {
        while (ia < a.count && reserved(a.fields[ia].key))
            ++ia;
        while (ib < b.count && reserved(b.fields[ib].key))
            ++ib;
        if (ia >= a.count || ib >= b.count)
            return ia >= a.count && ib >= b.count;
        if (std::strcmp(a.fields[ia].key, b.fields[ib].key) != 0 ||
            std::strcmp(a.fields[ia].value, b.fields[ib].value) != 0)
            return false;
        ++ia;
        ++ib;
    }
}

constexpr COLORREF kNoEdge = 0xFFFFFFFFu;

// Brings hwnd to the foreground even when the caller does not own the current
// foreground window (e.g. after a tray click or a second-instance handoff).
void force_foreground(HWND hwnd)
{
    if (!hwnd || !IsWindow(hwnd))
        return;
    const HWND foreground = GetForegroundWindow();
    if (foreground == hwnd && !IsIconic(hwnd)) {
        SetFocus(hwnd);
        return;
    }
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
        // Topmost toggle + SwitchToThisWindow fallback when the shell refuses
        // a normal SetForegroundWindow (background launch / tray handoff).
        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        BringWindowToTop(hwnd);
        SetForegroundWindow(hwnd);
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
    SetFocus(hwnd);
}

} // namespace

LRESULT CALLBACK MainWindow::wnd_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        auto* self = static_cast<MainWindow*>(cs->lpCreateParams);
        self->hwnd_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    auto* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self)
        return DefWindowProcW(hwnd, msg, wp, lp);
    return self->wnd_proc(msg, wp, lp);
}

LRESULT CALLBACK MainWindow::quick_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        auto* self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    auto* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self)
        return DefWindowProcW(hwnd, msg, wp, lp);
    return self->quick_proc(msg, wp, lp);
}

LRESULT CALLBACK MainWindow::splash_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        auto* self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    auto* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self)
        return DefWindowProcW(hwnd, msg, wp, lp);
    return self->splash_proc(msg, wp, lp);
}

const wchar_t* MainWindow::class_name() {
    return core::suite_identity(platform::suite_dev_mode()).main_class;
}
const wchar_t* MainWindow::quick_class() {
    return core::suite_identity(platform::suite_dev_mode()).quick_class;
}
const wchar_t* MainWindow::splash_class() {
    return core::suite_identity(platform::suite_dev_mode()).splash_class;
}

std::wstring MainWindow::window_title() {
    return core::suite_identity(platform::suite_dev_mode()).window_title;
}

MainWindow::MainWindow(HINSTANCE instance, const std::wstring& initial_page) : instance_(instance), icons_(instance)
{
    settings_ = platform::load_settings();
    if (platform::suite_dev_mode()) {
        // Read-only observer: never touch prod autostart value.
        settings_.start_with_windows = false;
        settings_.check_updates_on_start = false;
        settings_.start_mode = core::StartMode::Off;
    } else {
        settings_.start_with_windows = platform::autostart_enabled();
    }
    theme_ = load_theme(0);
    dpi_ = 96;
    fonts_ = make_suite_fonts(dpi_);

    if (initial_page == L"settings") {
        page_ = Page::Settings;
    } else if (initial_page == L"home") {
        page_ = Page::Home;
    } else if (!initial_page.empty()) {
        const core::AppId id = core::app_from_key(initial_page);
        if (id != core::AppId::Count) {
            page_ = Page::App;
            page_app_ = static_cast<int>(id);
        }
    }
    for (auto& app : apps_)
        app = AppState{};
}

MainWindow::~MainWindow()
{
    if (job_thread_.joinable())
        job_thread_.detach();
    if (icon_small_ && icon_small_ != icon_big_)
        DestroyIcon(icon_small_);
    if (icon_big_)
        DestroyIcon(icon_big_);
}

void MainWindow::register_classes()
{
    if (!icon_big_) {
        icon_big_ = static_cast<HICON>(LoadImageW(
            instance_, MAKEINTRESOURCEW(AppIcons::kSuite), IMAGE_ICON, GetSystemMetrics(SM_CXICON),
            GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    }
    if (!icon_small_) {
        icon_small_ = static_cast<HICON>(LoadImageW(
            instance_, MAKEINTRESOURCEW(AppIcons::kSuite), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
            GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    }
    if (!icon_big_)
        icon_big_ = LoadIconW(instance_, MAKEINTRESOURCEW(AppIcons::kSuite));
    if (!icon_small_)
        icon_small_ = icon_big_;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc_static;
    wc.hInstance = instance_;
    wc.hIcon = icon_big_;
    wc.hIconSm = icon_small_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = class_name();
    RegisterClassExW(&wc);

    WNDCLASSEXW qc{};
    qc.cbSize = sizeof(qc);
    qc.style = CS_DROPSHADOW | CS_HREDRAW | CS_VREDRAW;
    qc.lpfnWndProc = quick_proc_static;
    qc.hInstance = instance_;
    qc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    qc.lpszClassName = quick_class();
    RegisterClassExW(&qc);

    WNDCLASSEXW sc{};
    sc.cbSize = sizeof(sc);
    sc.style = CS_DROPSHADOW | CS_HREDRAW | CS_VREDRAW;
    sc.lpfnWndProc = splash_proc_static;
    sc.hInstance = instance_;
    sc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    sc.lpszClassName = splash_class();
    RegisterClassExW(&sc);

    if (!taskbar_created_msg_)
        taskbar_created_msg_ = RegisterWindowMessageW(L"TaskbarCreated");
}

void MainWindow::reload_theme_fonts()
{
    theme_ = load_theme(0);
    fonts_ = make_suite_fonts(dpi_);
    if (hwnd_)
        apply_window_theme(hwnd_, theme_);
}

int MainWindow::outer_window_width() const
{
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{ 0, 0, S(kClientW), S(kClientH) };
    AdjustWindowRectExForDpi(&rc, style, FALSE, WS_EX_APPWINDOW, static_cast<UINT>(monitor_dpi_));
    return rc.right - rc.left;
}

int MainWindow::outer_window_height() const
{
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{ 0, 0, S(kClientW), S(kClientH) };
    AdjustWindowRectExForDpi(&rc, style, FALSE, WS_EX_APPWINDOW, static_cast<UINT>(monitor_dpi_));
    return rc.bottom - rc.top;
}

void MainWindow::apply_initial_layout()
{
    const int win_w = outer_window_width();
    const int win_h = outer_window_height();

    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int x = work.left + ((work.right - work.left) - win_w) / 2;
    int y = work.top + ((work.bottom - work.top) - win_h) / 2;
    x = std::clamp<int>(x, work.left, std::max<int>(work.left, work.right - win_w));
    y = std::clamp<int>(y, work.top, std::max<int>(work.top, work.bottom - win_h));
    SetWindowPos(hwnd_, nullptr, x, y, win_w, win_h, SWP_NOZORDER | SWP_NOACTIVATE);
}

void MainWindow::sync_resolution_scale(int monitor_dpi, HWND anchor, const RECT* suggested, bool recenter)
{
    if (monitor_dpi <= 0) {
        if (anchor && IsWindow(anchor))
            monitor_dpi = static_cast<int>(GetDpiForWindow(anchor));
        if (monitor_dpi <= 0)
            monitor_dpi = static_cast<int>(GetDpiForSystem());
    }
    if (monitor_dpi <= 0)
        monitor_dpi = monitor_dpi_ > 0 ? monitor_dpi_ : 96;

    HMONITOR mon = nullptr;
    if (anchor && IsWindow(anchor))
        mon = MonitorFromWindow(anchor, MONITOR_DEFAULTTONEAREST);
    else if (hwnd_ && IsWindow(hwnd_))
        mon = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
    RECT work{};
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (mon && GetMonitorInfoW(mon, &mi)) {
        work = mi.rcWork;
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    }

    monitor_dpi_ = monitor_dpi;
    const int new_dpi = core::resolve_ui_dpi(monitor_dpi_, work.right - work.left,
                                             work.bottom - work.top, kClientW, kClientH);
    const bool changed = new_dpi != dpi_;
    dpi_ = new_dpi;
    if (changed) {
        reload_theme_fonts();
        rebuild_hot();
    }

    if (hwnd_ && IsWindow(hwnd_) && work.right > work.left && work.bottom > work.top) {
        const int win_w = outer_window_width();
        const int win_h = outer_window_height();
        RECT cur{};
        GetWindowRect(hwnd_, &cur);
        int x = cur.left;
        int y = cur.top;
        if (suggested) {
            x = suggested->left;
            y = suggested->top;
        } else if (recenter || changed) {
            x = work.left + ((work.right - work.left) - win_w) / 2;
            y = work.top + ((work.bottom - work.top) - win_h) / 2;
        }
        x = std::clamp<int>(x, work.left, std::max<int>(work.left, work.right - win_w));
        y = std::clamp<int>(y, work.top, std::max<int>(work.top, work.bottom - win_h));
        SetWindowPos(hwnd_, nullptr, x, y, win_w, win_h, SWP_NOZORDER | SWP_NOACTIVATE);
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    if (quick_visible_ && quick_hwnd_) {
        if (changed)
            hide_quick_panel();
        else
            show_quick_panel();
    }
    if (splash_hwnd_ && IsWindow(splash_hwnd_) && work.right > work.left && work.bottom > work.top) {
        const int sw = S(kSplashW);
        const int sh = S(kSplashH);
        const int sx = std::clamp<int>(work.left + ((work.right - work.left) - sw) / 2, work.left,
                                       std::max<int>(work.left, work.right - sw));
        const int sy = std::clamp<int>(work.top + ((work.bottom - work.top) - sh) / 2, work.top,
                                       std::max<int>(work.top, work.bottom - sh));
        SetWindowPos(splash_hwnd_, nullptr, sx, sy, sw, sh, SWP_NOZORDER | SWP_NOACTIVATE);
        HRGN rgn = CreateRoundRectRgn(0, 0, sw + 1, sh + 1, S(32), S(32));
        if (rgn)
            SetWindowRgn(splash_hwnd_, rgn, TRUE);
        InvalidateRect(splash_hwnd_, nullptr, FALSE);
    }
}

HWND MainWindow::create_quick_window()
{
    // Unowned on purpose (nullptr parent, like the splash below and the tray
    // panels in LightAPM/LightMusic): an owned window is grouped with its
    // owner in the z-order, so foregrounding the panel raised the main window
    // above whatever covered it. Lifetime is handled explicitly: WM_CLOSE
    // hides the panel and WM_DESTROY destroys it.
    HWND q = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, quick_class(),
                             core::suite_identity(platform::suite_dev_mode()).quick_title, WS_POPUP, 0, 0, 10, 10,
                             nullptr, nullptr, instance_, this);
    return q;
}

bool MainWindow::create(bool start_minimized)
{
    start_minimized_ = start_minimized;
    register_classes();

    monitor_dpi_ = static_cast<int>(GetDpiForSystem());
    if (monitor_dpi_ <= 0)
        monitor_dpi_ = 96;
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    dpi_ = core::resolve_ui_dpi(monitor_dpi_, work.right - work.left, work.bottom - work.top,
                                kClientW, kClientH);
    fonts_ = make_suite_fonts(dpi_);
    theme_ = load_theme(0);

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    const DWORD ex = WS_EX_APPWINDOW;
    const int win_w = outer_window_width();
    const int win_h = outer_window_height();

    const std::wstring main_title = window_title();
    hwnd_ = CreateWindowExW(ex, class_name(), main_title.c_str(), style, 0, 0, win_w, win_h,
                            nullptr, nullptr, instance_, this);
    if (!hwnd_)
        return false;
    if (icon_big_)
        SendMessageW(hwnd_, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon_big_));
    if (icon_small_)
        SendMessageW(hwnd_, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon_small_));
    apply_initial_layout();
    apply_window_theme(hwnd_, theme_);

    quick_hwnd_ = create_quick_window();

    refresh_installed();
    // Silent background at startup: installed apps whose exe carries --silent
    // are raised invisibly before the window appears, so the suite opens with
    // their live state ready. Apps that are not installed simply stay as
    // Install cards; older builds without --silent are left closed rather than
    // opened visibly. Disabled in DEV (read-only observer: never launch apps).
    bool wait_for_apps = false;
    if (!platform::suite_dev_mode()) {
        for (int i = 0; i < kAppCount; ++i) {
            const core::StartMode mode = core::effective_start_mode(settings_, static_cast<core::AppId>(i));
            if (mode == core::StartMode::Off)
                continue;
            const AppState& a = apps_[i];
            if (!a.installed.installed || background_caps_[static_cast<size_t>(i)] == 0)
                continue;
            const bool minimized_mode = mode == core::StartMode::Minimized;
            if (minimized_mode || !a.installed.running) {
                startup_wait_[static_cast<size_t>(i)] = true;
                if (minimized_mode)
                    minimize_phase_[static_cast<size_t>(i)] = 1;
                wait_for_apps = true;
            }
        }
    }
    poll_links(); // launches the pending silent apps and reads existing state
    rebuild_hot();
    update_tray_tip();

    if (!start_minimized_) {
        if (wait_for_apps)
            show_startup_splash();
        else {
            ShowWindow(hwnd_, SW_SHOWNORMAL);
            force_foreground(hwnd_);
            // poll_links above ran while hidden and armed the 1500 ms cadence.
            set_poll_interval(250);
            UpdateWindow(hwnd_);
        }
    }
    return true;
}

void MainWindow::start_initial_checks()
{
    if (platform::suite_dev_mode()) {
        // Read-only observer: never hit the network for update checks.
        start_check(false, false);
        return;
    }
    start_check(false, settings_.check_updates_on_start);
}

void MainWindow::show_main(int page_code)
{
    if (page_code == kShowHome) {
        page_ = Page::Home;
    } else if (page_code == kShowSettings) {
        page_ = Page::Settings;
    } else if (page_code >= kShowAppBase && page_code < kShowAppBase + kAppCount) {
        page_ = Page::App;
        page_app_ = page_code - kShowAppBase;
    }
    // Opening the main window always dismisses the quick panel (and any
    // startup splash still waiting on background apps).
    if (splash_hwnd_)
        finish_startup_splash();
    hide_quick_panel();
    confirm_uninstall_ = false;
    confirm_mon_reset_ = false;
    confirm_apm_reset_ = false;
    confirm_apo_discard_ = false;
    confirm_cleaner_boost_ = false;
    hover_ = Key{};
    pressed_ = Key{};
    if (IsIconic(hwnd_))
        ShowWindow(hwnd_, SW_RESTORE);
    else
        ShowWindow(hwnd_, SW_SHOW);
    force_foreground(hwnd_);
    // Visible again: back to the full poll cadence right away.
    hidden_idle_ticks_ = 0;
    runtime_cache_valid_ = false;
    if (page_ == Page::App && page_app_ >= 0 && page_app_ < kAppCount)
        link_force_read_[static_cast<size_t>(page_app_)] = true;
    set_poll_interval(250);
    refresh_installed();
    rebuild_hot();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::quit_app()
{
    // During a hub self-update the elevated setup asks the running hub to
    // close so it can replace LightSuite.exe and relaunch the new build.
    const bool self_update = job_active_ && job_type_ == JobType::SelfUpdate;
    if (busy() && !self_update) {
        show_main(kShowDefault);
        set_notice(L"Wait for the current task to finish before quitting.", true);
        return;
    }
    shutting_down_ = true;
    DestroyWindow(hwnd_);
}

// ------------------------------------------------------------------ state ----

void MainWindow::refresh_installed()
{
    for (int i = 0; i < kAppCount; ++i) {
        const core::AppInfo& info = core::app_info(static_cast<core::AppId>(i));
        apps_[i].installed = platform::detect_installed(info);
        background_caps_[static_cast<size_t>(i)] =
            apps_[i].installed.installed ? platform::app_background_caps(info, apps_[i].installed) : 0;
    }
    recompute_update_flags();
    rebuild_hot();
    update_tray_tip();
}

void MainWindow::recompute_update_flags()
{
    for (int i = 0; i < kAppCount; ++i) {
        AppState& st = apps_[i];
        st.update_available = false;
        if (!st.installed.installed || !st.release_ok)
            continue;
        core::Version have;
        core::Version latest = st.release.version;
        if (!core::parse_version(st.installed.version, have) ||
            (!latest.major && !latest.minor && !latest.patch))
            continue;
        st.update_available = core::compare_versions(have, latest) < 0;
    }
}

bool MainWindow::release_ready(const AppState& st) const
{
    return st.release_ok && core::pick_install_asset(st.release) != nullptr;
}

bool MainWindow::suite_update_available() const
{
    if (!suite_release_ok_)
        return false;
    core::Version have;
    if (!core::parse_version(LIGHTSUITE_VERSION_WIDE, have))
        return false;
    return core::compare_versions(have, suite_release_.version) < 0;
}

bool MainWindow::suite_update_ready() const
{
    return suite_release_ok_ && core::pick_install_asset(suite_release_) != nullptr;
}

bool MainWindow::suite_update_enabled() const
{
    if (platform::suite_dev_mode())
        return false;
    if (busy() || checking_)
        return false;
    return true;
}

std::wstring MainWindow::suite_update_label() const
{
    if (platform::suite_dev_mode())
        return L"Check updates";
    if (job_active_ && job_type_ == JobType::SelfUpdate) {
        if (job_status_.rfind(L"Downloading", 0) == 0)
            return L"Downloading\u2026";
        if (job_status_.rfind(L"Verifying", 0) == 0)
            return L"Verifying\u2026";
        return L"Installing\u2026";
    }
    if (checking_)
        return L"Checking\u2026";
    if (suite_update_available() && suite_update_ready())
        return L"Download & Install";
    return L"Check updates";
}

int MainWindow::installed_count() const
{
    int n = 0;
    for (const auto& a : apps_)
        n += a.installed.installed ? 1 : 0;
    return n;
}

int MainWindow::update_count() const
{
    int n = 0;
    for (const auto& a : apps_)
        n += a.update_available ? 1 : 0;
    return n;
}

int MainWindow::missing_count() const
{
    return kAppCount - installed_count();
}

bool MainWindow::missing_ready() const
{
    for (const auto& a : apps_) {
        if (!a.installed.installed && !release_ready(a))
            return false;
    }
    return true;
}

bool MainWindow::catalog_any() const
{
    for (const auto& a : apps_) {
        if (a.release_ok)
            return true;
    }
    return false;
}

bool MainWindow::catalog_all_ok() const
{
    for (const auto& a : apps_) {
        if (!a.release_ok)
            return false;
    }
    return true;
}

void MainWindow::set_notice(const std::wstring& text, bool error)
{
    notice_ = text;
    notice_error_ = error;
    notice_visible_ = true;
    if (hwnd_)
        SetTimer(hwnd_, 1, 8000, nullptr);
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

void MainWindow::clear_notice()
{
    notice_visible_ = false;
    notice_.clear();
    if (hwnd_)
        KillTimer(hwnd_, 1);
}

// ------------------------------------------------------------- LightLink ----

void MainWindow::set_poll_interval(UINT interval_ms)
{
    if (!hwnd_)
        return;
    if (poll_timer_ms_ == interval_ms)
        return;
    SetTimer(hwnd_, 4, interval_ms, nullptr);
    poll_timer_ms_ = interval_ms;
}

void MainWindow::poll_links(bool force)
{
    bool changed = false;
    bool wake_changed = false;
    int changed_mask = 0;
    const long long now = lightlink_now_ms();
    const DWORD tick = GetTickCount();
    const bool on_screen = (hwnd_ && IsWindowVisible(hwnd_)) || quick_visible_;
    // One process/window snapshot for the whole tick (was one Toolhelp
    // snapshot per app for running plus another per app for its window).
    // Timer ticks reuse it for a second: enumeration is the dominant idle
    // cost, while LightLink payloads still refresh at full command rate.
    const DWORD runtime_interval = on_screen ? 1000u : 2000u;
    if (force || !runtime_cache_valid_ ||
        static_cast<DWORD>(tick - runtime_refresh_tick_) >= runtime_interval) {
        runtime_cache_ = platform::apps_runtime_states();
        runtime_refresh_tick_ = tick;
        runtime_cache_valid_ = true;
    }
    const std::vector<platform::AppRuntimeState>& runtime = runtime_cache_;
    for (int i = 0; i < kAppCount; ++i) {
        const bool snap_running = i < static_cast<int>(runtime.size()) &&
                                  runtime[static_cast<size_t>(i)].running;
        AppState& a = apps_[i];
        bool ok = false;
        bool did_read = false;
        LightLinkState st;
        if (!platform::suite_dev_mode() && snap_running) {
            const bool active_app = page_ == Page::App && page_app_ == i;
            bool read = force || link_force_read_[static_cast<size_t>(i)];
            if (!read && on_screen && active_app)
                read = true;
            if (!read && tick >= link_next_read_tick_[static_cast<size_t>(i)])
                read = true;
            if (read) {
                did_read = true;
                link_force_read_[static_cast<size_t>(i)] = false;
                // The visible app page needs live slider/button echoes every
                // tick. Background apps' payloads are not visible anywhere
                // (Home/quick show only runtime/version; opening a page forces
                // a read), so sweep their files rarely to avoid heartbeat I/O.
                const DWORD interval = (on_screen && active_app) ? 0u : 15000u;
                link_next_read_tick_[static_cast<size_t>(i)] = tick + interval;
                ok = lightlink_read_state(app_key_utf8(i).c_str(), &st) != 0;
                if (ok) {
                    const long long updated = lightlink_get_int(&st, "updated", 0);
                    if (updated <= 0 || now - updated > 4000 || now < updated - 5000)
                        ok = false;
                }
            } else {
                ok = a.link.linked;
            }
        } else {
            link_next_read_tick_[static_cast<size_t>(i)] = 0;
        }
        if (ok != a.link.linked) {
            changed = true;
            wake_changed = true;
            changed_mask |= (1 << i);
        }
        if (ok) {
            if (did_read && !same_link_state(st, a.link.state)) {
                a.link.state = st;
                changed = true;
                changed_mask |= (1 << i);
            } else if (did_read) {
                // Payload unchanged ("updated" is ignored by the compare):
                // still refresh the stored timestamp so the cached state
                // keeps carrying the publisher's freshness.
                const char* updated = lightlink_get_value(&st, "updated");
                if (updated) {
                    for (int f = 0; f < a.link.state.count; ++f) {
                        if (std::strcmp(a.link.state.fields[f].key, "updated") == 0) {
                            std::snprintf(a.link.state.fields[f].value,
                                          sizeof(a.link.state.fields[f].value), "%s", updated);
                            break;
                        }
                    }
                }
            }
            a.link.linked = true;
        } else {
            if (a.link.linked)
                lightlink_state_clear(&a.link.state);
            a.link.linked = false;
        }
        // Linked states are only accepted for live processes, so `running`
        // follows the real process snapshot (no stale "Running" ghosts).
        const bool running = snap_running || a.link.linked;
        if (running != a.installed.running) {
            a.installed.running = running;
            changed = true;
            wake_changed = true;
            changed_mask |= (1 << i);
        }
        const bool snap_window_visible = i < static_cast<int>(runtime.size()) &&
                                         runtime[static_cast<size_t>(i)].window_visible;
        const bool window_visible = running && snap_window_visible;
        if (window_visible != a.window_visible) {
            a.window_visible = window_visible;
            changed = true;
            wake_changed = true;
            changed_mask |= (1 << i);
        }
        if (!running || window_visible)
            silent_running_[static_cast<size_t>(i)] = false;
    }
    // Start mode (default Off): installed apps that can start hidden are
    // raised once per not-running spell, so the live controls work without
    // opening their windows. Both background modes launch to the tray
    // (--minimized/--tray, else --silent); Minimized then iconifies the
    // window into a taskbar button (startup sweep), Silent leaves it
    // tray-only. Off is launcher-only. Open later shows the same process —
    // never a second copy.
    for (int i = 0; i < kAppCount; ++i) {
        if (platform::suite_dev_mode()) continue;
        AppState& a = apps_[i];
        if (a.installed.running) {
            auto_silent_tried_[static_cast<size_t>(i)] = false;
            continue;
        }
        const core::StartMode mode = core::effective_start_mode(settings_, static_cast<core::AppId>(i));
        if (mode == core::StartMode::Off)
            continue;
        if (auto_silent_tried_[static_cast<size_t>(i)] || busy() || checking_)
            continue;
        if (!a.installed.installed || background_caps_[static_cast<size_t>(i)] == 0)
            continue;
        auto_silent_tried_[static_cast<size_t>(i)] = true;
        const int caps = background_caps_[static_cast<size_t>(i)];
        const bool tray_launch = (caps & 2) != 0;
        const bool silent_launch = !tray_launch && (caps & 1) != 0;
        if (platform::launch_app_background(core::app_info(static_cast<core::AppId>(i)), a.installed)) {
            // silent_running_ means "already in the Silent-mode background
            // style": a fully invisible launch in any mode, or a tray launch
            // while Silent is selected (Minimized iconifies tray apps into
            // taskbar buttons instead).
            silent_running_[static_cast<size_t>(i)] =
                silent_launch || (mode == core::StartMode::Silent && tray_launch);
        }
    }
    // Inline reset confirmations mirror the app panels: they cancel by
    // themselves when the underlying action is no longer available.
    const int apm_idx = static_cast<int>(core::AppId::Apm);
    const int mon_idx = static_cast<int>(core::AppId::Monitor);
    if (confirm_apm_reset_ && !link_bool(apm_idx, "session", false)) {
        confirm_apm_reset_ = false;
        changed = true;
        changed_mask |= (1 << apm_idx);
    }
    if (confirm_mon_reset_ && link_int(mon_idx, "brightness", -1) < 0 &&
        link_int(mon_idx, "contrast", -1) < 0) {
        confirm_mon_reset_ = false;
        changed = true;
        changed_mask |= (1 << mon_idx);
    }
    const int apo_idx = static_cast<int>(core::AppId::Apo);
    const int cln_idx = static_cast<int>(core::AppId::Cleaner);
    if (confirm_apo_discard_ && !link_bool(apo_idx, "dirty", false)) {
        confirm_apo_discard_ = false;
        changed = true;
        changed_mask |= (1 << apo_idx);
    }
    if (confirm_cleaner_boost_ && link_bool(cln_idx, "busy", false)) {
        confirm_cleaner_boost_ = false;
        changed = true;
        changed_mask |= (1 << cln_idx);
    }
    // Poll at full rate only while something is on screen; hidden in the
    // tray (no main window, no quick panel) back off after a few unchanged
    // ticks, and wake right back up on any lifecycle change or UI open.
    if (on_screen || wake_changed || force)
        hidden_idle_ticks_ = 0;
    else if (hidden_idle_ticks_ < 1000)
        ++hidden_idle_ticks_;
    UINT poll_ms = 250;
    if (!on_screen) {
        const bool idle_slow = hidden_idle_ticks_ >= 4 && !busy() && !checking_;
        poll_ms = idle_slow ? 3000u : 1500u;
    }
    set_poll_interval(poll_ms);
    if (!changed)
        return;
    // Repaint only when a changed app is actually on screen: Home shows all
    // apps, an app page only its own, Settings shows no live app data.
    const bool page_relevant = page_ == Page::Home ||
                               (page_ == Page::App && (changed_mask & (1 << page_app_)) != 0);
    if (page_relevant) {
        rebuild_hot();
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
    }
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
    }
}

void MainWindow::send_link_command(int app, const char* cmd)
{
    if (platform::suite_dev_mode()) return;
    if (app < 0 || app >= kAppCount)
        return;
    link_force_read_[static_cast<size_t>(app)] = true;
    link_next_read_tick_[static_cast<size_t>(app)] = 0;
    if (!lightlink_send_command(app_key_utf8(app).c_str(), cmd, nullptr))
        set_notice(L"Could not reach the app. Open the app and try again.", true);
}

void MainWindow::send_link_command_int(int app, const char* cmd, int value)
{
    if (platform::suite_dev_mode()) return;
    if (app < 0 || app >= kAppCount)
        return;
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    if (!lightlink_send_command(app_key_utf8(app).c_str(), cmd, buf))
        set_notice(L"Could not reach the app. Open the app and try again.", true);
}

std::wstring MainWindow::link_str(int app, const char* key) const
{
    if (app < 0 || app >= kAppCount || !apps_[app].link.linked)
        return std::wstring();
    const char* v = lightlink_get_value(&apps_[app].link.state, key);
    return v ? utf8_to_wide(v) : std::wstring();
}

int MainWindow::link_int(int app, const char* key, int fallback) const
{
    if (app < 0 || app >= kAppCount || !apps_[app].link.linked)
        return fallback;
    return static_cast<int>(lightlink_get_int(&apps_[app].link.state, key, fallback));
}

long long MainWindow::link_int64(int app, const char* key, long long fallback) const
{
    if (app < 0 || app >= kAppCount || !apps_[app].link.linked)
        return fallback;
    return lightlink_get_int(&apps_[app].link.state, key, fallback);
}

bool MainWindow::link_bool(int app, const char* key, bool fallback) const
{
    if (app < 0 || app >= kAppCount || !apps_[app].link.linked)
        return fallback;
    return lightlink_get_bool(&apps_[app].link.state, key, fallback ? 1 : 0) != 0;
}

bool MainWindow::link_has(int app, const char* key) const
{
    if (app < 0 || app >= kAppCount || !apps_[app].link.linked)
        return false;
    return lightlink_get_value(&apps_[app].link.state, key) != nullptr;
}

MainWindow::CtrlLayout MainWindow::compute_controls(int app) const
{
    CtrlLayout cl;
    if (app < 0 || app >= kAppCount)
        return cl;
    const AppState& st = apps_[app];
    if (!st.installed.installed || !st.link.linked || page_ != Page::App || page_app_ != app)
        return cl;
    cl.visible = true;
    cl.top = 84;

    // The live card is a replica of the app's own 324 px tray quick panel
    // in a left column; the suite info rows move to the right column (see
    // paint_app_page). Geometry below mirrors each panel's row order and
    // proportions, with suite chrome kept outside the panel card.
    const int cx = kContentX;
    const int cw = 324;
    const int x0 = cx + 12;
    const int right = cx + cw - 12;
    auto add_btn = [&](int l, int t, int w, int h, const wchar_t* label, ButtonStyle style, Action action,
                       bool enabled, const wchar_t* glyph = nullptr) {
        CtrlBtn b;
        b.r = RECT{ l, t, l + w, t + h };
        b.label = label ? label : L"";
        b.glyph = glyph;
        b.style = style;
        b.action = action;
        b.enabled = enabled;
        cl.btns.push_back(b);
    };
    switch (static_cast<core::AppId>(app)) {
    case core::AppId::Apm: {
        // Replica of the LightAPM tray quick panel: stats card (APM +
        // session/keys/clicks, temps, CPU sensor), Show overlay switch,
        // Reset session, Refresh, admin row, Open row last.
        // The live state chip lives in the page header next to the title, so
        // the replica starts straight with its stats card at the 12 px inset.
        cl.h = 412;
        auto add_row = [&](int ry, int rh, const wchar_t* label, const wchar_t* glyph, Action action) {
            add_btn(x0, ry, right - x0, rh, label, ButtonStyle::Secondary, action, true, glyph);
            cl.btns.back().is_row = true;
        };
        add_btn(right - 12 - 42, cl.top + 191, 42, 24, L"", ButtonStyle::Secondary, Action::ApmOverlay, true);
        cl.btns.back().is_switch = true;
        cl.btns.back().switch_on = link_bool(app, "overlay", false);
        if (link_int(app, "sensor_state", -1) == 3)
            add_btn(right - 12 - 64, cl.top + 146, 64, 24, L"Install", ButtonStyle::Primary,
                    Action::ApmInstallSensor, true);
        const int by = cl.top + 230;
        if (confirm_apm_reset_) {
            const int yes_w = 62, no_w = 62;
            const int gx = right - yes_w - 8 - no_w;
            add_btn(x0, by, gx - 8 - x0, 34, L"Are you sure?", ButtonStyle::Secondary, Action::None, false);
            add_btn(gx, by, yes_w, 34, L"Yes", ButtonStyle::Primary, Action::ApmResetYes, true);
            add_btn(gx + yes_w + 8, by, no_w, 34, L"No", ButtonStyle::Secondary, Action::ApmResetNo, true);
        } else {
            add_btn(x0, by, right - x0, 34, L"Reset session", ButtonStyle::Secondary,
                    Action::ApmEndSession, link_bool(app, "session", false));
        }
        add_row(cl.top + 272, 34, L"Refresh", kGlyphRefresh, Action::ApmRefresh);
        // Older builds publish no `elevated` field and ignore `run_admin`:
        // hide the admin row entirely instead of showing a dead button, and
        // close the gap so the Open row sits 8 px under Refresh.
        const bool has_admin_row = link_has(app, "elevated");
        if (has_admin_row && !link_bool(app, "elevated", false))
            add_row(cl.top + 314, 34, L"Run as administrator", kGlyphWarning, Action::ApmRunAdmin);
        const std::wstring open_label = L"Open " + std::wstring(core::app_at(app).name);
        add_row(cl.top + (has_admin_row ? 356 : 314), 38, open_label.c_str(), kGlyphOpen, Action::OpenApp);
        if (!has_admin_row)
            cl.h -= 42;
        break;
    }
    case core::AppId::Apo: {
        // Replica of the LightAPO tray quick panel: EQ button, preset row,
        // TONE sliders (label+value above the track, ranges from
        // config_format.h: -30..30 dB, -20..20 dB, 20..200 Hz; values
        // travel x100 for the dB sliders), Auto clip switch, Record/Pause,
        // Discard changes, Refresh, Open row last. Slider internals are
        // offset to 0..max; the offset is restored when the command is
        // sent on mouse release (finish_slider_drag).
        cl.h = 504;
        auto add_row = [&](int ry, int rh, const wchar_t* label, const wchar_t* glyph, Action action) {
            add_btn(x0, ry, right - x0, rh, label, ButtonStyle::Secondary, action, true, glyph);
            cl.btns.back().is_row = true;
        };
        const bool enabled = link_bool(app, "enabled", true);
        add_btn(x0, cl.top + 12, right - x0, 36, enabled ? L"EQ On" : L"EQ Off",
                enabled ? ButtonStyle::Primary : ButtonStyle::Secondary, Action::ApoToggleEq, true);
        const bool can_cycle = !link_has(app, "preset_count") || link_int(app, "preset_count", 0) > 1;
        add_btn(right - 68, cl.top + 56, 30, 32, L"", ButtonStyle::Secondary, Action::ApoPresetPrev, can_cycle,
                kGlyphChevronLeft);
        add_btn(right - 30, cl.top + 56, 30, 32, L"", ButtonStyle::Secondary, Action::ApoPresetNext, can_cycle,
                kGlyphChevronRight);
        auto add_tone_slider = [&](int id, int track_top, bool has, int value, int maxv, const wchar_t* label,
                                   const std::wstring& value_text) {
            CtrlSlider s;
            s.id = id;
            // Track inset by the knob radius so the thumb/ring at 0 % and 100 %
            // stays clear of the card border.
            s.r = RECT{ x0 + 10, track_top, right - 10, track_top + 20 };
            s.value = value;
            s.max_value = maxv;
            s.enabled = has;
            s.label = label;
            s.value_text = value_text;
            cl.sliders.push_back(s);
        };
        const int preamp_x100 = link_int(app, "preamp_x100", 0);
        const int bass_gain_x100 = link_int(app, "bass_gain_x100", 0);
        const int bass_freq = link_int(app, "bass_freq", 100);
        add_tone_slider(4, cl.top + 136, link_has(app, "preamp_x100"),
                        std::max(0, std::min(6000, preamp_x100 + 3000)), 6000, L"Preamp",
                        format_db_x100(preamp_x100));
        add_tone_slider(5, cl.top + 188, link_has(app, "bass_gain_x100"),
                        std::max(0, std::min(4000, bass_gain_x100 + 2000)), 4000, L"Bass gain",
                        format_db_x100(bass_gain_x100));
        add_tone_slider(6, cl.top + 240, link_has(app, "bass_freq"),
                        std::max(0, std::min(180, bass_freq - 20)), 180, L"Bass freq",
                        std::to_wstring(bass_freq) + L" Hz");
        add_btn(right - 12 - 42, cl.top + 275, 42, 24, L"", ButtonStyle::Secondary, Action::ApoToggleAutoClip, true);
        cl.btns.back().is_switch = true;
        cl.btns.back().switch_on = link_bool(app, "auto_clip", false);
        const int by = cl.top + 318;
        const bool recording = link_bool(app, "recording", false);
        const bool paused = link_bool(app, "recording_paused", false);
        add_btn(x0, by, 146, 36, recording ? L"Stop" : L"Record",
                recording ? ButtonStyle::Danger : ButtonStyle::Primary, Action::ApoRecord, true);
        add_btn(x0 + 154, by, right - x0 - 154, 36, paused ? L"Resume" : L"Pause", ButtonStyle::Secondary,
                Action::ApoRecordPause, recording);
        const int dy = cl.top + 362;
        if (confirm_apo_discard_) {
            const int yes_w = 62, no_w = 62;
            const int gx = right - yes_w - 8 - no_w;
            add_btn(x0, dy, gx - 8 - x0, 36, L"Are you sure?", ButtonStyle::Secondary, Action::None, false);
            add_btn(gx, dy, yes_w, 36, L"Yes", ButtonStyle::Primary, Action::ApoDiscardYes, true);
            add_btn(gx + yes_w + 8, dy, no_w, 36, L"No", ButtonStyle::Secondary, Action::ApoDiscardNo, true);
        } else {
            add_btn(x0, dy, right - x0, 36, L"Discard changes", ButtonStyle::Secondary,
                    Action::ApoDiscard, link_bool(app, "dirty", false));
        }
        add_row(cl.top + 406, 34, L"Refresh", kGlyphRefresh, Action::ApoRefresh);
        const std::wstring open_label = L"Open " + std::wstring(core::app_at(app).name);
        add_row(cl.top + 448, 38, open_label.c_str(), kGlyphOpen, Action::OpenApp);
        break;
    }
    case core::AppId::Monitor: {
        // Replica of the LightMonitor tray flyout: monitor card,
        // Brightness/Contrast sliders (label+value above the track),
        // Reset brightness & contrast, Refresh, Open row last.
        cl.h = 354;
        auto add_row = [&](int ry, int rh, const wchar_t* label, const wchar_t* glyph, Action action) {
            add_btn(x0, ry, right - x0, rh, label, ButtonStyle::Secondary, action, true, glyph);
            cl.btns.back().is_row = true;
        };
        auto add_slider = [&](int id, int track_top, bool enabled, int value, int maxv, const wchar_t* label,
                              const std::wstring& value_text) {
            CtrlSlider s;
            s.id = id;
            // Track inset by the knob radius so the thumb/ring at 0 % and 100 %
            // stays clear of the card border.
            s.r = RECT{ x0 + 10, track_top, right - 10, track_top + 20 };
            s.value = value;
            s.max_value = maxv;
            s.enabled = enabled;
            s.label = label;
            s.value_text = value_text;
            cl.sliders.push_back(s);
        };
        const int bri = link_int(app, "brightness", -1);
        const int con = link_int(app, "contrast", -1);
        // 52 px per slider block (20 px label row + 12 px gap + 20 px track)
        // keeps the two sliders and the Reset button visually separated.
        add_slider(0, cl.top + 126, bri >= 0, bri, 100, L"Brightness", bri >= 0 ? std::to_wstring(bri) + L"%" : L"--");
        add_slider(1, cl.top + 178, con >= 0, con, 100, L"Contrast", con >= 0 ? std::to_wstring(con) + L"%" : L"--");
        const bool can_reset = bri >= 0 || con >= 0;
        const int by = cl.top + 212;
        if (confirm_mon_reset_) {
            const int yes_w = 62, no_w = 62;
            const int gx = right - yes_w - 8 - no_w;
            add_btn(x0, by, gx - 8 - x0, 36, L"Are you sure?", ButtonStyle::Secondary, Action::None, false);
            add_btn(gx, by, yes_w, 36, L"Yes", ButtonStyle::Primary, Action::MonResetYes, true);
            add_btn(gx + yes_w + 8, by, no_w, 36, L"No", ButtonStyle::Secondary, Action::MonResetNo, true);
        } else {
            add_btn(x0, by, right - x0, 36, L"Reset brightness & contrast", ButtonStyle::Primary,
                    Action::MonReset, can_reset);
        }
        add_row(cl.top + 256, 34, L"Refresh", kGlyphRefresh, Action::MonRefresh);
        const std::wstring open_label = L"Open " + std::wstring(core::app_at(app).name);
        add_row(cl.top + 298, 38, open_label.c_str(), kGlyphOpen, Action::OpenApp);
        break;
    }
    case core::AppId::Music: {
        // Replica of the LightMusic tray quick panel: Log volume /
        // ReplayGain switches, now-playing card, centered transport,
        // volume slider, Open row last. The live playback chip lives in the
        // page header next to the title, so content starts at the 12 px inset.
        cl.h = 262;
        const bool playing = link_bool(app, "playing", false);
        auto add_switch = [&](int sx, Action action, const char* field) {
            const bool avail = link_has(app, field);
            add_btn(sx, cl.top + 12, 42, 24, L"", ButtonStyle::Secondary, action, avail);
            CtrlBtn& nb = cl.btns.back();
            nb.is_switch = true;
            nb.switch_on = avail && link_bool(app, field, false);
        };
        const int half_w = (right - x0 - 8) / 2;
        add_switch(x0 + half_w - 42, Action::MusToggleLogVolume, "log_volume");
        add_switch(right - 42, Action::MusToggleReplayGain, "replaygain_enabled");
        // Centered transport group: prev / play-pause / next.
        const int tw = 38 + 6 + 46 + 6 + 38;
        int bx = x0 + (right - x0 - tw) / 2;
        const int by = cl.top + 120;
        add_btn(bx, by, 38, 40, L"", ButtonStyle::Secondary, Action::MusPrev, true, kGlyphPrev);
        bx += 44;
        add_btn(bx, by, 46, 40, L"", ButtonStyle::Primary, Action::MusPlayPause, true,
                playing ? kGlyphPause : kGlyphPlay);
        bx += 52;
        add_btn(bx, by, 38, 40, L"", ButtonStyle::Secondary, Action::MusNext, true, kGlyphNext);
        const int vol = std::max(0, std::min(100, link_int(app, "volume", 0)));
        CtrlSlider vs;
        vs.id = 2;
        vs.r = RECT{ x0 + 28, cl.top + 174, right - 52, cl.top + 194 };
        vs.value = vol;
        vs.max_value = 100;
        vs.enabled = true;
        vs.label = L"Volume";
        vs.value_text = std::to_wstring(vol) + L"%";
        cl.sliders.push_back(vs);
        const std::wstring open_label = L"Open " + std::wstring(core::app_at(app).name);
        add_btn(x0, cl.top + 206, right - x0, 38, open_label.c_str(), ButtonStyle::Secondary,
                Action::OpenApp, true, kGlyphOpen);
        cl.btns.back().is_row = true;
        break;
    }
    case core::AppId::Cleaner: {
        // Replica of the Cleaner tray flyout: PC boost card (memory usage,
        // temporary files), Boost button, Analyze now row, Open row last.
        cl.h = 302;
        auto add_row = [&](int ry, int rh, const wchar_t* label, const wchar_t* glyph, Action action, bool enabled) {
            add_btn(x0, ry, right - x0, rh, label, ButtonStyle::Secondary, action, enabled, glyph);
            cl.btns.back().is_row = true;
        };
        const bool busy_now = link_bool(app, "busy", false);
        const int by = cl.top + 160;
        if (confirm_cleaner_boost_) {
            const int yes_w = 62, no_w = 62;
            const int gx = right - yes_w - 8 - no_w;
            add_btn(x0, by, gx - 8 - x0, 36, L"Are you sure?", ButtonStyle::Secondary, Action::None, false);
            add_btn(gx, by, yes_w, 36, L"Yes", ButtonStyle::Primary, Action::CleanerBoostYes, true);
            add_btn(gx + yes_w + 8, by, no_w, 36, L"No", ButtonStyle::Secondary, Action::CleanerBoostNo, true);
        } else {
            add_btn(x0, by, right - x0, 36, L"Boost", ButtonStyle::Primary, Action::CleanerBoost, !busy_now);
        }
        add_row(cl.top + 204, 34, L"Analyze now", kGlyphSearch, Action::CleanerAnalyze, !busy_now);
        const std::wstring open_label = L"Open " + std::wstring(core::app_at(app).name);
        add_row(cl.top + 246, 38, open_label.c_str(), kGlyphOpen, Action::OpenApp, true);
        break;
    }
    case core::AppId::TaskMgr: {
        // Read-only replica of LightTaskMgr's LightLink summary: CPU and
        // memory usage, top process, process count and up time, Open row
        // last. LightTaskMgr publishes state only (no commands), so no
        // mutating controls are offered here.
        cl.h = 244;
        const std::wstring open_label = L"Open " + std::wstring(core::app_at(app).name);
        add_btn(x0, cl.top + 194, right - x0, 38, open_label.c_str(), ButtonStyle::Secondary,
                Action::OpenApp, true, kGlyphOpen);
        cl.btns.back().is_row = true;
        break;
    }
    case core::AppId::Explorer: {
        // Read-only replica of LightExplorer's LightLink state: folder name,
        // items, selected count and view, Open row last. LightExplorer
        // publishes state only (no commands), so no mutating controls here.
        cl.h = 244;
        const std::wstring open_label = L"Open " + std::wstring(core::app_at(app).name);
        add_btn(x0, cl.top + 194, right - x0, 38, open_label.c_str(), ButtonStyle::Secondary,
                Action::OpenApp, true, kGlyphOpen);
        cl.btns.back().is_row = true;
        break;
    }
    default:
        cl.visible = false;
        break;
    }
    return cl;
}

MainWindow::AppLayout MainWindow::compute_app_layout(int app) const
{
    AppLayout lay;
    const CtrlLayout cl = compute_controls(app);
    if (cl.visible) {
        // Two columns: panel replica on the left, info rows on the right
        // starting at the same top as the panel card.
        lay.controls_top = cl.top;
        lay.controls_h = cl.h;
        lay.rows_top = cl.top;
        lay.about_top = -1;
    } else {
        lay.rows_top = 100;
        lay.about_top = -1;
    }
    return lay;
}

int MainWindow::slider_display_value(const CtrlSlider& slider) const
{
    if (drag_slider_ == slider.id)
        return drag_value_;
    if (pending_slider_id_ == slider.id && pending_slider_app_ == page_app_ &&
        GetTickCount64() < pending_slider_until_ && pending_slider_value_ != slider.value)
        return pending_slider_value_;
    return slider.value;
}

int MainWindow::slider_value_from_x(int id, int lx) const
{
    if (id < 0 || id >= kSliderCount || !slider_active_[id])
        return 0;
    const RECT& r = slider_rect_[id];
    const int maxv = slider_max_[id];
    if (maxv <= 0 || r.right <= r.left)
        return 0;
    double t = static_cast<double>(lx - r.left) / static_cast<double>(r.right - r.left);
    t = std::max(0.0, std::min(1.0, t));
    return static_cast<int>(std::llround(t * maxv));
}

void MainWindow::begin_slider_drag(int id, int lx)
{
    if (id < 0 || id >= kSliderCount || !slider_active_[id])
        return;
    drag_slider_ = id;
    drag_value_ = slider_value_from_x(id, lx);
    pending_slider_id_ = -1;
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::finish_slider_drag()
{
    if (drag_slider_ < 0)
        return;
    const int id = drag_slider_;
    const int value = drag_value_;
    drag_slider_ = -1;
    const int app = page_app_;
    if (id == 0)
        send_link_command_int(app, "brightness_set", value);
    else if (id == 1)
        send_link_command_int(app, "contrast_set", value);
    else if (id == 2)
        send_link_command_int(app, "volume_set", value);
    else if (id == 3)
        send_link_command_int(app, "seek", value);
    else if (id == 4)
        send_link_command_int(app, "preamp_set", value - 3000);
    else if (id == 5)
        send_link_command_int(app, "bass_gain_set", value - 2000);
    else if (id == 6)
        send_link_command_int(app, "bass_freq_set", value + 20);
    // Hold the chosen value in the UI until the app applies it and the fresh
    // LightLink state comes back (bounded by a short timeout).
    pending_slider_app_ = app;
    pending_slider_id_ = id;
    pending_slider_value_ = value;
    pending_slider_until_ = GetTickCount64() + 2500;
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::clear_slider_state()
{
    drag_slider_ = -1;
    drag_value_ = 0;
    pending_slider_app_ = -1;
    pending_slider_id_ = -1;
    pending_slider_value_ = 0;
    pending_slider_until_ = 0;
}

// ------------------------------------------------------------- release check --

void MainWindow::start_check(bool force, bool allow_network)
{
    if (checking_)
        return;
    checking_ = true;
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
    const HWND hwnd = hwnd_;
    std::thread([hwnd, force, allow_network]() { check_worker(hwnd, force, allow_network); }).detach();
}

void MainWindow::check_worker(HWND hwnd, bool force, bool allow_network)
{
    const int count = core::app_count();
    // Index kAppCount is the LightSuite hub itself (repo "LightSuite").
    for (int i = 0; i <= count; ++i) {
        const bool hub = i == count;
        const std::wstring repo = hub ? L"LightSuite" : std::wstring(core::app_at(i).repo);
        std::string raw;
        bool got = false;
        if (!force && platform::read_release_cache(repo, 6 * 3600, raw))
            got = !raw.empty();
        // DEV: never hit the network for release metadata (http also refuses).
        if (!got && allow_network && platform::suite_can_mutate()) {
            const std::wstring url = std::wstring(L"https://api.github.com/repos/LightSuite/") + repo +
                                     L"/releases/latest";
            std::string body;
            std::wstring err;
            if (platform::http_get_text(url, body, err)) {
                raw = body;
                platform::write_release_cache(repo, body);
                got = true;
            }
        }
        if (!got && force && platform::read_release_cache(repo, 0, raw))
            got = !raw.empty();

        auto* result = new CheckResult();
        result->index = i;
        if (got) {
            result->release = core::parse_release_json(raw);
            result->ok = result->release.valid;
            if (!result->ok)
                result->error = L"Invalid release data.";
        } else {
            result->error = L"Release information unavailable.";
        }
        if (!PostMessageW(hwnd, WM_APP_RELEASE, 0, reinterpret_cast<LPARAM>(result)))
            delete result;
    }
    PostMessageW(hwnd, WM_APP_CHECK_DONE, 0, 0);
}

void MainWindow::on_release_result(CheckResult* result)
{
    if (!result)
        return;
    const int idx = result->index;
    if (idx >= 0 && idx < kAppCount) {
        AppState& st = apps_[idx];
        st.release = result->release;
        st.release_ok = result->ok && result->release.valid;
        st.release_error = !st.release_ok;
        st.release_message = result->error;
        st.update_available = false;
        recompute_update_flags();
    } else if (idx == kAppCount) {
        suite_release_ = result->release;
        suite_release_ok_ = result->ok && result->release.valid;
        suite_release_error_ = !suite_release_ok_;
        suite_release_message_ = result->error;
        suite_checked_ = true;
        if (suite_release_ok_)
            suite_install_error_.clear();
    }
    delete result;
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
    }
    update_tray_tip();
}

void MainWindow::on_check_done()
{
    checking_ = false;
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
    }
    update_tray_tip();
}

// -------------------------------------------------------------------- jobs ---

void MainWindow::start_install_queue(std::vector<int> queue, bool updating)
{
    if (busy())
        return;
    std::vector<int> plan;
    for (int idx : queue) {
        if (idx < 0 || idx >= kAppCount)
            continue;
        const AppState& st = apps_[idx];
        if (!release_ready(st))
            continue;
        if (updating) {
            if (!st.update_available)
                continue;
        } else {
            if (st.installed.installed)
                continue;
        }
        plan.push_back(idx);
    }
    if (plan.empty()) {
        set_notice(L"Nothing to install right now. Check for updates and try again.", true);
        return;
    }
    batch_active_ = true;
    batch_updating_ = updating;
    batch_total_ = static_cast<int>(plan.size());
    batch_done_ = 0;
    job_queue_ = std::move(plan);
    notice_visible_ = false;
    clear_notice();
    rebuild_hot();
    start_next_queued();
}

void MainWindow::start_next_queued()
{
    while (true) {
        if (job_queue_.empty()) {
            finish_batch();
            return;
        }
        const int idx = job_queue_.front();
        job_queue_.erase(job_queue_.begin());
        AppState& st = apps_[idx];
        const bool still = batch_updating_ ? st.update_available : !st.installed.installed;
        if (!still || !release_ready(st))
            continue;
        start_install_job(idx, batch_updating_);
        return;
    }
}

void MainWindow::finish_batch()
{
    const bool was_updating = batch_updating_;
    const int done = batch_done_;
    batch_active_ = false;
    batch_updating_ = false;
    batch_total_ = 0;
    batch_done_ = 0;
    job_queue_.clear();
    if (done > 0) {
        if (was_updating)
            set_notice(std::to_wstring(done) + (done == 1 ? L" app updated." : L" apps updated."), false);
        else
            set_notice(std::to_wstring(done) + (done == 1 ? L" app installed." : L" apps installed."), false);
    }
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        show_quick_panel();
    }
}

void MainWindow::start_install_job(int app, bool updating)
{
    if (job_active_)
        return;
    const core::AppInfo info = core::app_info(static_cast<core::AppId>(app));
    const core::ReleaseAsset* asset = core::pick_install_asset(apps_[app].release);
    if (!asset) {
        batch_active_ = false;
        job_queue_.clear();
        set_notice(L"Release information is unavailable.", true);
        return;
    }
    const core::ReleaseAsset asset_copy = *asset;

    job_active_ = true;
    job_type_ = JobType::Install;
    job_index_ = app;
    job_was_update_ = updating;
    job_percent_ = -1;
    job_status_ = L"Preparing download\u2026";
    job_cancel_.store(false);
    {
        std::lock_guard<std::mutex> lock(job_mutex_);
        shared_status_ = job_status_;
        shared_percent_ = -1;
        shared_outcome_ = JobOutcome{};
    }
    clear_notice();
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        show_quick_panel();
    }

    job_thread_ = std::thread([this, info, asset_copy]() {
        platform::JobCallbacks cb;
        cb.progress = [this](const std::wstring& status, int percent) {
            {
                std::lock_guard<std::mutex> lock(job_mutex_);
                shared_status_ = status;
                shared_percent_ = percent;
            }
            if (hwnd_)
                PostMessageW(hwnd_, WM_APP_JOB_UPDATE, 0, 0);
        };
        cb.canceled = [this]() { return job_cancel_.load(); };
        const platform::JobResult r = platform::install_release(info, asset_copy, cb);
        {
            std::lock_guard<std::mutex> lock(job_mutex_);
            shared_outcome_.ok = r.ok;
            shared_outcome_.canceled = r.canceled;
            shared_outcome_.message = r.message;
            shared_outcome_.index = static_cast<int>(info.id);
            shared_outcome_.type = JobType::Install;
        }
        if (hwnd_)
            PostMessageW(hwnd_, WM_APP_JOB_DONE, 0, 0);
    });
}

void MainWindow::start_uninstall_job(int app)
{
    if (busy())
        return;
    const core::AppInfo info = core::app_info(static_cast<core::AppId>(app));
    const platform::InstalledInfo inst = apps_[app].installed;
    job_active_ = true;
    job_type_ = JobType::Uninstall;
    job_index_ = app;
    job_was_update_ = false;
    job_percent_ = -1;
    job_status_ = L"Uninstalling " + std::wstring(info.name) + L"\u2026";
    job_cancel_.store(false);
    {
        std::lock_guard<std::mutex> lock(job_mutex_);
        shared_status_ = job_status_;
        shared_percent_ = -1;
        shared_outcome_ = JobOutcome{};
    }
    clear_notice();
    rebuild_hot();
    InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        show_quick_panel();
    }

    job_thread_ = std::thread([this, info, inst]() {
        platform::JobCallbacks cb;
        cb.progress = [this](const std::wstring& status, int percent) {
            {
                std::lock_guard<std::mutex> lock(job_mutex_);
                shared_status_ = status;
                shared_percent_ = percent;
            }
            if (hwnd_)
                PostMessageW(hwnd_, WM_APP_JOB_UPDATE, 0, 0);
        };
        cb.canceled = []() { return false; };
        const platform::JobResult r = platform::uninstall_app(info, inst, cb);
        {
            std::lock_guard<std::mutex> lock(job_mutex_);
            shared_outcome_.ok = r.ok;
            shared_outcome_.canceled = r.canceled;
            shared_outcome_.message = r.message;
            shared_outcome_.index = static_cast<int>(info.id);
            shared_outcome_.type = JobType::Uninstall;
        }
        if (hwnd_)
            PostMessageW(hwnd_, WM_APP_JOB_DONE, 0, 0);
    });
}

void MainWindow::activate_suite_update()
{
    if (platform::suite_dev_mode()) {
        set_notice(L"DEV build: updates are disabled.", true);
        return;
    }
    if (busy() || checking_)
        return;
    if (suite_update_available() && suite_update_ready()) {
        start_self_update_job();
        return;
    }
    start_check(true, true);
}

void MainWindow::start_self_update_job()
{
    if (busy())
        return;
    if (platform::suite_dev_mode()) {
        set_notice(L"DEV build: updates are disabled.", true);
        return;
    }
    if (!suite_update_available()) {
        start_check(true, true);
        return;
    }
    const core::ReleaseAsset* asset = core::pick_install_asset(suite_release_);
    if (!asset) {
        set_notice(L"Release information is unavailable.", true);
        return;
    }
    const core::ReleaseAsset asset_copy = *asset;
    job_active_ = true;
    job_type_ = JobType::SelfUpdate;
    job_index_ = kAppCount;
    job_was_update_ = true;
    job_percent_ = -1;
    job_status_ = L"Preparing update\u2026";
    job_cancel_.store(false);
    {
        std::lock_guard<std::mutex> lock(job_mutex_);
        shared_status_ = job_status_;
        shared_percent_ = -1;
        shared_outcome_ = JobOutcome{};
    }
    suite_install_error_.clear();
    clear_notice();
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        show_quick_panel();
    }
    job_thread_ = std::thread([this, asset_copy]() {
        platform::JobCallbacks cb;
        cb.progress = [this](const std::wstring& status, int percent) {
            {
                std::lock_guard<std::mutex> lock(job_mutex_);
                shared_status_ = status;
                shared_percent_ = percent;
            }
            if (hwnd_)
                PostMessageW(hwnd_, WM_APP_JOB_UPDATE, 0, 0);
        };
        cb.canceled = [this]() { return job_cancel_.load(); };
        const platform::JobResult r = platform::install_self_update(asset_copy, cb);
        {
            std::lock_guard<std::mutex> lock(job_mutex_);
            shared_outcome_.ok = r.ok;
            shared_outcome_.canceled = r.canceled;
            shared_outcome_.restart_self = r.restart_self;
            shared_outcome_.message = r.message;
            shared_outcome_.index = kAppCount;
            shared_outcome_.type = JobType::SelfUpdate;
        }
        if (hwnd_)
            PostMessageW(hwnd_, WM_APP_JOB_DONE, 0, 0);
    });
}

void MainWindow::on_job_update_message()
{
    {
        std::lock_guard<std::mutex> lock(job_mutex_);
        job_status_ = shared_status_;
        job_percent_ = shared_percent_;
    }
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

void MainWindow::on_job_done_message()
{
    if (job_thread_.joinable())
        job_thread_.join();
    JobOutcome outcome;
    {
        std::lock_guard<std::mutex> lock(job_mutex_);
        outcome = shared_outcome_;
    }
    const int idx = outcome.index;
    const bool was_update = job_was_update_;
    job_active_ = false;
    job_type_ = JobType::None;
    job_percent_ = -1;
    job_status_.clear();
    job_cancel_.store(false);
    confirm_uninstall_ = false;

    refresh_installed();

    if (outcome.type == JobType::SelfUpdate) {
        if (outcome.ok) {
            suite_install_error_.clear();
            set_notice(L"LightSuite update installed.", false);
            if (outcome.restart_self)
                PostMessageW(hwnd_, WM_APP_QUIT_REQUEST, 0, 0);
        } else {
            std::wstring message = outcome.canceled ? L"Update canceled." : outcome.message;
            if (message.empty())
                message = L"The update failed.";
            suite_install_error_ = message;
            set_notice(message, true);
        }
    } else if (outcome.ok) {
        if (outcome.type == JobType::Install) {
            if (idx >= 0 && idx < kAppCount) {
                const core::AppInfo& info = core::app_info(static_cast<core::AppId>(idx));
                std::wstring ver = apps_[idx].release_ok ? core::format_version(apps_[idx].release.version) : L"";
                if (batch_active_) {
                    batch_done_++;
                    if (!job_queue_.empty()) {
                        start_next_queued();
                    } else {
                        finish_batch();
                    }
                } else {
                    std::wstring text = std::wstring(info.name);
                    if (was_update) {
                        text += L" updated";
                        if (!ver.empty())
                            text += L" to v" + ver;
                    } else {
                        if (!ver.empty())
                            text += L" v" + ver;
                        text += L" installed";
                    }
                    text += L".";
                    set_notice(text, false);
                }
            }
        } else if (outcome.type == JobType::Uninstall) {
            batch_active_ = false;
            job_queue_.clear();
            if (idx >= 0 && idx < kAppCount) {
                const core::AppInfo& info = core::app_info(static_cast<core::AppId>(idx));
                set_notice(std::wstring(info.name) + L" was uninstalled.", false);
            }
        }
    } else {
        if (batch_active_ || outcome.type == JobType::Install) {
            batch_active_ = false;
            batch_updating_ = false;
            batch_total_ = 0;
            batch_done_ = 0;
            job_queue_.clear();
        }
        std::wstring message = outcome.canceled ? L"Download canceled." : outcome.message;
        if (message.empty())
            message = L"The operation failed.";
        set_notice(message, true);
    }

    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_) {
        quick_rebuild_hot();
        show_quick_panel();
    }
    update_tray_tip();
}

// ---------------------------------------------------------------- actions ----

void MainWindow::activate_app_primary(int app)
{
    if (app < 0 || app >= kAppCount)
        return;
    AppState& st = apps_[app];
    if (st.update_available) {
        start_install_queue({ app }, true);
    } else if (st.installed.installed) {
        const core::AppInfo& info = core::app_info(static_cast<core::AppId>(app));
        if (st.installed.running) {
            // Running (visible window or hidden in the tray): the card/header action closes it.
            if (platform::close_app(info)) {
                st.installed.running = false;
                st.window_visible = false;
                silent_running_[static_cast<size_t>(app)] = false;
                rebuild_hot();
                if (hwnd_)
                    InvalidateRect(hwnd_, nullptr, FALSE);
            } else {
                set_notice(std::wstring(L"Could not close ") + info.name + L".", true);
            }
        } else if (platform::launch_app(info, st.installed)) {
            st.installed.running = true;
            st.window_visible = true;
            silent_running_[static_cast<size_t>(app)] = false;
            rebuild_hot();
            if (hwnd_)
                InvalidateRect(hwnd_, nullptr, FALSE);
        } else {
            set_notice(std::wstring(L"Could not open ") + info.name + L".", true);
        }
    } else if (release_ready(st)) {
        start_install_queue({ app }, false);
    } else {
        set_notice(L"Release information is not available yet. Check for updates and try again.", true);
    }
}

void MainWindow::toggle_setting(bool startup)
{
    if (startup) {
        const bool want = !settings_.start_with_windows;
        if (!platform::set_autostart(want)) {
            set_notice(L"Could not update the Windows startup entry.", true);
            return;
        }
        settings_.start_with_windows = want;
        platform::save_settings(settings_);
    } else {
        settings_.check_updates_on_start = !settings_.check_updates_on_start;
        platform::save_settings(settings_);
    }
    rebuild_hot();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::toggle_shortcut(int which)
{
    const bool want = !platform::shortcut_enabled(which);
    if (!platform::set_shortcut(which, want)) {
        set_notice(want ? L"Could not create the shortcut." : L"Could not remove the shortcut.", true);
        return;
    }
    rebuild_hot();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::set_start_mode(core::StartMode mode)
{
    if (settings_.start_mode == mode)
        return;
    settings_.start_mode = mode;
    platform::save_settings(settings_);
    // Re-arm the auto-start and convert apps already running from a previous
    // mode, with the same loading splash as a startup sweep. Apps with a
    // per-app override convert to their override, not to this global mode.
    auto_silent_tried_.fill(false);
    startup_wait_.fill(false);
    minimize_phase_.fill(0);
    for (int i = 0; i < kAppCount; ++i)
        apply_mode_conversion(i);
    finish_mode_change();
}

void MainWindow::set_app_start_mode(int app, int override_mode)
{
    if (app < 0 || app >= kAppCount)
        return;
    if (settings_.app_start_mode[static_cast<size_t>(app)] == override_mode)
        return;
    settings_.app_start_mode[static_cast<size_t>(app)] = override_mode;
    platform::save_settings(settings_);
    auto_silent_tried_[static_cast<size_t>(app)] = false;
    startup_wait_[static_cast<size_t>(app)] = false;
    minimize_phase_[static_cast<size_t>(app)] = 0;
    apply_mode_conversion(app);
    finish_mode_change();
}

void MainWindow::apply_mode_conversion(int i)
{
    AppState& a = apps_[static_cast<size_t>(i)];
    if (!a.installed.installed || background_caps_[static_cast<size_t>(i)] == 0)
        return;
    const core::StartMode mode = core::effective_start_mode(settings_, static_cast<core::AppId>(i));
    if (mode == core::StartMode::Silent) {
        // Tray only, no taskbar: hide visible/iconic windows back into
        // the tray in place — no restart. Terminate + relaunch is only
        // the fallback when the window cannot be driven from here (e.g.
        // an elevated instance) and the exe supports a background
        // switch. Already tray-hidden/invisible apps are left untouched.
        if (a.installed.running && a.window_visible) {
            if (platform::app_hide_window(core::app_info(static_cast<core::AppId>(i)))) {
                silent_running_[static_cast<size_t>(i)] = true;
            } else if (background_caps_[static_cast<size_t>(i)] != 0 &&
                       platform::terminate_app(core::app_info(static_cast<core::AppId>(i)))) {
                a.installed.running = false;
                a.window_visible = false;
                a.link.linked = false;
                lightlink_state_clear(&a.link.state);
                silent_running_[static_cast<size_t>(i)] = false;
            }
        }
        if (!a.installed.running)
            startup_wait_[static_cast<size_t>(i)] = true;
    } else if (mode == core::StartMode::Minimized) {
        // Tray plus a taskbar button: the sweep iconifies every app in
        // place (visible windows minimize, tray windows surface only a
        // taskbar button) and closed apps are launched to the tray by
        // poll_links, then iconified the same way. Nothing is shown in
        // front and nothing is restarted.
        startup_wait_[static_cast<size_t>(i)] = true;
        minimize_phase_[static_cast<size_t>(i)] = 1;
    }
    // Off: leave the app exactly as it is.
}

void MainWindow::finish_mode_change()
{
    poll_links(); // launches closed apps per their effective mode
    bool any_wait = false;
    for (int i = 0; i < kAppCount; ++i)
        any_wait = any_wait || startup_wait_[static_cast<size_t>(i)];
    const bool main_open = !start_minimized_ && hwnd_ && IsWindowVisible(hwnd_);
    if (any_wait && main_open)
        show_startup_splash();
    else
        startup_wait_.fill(false);
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

void MainWindow::activate(const Hot& hot)
{
    if (busy() && hot.action != Action::CancelJob && hot.action != Action::NavHome && hot.action != Action::NavApp &&
        hot.action != Action::NavSettings) {
        // While a job is active only navigation and cancel are accepted; hots
        // for other actions are not registered anyway.
    }
    switch (hot.action) {
    case Action::NavHome:
        page_ = Page::Home;
        confirm_uninstall_ = false;
        confirm_mon_reset_ = false;
        confirm_apm_reset_ = false;
        confirm_apo_discard_ = false;
        confirm_cleaner_boost_ = false;
        hover_ = Key{};
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::NavApp:
    case Action::CardOpen:
        if (hot.arg >= 0 && hot.arg < kAppCount) {
            page_ = Page::App;
            page_app_ = hot.arg;
            link_force_read_[static_cast<size_t>(hot.arg)] = true;
            link_next_read_tick_[static_cast<size_t>(hot.arg)] = 0;
            confirm_uninstall_ = false;
            confirm_mon_reset_ = false;
            confirm_apm_reset_ = false;
            confirm_apo_discard_ = false;
            confirm_cleaner_boost_ = false;
            hover_ = Key{};
            pressed_ = Key{};
            clear_slider_state();
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        break;
    case Action::NavSettings:
        page_ = Page::Settings;
        confirm_uninstall_ = false;
        confirm_mon_reset_ = false;
        confirm_apm_reset_ = false;
        confirm_apo_discard_ = false;
        confirm_cleaner_boost_ = false;
        hover_ = Key{};
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::HeroPrimary: {
        if (busy())
            break;
        const int updates = update_count();
        const int missing = missing_count();
        if (updates > 0) {
            std::vector<int> queue;
            for (int i = 0; i < kAppCount; ++i) {
                if (apps_[i].update_available)
                    queue.push_back(i);
            }
            start_install_queue(queue, true);
        } else if (missing > 0) {
            if (missing_ready() && !checking_) {
                std::vector<int> queue;
                for (int i = 0; i < kAppCount; ++i) {
                    if (!apps_[i].installed.installed)
                        queue.push_back(i);
                }
                start_install_queue(queue, false);
            } else if (!checking_) {
                start_check(true, true);
            }
        } else if (suite_update_available() && suite_update_ready()) {
            start_self_update_job();
        } else if (!checking_) {
            start_check(true, true);
        }
        break;
    }
    case Action::CheckUpdates:
        if (!checking_ && !busy())
            start_check(true, true);
        break;
    case Action::SuiteUpdateAction:
        activate_suite_update();
        break;
    case Action::CardAction:
        activate_app_primary(hot.arg);
        break;
    case Action::OpenApp:
        if (hot.arg >= 0 && hot.arg < kAppCount && apps_[hot.arg].installed.installed) {
            AppState& st = apps_[hot.arg];
            if (platform::launch_app(core::app_info(static_cast<core::AppId>(hot.arg)), st.installed)) {
                silent_running_[static_cast<size_t>(hot.arg)] = false;
                st.installed.running = true;
                st.window_visible = true;
                rebuild_hot();
                if (hwnd_)
                    InvalidateRect(hwnd_, nullptr, FALSE);
            } else {
                set_notice(L"Could not open the application.", true);
            }
        }
        break;
    case Action::CloseApp:
        if (hot.arg >= 0 && hot.arg < kAppCount && apps_[hot.arg].installed.installed) {
            AppState& st = apps_[hot.arg];
            if (platform::close_app(core::app_info(static_cast<core::AppId>(hot.arg)))) {
                st.installed.running = false;
                st.window_visible = false;
                silent_running_[static_cast<size_t>(hot.arg)] = false;
                rebuild_hot();
                if (hwnd_)
                    InvalidateRect(hwnd_, nullptr, FALSE);
            } else {
                set_notice(L"Could not close the application.", true);
            }
        }
        break;
    case Action::InstallApp:
        start_install_queue({ hot.arg }, false);
        break;
    case Action::UpdateApp:
        start_install_queue({ hot.arg }, true);
        break;
    case Action::OpenFolder:
        if (hot.arg >= 0 && hot.arg < kAppCount) {
            const std::wstring& dir = apps_[hot.arg].installed.install_dir;
            if (!dir.empty() && !platform::shell_open(dir))
                set_notice(L"Could not open the install folder.", true);
        }
        break;
    case Action::OpenRelease:
        if (hot.arg >= 0 && hot.arg < kAppCount) {
            const core::AppInfo& info = core::app_info(static_cast<core::AppId>(hot.arg));
            platform::shell_open_url(std::wstring(L"https://github.com/LightSuite/") + info.repo + L"/releases/latest");
        }
        break;
    case Action::AskUninstall:
        confirm_uninstall_ = true;
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::CancelUninstall:
        confirm_uninstall_ = false;
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::ConfirmUninstall:
        start_uninstall_job(hot.arg);
        break;
    case Action::CancelJob:
        job_cancel_.store(true);
        break;
    case Action::ToggleStartup:
        toggle_setting(true);
        break;
    case Action::ToggleStartupChecks:
        toggle_setting(false);
        break;
    case Action::ToggleDesktopShortcut:
        toggle_shortcut(0);
        break;
    case Action::ToggleStartMenuShortcut:
        toggle_shortcut(1);
        break;
    case Action::SetStartMode:
        set_start_mode(static_cast<core::StartMode>(std::max(0, std::min(2, hot.arg))));
        break;
    case Action::SetAppStartMode: {
        // arg encodes app * 4 + choice (0=Auto, 1=Silent, 2=Minimized, 3=Off).
        const int app = hot.arg / 4;
        const int choice = hot.arg % 4;
        set_app_start_mode(app, choice == 0 ? -1 : choice - 1);
        break;
    }
    case Action::OpenDataFolder:
        platform::shell_open(platform::suite_data_dir());
        break;
    case Action::OpenRepo:
        platform::shell_open_url(kAboutRepoUrl);
        break;
    case Action::PanelOpenMain:
        break;
    case Action::Slider:
        break;
    case Action::ApoPresetPrev:
        send_link_command(hot.arg, "preset_prev");
        break;
    case Action::ApoPresetNext:
        send_link_command(hot.arg, "preset_next");
        break;
    case Action::ApoToggleEq:
        send_link_command(hot.arg, "toggle_eq");
        break;
    case Action::ApoToggleAutoClip:
        send_link_command(hot.arg, "toggle_auto_clip");
        break;
    case Action::ApoRecord:
        send_link_command(hot.arg, "record_toggle");
        break;
    case Action::ApoRecordPause:
        send_link_command(hot.arg, "record_pause_toggle");
        break;
    case Action::ApoDiscard:
        if (link_bool(hot.arg, "dirty", false)) {
            confirm_apo_discard_ = true;
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        break;
    case Action::ApoDiscardYes:
        confirm_apo_discard_ = false;
        send_link_command(hot.arg, "discard_changes");
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::ApoDiscardNo:
        confirm_apo_discard_ = false;
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::ApoRefresh:
        send_link_command(hot.arg, "refresh");
        break;
    case Action::ApmRefresh:
        send_link_command(hot.arg, "refresh");
        break;
    case Action::ApmRunAdmin:
        send_link_command(hot.arg, "run_admin");
        break;
    case Action::ApmInstallSensor:
        send_link_command(hot.arg, "install_sensor");
        break;
    case Action::ApmOverlay:
        send_link_command(hot.arg, "toggle_overlay");
        break;
    case Action::ApmEndSession:
        if (link_bool(hot.arg, "session", false)) {
            confirm_apm_reset_ = true;
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        break;
    case Action::ApmResetYes:
        confirm_apm_reset_ = false;
        send_link_command(hot.arg, "end_session");
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::ApmResetNo:
        confirm_apm_reset_ = false;
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::MonReset:
        confirm_mon_reset_ = true;
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::MonResetYes:
        confirm_mon_reset_ = false;
        send_link_command_int(hot.arg, "brightness_set", 50);
        send_link_command_int(hot.arg, "contrast_set", 50);
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::MonResetNo:
        confirm_mon_reset_ = false;
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::MonRefresh:
        send_link_command(hot.arg, "refresh");
        break;
    case Action::MusPrev:
        send_link_command(hot.arg, "prev");
        break;
    case Action::MusPlayPause:
        send_link_command(hot.arg, "play_pause");
        break;
    case Action::MusNext:
        send_link_command(hot.arg, "next");
        break;
    case Action::MusToggleLogVolume:
        send_link_command(hot.arg, "toggle_log_volume");
        break;
    case Action::MusToggleReplayGain:
        send_link_command(hot.arg, "toggle_replaygain");
        break;
    case Action::CleanerAnalyze:
        send_link_command(hot.arg, "analyze");
        break;
    case Action::CleanerBoost:
        if (!link_bool(hot.arg, "busy", false)) {
            confirm_cleaner_boost_ = true;
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        break;
    case Action::CleanerBoostYes:
        confirm_cleaner_boost_ = false;
        send_link_command(hot.arg, "boost");
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    case Action::CleanerBoostNo:
        confirm_cleaner_boost_ = false;
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    default:
        break;
    }
}

// ------------------------------------------------------------------ layout ---

int MainWindow::text_w(const UiFont& font, const std::wstring& value) const
{
    const SIZE sz = text_measure(font, value);
    return MulDiv(sz.cx, 96, dpi_);
}

void MainWindow::txt(Canvas& c, const UiFont& font, const std::wstring& value, int l, int t, int r, int b,
                     UINT flags, COLORREF color) const
{
    RECT rc{ S(l), S(t), S(r), S(b) };
    c.text(font, value, rc, flags, color);
}

void MainWindow::pill(Canvas& c, int l, int t, int r, int b, int radius, COLORREF fill, COLORREF edge) const
{
    if (edge == kNoEdge)
        c.round_fill(S(l), S(t), S(r), S(b), S(radius), fill);
    else
        c.boxed(S(l), S(t), S(r), S(b), S(radius), fill, edge);
}

void MainWindow::draw_status_dot(Canvas& c, int l, int cy, COLORREF color) const
{
    c.fill_circle(S(l + 4), S(cy), std::max(1, S(3)), color);
}

void MainWindow::draw_glyph_tile(Canvas& c, int l, int t, const wchar_t* glyph) const
{
    pill(c, l, t, l + 34, t + 34, 9, style_chip_bg(theme_), kNoEdge);
    txt(c, fonts_.icons, glyph, l, t, l + 34, t + 34, DT_CENTER, theme_.accent);
}

int MainWindow::draw_button(Canvas& c, int l, int t, int w, int h, const std::wstring& label, ButtonStyle style,
                            Key key, bool disabled, const UiFont* label_font) const
{
    const bool hover = !disabled && hover_ == key && key.valid();
    const bool pressed = !disabled && pressed_ == key && key.valid();
    COLORREF fill = theme_.control;
    COLORREF edge = theme_.border;
    COLORREF text = theme_.text;

    switch (style) {
    case ButtonStyle::Primary:
        if (disabled) {
            fill = blend_color(theme_.accent, theme_.card, 0.68);
            edge = fill;
            text = blend_color(theme_.on_accent, fill, 0.45);
        } else {
            fill = pressed ? style_accent_pressed(theme_) : (hover ? style_accent_hover(theme_) : theme_.accent);
            edge = fill;
            text = theme_.on_accent;
        }
        break;
    case ButtonStyle::Secondary:
        if (disabled) {
            fill = blend_color(theme_.control, theme_.bg, 0.35);
            edge = blend_color(theme_.border, theme_.bg, 0.4);
            text = blend_color(theme_.text2, theme_.bg, 0.4);
        } else {
            fill = pressed ? blend_color(theme_.control, theme_.text, theme_.dark ? 0.14 : 0.09)
                           : (hover ? blend_color(theme_.control, theme_.text, theme_.dark ? 0.08 : 0.05)
                                    : theme_.control);
            edge = theme_.border;
            text = theme_.text;
        }
        break;
    case ButtonStyle::Danger:
        if (disabled) {
            fill = blend_color(theme_.control, theme_.bg, 0.35);
            edge = blend_color(theme_.border, theme_.bg, 0.4);
            text = blend_color(theme_.bad, theme_.bg, 0.5);
        } else {
            fill = pressed ? blend_color(theme_.control, theme_.bad, 0.18)
                           : (hover ? blend_color(theme_.control, theme_.bad, 0.11) : theme_.control);
            edge = hover ? blend_color(theme_.border, theme_.bad, 0.45) : theme_.border;
            text = theme_.bad;
        }
        break;
    case ButtonStyle::DangerSolid:
        fill = pressed ? blend_color(theme_.bad, theme_.text, 0.2)
                       : (hover ? blend_color(theme_.bad, theme_.text, 0.1) : theme_.bad);
        edge = fill;
        text = on_color(theme_.bad);
        break;
    }
    pill(c, l, t, l + w, t + h, 8, fill, edge);
    txt(c, label_font ? *label_font : fonts_.button, label, l + 6, t, l + w - 6, t + h,
        DT_CENTER | DT_END_ELLIPSIS, text);
    return w;
}

void MainWindow::add_hot(int l, int t, int r, int b, Action action, int arg)
{
    Hot h;
    h.r = RECT{ l, t, r, b };
    h.action = action;
    h.arg = arg;
    hots_.push_back(h);
}

MainWindow::Key MainWindow::find_hot(int x, int y) const
{
    const int lx = MulDiv(x, 96, dpi_);
    const int ly = MulDiv(y, 96, dpi_);
    for (auto it = hots_.rbegin(); it != hots_.rend(); ++it) {
        if (lx >= it->r.left && lx < it->r.right && ly >= it->r.top && ly < it->r.bottom)
            return Key{ it->action, it->arg };
    }
    return Key{};
}

void MainWindow::invalidate_key_rect(const Key& key)
{
    if (!key.valid() || !hwnd_)
        return;
    // A key can match several hots (e.g. OpenApp in the header and in the
    // replica panel row): invalidate every match, not just the first.
    bool found = false;
    for (auto it = hots_.rbegin(); it != hots_.rend(); ++it) {
        if (it->action == key.action && it->arg == key.arg) {
            RECT pr{ S(it->r.left), S(it->r.top), S(it->r.right), S(it->r.bottom) };
            if (it->action == Action::Slider) {
                // The active thumb ring (radius 8 + 3, see paint_slider) is
                // painted outside the hot rect; cover it on hover in/out.
                pr.left -= S(7);
                pr.right += S(7);
                pr.top -= S(3);
                pr.bottom += S(3);
            }
            InvalidateRect(hwnd_, &pr, FALSE);
            found = true;
        }
    }
    if (!found)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::invalidate_quick_key_rect(const Key& key)
{
    if (!key.valid() || !quick_hwnd_)
        return;
    bool found = false;
    for (auto it = quick_hots_.rbegin(); it != quick_hots_.rend(); ++it) {
        if (it->action == key.action && it->arg == key.arg) {
            RECT pr{ S(it->r.left), S(it->r.top), S(it->r.right), S(it->r.bottom) };
            InvalidateRect(quick_hwnd_, &pr, FALSE);
            found = true;
        }
    }
    if (!found)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

void MainWindow::rebuild_hot()
{
    hots_.clear();
    for (int i = 0; i < kSliderCount; ++i) {
        slider_active_[i] = false;
        slider_max_[i] = 0;
        slider_rect_[i] = RECT{};
    }
    add_hot(6, 64, 78, 118, Action::NavHome, 0);
    for (int i = 0; i < kAppCount; ++i) {
        const int y = kSidebarAppTop + i * kSidebarItemStep;
        add_hot(6, y, 78, y + kSidebarItemH, Action::NavApp, i);
    }
    add_hot(6, kSidebarSettingsTop, 78, kSidebarSettingsBottom, Action::NavSettings, 0);

    if (page_ == Page::Home) {
        int pl = 0, pt = 0, pw = 0, ph = 0, sl = 0, st = 0, sw = 0, sh = 0;
        bool p_en = false, has_s = false, s_en = false;
        std::wstring label;
        hero_rects(pl, pt, pw, ph, p_en, has_s, sl, st, sw, sh, s_en, label);
        if (p_en)
            add_hot(pl, pt, pl + pw, pt + ph, Action::HeroPrimary, 0);
        if (has_s && s_en)
            add_hot(sl, st, sl + sw, st + sh, Action::CheckUpdates, 0);

        const int grid_top = kHomeGridTop;
        const int card_w = kHomeCardW;
        for (int i = 0; i < kAppCount; ++i) {
            const int col = i % 2;
            const int row = i / 2;
            const int x = kContentX + col * (card_w + 12);
            const int y = grid_top + row * kHomeCardStep;
            add_hot(x, y, x + card_w, y + kHomeCardH, Action::CardOpen, i);
            if (card_action_enabled(i)) {
                const int bl = x + card_w - 16 - 82;
                add_hot(bl, y + 12, bl + 82, y + 42, Action::CardAction, i);
            }
        }
    } else if (page_ == Page::App) {
        const int app = page_app_;
        const AppState& st = apps_[app];
        const AppLayout lay = compute_app_layout(app);
        const CtrlLayout cl = compute_controls(app);
        cached_controls_ = cl;
        cached_controls_app_ = app;
        if (cl.visible) {
            for (const auto& b : cl.btns) {
                if (b.enabled)
                    add_hot(static_cast<int>(b.r.left), static_cast<int>(b.r.top), static_cast<int>(b.r.right),
                            static_cast<int>(b.r.bottom), b.action, app);
            }
            for (const auto& s : cl.sliders) {
                if (!s.enabled || s.id < 0 || s.id >= kSliderCount)
                    continue;
                slider_rect_[s.id] = s.r;
                slider_max_[s.id] = s.max_value;
                slider_active_[s.id] = true;
                add_hot(static_cast<int>(s.r.left) - 4, static_cast<int>(s.r.top) + 2, static_cast<int>(s.r.right) + 4,
                        static_cast<int>(s.r.bottom) - 2, Action::Slider, s.id);
            }
        }
        int y = lay.rows_top;
        // Header action button (big Open/Close/Install at the top right)
        {
            const bool installed = st.installed.installed;
            const bool enabled = installed || (release_ready(st) && !busy());
            if (enabled) {
                const bool running = installed && st.installed.running;
                const std::wstring label = running ? L"Close" : (installed ? L"Open" : L"Install");
                const int bw = std::max(104, text_w(fonts_.button, label) + 44);
                const int bl = kContentX + kContentW - bw;
                const Action action = running ? Action::CloseApp : (installed ? Action::OpenApp : Action::InstallApp);
                add_hot(bl, 20, bl + bw, 58, action, app);
            }
        }
        y += 72;
        // Updates row
        {
            const RowBtn rb = row_update_button(app);
            if (rb.visible && rb.enabled) {
                const int bw = std::max(76, text_w(fonts_.button, rb.label) + 34);
                const int bl = kContentX + kContentW - 16 - bw;
                add_hot(bl, y + 17, bl + bw, y + 47, rb.action, app);
            }
        }
        y += 72;
        if (st.installed.installed && !st.installed.install_dir.empty()) {
            const std::wstring label = L"Open folder";
            const int bw = std::max(76, text_w(fonts_.button, label) + 34);
            const int bl = kContentX + kContentW - 16 - bw;
            add_hot(bl, y + 17, bl + bw, y + 47, Action::OpenFolder, app);
            y += 72;
        }
        if (st.installed.installed) {
            const int rowR = kContentX + kContentW - 16;
            if (confirm_uninstall_) {
                if (!busy()) {
                    const std::wstring confirm = L"Uninstall";
                    const std::wstring cancel = L"Cancel";
                    const int cw = std::max(70, text_w(fonts_.button, confirm) + 34);
                    const int cw2 = std::max(66, text_w(fonts_.button, cancel) + 30);
                    const int cl = rowR - cw;
                    add_hot(cl, y + 17, cl + cw, y + 47, Action::ConfirmUninstall, app);
                    const int c2l = cl - 8 - cw2;
                    add_hot(c2l, y + 17, c2l + cw2, y + 47, Action::CancelUninstall, app);
                }
            } else if (!busy()) {
                const std::wstring label = L"Uninstall";
                const int bw = std::max(84, text_w(fonts_.button, label) + 34);
                const int bl = rowR - bw;
                add_hot(bl, y + 17, bl + bw, y + 47, Action::AskUninstall, app);
            }
            y += 72;
        }
    } else if (page_ == Page::Settings) {
        const int left_x = kContentX;
        const int left_w = kSetLeftW;
        const int right_x = kSetRightX;
        const int right_w = kSetRightW;
        static const Action kToggleActions[4] = { Action::ToggleStartup, Action::ToggleStartupChecks,
                                                  Action::ToggleDesktopShortcut,
                                                  Action::ToggleStartMenuShortcut };
        for (int i = 0; i < 4; ++i) {
            const int y = kSetCardY + kSetPrefPad + i * kSetPrefRowH;
            add_hot(left_x, y, left_x + left_w, y + kSetPrefRowH, kToggleActions[i], 0);
        }
        {
            const int y = kSetCardY + kSetPrefPad + 4 * kSetPrefRowH;
            const int seg_w = 64, seg_gap = 6;
            const int group_l = left_x + left_w - 18 - (3 * seg_w + 2 * seg_gap);
            const int group_y = y + (kSetPrefRowH - 30) / 2;
            for (int i = 0; i < 3; ++i) {
                const int l = group_l + i * (seg_w + seg_gap);
                add_hot(l, group_y, l + seg_w, group_y + 30, Action::SetStartMode, i);
            }
        }
        {
            const int group_l =
                left_x + left_w - 18 - (4 * kSetAppSegW + 3 * kSetAppSegGap);
            for (int app = 0; app < kAppCount; ++app) {
                const int ry = kSetAppsY + kSetAppsPad + app * kSetAppRowH;
                const int seg_y = ry + (kSetAppRowH - kSetAppSegH) / 2;
                for (int choice = 0; choice < 4; ++choice) {
                    const int l = group_l + choice * (kSetAppSegW + kSetAppSegGap);
                    add_hot(l, seg_y, l + kSetAppSegW, seg_y + kSetAppSegH,
                            Action::SetAppStartMode, app * 4 + choice);
                }
            }
        }
        {
            const std::wstring label = suite_update_label();
            const int bw = std::max(120, text_w(fonts_.button, label) + 34);
            const int bl = right_x + right_w - 16 - bw;
            if (suite_update_enabled())
                add_hot(bl, kSetUpdateY + 118, bl + bw, kSetUpdateY + 150,
                        Action::SuiteUpdateAction, 0);
        }
        {
            const std::wstring label = L"Open folder";
            const int bw = std::max(76, text_w(fonts_.button, label) + 34);
            const int bl = right_x + right_w - 16 - bw;
            add_hot(bl, kSetLinkY + 13, bl + bw, kSetLinkY + 43, Action::OpenDataFolder, 0);
        }
        {
            const int btn_y = kSetAboutY + kSetAboutH - 12 - 32;
            const int right = right_x + right_w - 16;
            const int bw = std::max(96, text_w(fonts_.button, kAboutRepoLabel) + 24);
            add_hot(right - bw, btn_y, right, btn_y + 32, Action::OpenRepo, 0);
        }
    }

    if (job_active_ && job_type_ == JobType::Install && job_percent_ >= 0 && !job_cancel_.load()) {
        const int bw = 70;
        const int bl = kContentX + kContentW - 16 - bw;
        add_hot(bl, kStripTop + 8, bl + bw, kStripTop + 36, Action::CancelJob, 0);
    }
}

void MainWindow::hero_rects(int& pl, int& pt, int& pw, int& ph, bool& p_enabled, bool& has_secondary,
                            int& sl, int& st, int& sw, int& sh, bool& s_enabled, std::wstring& label) const
{
    const int hero_top = 72;
    ph = 34;
    pt = hero_top + 41;
    st = pt;
    sh = 34;
    const int right = kContentX + kContentW - 20;
    bool is_check = false;
    p_enabled = true;
    label = hero_primary_label(p_enabled, is_check);
    pw = std::max(104, text_w(fonts_.button, label) + 42);
    pl = right - pw;
    has_secondary = !is_check;
    if (has_secondary) {
        const std::wstring check = L"Check updates";
        sw = std::max(74, text_w(fonts_.button, check) + 32);
        sl = pl - 8 - sw;
        s_enabled = !checking_ && !busy();
    } else {
        sl = st = sw = sh = 0;
        s_enabled = false;
    }
}

std::wstring MainWindow::hero_primary_label(bool& enabled, bool& is_check) const
{
    enabled = true;
    is_check = false;
    if (busy()) {
        enabled = false;
        return L"Working\u2026";
    }
    const int updates = update_count();
    const int missing = missing_count();
    if (updates > 0)
        return L"Update all";
    if (missing > 0) {
        if (missing_ready() && !checking_)
            return L"Install missing";
        if (checking_) {
            enabled = false;
            return L"Checking\u2026";
        }
        is_check = true;
        return L"Retry check";
    }
    if (suite_update_available() && suite_update_ready())
        return L"Update LightSuite";
    is_check = true;
    if (checking_) {
        enabled = false;
        return L"Checking\u2026";
    }
    return L"Check updates";
}

bool MainWindow::card_action_enabled(int app) const
{
    const AppState& st = apps_[app];
    if (busy())
        return false;
    if (st.update_available)
        return true;
    if (st.installed.installed)
        return true;
    return release_ready(st);
}

MainWindow::RowBtn MainWindow::row_update_button(int app) const
{
    const AppState& st = apps_[app];
    RowBtn b;
    if (st.installed.installed) {
        if (st.update_available) {
            b.visible = true;
            b.enabled = !busy();
            b.primary = true;
            b.label = L"Update";
            b.action = Action::UpdateApp;
        } else if (!st.release_ok && !checking_) {
            b.visible = true;
            b.enabled = !busy();
            b.primary = false;
            b.label = L"Retry";
            b.action = Action::CheckUpdates;
        }
    } else {
        if (st.release_ok) {
            b.visible = true;
            b.enabled = true;
            b.primary = false;
            b.label = L"Release";
            b.action = Action::OpenRelease;
        } else if (!checking_) {
            b.visible = true;
            b.enabled = true;
            b.primary = false;
            b.label = L"Retry";
            b.action = Action::CheckUpdates;
        }
    }
    return b;
}

void MainWindow::paint_slider(Canvas& c, const CtrlSlider& s)
{
    const int cy = (s.r.top + s.r.bottom) / 2;
    const int l = s.r.left;
    const int r = s.r.right;
    const COLORREF track = s.enabled ? blend_color(theme_.control, theme_.text2, 0.45)
                                     : blend_color(theme_.bg, theme_.text2, 0.18);
    const COLORREF fill = s.enabled ? theme_.accent : blend_color(theme_.control, theme_.text2, 0.3);
    c.round_fill(S(l), S(cy - 2), S(r), S(cy + 2), S(2), track);
    const int maxv = s.max_value > 0 ? s.max_value : 1;
    const int value = std::max(0, std::min(maxv, slider_display_value(s)));
    const int tx = l + static_cast<int>(std::llround(static_cast<double>(r - l) * value / maxv));
    if (tx > l)
        c.round_fill(S(l), S(cy - 2), S(tx), S(cy + 2), S(2), fill);
    if (!s.enabled)
        return;
    const bool active = drag_slider_ == s.id || hover_ == Key{ Action::Slider, s.id };
    const int radius = active ? 8 : 7;
    c.fill_circle(S(tx), S(cy), S(radius), fill);
    c.fill_circle(S(tx), S(cy), S(3), kOnSolid);
    if (active)
        c.ring(S(tx - radius - 3), S(cy - radius - 3), S(tx + radius + 3), S(cy + radius + 3), radius + 3, std::max(1, S(1)),
               blend_color(theme_.accent, theme_.card, 0.55), theme_.card);
}

void MainWindow::paint_controls(Canvas& c, int app, const CtrlLayout& cl)
{
    const int cx = kContentX;
    const int cw = 324;
    const int x0 = cx + 12;
    const int right = cx + cw - 12;
    const int top = cl.top;
    pill(c, cx, top, cx + cw, top + cl.h, 14, theme_.card, theme_.border);
    const COLORREF inner = blend_color(theme_.card, theme_.bg, 0.45);

    auto lstr = [&](const char* key) {
        const char* v = lightlink_get_value(&apps_[app].link.state, key);
        return v ? utf8_to_wide(v) : std::wstring();
    };

    switch (static_cast<core::AppId>(app)) {
    case core::AppId::Apm: {
        const bool paused = link_bool(app, "paused", false);
        // Stats card, like the panel's inner card.
        pill(c, x0, top + 12, right, top + 176, 10, inner, theme_.border);
        txt(c, fonts_.card_title, std::to_wstring(std::max(0, link_int(app, "apm", 0))),
            x0 + 12, top + 28, x0 + 110, top + 56, DT_LEFT, paused ? theme_.warn : theme_.text);
        txt(c, fonts_.small, L"APM", x0 + 12, top + 58, x0 + 110, top + 72, DT_LEFT, theme_.text2);
        if (link_has(app, "session_seconds")) {
            const std::wstring session_line =
                L"Session " + format_clock(std::max(0, link_int(app, "session_seconds", 0)));
            txt(c, fonts_.card_title, session_line, right - 170, top + 26, right - 12, top + 48, DT_RIGHT,
                theme_.text);
        }
        const std::wstring counts = std::to_wstring(std::max(0, link_int(app, "keys", 0))) + L" keys \u00B7 " +
                                    std::to_wstring(std::max(0, link_int(app, "clicks", 0))) + L" clicks";
        txt(c, fonts_.small, counts, right - 170, top + 50, right - 12, top + 64, DT_RIGHT, theme_.text2);
        c.fill_rect(S(x0 + 12), S(top + 82), S(right - 12), S(top + 83), theme_.border);
        const int cpu_deci = link_int(app, "cpu_temp_deci", -1);
        const int gpu_deci = link_int(app, "gpu_temp_deci", -1);
        txt(c, fonts_.small, L"CPU temp", x0 + 12, top + 90, x0 + 140, top + 104, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title, format_temp_deci(cpu_deci), x0 + 12, top + 106, x0 + 140, top + 132, DT_LEFT,
            cpu_deci >= 0 ? theme_.text : theme_.text2);
        txt(c, fonts_.small, L"GPU temp", x0 + 160, top + 90, right - 12, top + 104, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title, format_temp_deci(gpu_deci), x0 + 160, top + 106, right - 12, top + 132, DT_LEFT,
            gpu_deci >= 0 ? theme_.text : theme_.text2);
        c.fill_rect(S(x0 + 12), S(top + 142), S(right - 12), S(top + 143), theme_.border);
        static const wchar_t* const kSensorState[] = { L"Not supported", L"PawnIO ready", L"Fallback active",
                                                       L"Not installed" };
        const int sensor = link_int(app, "sensor_state", -1);
        const wchar_t* sensor_text = L"--";
        COLORREF sensor_color = theme_.text2;
        if (sensor >= 0 && sensor <= 3) {
            sensor_text = kSensorState[sensor];
            sensor_color = (sensor == 1) ? theme_.accent : ((sensor == 3) ? theme_.warn : theme_.text);
        }
        txt(c, fonts_.small, L"CPU sensor", x0 + 12, top + 150, x0 + 100, top + 164, DT_LEFT, theme_.text2);
        txt(c, fonts_.body, sensor_text, x0 + 100, top + 148, right - 84, top + 168, DT_LEFT | DT_END_ELLIPSIS,
            sensor_color);
        // Show overlay switch row container.
        pill(c, x0, top + 184, right, top + 222, 10, inner, theme_.border);
        txt(c, fonts_.body, L"Show overlay", x0 + 12, top + 192, right - 62, top + 214, DT_LEFT, theme_.text);
        if (link_bool(app, "elevated", false)) {
            txt(c, fonts_.icons, kGlyphCheck, x0 + 10, top + 314, x0 + 38, top + 348, DT_LEFT, theme_.accent);
            txt(c, fonts_.body, L"Running as administrator", x0 + 40, top + 314, right, top + 348, DT_LEFT,
                theme_.text2);
        }
        break;
    }
    case core::AppId::Apo: {
        txt(c, fonts_.small, L"Preset", x0, top + 62, x0 + 52, top + 82, DT_LEFT, theme_.text2);
        std::wstring preset = lstr("preset");
        if (preset.empty())
            preset = L"Custom";
        if (link_bool(app, "dirty", false))
            preset += L" *";
        txt(c, fonts_.card_title, preset, x0 + 52, top + 60, right - 76, top + 84, DT_CENTER | DT_END_ELLIPSIS,
            theme_.text);
        txt(c, fonts_.small, L"TONE", x0, top + 94, right, top + 108, DT_LEFT, theme_.text2);
        for (const auto& s : cl.sliders) {
            txt(c, fonts_.body, s.label, x0, s.r.top - 20, x0 + 140, s.r.top, DT_LEFT | DT_END_ELLIPSIS,
                s.enabled ? theme_.text : theme_.text2);
            // Read the same display value as the track/knob so the label never
            // snaps back to the old published number between release and echo.
            const int value = slider_display_value(s);
            std::wstring vt = s.value_text;
            if (s.enabled) {
                if (s.id == 4)
                    vt = format_db_x100(value - 3000);
                else if (s.id == 5)
                    vt = format_db_x100(value - 2000);
                else if (s.id == 6)
                    vt = std::to_wstring(value + 20) + L" Hz";
            }
            txt(c, fonts_.card_title, vt, right - 90, s.r.top - 20, right, s.r.top, DT_RIGHT,
                s.enabled ? theme_.text : theme_.text2);
        }
        pill(c, x0, top + 272, right, top + 310, 10, inner, theme_.border);
        txt(c, fonts_.body, L"Auto clip", x0 + 12, top + 279, right - 62, top + 303, DT_LEFT, theme_.text);
        break;
    }
    case core::AppId::Monitor: {
        pill(c, x0, top + 12, right, top + 88, 10, inner, theme_.border);
        draw_glyph_tile(c, x0 + 12, top + 30, kGlyphDisplay);
        const std::wstring mon = lstr("monitor");
        txt(c, fonts_.card_title, mon.empty() ? L"Monitor" : mon, x0 + 56, top + 30, right - 12, top + 52,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        const bool ready = link_int(app, "brightness", -1) >= 0 || link_int(app, "contrast", -1) >= 0;
        txt(c, fonts_.small, ready ? L"Ready" : L"Unavailable", x0 + 56, top + 54, right - 12, top + 70, DT_LEFT,
            ready ? theme_.text2 : theme_.warn);
        for (const auto& s : cl.sliders) {
            txt(c, fonts_.body, s.label, x0, s.r.top - 20, x0 + 140, s.r.top, DT_LEFT | DT_END_ELLIPSIS,
                s.enabled ? theme_.text : theme_.text2);
            // Same display value as the track/knob: keeps the chosen number
            // after release until the app echoes it (no 0 -> 8 -> 0 flicker).
            const std::wstring vt =
                s.enabled ? std::to_wstring(slider_display_value(s)) + L"%" : s.value_text;
            txt(c, fonts_.card_title, vt, right - 64, s.r.top - 20, right, s.r.top, DT_RIGHT,
                s.enabled ? theme_.text : theme_.text2);
        }
        break;
    }
    case core::AppId::Music: {
        std::wstring track = lstr("track");
        const std::wstring artist = lstr("artist");
        const bool has_track = !track.empty();
        if (!has_track)
            track = L"Nothing playing";
        const int half_w = (right - x0 - 8) / 2;
        txt(c, fonts_.body, L"Log volume", x0, top + 14, x0 + half_w - 48, top + 34, DT_LEFT | DT_END_ELLIPSIS,
            link_has(app, "log_volume") ? theme_.text : theme_.text2);
        txt(c, fonts_.body, L"ReplayGain", x0 + half_w + 8, top + 14, right - 48, top + 34,
            DT_LEFT | DT_END_ELLIPSIS, link_has(app, "replaygain_enabled") ? theme_.text : theme_.text2);
        pill(c, x0, top + 44, right, top + 108, 10, inner, theme_.border);
        draw_glyph_tile(c, x0 + 12, top + 59, kGlyphMusicNote);
        const int tx = x0 + 58;
        txt(c, fonts_.card_title, track, tx, top + 58, right - 120, top + 76, DT_LEFT | DT_END_ELLIPSIS,
            has_track ? theme_.text : theme_.text2);
        if (!artist.empty())
            txt(c, fonts_.small, artist, tx, top + 78, right - 120, top + 92, DT_LEFT | DT_END_ELLIPSIS,
                theme_.text2);
        const int dur = std::max(0, link_int(app, "duration", 0));
        const int pos = std::max(0, std::min(dur > 0 ? dur : 0, link_int(app, "position", 0)));
        if (dur > 0) {
            const std::wstring time_text = format_clock(pos) + L" / " + format_clock(dur);
            txt(c, fonts_.small, time_text, right - 112, top + 60, right - 12, top + 76, DT_RIGHT,
                theme_.text2);
        }
        txt(c, fonts_.icons, kGlyphVolume, x0, top + 174, x0 + 24, top + 194, DT_LEFT, theme_.text2);
        int vol = std::max(0, std::min(100, link_int(app, "volume", 0)));
        for (const auto& s : cl.sliders) {
            if (s.id == 2)
                vol = std::max(0, std::min(100, slider_display_value(s)));
        }
        txt(c, fonts_.card_title, std::to_wstring(vol) + L"%", right - 48, top + 172, right, top + 196, DT_RIGHT,
            theme_.text);
        break;
    }
    case core::AppId::Cleaner: {
        const bool busy_now = link_bool(app, "busy", false);
        pill(c, x0, top + 12, right, top + 146, 10, inner, theme_.border);
        txt(c, fonts_.icons, kGlyphStartup, x0 + 12, top + 24, x0 + 36, top + 44, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title, L"PC boost", x0 + 38, top + 26, right - 12, top + 46, DT_LEFT, theme_.text);
        txt(c, fonts_.small, busy_now ? L"Working\u2026" : L"Free up resources to help your PC run faster.",
            x0 + 12, top + 50, right - 12, top + 66, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        txt(c, fonts_.small, L"Memory usage", x0 + 12, top + 84, x0 + 140, top + 98, DT_LEFT, theme_.text2);
        std::wstring mem = L"--";
        if (link_has(app, "boost_mem_pct"))
            mem = std::to_wstring(std::max(0, link_int(app, "boost_mem_pct", 0))) + L"%";
        txt(c, fonts_.card_title, mem, x0 + 12, top + 102, x0 + 140, top + 126, DT_LEFT | DT_END_ELLIPSIS,
            link_has(app, "boost_mem_pct") ? theme_.text : theme_.text2);
        txt(c, fonts_.small, L"Temporary files", x0 + 160, top + 84, right - 12, top + 98, DT_LEFT,
            theme_.text2);
        std::wstring tmp = L"--";
        if (link_has(app, "boost_temp_bytes"))
            tmp = core::format_bytes(std::max(0LL, link_int64(app, "boost_temp_bytes", 0)));
        txt(c, fonts_.card_title, tmp, x0 + 160, top + 102, right - 12, top + 126, DT_LEFT | DT_END_ELLIPSIS,
            link_has(app, "boost_temp_bytes") ? theme_.text : theme_.text2);
        break;
    }
    case core::AppId::TaskMgr: {
        // Read-only LightLink summary card: CPU/memory, top process,
        // process count and up time. Missing fields degrade to "--".
        pill(c, x0, top + 12, right, top + 140, 10, inner, theme_.border);
        const bool has_cpu = link_has(app, "cpu_percent");
        const bool has_mem = link_has(app, "mem_percent");
        txt(c, fonts_.small, L"CPU", x0 + 12, top + 24, x0 + 140, top + 38, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title,
            has_cpu ? std::to_wstring(std::max(0, link_int(app, "cpu_percent", 0))) + L"%" : L"--",
            x0 + 12, top + 40, x0 + 140, top + 64, DT_LEFT | DT_END_ELLIPSIS,
            has_cpu ? theme_.text : theme_.text2);
        txt(c, fonts_.small, L"Memory", x0 + 160, top + 24, right - 12, top + 38, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title,
            has_mem ? std::to_wstring(std::max(0, link_int(app, "mem_percent", 0))) + L"%" : L"--",
            x0 + 160, top + 40, right - 12, top + 64, DT_LEFT | DT_END_ELLIPSIS,
            has_mem ? theme_.text : theme_.text2);
        c.fill_rect(S(x0 + 12), S(top + 74), S(right - 12), S(top + 75), theme_.border);
        txt(c, fonts_.small, L"Top process", x0 + 12, top + 82, x0 + 120, top + 96, DT_LEFT, theme_.text2);
        const std::wstring top_proc = lstr("top_process");
        const bool has_top = !top_proc.empty();
        txt(c, fonts_.body, has_top ? top_proc : L"--", x0 + 12, top + 98, right - 76, top + 118,
            DT_LEFT | DT_END_ELLIPSIS, has_top ? theme_.text : theme_.text2);
        if (has_top && link_has(app, "top_process_cpu")) {
            txt(c, fonts_.small_strong,
                std::to_wstring(std::max(0, link_int(app, "top_process_cpu", 0))) + L"% CPU",
                right - 76, top + 98, right - 12, top + 118, DT_RIGHT, theme_.text2);
        }
        pill(c, x0, top + 148, right, top + 186, 10, inner, theme_.border);
        std::wstring summary;
        if (link_has(app, "process_count"))
            summary = std::to_wstring(std::max(0, link_int(app, "process_count", 0))) + L" processes";
        if (link_has(app, "uptime_ms")) {
            if (!summary.empty())
                summary += L" \u00B7 ";
            summary += L"up " + format_uptime_ms(link_int64(app, "uptime_ms", -1));
        }
        if (summary.empty())
            summary = L"Waiting for summary\u2026";
        txt(c, fonts_.body, summary, x0 + 12, top + 154, right - 12, top + 180,
            DT_LEFT | DT_END_ELLIPSIS, summary == L"Waiting for summary\u2026" ? theme_.text2 : theme_.text);
        break;
    }
    case core::AppId::Explorer: {
        // Read-only LightLink state card: folder name, items, selected and
        // view. Missing fields degrade to "--".
        pill(c, x0, top + 12, right, top + 140, 10, inner, theme_.border);
        const std::wstring folder = lstr("folder_name");
        txt(c, fonts_.small, L"Folder", x0 + 12, top + 24, right - 12, top + 38, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title, folder.empty() ? L"--" : folder, x0 + 12, top + 40, right - 12, top + 64,
            DT_LEFT | DT_END_ELLIPSIS, folder.empty() ? theme_.text2 : theme_.text);
        c.fill_rect(S(x0 + 12), S(top + 72), S(right - 12), S(top + 73), theme_.border);
        const bool has_items = link_has(app, "item_count");
        const bool has_sel = link_has(app, "selected_count");
        const std::wstring view = lstr("view");
        txt(c, fonts_.small, L"Items", x0 + 12, top + 82, x0 + 90, top + 96, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title,
            has_items ? std::to_wstring(std::max(0, link_int(app, "item_count", 0))) : L"--",
            x0 + 12, top + 98, x0 + 90, top + 122, DT_LEFT | DT_END_ELLIPSIS,
            has_items ? theme_.text : theme_.text2);
        txt(c, fonts_.small, L"Selected", x0 + 98, top + 82, x0 + 186, top + 96, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title,
            has_sel ? std::to_wstring(std::max(0, link_int(app, "selected_count", 0))) : L"--",
            x0 + 98, top + 98, x0 + 186, top + 122, DT_LEFT | DT_END_ELLIPSIS,
            has_sel ? theme_.text : theme_.text2);
        txt(c, fonts_.small, L"View", x0 + 194, top + 82, right - 12, top + 96, DT_LEFT, theme_.text2);
        txt(c, fonts_.card_title, view.empty() ? L"--" : view, x0 + 194, top + 98, right - 12, top + 122,
            DT_LEFT | DT_END_ELLIPSIS, view.empty() ? theme_.text2 : theme_.text);
        pill(c, x0, top + 148, right, top + 186, 10, inner, theme_.border);
        std::wstring summary;
        if (has_items)
            summary = std::to_wstring(std::max(0, link_int(app, "item_count", 0))) + L" items";
        if (has_sel) {
            if (!summary.empty())
                summary += L" \u00B7 ";
            summary += std::to_wstring(std::max(0, link_int(app, "selected_count", 0))) + L" selected";
        }
        if (link_has(app, "dark") && link_bool(app, "dark", false)) {
            if (!summary.empty())
                summary += L" \u00B7 ";
            summary += L"Dark";
        }
        if (summary.empty())
            summary = L"Waiting for summary\u2026";
        txt(c, fonts_.body, summary, x0 + 12, top + 154, right - 12, top + 180,
            DT_LEFT | DT_END_ELLIPSIS, summary == L"Waiting for summary\u2026" ? theme_.text2 : theme_.text);
        break;
    }
    default:
        break;
    }

    for (const auto& s : cl.sliders)
        paint_slider(c, s);
    for (const auto& b : cl.btns) {
        if (b.is_switch) {
            const COLORREF track = !b.enabled ? blend_color(theme_.bg, theme_.text2, 0.25)
                                              : (b.switch_on ? theme_.accent
                                                             : blend_color(theme_.control, theme_.text2, 0.55));
            pill(c, b.r.left, b.r.top, b.r.right, b.r.bottom, 12, track,
                 b.switch_on && b.enabled ? kNoEdge : theme_.border);
            const int cy = (b.r.top + b.r.bottom) / 2;
            c.fill_circle(S(b.switch_on ? b.r.right - 12 : b.r.left + 12), S(cy), S(8), kOnSolid);
            continue;
        }
        if (b.is_row) {
            // Flat panel row: glyph + left label, hover/pressed fill only;
            // the Open row (last in every panel) keeps a subtle fill.
            const Key key{ b.action, app };
            const bool hover = b.enabled && hover_ == key;
            const bool pressed = b.enabled && pressed_ == key;
            const bool is_open = b.glyph == kGlyphOpen;
            if (pressed)
                pill(c, b.r.left, b.r.top, b.r.right, b.r.bottom, 8,
                     blend_color(theme_.control, theme_.text, theme_.dark ? 0.14 : 0.09), kNoEdge);
            else if (hover)
                pill(c, b.r.left, b.r.top, b.r.right, b.r.bottom, 8,
                     blend_color(theme_.control, theme_.text, theme_.dark ? 0.08 : 0.05), kNoEdge);
            else if (is_open)
                pill(c, b.r.left, b.r.top, b.r.right, b.r.bottom, 8,
                     blend_color(theme_.control, theme_.bg, 0.35), kNoEdge);
            const COLORREF fg = b.enabled ? theme_.text : blend_color(theme_.text2, theme_.bg, 0.4);
            if (b.glyph)
                txt(c, fonts_.icons, b.glyph, b.r.left + 10, b.r.top, b.r.left + 38, b.r.bottom, DT_LEFT, fg);
            txt(c, fonts_.body, b.label, b.r.left + (b.glyph ? 40 : 12), b.r.top, b.r.right - 8, b.r.bottom,
                DT_LEFT | DT_END_ELLIPSIS, fg);
            continue;
        }
        const int w = static_cast<int>(b.r.right - b.r.left);
        const int h = static_cast<int>(b.r.bottom - b.r.top);
        draw_button(c, static_cast<int>(b.r.left), static_cast<int>(b.r.top), w, h,
                    b.glyph ? std::wstring(b.glyph) : b.label, b.style, Key{ b.action, app }, !b.enabled,
                    b.glyph ? &fonts_.icons : nullptr);
    }
}

// ----------------------------------------------------------------- painting --

void MainWindow::paint(HDC dc, int w, int h, const RECT* dirty)
{
    // No rebuild_hot() here: hots/layouts are rebuilt on state changes
    // (nav, poll relevance gate, resize/DPI/theme), not per frame.
    Canvas c;
    const int ox = dirty ? dirty->left : 0;
    const int oy = dirty ? dirty->top : 0;
    const int sw = dirty ? std::max(1, static_cast<int>(dirty->right - dirty->left)) : w;
    const int sh = dirty ? std::max(1, static_cast<int>(dirty->bottom - dirty->top)) : h;
    if (!c.begin(dc, sw, sh, theme_.bg, dpi_, ox, oy))
        return;

    // Sidebar background
    c.fill_rect(0, 0, S(kSidebarW), h, blend_color(theme_.bg, theme_.card, 0.55));
    c.fill_rect(S(kSidebarW - 1), 0, S(kSidebarW), h, theme_.border);
    paint_sidebar(c);

    switch (page_) {
    case Page::Home:
        paint_home(c);
        break;
    case Page::App:
        paint_app_page(c);
        break;
    case Page::Settings:
        paint_settings(c);
        break;
    }
    paint_strip(c);
    c.end(ox, oy);
}

void MainWindow::paint_sidebar(Canvas& c)
{
    icons_.draw(c, AppIcons::kSuite, S(29), S(20), S(26), true);

    static const wchar_t* kShort[kAppCount] = { L"APM", L"APO", L"Monitor", L"Music", L"Cleaner", L"TaskMgr",
                                                L"Explorer", L"Compressor" };

    paint_sidebar_item(c, 6, 64, 78, 118, -1, L"Home", 0, page_ == Page::Home,
                       hover_ == Key{ Action::NavHome, 0 });
    c.fill_rect(S(26), S(126), S(58), S(127), theme_.border);
    for (int i = 0; i < kAppCount; ++i) {
        const int y = kSidebarAppTop + i * kSidebarItemStep;
        paint_sidebar_item(c, 6, y, 78, y + kSidebarItemH, i, kShort[i], -1,
                           page_ == Page::App && page_app_ == i, hover_ == Key{ Action::NavApp, i });
    }
    paint_sidebar_item(c, 6, kSidebarSettingsTop, 78, kSidebarSettingsBottom, -1, L"Settings", 1,
                       page_ == Page::Settings, hover_ == Key{ Action::NavSettings, 0 });
}

void MainWindow::paint_sidebar_item(Canvas& c, int l, int t, int r, int b, int app, const wchar_t* label,
                                    int icon_kind, bool active, bool hover)
{
    if (active)
        pill(c, l, t, r, b, 10, style_selected_side(theme_), kNoEdge);
    else if (hover)
        pill(c, l, t, r, b, 10, style_hover_fill(theme_), kNoEdge);

    const COLORREF fg = active ? theme_.accent : (hover ? theme_.text : theme_.text2);
    if (app >= 0) {
        const int cx = (l + r) / 2;
        icons_.draw(c, AppIcons::app_resource(app), S(cx - 13), S(t + 8), S(26), apps_[app].installed.installed);
    } else if (icon_kind == 0) {
        txt(c, fonts_.icons_large, kGlyphHome, l, t + 9, r, t + 33, DT_CENTER, fg);
    } else {
        txt(c, fonts_.icons_large, kGlyphSettings, l, t + 9, r, t + 33, DT_CENTER, fg);
    }
    txt(c, fonts_.label, label, l, t + 35, r, t + 49, DT_CENTER, fg);
}

void MainWindow::draw_glyph_button(Canvas& c, int l, int t, int size, const wchar_t* glyph, Key key)
{
    const bool hover = hover_ == key && key.valid();
    if (hover)
        pill(c, l, t, l + size, t + size, 8, style_hover_fill(theme_), kNoEdge);
    txt(c, fonts_.icons, glyph, l, t, l + size, t + size, DT_CENTER, hover ? theme_.accent : theme_.text2);
}

void MainWindow::paint_home(Canvas& c)
{
    const int cx = kContentX;
    const int cw = kContentW;
    const int hero_top = 72;

    txt(c, fonts_.page_title, L"Home", cx, 16, cx + 400, 44, DT_LEFT, theme_.text);
    txt(c, fonts_.small, L"Install and manage your Light apps.", cx, 42, cx + 520, 60, DT_LEFT, theme_.text2);

    // Hero card
    pill(c, cx, hero_top, cx + cw, hero_top + 116, 14, theme_.card, theme_.border);
    txt(c, fonts_.hero_title, L"Your suite", cx + 20, hero_top + 10, cx + 320, hero_top + 34, DT_LEFT, theme_.text);
    txt(c, fonts_.small, L"Installed", cx + 20, hero_top + 42, cx + 140, hero_top + 56, DT_LEFT, theme_.text2);
    txt(c, fonts_.metric, std::to_wstring(installed_count()) + L" / " + std::to_wstring(kAppCount), cx + 20, hero_top + 55, cx + 160,
        hero_top + 92, DT_LEFT, theme_.text);
    const int updates = update_count();
    txt(c, fonts_.small, L"Updates", cx + 158, hero_top + 42, cx + 280, hero_top + 56, DT_LEFT, theme_.text2);
    txt(c, fonts_.metric, std::to_wstring(updates), cx + 158, hero_top + 55, cx + 280, hero_top + 92, DT_LEFT,
        updates > 0 ? theme_.warn : theme_.text);

    int pl = 0, pt = 0, pw = 0, ph = 0, sl = 0, st = 0, sw = 0, sh = 0;
    bool p_en = false, has_s = false, s_en = false;
    std::wstring label;
    hero_rects(pl, pt, pw, ph, p_en, has_s, sl, st, sw, sh, s_en, label);
    draw_button(c, pl, pt, pw, ph, label, ButtonStyle::Primary, Key{ Action::HeroPrimary, 0 }, !p_en);
    if (has_s)
        draw_button(c, sl, st, sw, sh, L"Check updates", ButtonStyle::Secondary,
                    Key{ Action::CheckUpdates, 0 }, !s_en);

    // App cards (compact grid: 8 apps = 4 rows above the status strip)
    const int grid_top = kHomeGridTop;
    const int card_w = kHomeCardW;
    const int card_h = kHomeCardH;
    for (int i = 0; i < kAppCount; ++i) {
        const core::AppInfo& info = core::app_at(i);
        const AppState& st = apps_[i];
        const int col = i % 2;
        const int row = i / 2;
        const int x = cx + col * (card_w + 12);
        const int y = grid_top + row * kHomeCardStep;
        const bool installed = st.installed.installed;
        const bool card_hover = hover_ == Key{ Action::CardOpen, i };

        pill(c, x, y, x + card_w, y + card_h, 13, card_hover ? style_hover_card(theme_) : theme_.card,
             card_hover ? blend_color(theme_.border, theme_.accent, 0.35) : theme_.border);
        icons_.draw(c, AppIcons::app_resource(i), S(x + 16), S(y + 23), S(38), installed);

        const int tx = x + 66;
        const int btn_l = x + card_w - 16 - 82;
        const int btn_t = y + 12;
        const int text_r = btn_l - 10;

        txt(c, fonts_.card_title, info.name, tx, y + 10, text_r, y + 28, DT_LEFT | DT_END_ELLIPSIS, theme_.text);

        std::wstring status;
        if (installed) {
            const std::wstring ver = st.installed.version.empty() ? L"" : L"v" + st.installed.version;
            if (st.installed.running)
                status = ver.empty() ? L"Running" : L"Running \u00B7 " + ver;
            else
                status = ver.empty() ? L"Installed" : L"Installed \u00B7 " + ver;
            if (st.update_available)
                status += L" \u00B7 Update";
        } else {
            status = L"Not installed";
        }
        const COLORREF status_color = st.update_available ? theme_.accent : theme_.text2;
        if (st.installed.running) {
            draw_status_dot(c, tx, y + 37, theme_.good);
            txt(c, fonts_.small, status, tx + 11, y + 30, text_r, y + 44, DT_LEFT | DT_END_ELLIPSIS, status_color);
        } else {
            txt(c, fonts_.small, status, tx, y + 30, text_r, y + 44, DT_LEFT | DT_END_ELLIPSIS, status_color);
        }
        txt(c, fonts_.small, info.tagline, tx, y + 56, x + card_w - 16, y + 72, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);

        const bool enabled = card_action_enabled(i);
        const bool running = installed && st.installed.running;
        const std::wstring blabel =
            st.update_available ? L"Update" : (running ? L"Close" : (installed ? L"Open" : L"Install"));
        const ButtonStyle bstyle =
            (!installed || st.update_available)
                ? ButtonStyle::Primary
                : (running ? ButtonStyle::Danger : ButtonStyle::Secondary);
        draw_button(c, btn_l, btn_t, 82, 30, blabel, bstyle, Key{ Action::CardAction, i }, !enabled);
    }
}

void MainWindow::paint_app_page(Canvas& c)
{
    const int cx = kContentX;
    const int cw = kContentW;
    const int app = page_app_;
    const core::AppInfo& info = core::app_at(app);
    const AppState& st = apps_[app];
    const bool installed = st.installed.installed;

    // Header
    icons_.draw(c, AppIcons::app_resource(app), S(cx), S(16), S(46), installed);
    txt(c, fonts_.app_title, info.name, cx + 60, 15, cx + cw, 47, DT_LEFT, theme_.text);
    // Big action at the top right of every app page header: Close while the
    // app window is open, Open when installed (hidden/silent), Install when
    // missing.
    const bool running = installed && st.installed.running;
    const std::wstring header_label = running ? L"Close" : (installed ? L"Open" : L"Install");
    const bool header_enabled = installed || (release_ready(st) && !busy());
    const int header_bw = std::max(104, text_w(fonts_.button, header_label) + 44);
    const int header_bl = cx + cw - header_bw;
    const Action header_action =
        running ? Action::CloseApp : (installed ? Action::OpenApp : Action::InstallApp);
    const ButtonStyle header_style =
        !installed ? ButtonStyle::Primary
                   : (running ? ButtonStyle::Danger : ButtonStyle::Secondary);
    draw_button(c, header_bl, 20, header_bw, 38, header_label, header_style,
                Key{ header_action, app }, !header_enabled);
    // Reuse the layout rebuild_hot computed for this app (state changes
    // always rebuild); fall back to computing when the cache is for another
    // app (first paint after a page switch before any rebuild).
    const CtrlLayout cl = cached_controls_app_ == app ? cached_controls_ : compute_controls(app);
    if (cl.visible) {
        // Live quick-panel state as a tag next to the page title (the panel
        // replica keeps its content aligned at the 12 px inset instead of
        // floating an orphan chip in its top-right corner).
        std::wstring tag;
        COLORREF tag_fg = theme_.text2;
        if (app == static_cast<int>(core::AppId::Apm)) {
            const bool paused = link_bool(app, "paused", false);
            const bool session = link_bool(app, "session", false);
            tag = !session ? L"Idle" : (paused ? L"Paused" : L"Active");
            tag_fg = tag == L"Active" ? theme_.good : (paused ? theme_.warn : theme_.text2);
        } else if (app == static_cast<int>(core::AppId::Music)) {
            const bool playing = link_bool(app, "playing", false);
            const bool paused = link_bool(app, "paused", false);
            tag = playing ? L"Playing" : (paused ? L"Paused" : L"Stopped");
            tag_fg = tag == L"Playing" ? theme_.good : (paused ? theme_.warn : theme_.text2);
        } else if (app == static_cast<int>(core::AppId::Explorer)) {
            const bool visible = link_bool(app, "visible", false);
            tag = visible ? L"Visible" : L"Hidden";
            tag_fg = visible ? theme_.good : theme_.text2;
        }
        if (!tag.empty()) {
            const int title_w = text_w(fonts_.app_title, info.name);
            const int tag_w = text_w(fonts_.small_strong, tag) + 20;
            const int tag_l = cx + 60 + title_w + 12;
            const int tag_t = 20;
            pill(c, tag_l, tag_t, tag_l + tag_w, tag_t + 22, 11, theme_.control, theme_.border);
            txt(c, fonts_.small_strong, tag, tag_l, tag_t, tag_l + tag_w, tag_t + 22, DT_CENTER, tag_fg);
        }
    }
    std::wstring sub = std::wstring(info.category);
    sub += L" \u00B7 ";
    sub += installed ? L"Installed" : L"Not installed";
    if (installed && !st.installed.version.empty())
        sub += L" v" + st.installed.version;
    txt(c, fonts_.small, sub, cx + 60, 46, cx + cw, 62, DT_LEFT, theme_.text2);

    if (cl.visible)
        paint_controls(c, app, cl);

    // Linked: panel replica column on the left, info rows stacked in the
    // right column. Not linked: full-width rows as before.
    const int rx = cl.visible ? cx + 324 + 16 : cx;
    const int rw = cl.visible ? (cx + cw - rx) : cw;
    int y = cl.visible ? 84 : 100;
    const int row_h = 64;
    const int gap = 8;

    auto draw_row_bg = [&](int row_y) {
        pill(c, rx, row_y, rx + rw, row_y + row_h, 12, theme_.card, theme_.border);
    };
    auto subtitle_clip = [&](int btn_l) { return btn_l - 12; };

    // --- Row 0: app status
    {
        draw_row_bg(y);
        draw_glyph_tile(c, rx + 16, y + 15, kGlyphApp);
        txt(c, fonts_.card_title, L"Status", rx + 64, y + 12, rx + rw - 24, y + 29, DT_LEFT,
            theme_.text);
        std::wstring line;
        if (installed) {
            line = L"Installed";
            if (!st.installed.version.empty())
                line += L" \u00B7 v" + st.installed.version;
            line += st.installed.running ? L" \u00B7 Running" : L" \u00B7 Not running";
        } else {
            line = L"Not installed on this PC";
        }
        txt(c, fonts_.small, line, rx + 64, y + 33, rx + rw - 24, y + 49, DT_LEFT | DT_END_ELLIPSIS,
            installed && st.installed.running ? theme_.good : theme_.text2);
        y += row_h + gap;
    }

    // --- Row 1: updates
    {
        draw_row_bg(y);
        draw_glyph_tile(c, rx + 16, y + 15, kGlyphSync);
        txt(c, fonts_.card_title, L"Updates", rx + 64, y + 12, rx + rw - 24, y + 29, DT_LEFT, theme_.text);
        const RowBtn rb = row_update_button(app);
        std::wstring line;
        if (!installed) {
            if (st.release_ok) {
                line = L"Latest version v" + core::format_version(st.release.version);
                if (const core::ReleaseAsset* asset = core::pick_install_asset(st.release)) {
                    if (asset->size > 0)
                        line += L" \u00B7 " + core::format_bytes(asset->size);
                }
            } else if (checking_) {
                line = L"Checking the latest release\u2026";
            } else {
                line = L"Latest version unavailable.";
            }
        } else if (st.update_available) {
            line = L"Version v" + core::format_version(st.release.version) + L" is available (installed v" +
                   (st.installed.version.empty() ? L"?" : st.installed.version) + L").";
        } else if (st.release_ok) {
            line = L"You have the latest version";
            line += st.installed.version.empty() ? L"." : L" (v" + st.installed.version + L").";
        } else if (checking_) {
            line = L"Checking for updates\u2026";
        } else {
            line = L"Could not check for updates.";
        }
        int bw = 0, bl = 0;
        if (rb.visible) {
            bw = std::max(76, text_w(fonts_.button, rb.label) + 34);
            bl = rx + rw - 16 - bw;
            draw_button(c, bl, y + 17, bw, 30, rb.label, rb.primary ? ButtonStyle::Primary : ButtonStyle::Secondary,
                        Key{ rb.action, app }, !rb.enabled);
            txt(c, fonts_.small, line, rx + 64, y + 33, subtitle_clip(bl), y + 49, DT_LEFT | DT_END_ELLIPSIS,
                theme_.text2);
        } else {
            const int right = rx + rw - 24;
            if (checking_) {
                const std::wstring text = L"Checking\u2026";
                const int tw = text_w(fonts_.small, text);
                txt(c, fonts_.small, text, right - tw, y + 24, right, y + 40, DT_LEFT, theme_.text2);
            } else if (installed && st.release_ok) {
                const std::wstring text = L"Up to date";
                const int tw = text_w(fonts_.small, text);
                draw_status_dot(c, right - tw - 13, y + 32, theme_.good);
                txt(c, fonts_.small, text, right - tw, y + 24, right, y + 40, DT_LEFT, theme_.good);
            }
            txt(c, fonts_.small, line, rx + 64, y + 33, right - 130, y + 49, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        }
        y += row_h + gap;
    }

    // --- Row 2: location (installed only)
    if (installed && !st.installed.install_dir.empty()) {
        draw_row_bg(y);
        draw_glyph_tile(c, rx + 16, y + 15, kGlyphFolder);
        txt(c, fonts_.card_title, L"Install location", rx + 64, y + 12, rx + rw - 24, y + 29, DT_LEFT, theme_.text);
        const std::wstring label = L"Open folder";
        const int bw = std::max(76, text_w(fonts_.button, label) + 34);
        const int bl = rx + rw - 16 - bw;
        txt(c, fonts_.small, st.installed.install_dir, rx + 64, y + 33, subtitle_clip(bl), y + 49,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        draw_button(c, bl, y + 17, bw, 30, label, ButtonStyle::Secondary, Key{ Action::OpenFolder, app }, false);
        y += row_h + gap;
    }

    // --- Row 3: uninstall (installed only)
    if (installed) {
        draw_row_bg(y);
        draw_glyph_tile(c, rx + 16, y + 15, kGlyphDelete);
        if (confirm_uninstall_) {
            txt(c, fonts_.card_title, L"Uninstall " + std::wstring(info.name) + L"?", rx + 64, y + 12, rx + rw - 24,
                y + 29, DT_LEFT | DT_END_ELLIPSIS, theme_.text);
            txt(c, fonts_.small, L"This removes the app. Your personal files and presets are kept.", rx + 64,
                y + 33, rx + rw - 250, y + 49, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
            const std::wstring confirm = L"Uninstall";
            const std::wstring cancel = L"Cancel";
            const int cw1 = std::max(70, text_w(fonts_.button, confirm) + 34);
            const int cw2 = std::max(66, text_w(fonts_.button, cancel) + 30);
            const int c1l = rx + rw - 16 - cw1;
            const int c2l = c1l - 8 - cw2;
            draw_button(c, c2l, y + 17, cw2, 30, cancel, ButtonStyle::Secondary, Key{ Action::CancelUninstall, app },
                        busy());
            draw_button(c, c1l, y + 17, cw1, 30, confirm, ButtonStyle::DangerSolid,
                        Key{ Action::ConfirmUninstall, app }, busy());
        } else {
            txt(c, fonts_.card_title, L"Uninstall", rx + 64, y + 12, rx + rw - 24, y + 29, DT_LEFT, theme_.text);
            const std::wstring label = L"Uninstall";
            const int bw = std::max(84, text_w(fonts_.button, label) + 34);
            const int bl = rx + rw - 16 - bw;
            txt(c, fonts_.small, L"Remove " + std::wstring(info.name) + L" from this PC.", rx + 64, y + 33,
                subtitle_clip(bl), y + 49, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
            draw_button(c, bl, y + 17, bw, 30, label, ButtonStyle::Danger, Key{ Action::AskUninstall, app }, busy());
        }
        y += row_h + gap;
    }

    // --- About card: right column under the info rows when linked,
    // full width below them otherwise. Height follows the wrapped text so
    // the card never stretches into a large empty block.
    {
        const int about_top = y - gap + 12;
        const int inset = 20;
        const int line_h = 19;
        const int desc_w_px = S(rx + rw - inset) - S(rx + inset);
        const int desc_h_px = measure_wrapped(c, fonts_.body, info.description, desc_w_px, S(line_h));
        const int desc_h = MulDiv(desc_h_px, 96, dpi_);
        const int about_h = 70 + desc_h;
        pill(c, rx, about_top, rx + rw, about_top + about_h, 14, theme_.card, theme_.border);
        txt(c, fonts_.label, L"ABOUT", rx + inset, about_top + 14, rx + rw - inset, about_top + 28, DT_LEFT,
            theme_.text2);
        txt(c, fonts_.card_title, info.tagline, rx + inset, about_top + 32, rx + rw - inset, about_top + 50,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        RECT text_rect{ S(rx + inset), S(about_top + 56), S(rx + rw - inset), S(about_top + about_h - 14) };
        draw_wrapped(c, fonts_.body, info.description, text_rect, theme_.text2, S(line_h), 64);
    }
}

void MainWindow::paint_settings(Canvas& c)
{
    const int left_x = kContentX;
    const int left_w = kSetLeftW;
    const int right_x = kSetRightX;
    const int right_w = kSetRightW;

    txt(c, fonts_.page_title, L"Settings", kContentX, 16, kContentX + 400, 44, DT_LEFT, theme_.text);
    txt(c, fonts_.small,
        core::suite_identity(platform::suite_dev_mode()).version_label +
            L" \u00B7 Preferences, updates and readiness",
        kContentX, 42, kContentX + 620, 60, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);

    auto draw_switch = [&](int x, int y, bool on) {
        const COLORREF track = on ? theme_.accent : blend_color(theme_.control, theme_.text2, 0.55);
        pill(c, x, y, x + 40, y + 20, 10, track, on ? kNoEdge : theme_.border);
        c.fill_circle(S(x + (on ? 30 : 10)), S(y + 10), S(8), kOnSolid);
    };

    txt(c, fonts_.label, L"PREFERENCES", left_x + 4, 76, left_x + left_w - 4, 90, DT_LEFT, theme_.text2);
    txt(c, fonts_.label, L"LIGHTSUITE", right_x + 4, 76, right_x + right_w - 4, 90, DT_LEFT, theme_.text2);

    // ---- Left column: one preferences card with compact 50px rows --------
    pill(c, left_x, kSetCardY, left_x + left_w, kSetCardY + kSetPrefsH, 12, theme_.card, theme_.border);
    static const Action kToggleActions[4] = { Action::ToggleStartup, Action::ToggleStartupChecks,
                                              Action::ToggleDesktopShortcut,
                                              Action::ToggleStartMenuShortcut };
    for (int i = 0; i < 5; ++i) {
        const int row_y = kSetCardY + kSetPrefPad + i * kSetPrefRowH;
        const bool toggle_row = i < 4;
        const Action row_action = toggle_row ? kToggleActions[i] : Action::SetStartMode;
        const bool hover = (toggle_row || i == 4) && hover_.action == row_action &&
                           (toggle_row ? hover_.arg == 0 : true);
        if (hover && toggle_row)
            pill(c, left_x + 6, row_y + 3, left_x + left_w - 6, row_y + kSetPrefRowH - 3, 8,
                 style_hover_card(theme_), kNoEdge);
        const wchar_t* glyph = i == 0 ? kGlyphStartup
                                : i == 1 ? kGlyphSync
                                : i < 4 ? kGlyphLink
                                        : kGlyphApp;
        draw_glyph_tile(c, left_x + 16, row_y + (kSetPrefRowH - 34) / 2, glyph);

        std::wstring title, line;
        if (i == 0) {
            title = L"Start with Windows";
            line = L"Open LightSuite minimized to the tray when you sign in.";
        } else if (i == 1) {
            title = L"Check for updates on start";
            line = L"Look for new app and LightSuite releases when LightSuite opens.";
        } else if (i == 2) {
            title = L"Desktop shortcut";
            line = L"Create a per-user desktop shortcut for LightSuite.";
        } else if (i == 3) {
            title = L"Start Menu shortcut";
            line = L"Add LightSuite to the Start Menu for this user.";
        } else {
            title = L"Start installed apps";
            line = L"Tray, taskbar or off.";
        }
        txt(c, fonts_.card_title, title, left_x + 64, row_y + 6, left_x + left_w - 18, row_y + 24,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        int text_r = left_x + left_w - 18;
        if (i == 4) {
            const int seg_w = 64, seg_gap = 6;
            const int group_l = left_x + left_w - 18 - (3 * seg_w + 2 * seg_gap);
            const int group_y = row_y + (kSetPrefRowH - 30) / 2;
            static const wchar_t* const kModes[3] = { L"Silent", L"Minimized", L"Off" };
            const int current = settings_.start_mode == core::StartMode::Minimized
                                    ? 1
                                    : (settings_.start_mode == core::StartMode::Off ? 2 : 0);
            text_r = group_l - 12;
            for (int s = 0; s < 3; ++s) {
                const int l = group_l + s * (seg_w + seg_gap);
                const bool active = s == current;
                const bool seg_hover = !active && hover_ == Key{ Action::SetStartMode, s };
                if (active)
                    pill(c, l, group_y, l + seg_w, group_y + 30, 8, theme_.accent, kNoEdge);
                else
                    pill(c, l, group_y, l + seg_w, group_y + 30, 8,
                         seg_hover ? style_hover_fill(theme_) : theme_.control, theme_.border);
                txt(c, fonts_.small_strong, kModes[s], l, group_y, l + seg_w, group_y + 30, DT_CENTER,
                    active ? theme_.on_accent : theme_.text2);
            }
        } else {
            const bool on = i == 0 ? settings_.start_with_windows
                            : i == 1 ? settings_.check_updates_on_start
                            : i == 2 ? platform::shortcut_enabled(0)
                                     : platform::shortcut_enabled(1);
            const int toggle_x = left_x + left_w - 18 - 40;
            const int toggle_y = row_y + (kSetPrefRowH - 20) / 2;
            draw_switch(toggle_x, toggle_y, on);
            text_r = toggle_x - 12;
        }
        txt(c, fonts_.small, line, left_x + 64, row_y + 25, text_r, row_y + 41,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        if (i < 4)
            c.fill_rect(S(left_x + 16), S(row_y + kSetPrefRowH - 1), S(left_x + left_w - 16),
                        S(row_y + kSetPrefRowH), blend_color(theme_.card, theme_.border, 0.65));
    }

    // Per-app start-mode card (Auto | Silent | Minimized | Off).
    {
        pill(c, left_x, kSetAppsY, left_x + left_w, kSetAppsY + kSetAppsH, 12, theme_.card,
             theme_.border);
        static const wchar_t* const kAppModes[4] = { L"Auto", L"Silent", L"Minimized", L"Off" };
        const int group_l =
            left_x + left_w - 18 - (4 * kSetAppSegW + 3 * kSetAppSegGap);
        for (int app = 0; app < kAppCount; ++app) {
            const int ry = kSetAppsY + kSetAppsPad + app * kSetAppRowH;
            const core::AppInfo& info = core::app_at(app);
            icons_.draw(c, AppIcons::app_resource(app), S(left_x + 16), S(ry + (kSetAppRowH - 20) / 2),
                        S(20), apps_[static_cast<size_t>(app)].installed.installed);
            txt(c, fonts_.body_strong, info.name, left_x + 48, ry, group_l - 12, ry + kSetAppRowH,
                DT_LEFT | DT_END_ELLIPSIS, theme_.text);
            const int current = settings_.app_start_mode[static_cast<size_t>(app)] + 1;
            const int seg_y = ry + (kSetAppRowH - kSetAppSegH) / 2;
            for (int choice = 0; choice < 4; ++choice) {
                const int l = group_l + choice * (kSetAppSegW + kSetAppSegGap);
                const bool active = choice == current;
                const bool seg_hover =
                    !active && hover_ == Key{ Action::SetAppStartMode, app * 4 + choice };
                if (active)
                    pill(c, l, seg_y, l + kSetAppSegW, seg_y + kSetAppSegH, 6, theme_.accent, kNoEdge);
                else
                    pill(c, l, seg_y, l + kSetAppSegW, seg_y + kSetAppSegH, 6,
                         seg_hover ? style_hover_fill(theme_) : theme_.control, theme_.border);
                txt(c, fonts_.small_strong, kAppModes[choice], l, seg_y, l + kSetAppSegW,
                    seg_y + kSetAppSegH, DT_CENTER, active ? theme_.on_accent : theme_.text2);
            }
        }
    }

    // ---- Right column: LightSuite updates + readiness ----------------------
    const int up_y = kSetUpdateY;
    pill(c, right_x, up_y, right_x + right_w, up_y + kSetUpdateH, 12, theme_.card, theme_.border);
    draw_glyph_tile(c, right_x + 16, up_y + 16, kGlyphSync);
    txt(c, fonts_.card_title, L"LightSuite updates", right_x + 64, up_y + 18,
        right_x + right_w - 16, up_y + 40, DT_LEFT | DT_END_ELLIPSIS, theme_.text);

    const bool dev = platform::suite_dev_mode();
    const bool self_job = job_active_ && job_type_ == JobType::SelfUpdate;
    const bool available = suite_update_available() && suite_update_ready();
    std::wstring status, hint;
    COLORREF status_color = theme_.text;
    bool show_progress = false;
    int progress = -1;
    if (dev) {
        status = L"DEV build";
        status_color = theme_.text2;
        hint = L"Network checks, downloads and installs are disabled.";
    } else if (self_job) {
        if (job_status_.rfind(L"Downloading", 0) == 0) {
            status = L"Downloading update\u2026";
            if (job_percent_ >= 0)
                status += L" " + std::to_wstring(job_percent_) + L"%";
            status_color = theme_.accent;
            hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Fetching the setup from GitHub Releases.";
            show_progress = job_percent_ >= 0;
            progress = job_percent_;
        } else if (job_status_.rfind(L"Verifying", 0) == 0) {
            status = L"Verifying download\u2026";
            status_color = theme_.accent;
            hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Checking the SHA-256 checksum.";
        } else {
            status = L"Installing update\u2026";
            status_color = theme_.accent;
            hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". LightSuite closes and restarts automatically.";
        }
    } else if (checking_) {
        status = L"Checking for updates\u2026";
        status_color = theme_.text2;
        hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Contacting GitHub Releases.";
    } else if (!suite_install_error_.empty()) {
        status = suite_install_error_;
        status_color = theme_.bad;
        hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Click the button to retry the update.";
    } else if (available) {
        status = L"Update available: v" + core::format_version(suite_release_.version);
        status_color = theme_.accent;
        hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Downloads, verifies SHA-256, then installs.";
    } else if (suite_checked_ && suite_release_error_ && !suite_release_ok_) {
        status = L"Could not check for updates";
        status_color = theme_.text2;
        hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Check your connection and try again.";
    } else if (suite_checked_) {
        status = L"You're up to date";
        status_color = theme_.good;
        hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Checks GitHub Releases on start.";
    } else {
        status = L"Not checked yet";
        status_color = theme_.text2;
        hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Checks GitHub Releases on start.";
    }
    txt(c, fonts_.body_strong, status, right_x + 16, up_y + 56, right_x + right_w - 16, up_y + 78,
        DT_LEFT | DT_END_ELLIPSIS, status_color);
    txt(c, fonts_.small, hint, right_x + 16, up_y + 80, right_x + right_w - 16, up_y + 96,
        DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
    if (show_progress) {
        const int bar_l = right_x + 16;
        const int bar_r = right_x + right_w - 16;
        const int pct = std::max(0, std::min(100, progress));
        c.round_fill(S(bar_l), S(up_y + 106), S(bar_r), S(up_y + 111), S(2),
                     blend_color(theme_.control, theme_.border, 0.5));
        if (pct > 0) {
            const int fill_r = bar_l + std::max(4, (bar_r - bar_l) * pct / 100);
            c.round_fill(S(bar_l), S(up_y + 106), S(fill_r), S(up_y + 111), S(2), theme_.accent);
        }
    }
    {
        const std::wstring label = suite_update_label();
        const int bw = std::max(120, text_w(fonts_.button, label) + 34);
        const int bl = right_x + right_w - 16 - bw;
        const bool enabled = suite_update_enabled();
        const ButtonStyle bs = (available && enabled) ? ButtonStyle::Primary : ButtonStyle::Secondary;
        draw_button(c, bl, up_y + 118, bw, 32, label, bs, Key{ Action::SuiteUpdateAction, 0 }, !enabled);
    }

    // Installation & readiness card (LightSuite-appropriate checks).
    {
        const platform::SuiteReadiness ready = platform::inspect_suite_readiness();
        const int rd_y = kSetReadyY;
        pill(c, right_x, rd_y, right_x + right_w, rd_y + kSetReadyH, 12, theme_.card, theme_.border);
        txt(c, fonts_.card_title, L"Installation & readiness", right_x + 16, rd_y + 14,
            right_x + right_w - 16, rd_y + 34, DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        std::wstring summary;
        COLORREF summary_color = theme_.text2;
        if (ready.dev_mode) {
            summary = L"DEV build \u00B7 isolated data";
        } else if (ready.installed_for_all_users && ready.uninstaller_present) {
            summary = L"Ready \u00B7 installed for all users";
            summary_color = theme_.good;
        } else if (ready.installed_for_all_users) {
            summary = L"Attention \u00B7 uninstaller missing";
            summary_color = theme_.bad;
        } else {
            summary = L"Ready \u00B7 portable or custom folder";
            summary_color = theme_.warn;
        }
        txt(c, fonts_.body_strong, summary, right_x + 16, rd_y + 40, right_x + right_w - 16, rd_y + 62,
            DT_LEFT | DT_END_ELLIPSIS, summary_color);
        const std::wstring details = L"v" + ready.version + L" \u00B7 " +
                                     (ready.uninstaller_present ? L"Uninstaller present" : L"No uninstaller") +
                                     L" \u00B7 " + (ready.data_dir_exists ? L"Data ready" : L"Data not created");
        txt(c, fonts_.small, details, right_x + 16, rd_y + 66, right_x + right_w - 16, rd_y + 82,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        txt(c, fonts_.small, L"Install: " + ready.exe_dir, right_x + 16, rd_y + 88, right_x + right_w - 16,
            rd_y + 104, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        txt(c, fonts_.small, L"Data: " + ready.data_dir, right_x + 16, rd_y + 108, right_x + right_w - 16,
            rd_y + 124, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
    }

    // Data folder row + About & credits card at the bottom of the right column.
    {
        const int y = kSetLinkY;
        pill(c, right_x, y, right_x + right_w, y + kSetLinkH, 12, theme_.card, theme_.border);
        draw_glyph_tile(c, right_x + 16, y + 11, kGlyphFolder);
        const std::wstring label = L"Open folder";
        const int bw = std::max(76, text_w(fonts_.button, label) + 34);
        const int bl = right_x + right_w - 16 - bw;
        txt(c, fonts_.card_title, L"Data folder", right_x + 64, y + 9, right_x + right_w - 24, y + 26,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        txt(c, fonts_.small, platform::suite_data_dir(), right_x + 64, y + 29, bl - 10, y + 45,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        draw_button(c, bl, y + 13, bw, 30, label, ButtonStyle::Secondary,
                    Key{ Action::OpenDataFolder, 0 }, false);
    }
    {
        const int y = kSetAboutY;
        pill(c, right_x, y, right_x + right_w, y + kSetAboutH, 12, theme_.card, theme_.border);
        txt(c, fonts_.card_title, L"About & credits", right_x + 16, y + 12, right_x + right_w - 16,
            y + 30, DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        const std::wstring ver = L"LightSuite " LIGHTSUITE_VERSION_WIDE;
        txt(c, fonts_.body_strong, ver, right_x + 16, y + 34, right_x + right_w - 16, y + 52,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        txt(c, fonts_.small, L"Created by Daniel Khadour  |  MIT License", right_x + 16, y + 54,
            right_x + right_w - 16, y + 70, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        txt(c, fonts_.small, L"Icons: Segoe Fluent Icons  |  LightLink: LightSuite", right_x + 16,
            y + 72, right_x + right_w - 16, y + 88, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        const int btn_y = y + kSetAboutH - 12 - 32;
        const int right = right_x + right_w - 16;
        const int bw = std::max(96, text_w(fonts_.button, kAboutRepoLabel) + 24);
        draw_button(c, right - bw, btn_y, bw, 32, kAboutRepoLabel, ButtonStyle::Secondary,
                    Key{ Action::OpenRepo, 0 }, false);
    }
}

void MainWindow::paint_strip(Canvas& c)
{
    const int cx = kContentX;
    const int cw = kContentW;
    const int top = kStripTop;
    const int h = kStripH;
    const bool working = job_active_ || batch_active_;
    if (!working && !notice_visible_)
        return;

    pill(c, cx, top, cx + cw, top + h, 12, theme_.card, theme_.border);
    if (working) {
        std::wstring text = job_status_.empty() ? (batch_active_ ? L"Working\u2026" : L"Preparing\u2026") : job_status_;
        int right = cx + cw - 16;
        const bool cancelable = job_active_ && job_type_ == JobType::Install && job_percent_ >= 0 &&
                                !job_cancel_.load();
        if (cancelable) {
            const int bw = 70;
            right -= bw + 10;
            draw_button(c, cx + cw - 16 - bw, top + 8, bw, 28, L"Cancel", ButtonStyle::Secondary,
                        Key{ Action::CancelJob, 0 }, false);
        }
        if (job_percent_ >= 0)
            text += L"  " + std::to_wstring(job_percent_) + L"%";
        txt(c, fonts_.icons, kGlyphSync, cx + 16, top, cx + 36, top + h, DT_CENTER, theme_.accent);
        txt(c, fonts_.body, text, cx + 44, top + 6, right - 8, top + (job_percent_ >= 0 ? 32 : h - 6),
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        if (job_percent_ >= 0) {
            const int bar_l = cx + 44;
            const int bar_r = cx + cw - 20;
            const int pct = std::max(0, std::min(100, job_percent_));
            c.round_fill(S(bar_l), S(top + h - 12), S(bar_r), S(top + h - 8), S(2),
                         blend_color(theme_.control, theme_.border, 0.5));
            if (pct > 0) {
                const int fill_r = bar_l + std::max(4, (bar_r - bar_l) * pct / 100);
                c.round_fill(S(bar_l), S(top + h - 12), S(fill_r), S(top + h - 8), S(2), theme_.accent);
            }
        }
    } else {
        const wchar_t* glyph = notice_error_ ? kGlyphWarning : kGlyphCheck;
        const COLORREF color = notice_error_ ? theme_.bad : theme_.good;
        txt(c, fonts_.icons, glyph, cx + 16, top, cx + 36, top + h, DT_CENTER, color);
        txt(c, fonts_.body, notice_, cx + 44, top, cx + cw - 16, top + h, DT_LEFT | DT_END_ELLIPSIS, theme_.text);
    }
}

// --------------------------------------------------------------- tray / quick --

void MainWindow::add_tray_icon()
{
    if (tray_added_)
        remove_tray_icon();
    ZeroMemory(&nid_, sizeof(nid_));
    nid_.cbSize = sizeof(nid_);
    nid_.hWnd = hwnd_;
    nid_.uID = 1;
    nid_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid_.uCallbackMessage = WM_APP_TRAY;
    const int cx = GetSystemMetrics(SM_CXSMICON);
    const int cy = GetSystemMetrics(SM_CYSMICON);
    nid_.hIcon = static_cast<HICON>(LoadImageW(instance_, MAKEINTRESOURCEW(AppIcons::kSuite), IMAGE_ICON, cx, cy,
                                               LR_DEFAULTCOLOR));
    if (!nid_.hIcon)
        nid_.hIcon = LoadIconW(instance_, MAKEINTRESOURCEW(AppIcons::kSuite));
    wcsncpy(nid_.szTip, core::suite_identity(platform::suite_dev_mode()).tray_tip_base, 127);
    nid_.szTip[127] = 0;
    tray_added_ = Shell_NotifyIconW(NIM_ADD, &nid_) != FALSE;
    update_tray_tip();
}

void MainWindow::remove_tray_icon()
{
    if (!tray_added_)
        return;
    Shell_NotifyIconW(NIM_DELETE, &nid_);
    if (nid_.hIcon) {
        DestroyIcon(nid_.hIcon);
        nid_.hIcon = nullptr;
    }
    tray_added_ = false;
}

void MainWindow::update_tray_tip()
{
    if (!tray_added_)
        return;
    std::wstring tip = core::suite_identity(platform::suite_dev_mode()).version_label + L" - " +
                       std::to_wstring(installed_count()) + L"/" + std::to_wstring(kAppCount) + L" installed";
    const int u = update_count();
    if (u > 0)
        tip += L" - " + std::to_wstring(u) + (u == 1 ? L" update" : L" updates");
    wcsncpy(nid_.szTip, tip.c_str(), 127);
    nid_.szTip[127] = 0;
    nid_.uFlags = NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
    nid_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
}

void MainWindow::on_tray_message(WPARAM wp, LPARAM lp)
{
    (void)wp;
    // Legacy packing like every other Light app (no NIM_SETVERSION): event in
    // LOWORD(lParam), same pattern LightMusic/LightAPM use.
    const UINT ev = LOWORD(lp);
    if (ev == WM_LBUTTONDBLCLK) {
        if (tray_click_pending_) {
            KillTimer(hwnd_, 2);
            tray_click_pending_ = false;
        }
        tray_last_dblclick_tick_ = GetTickCount();
        hide_quick_panel();
        show_main(kShowDefault);
        return;
    }
    if (ev == WM_LBUTTONUP) {
        // Do not arm the single-click timer right after a double-click: the
        // trailing UP of a double-click would otherwise pop the quick panel
        // over the main window it just opened.
        if (GetTickCount() - tray_last_dblclick_tick_ >
            static_cast<DWORD>(GetDoubleClickTime())) {
            if (!tray_click_pending_) {
                tray_click_pending_ = true;
                SetTimer(hwnd_, 2, GetDoubleClickTime(), nullptr);
            }
        }
        return;
    }
    if (ev == WM_RBUTTONUP || ev == WM_CONTEXTMENU) {
        if (tray_click_pending_) {
            KillTimer(hwnd_, 2);
            tray_click_pending_ = false;
        }
        show_tray_menu();
        return;
    }
}

void MainWindow::show_tray_menu()
{
    std::vector<ThemedMenuSpec> specs;
    specs.emplace_back(L"Open LightSuite", 1);
    specs.emplace_back(L"Check for updates", 2, false, false, !(busy() || checking_));
    if (suite_update_available() && suite_update_ready()) {
        const std::wstring label = L"Update LightSuite to v" + core::format_version(suite_release_.version);
        specs.emplace_back(label, 4, false, false, !busy());
    }
    specs.emplace_back(L"", 0, true);
    specs.emplace_back(L"Quit LightSuite", 3);
    POINT pt{};
    GetCursorPos(&pt);
    const int cmd = show_themed_menu(hwnd_, theme_, fonts_, dpi_, pt, specs);
    if (cmd == 1) {
        hide_quick_panel();
        show_main(kShowDefault);
    } else if (cmd == 2) {
        if (!busy())
            start_check(true, true);
    } else if (cmd == 4) {
        if (!busy())
            start_self_update_job();
    } else if (cmd == 3) {
        quit_app();
    }
}

void MainWindow::toggle_quick_panel()
{
    if (quick_visible_) {
        hide_quick_panel();
        return;
    }
    const DWORD now = GetTickCount();
    if (now - quick_hidden_tick_ < static_cast<DWORD>(GetDoubleClickTime()) + 300)
        return;
    show_quick_panel();
}

void MainWindow::hide_quick_panel()
{
    if (!quick_hwnd_)
        return;
    if (quick_visible_ || IsWindowVisible(quick_hwnd_)) {
        // Mark hidden before releasing capture so the WM_CAPTURECHANGED it
        // raises does not re-enter here.
        quick_visible_ = false;
        if (GetCapture() == quick_hwnd_)
            ReleaseCapture();
        ShowWindow(quick_hwnd_, SW_HIDE);
        quick_hidden_tick_ = GetTickCount();
    }
    quick_visible_ = false;
    quick_hover_ = Key{};
    quick_pressed_ = Key{};
    quick_tracking_ = false;
}

void MainWindow::show_quick_panel()
{
    if (!quick_hwnd_)
        return;
    // The tray click only toggles the quick panel: the main window is never
    // opened or hidden here (if it is visible it simply stays behind the
    // topmost panel; if it is hidden in the tray it stays hidden).
    const int w = kQuickW;
    const bool has_job = job_active_ || batch_active_;
    const int h_logical = quick_height(kAppCount, has_job);
    const int pw = S(w);
    const int ph = S(h_logical);

    POINT anchor{};
    GetCursorPos(&anchor);
    HMONITOR mon = MonitorFromPoint(anchor, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    RECT work{};
    if (GetMonitorInfoW(mon, &mi)) {
        work = mi.rcWork;
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    }
    const int margin = S(8);
    int x = work.right - pw - margin;
    int y = work.bottom - ph - margin;
    if (x < work.left + margin)
        x = work.left + margin;
    if (y < work.top + margin)
        y = work.top + margin;

    SetWindowPos(quick_hwnd_, HWND_TOPMOST, x, y, pw, ph, SWP_SHOWWINDOW);
    HRGN rgn = CreateRoundRectRgn(0, 0, pw + 1, ph + 1, S(32), S(32));
    if (rgn)
        SetWindowRgn(quick_hwnd_, rgn, TRUE);
    quick_rebuild_hot();
    quick_visible_ = true;
    hidden_idle_ticks_ = 0;
    runtime_cache_valid_ = false;
    // Quick panel on screen: poll at full rate even if the main window is
    // hidden in the tray (timer 4 belongs to the main window).
    set_poll_interval(250);
    quick_hover_ = Key{};
    quick_pressed_ = Key{};
    quick_tracking_ = false;
    InvalidateRect(quick_hwnd_, nullptr, FALSE);
    UpdateWindow(quick_hwnd_);
    force_foreground(quick_hwnd_);
    SetFocus(quick_hwnd_);
    // Capture makes outside clicks land on the panel (dismissed in
    // quick_proc) and its loss dismisses it too; WM_ACTIVATE alone did not
    // reliably close the panel when another app was clicked.
    SetCapture(quick_hwnd_);
    // Capture suppresses WM_SETCURSOR; apply the panel's own cursor state
    // (freshly reset to no hover -> arrow) instead of inheriting a stale one.
    SetCursor(LoadCursorW(nullptr, quick_hover_.valid() ? IDC_HAND : IDC_ARROW));
}

void MainWindow::quick_rebuild_hot()
{
    quick_hots_.clear();
    const int w = kQuickW;
    const bool has_job = job_active_ || batch_active_;
    const int footer_top = quick_footer_top(kAppCount, has_job);
    if (!busy() && !checking_)
        quick_hots_.push_back(Hot{ RECT{ w - 44, 12, w - 12, 40 }, Action::CheckUpdates, 0 });
    for (int i = 0; i < kAppCount; ++i) {
        const int y = kQuickTop + i * kQuickRowStep;
        quick_hots_.push_back(Hot{ RECT{ 10, y, w - 10, y + kQuickRowH }, Action::NavApp, i });
        if (card_action_enabled(i))
            quick_hots_.push_back(Hot{ RECT{ w - 98, y + 9, w - 22, y + 37 }, Action::CardAction, i });
    }
    quick_hots_.push_back(Hot{ RECT{ 12, footer_top, w - 12, footer_top + 34 }, Action::PanelOpenMain, 0 });
}

MainWindow::Key MainWindow::find_quick_hot(int x, int y) const
{
    const int lx = MulDiv(x, 96, dpi_);
    const int ly = MulDiv(y, 96, dpi_);
    for (auto it = quick_hots_.rbegin(); it != quick_hots_.rend(); ++it) {
        if (lx >= it->r.left && lx < it->r.right && ly >= it->r.top && ly < it->r.bottom)
            return Key{ it->action, it->arg };
    }
    return Key{};
}

void MainWindow::quick_activate(const Hot& hot)
{
    switch (hot.action) {
    case Action::CheckUpdates:
        if (!busy() && !checking_)
            start_check(true, true);
        break;
    case Action::NavApp:
        page_ = Page::App;
        page_app_ = hot.arg;
        confirm_uninstall_ = false;
        hide_quick_panel();
        show_main(kShowAppBase + hot.arg);
        break;
    case Action::CardAction: {
        const int app = hot.arg;
        const bool opens_only = apps_[app].installed.installed &&
                                !apps_[app].update_available && !apps_[app].installed.running;
        activate_app_primary(app);
        if (opens_only) {
            hide_quick_panel();
        } else if (quick_visible_) {
            quick_rebuild_hot();
            show_quick_panel();
        }
        break;
    }
    case Action::PanelOpenMain:
        hide_quick_panel();
        show_main(kShowDefault);
        break;
    default:
        break;
    }
}

void MainWindow::quick_on_mouse_move(int x, int y)
{
    const Key k = find_quick_hot(x, y);
    if (k != quick_hover_) {
        const Key old = quick_hover_;
        quick_hover_ = k;
        invalidate_quick_key_rect(old);
        invalidate_quick_key_rect(k);
    }
    // Capture suppresses WM_SETCURSOR; mirror the hit-test cursor here.
    SetCursor(LoadCursorW(nullptr, quick_hover_.valid() ? IDC_HAND : IDC_ARROW));
    if (!quick_tracking_) {
        TRACKMOUSEEVENT t{ sizeof(t), TME_LEAVE, quick_hwnd_, 0 };
        TrackMouseEvent(&t);
        quick_tracking_ = true;
    }
}

void MainWindow::quick_on_lbutton_down(int x, int y)
{
    SetFocus(quick_hwnd_);
    quick_pressed_ = find_quick_hot(x, y);
    InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

void MainWindow::quick_on_lbutton_up(int x, int y)
{
    const Key pressed = quick_pressed_;
    quick_pressed_ = Key{};
    const Key k = find_quick_hot(x, y);
    if (pressed.valid() && k == pressed) {
        Hot copy{};
        bool found = false;
        for (auto it = quick_hots_.rbegin(); it != quick_hots_.rend(); ++it) {
            if (it->action == k.action && it->arg == k.arg) {
                copy = *it;
                found = true;
                break;
            }
        }
        if (found)
            quick_activate(copy);
    }
    if (quick_hwnd_)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

LRESULT MainWindow::quick_proc(UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(quick_hwnd_, &ps);
        RECT rc{};
        GetClientRect(quick_hwnd_, &rc);
        paint_quick(dc, rc.right, rc.bottom, &ps.rcPaint);
        EndPaint(quick_hwnd_, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
        quick_on_mouse_move(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        return 0;
    case WM_MOUSELEAVE:
        quick_tracking_ = false;
        if (quick_hover_.valid()) {
            const Key old = quick_hover_;
            quick_hover_ = Key{};
            invalidate_quick_key_rect(old);
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && quick_hover_.valid()) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN: {
        // With capture held, clicks on other windows (or the tray) arrive
        // here with client coords outside the panel: dismiss instead of
        // activating. Inside clicks keep the normal press handling.
        RECT rc{};
        GetClientRect(quick_hwnd_, &rc);
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (quick_visible_ && (x < 0 || y < 0 || x >= rc.right || y >= rc.bottom)) {
            hide_quick_panel();
            return 0;
        }
        if (msg == WM_LBUTTONDOWN)
            quick_on_lbutton_down(x, y);
        return 0;
    }
    case WM_CAPTURECHANGED:
        if (quick_visible_)
            hide_quick_panel();
        return 0;
    case WM_LBUTTONUP:
        quick_on_lbutton_up(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && quick_visible_)
            hide_quick_panel();
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            hide_quick_panel();
            return 0;
        }
        break;
    case WM_DPICHANGED:
        sync_resolution_scale(static_cast<int>(HIWORD(wp)), quick_hwnd_, nullptr, false);
        return 0;
    case WM_CLOSE:
        hide_quick_panel();
        return 0;
    default:
        break;
    }
    return DefWindowProcW(quick_hwnd_, msg, wp, lp);
}

void MainWindow::paint_quick(HDC dc, int w, int h, const RECT* dirty)
{
    Canvas c;
    const int ox = dirty ? dirty->left : 0;
    const int oy = dirty ? dirty->top : 0;
    const int sw = dirty ? std::max(1, static_cast<int>(dirty->right - dirty->left)) : w;
    const int sh = dirty ? std::max(1, static_cast<int>(dirty->bottom - dirty->top)) : h;
    if (!c.begin(dc, sw, sh, theme_.card, dpi_, ox, oy))
        return;

    // Logical panel width: w/h are physical client pixels (used only for the
    // canvas/ring), while pill/txt/draw_button take logical coordinates.
    const int W = kQuickW;
    // Swap hover/pressed to the quick panel's own input state while reusing
    // the shared button painter.
    const Key saved_hover = hover_;
    const Key saved_pressed = pressed_;
    hover_ = quick_hover_;
    pressed_ = quick_pressed_;

    c.ring(0, 0, w, h, S(16), std::max(1, S(1)), theme_.border, theme_.card);

    icons_.draw(c, AppIcons::kSuite, S(14), S(12), S(26), true);
    txt(c, fonts_.brand, L"LightSuite", 50, 11, 290, 27, DT_LEFT, theme_.text);
    std::wstring sub = std::to_wstring(installed_count()) + L" of " + std::to_wstring(kAppCount) + L" installed";
    const int upd = update_count();
    if (upd > 0)
        sub += L" \u00B7 " + std::to_wstring(upd) + (upd == 1 ? L" update" : L" updates");
    if (suite_update_available() && suite_update_ready())
        sub += L" \u00B7 LightSuite v" + core::format_version(suite_release_.version);
    txt(c, fonts_.small, sub, 50, 27, 300, 41, DT_LEFT | DT_END_ELLIPSIS, theme_.text2);

    const Key check_key{ Action::CheckUpdates, 0 };
    const bool check_hover = quick_hover_ == check_key && !busy() && !checking_;
    if (check_hover)
        pill(c, 304, 12, 336, 40, 8, style_hover_fill(theme_), kNoEdge);
    txt(c, fonts_.icons, kGlyphRefresh, 304, 12, 336, 40, DT_CENTER,
        check_hover ? theme_.accent : theme_.text2);

    for (int i = 0; i < kAppCount; ++i) {
        const core::AppInfo& info = core::app_at(i);
        const AppState& st = apps_[i];
        const int y = kQuickTop + i * kQuickRowStep;
        const bool installed = st.installed.installed;
        const bool row_hover = quick_hover_ == Key{ Action::NavApp, i };
        if (row_hover)
            pill(c, 10, y, W - 10, y + kQuickRowH, 10, style_hover_card(theme_), kNoEdge);
        icons_.draw(c, AppIcons::app_resource(i), S(22), S(y + 10), S(24), installed);

        txt(c, fonts_.body_strong, info.name, 56, y + 5, 244, y + 21, DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        std::wstring line;
        COLORREF line_color = theme_.text2;
        if (installed) {
            if (st.update_available) {
                line = L"Update v" + core::format_version(st.release.version) + L" available";
                line_color = theme_.accent;
            } else if (st.installed.running) {
                line = L"Running";
                if (!st.installed.version.empty())
                    line += L" \u00B7 v" + st.installed.version;
            } else {
                line = L"Installed";
                if (!st.installed.version.empty())
                    line += L" \u00B7 v" + st.installed.version;
            }
        } else {
            line = L"Not installed";
        }
        txt(c, fonts_.small, line, 56, y + 24, 244, y + 38, DT_LEFT | DT_END_ELLIPSIS, line_color);

        const bool enabled = card_action_enabled(i);
        const bool running = installed && st.installed.running;
        const std::wstring blabel =
            st.update_available ? L"Update" : (running ? L"Close" : (installed ? L"Open" : L"Install"));
        const ButtonStyle bstyle =
            (!installed || st.update_available)
                ? ButtonStyle::Primary
                : (running ? ButtonStyle::Danger : ButtonStyle::Secondary);
        draw_button(c, 250, y + 9, 76, 28, blabel, bstyle, Key{ Action::CardAction, i }, !enabled);
    }

    const bool has_job = job_active_ || batch_active_;
    const int rows_bottom = quick_rows_bottom(kAppCount);
    if (has_job) {
        std::wstring text = job_status_.empty() ? (batch_active_ ? L"Working\u2026" : L"Preparing\u2026") : job_status_;
        if (job_percent_ >= 0)
            text += L"  " + std::to_wstring(job_percent_) + L"%";
        txt(c, fonts_.small, text, 14, rows_bottom + 4, W - 14, rows_bottom + 24, DT_LEFT | DT_END_ELLIPSIS,
            theme_.accent);
    }
    const int footer_top = quick_footer_top(kAppCount, has_job);
    draw_button(c, 12, footer_top, W - 24, kQuickFooterH, L"Open LightSuite", ButtonStyle::Secondary,
                Key{ Action::PanelOpenMain, 0 }, false);

    hover_ = saved_hover;
    pressed_ = saved_pressed;
    c.end(ox, oy);
}

// ------------------------------------------------------------ startup splash --

void MainWindow::show_startup_splash()
{
    if (!hwnd_)
        return;
    const int sw = S(kSplashW);
    const int sh = S(kSplashH);
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const int x = work.left + ((work.right - work.left) - sw) / 2;
    const int y = work.top + ((work.bottom - work.top) - sh) / 2;
    splash_apps_ = startup_wait_;
    startup_tick_ = GetTickCount();
    splash_hwnd_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, splash_class(),
                                   core::suite_identity(platform::suite_dev_mode()).quick_title, WS_POPUP, x, y,
                                   sw, sh, nullptr, nullptr, instance_, this);
    if (!splash_hwnd_) {
        // No splash available: show the window right away and let the live
        // cards fill in as the apps come online.
        startup_wait_.fill(false);
        splash_apps_.fill(false);
        ShowWindow(hwnd_, SW_SHOWNORMAL);
        force_foreground(hwnd_);
        UpdateWindow(hwnd_);
        return;
    }
    HRGN rgn = CreateRoundRectRgn(0, 0, sw + 1, sh + 1, S(32), S(32));
    if (rgn)
        SetWindowRgn(splash_hwnd_, rgn, TRUE);
    ShowWindow(splash_hwnd_, SW_SHOW);
    force_foreground(splash_hwnd_);
    InvalidateRect(splash_hwnd_, nullptr, FALSE);
    UpdateWindow(splash_hwnd_);
    SetTimer(hwnd_, 5, 120, nullptr);
}

void MainWindow::poll_startup_wait()
{
    poll_links();
    const DWORD elapsed = GetTickCount() - startup_tick_;
    bool any_pending = false;
    for (int i = 0; i < kAppCount; ++i) {
        if (!startup_wait_[static_cast<size_t>(i)])
            continue;
        AppState& a = apps_[i];
        const core::AppInfo& info = core::app_at(i);
        if (minimize_phase_[static_cast<size_t>(i)] != 0) {
            // Minimized mode sweep: land the app in tray + taskbar without
            // ever showing its window in front. Iconify in place until the
            // window is a taskbar button; if it cannot be iconified (no
            // window yet, or an elevated instance we cannot drive) keep
            // trying until the grace timeout, then leave it in the tray.
            if (elapsed > 4500) {
                minimize_phase_[static_cast<size_t>(i)] = 0;
                startup_wait_[static_cast<size_t>(i)] = false;
                continue;
            }
            if (a.installed.running) {
                if (platform::app_window_iconic(info)) {
                    minimize_phase_[static_cast<size_t>(i)] = 0;
                    startup_wait_[static_cast<size_t>(i)] = false;
                    silent_running_[static_cast<size_t>(i)] = false;
                    continue;
                }
                platform::app_iconify_window(info);
            }
            any_pending = true;
            continue;
        }
        // Ready when the app publishes fresh LightLink state; if it is up but
        // slow to link, or never came up, stop blocking the suite after a
        // short grace period.
        if (a.link.linked || (a.installed.running && elapsed > 2500) || (!a.installed.running && elapsed > 1800)) {
            startup_wait_[static_cast<size_t>(i)] = false;
            continue;
        }
        any_pending = true;
    }
    if (splash_hwnd_)
        InvalidateRect(splash_hwnd_, nullptr, FALSE);
    if (!any_pending || elapsed > 7000)
        finish_startup_splash();
}

void MainWindow::finish_startup_splash()
{
    KillTimer(hwnd_, 5);
    startup_wait_.fill(false);
    minimize_phase_.fill(0);
    if (splash_hwnd_) {
        HWND splash = splash_hwnd_;
        splash_hwnd_ = nullptr;
        DestroyWindow(splash);
    }
    if (!start_minimized_ && hwnd_ && !IsWindowVisible(hwnd_)) {
        ShowWindow(hwnd_, SW_SHOWNORMAL);
        force_foreground(hwnd_);
        // Splash ticks armed timer 4 at 1500 ms while hidden; restore 250 ms.
        set_poll_interval(250);
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        UpdateWindow(hwnd_);
    }
}

void MainWindow::paint_splash(HDC dc, int w, int h, const RECT* dirty)
{
    Canvas c;
    const int ox = dirty ? dirty->left : 0;
    const int oy = dirty ? dirty->top : 0;
    const int sw = dirty ? std::max(1, static_cast<int>(dirty->right - dirty->left)) : w;
    const int sh = dirty ? std::max(1, static_cast<int>(dirty->bottom - dirty->top)) : h;
    if (!c.begin(dc, sw, sh, theme_.card, dpi_, ox, oy))
        return;
    const int W = 420;
    c.ring(0, 0, w, h, S(16), std::max(1, S(1)), theme_.border, theme_.card);
    icons_.draw(c, AppIcons::kSuite, S(20), S(18), S(34), true);
    txt(c, fonts_.hero_title, L"LightSuite", 66, 14, W - 20, 36, DT_LEFT, theme_.text);
    txt(c, fonts_.small, L"Starting your apps in the background\u2026", 66, 37, W - 20, 53, DT_LEFT,
        theme_.text2);

    static const wchar_t* kShort[kAppCount] = { L"APM", L"APO", L"Monitor", L"Music", L"Cleaner", L"TaskMgr",
                                                L"Explorer", L"Compressor" };
    const int inner = blend_color(theme_.card, theme_.bg, 0.45);
    int total = 0;
    int done = 0;
    for (int i = 0; i < kAppCount; ++i) {
        if (splash_apps_[static_cast<size_t>(i)]) {
            ++total;
            if (!startup_wait_[static_cast<size_t>(i)])
                ++done;
        }
    }
    const int cell_w = total > 0 ? std::min(72, (W - 32) / total) : 72;
    int cx = (W - total * cell_w) / 2;
    for (int i = 0; i < kAppCount; ++i) {
        if (!splash_apps_[static_cast<size_t>(i)])
            continue;
        const int tx = cx + (cell_w - 40) / 2;
        const bool ready = !startup_wait_[static_cast<size_t>(i)];
        pill(c, tx, 70, tx + 40, 110, 10, inner, theme_.border);
        icons_.draw(c, AppIcons::app_resource(i), S(tx + 8), S(78), S(24), true);
        txt(c, fonts_.small, kShort[i], cx, 114, cx + cell_w, 130, DT_CENTER, ready ? theme_.text : theme_.text2);
        if (ready) {
            c.fill_circle(S(tx + 34), S(76), S(7), theme_.good);
            txt(c, fonts_.icons_small, kGlyphCheck, tx + 27, 68, tx + 43, 84, DT_CENTER, kOnSolid);
        }
        cx += cell_w;
    }

    const int bar_l = 20;
    const int bar_r = W - 20;
    const int bar_y = 138;
    c.round_fill(S(bar_l), S(bar_y), S(bar_r), S(bar_y + 4), S(2), blend_color(theme_.control, theme_.border, 0.5));
    if (total > 0 && done > 0) {
        const int fill_r = bar_l + std::max(4, (bar_r - bar_l) * done / total);
        c.round_fill(S(bar_l), S(bar_y), S(fill_r), S(bar_y + 4), S(2), theme_.accent);
    }
    c.end(ox, oy);
}

LRESULT MainWindow::splash_proc(UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(splash_hwnd_, &ps);
        RECT rc{};
        GetClientRect(splash_hwnd_, &rc);
        paint_splash(dc, rc.right, rc.bottom, &ps.rcPaint);
        EndPaint(splash_hwnd_, &ps);
        return 0;
    }
    case WM_LBUTTONUP:
    case WM_KEYDOWN:
        finish_startup_splash();
        return 0;
    case WM_DPICHANGED:
        sync_resolution_scale(static_cast<int>(HIWORD(wp)), splash_hwnd_, nullptr, false);
        return 0;
    case WM_CLOSE:
        finish_startup_splash();
        return 0;
    default:
        break;
    }
    return DefWindowProcW(splash_hwnd_, msg, wp, lp);
}

// ------------------------------------------------------------------ window ---

LRESULT MainWindow::wnd_proc(UINT msg, WPARAM wp, LPARAM lp)
{
    if (taskbar_created_msg_ && msg == taskbar_created_msg_) {
        tray_added_ = false;
        add_tray_icon();
        return 0;
    }
    switch (msg) {
    case WM_CREATE:
        add_tray_icon();
        set_poll_interval(250);
        return 0;
    case WM_ENTERSIZEMOVE:
        in_size_move_ = true;
        return 0;
    case WM_EXITSIZEMOVE:
        in_size_move_ = false;
        poll_links();
        return 0;
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED) {
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        return 0;
    case WM_DPICHANGED:
        sync_resolution_scale(static_cast<int>(HIWORD(wp)), hwnd_,
                              reinterpret_cast<const RECT*>(lp), false);
        return 0;
    case WM_DISPLAYCHANGE:
        sync_resolution_scale(0, hwnd_, nullptr, false);
        return 0;
    case WM_SETTINGCHANGE:
        if (wp == SPI_SETWORKAREA ||
            (lp && wcscmp(reinterpret_cast<const wchar_t*>(lp), L"WorkArea") == 0)) {
            sync_resolution_scale(0, hwnd_, nullptr, false);
        } else if (lp && wcscmp(reinterpret_cast<const wchar_t*>(lp), L"ImmersiveColorSet") == 0) {
            reload_theme_fonts();
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
            if (quick_visible_ && quick_hwnd_)
                InvalidateRect(quick_hwnd_, nullptr, FALSE);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd_, &ps);
        RECT rc{};
        GetClientRect(hwnd_, &rc);
        paint(dc, rc.right, rc.bottom, &ps.rcPaint);
        EndPaint(hwnd_, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (drag_slider_ >= 0) {
            const int value = slider_value_from_x(drag_slider_, MulDiv(x, 96, dpi_));
            if (value != drag_value_) {
                drag_value_ = value;
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return 0;
        }
        const Key k = find_hot(x, y);
        if (k != hover_) {
            const Key old = hover_;
            hover_ = k;
            invalidate_key_rect(old);
            invalidate_key_rect(k);
        }
        if (!mouse_tracking_) {
            TRACKMOUSEEVENT t{ sizeof(t), TME_LEAVE, hwnd_, 0 };
            TrackMouseEvent(&t);
            mouse_tracking_ = true;
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        mouse_tracking_ = false;
        if (hover_.valid()) {
            const Key old = hover_;
            hover_ = Key{};
            invalidate_key_rect(old);
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && hover_.valid() && hover_.action != Action::Slider) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN: {
        SetFocus(hwnd_);
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        const Key k = find_hot(x, y);
        if (k.action == Action::Slider) {
            begin_slider_drag(k.arg, MulDiv(x, 96, dpi_));
            if (drag_slider_ >= 0)
                SetCapture(hwnd_);
            pressed_ = Key{};
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }
        pressed_ = k;
        if (k.valid())
            SetCapture(hwnd_);
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    }
    case WM_LBUTTONUP: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (drag_slider_ >= 0) {
            const int id = drag_slider_;
            drag_value_ = slider_value_from_x(id, MulDiv(x, 96, dpi_));
            finish_slider_drag();
            if (GetCapture() == hwnd_)
                ReleaseCapture();
            return 0;
        }
        const Key pressed = pressed_;
        pressed_ = Key{};
        if (GetCapture() == hwnd_)
            ReleaseCapture();
        const Key k = find_hot(x, y);
        if (pressed.valid() && k == pressed) {
            Hot copy{};
            bool found = false;
            for (auto it = hots_.rbegin(); it != hots_.rend(); ++it) {
                if (it->action == pressed.action && it->arg == pressed.arg) {
                    copy = *it;
                    found = true;
                    break;
                }
            }
            if (found)
                activate(copy);
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    }
    case WM_CAPTURECHANGED:
        if (pressed_.valid() || drag_slider_ >= 0) {
            pressed_ = Key{};
            drag_slider_ = -1;
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && confirm_uninstall_) {
            confirm_uninstall_ = false;
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }
        if (wp == VK_ESCAPE &&
            (confirm_mon_reset_ || confirm_apm_reset_ || confirm_apo_discard_ || confirm_cleaner_boost_)) {
            confirm_mon_reset_ = false;
            confirm_apm_reset_ = false;
            confirm_apo_discard_ = false;
            confirm_cleaner_boost_ = false;
            rebuild_hot();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_TIMER:
        if (wp == 1) {
            clear_notice();
            // Notice lives only in the bottom strip: repaint just that band.
            RECT strip{ S(kContentX), S(kStripTop), S(kContentX + kContentW), S(kStripTop + kStripH) };
            InvalidateRect(hwnd_, &strip, FALSE);
            return 0;
        }
        if (wp == 4) {
            // Polling enumerates processes/windows on the UI thread: never
            // while the user drags the window. poll_links picks the cadence
            // (250 ms on screen; hidden backs off 1500 -> 3000 ms idle).
            if (!in_size_move_)
                poll_links(false);
            return 0;
        }
        if (wp == 5) {
            poll_startup_wait();
            return 0;
        }
        if (wp == 2) {
            KillTimer(hwnd_, 2);
            if (tray_click_pending_) {
                tray_click_pending_ = false;
                toggle_quick_panel();
            }
            return 0;
        }
        break;
    case WM_APP_RELEASE:
        on_release_result(reinterpret_cast<CheckResult*>(lp));
        return 0;
    case WM_APP_CHECK_DONE:
        on_check_done();
        return 0;
    case WM_APP_JOB_UPDATE:
        on_job_update_message();
        return 0;
    case WM_APP_JOB_DONE:
        on_job_done_message();
        return 0;
    case WM_APP_TRAY:
        on_tray_message(wp, lp);
        return 0;
    case WM_APP_SHOW:
        show_main(static_cast<int>(wp));
        return 0;
    case WM_APP_QUIT_REQUEST:
        quit_app();
        return 0;
    case WM_CLOSE:
        if (!shutting_down_) {
            hide_quick_panel();
            ShowWindow(hwnd_, SW_HIDE);
        }
        return 0;
    case WM_DESTROY:
        shutting_down_ = true;
        remove_tray_icon();
        KillTimer(hwnd_, 1);
        KillTimer(hwnd_, 2);
        KillTimer(hwnd_, 4);
        poll_timer_ms_ = 0;
        KillTimer(hwnd_, 5);
        clear_slider_state();
        if (splash_hwnd_ && IsWindow(splash_hwnd_)) {
            DestroyWindow(splash_hwnd_);
            splash_hwnd_ = nullptr;
        }
        if (quick_hwnd_ && IsWindow(quick_hwnd_)) {
            DestroyWindow(quick_hwnd_);
            quick_hwnd_ = nullptr;
        }
        if (job_thread_.joinable())
            job_thread_.detach();
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}
