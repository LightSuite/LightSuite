#include "main_window.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

#include <commctrl.h>
#include <objbase.h>
#include <shellapi.h>
#include <windowsx.h>

#include "ui_style.h"
#include "widgets.h"
#include "core/dock.h"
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
constexpr wchar_t kGlyphChevronDown[] = L"\uE70D";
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
constexpr int kContentX = 108; // sidebar + 24 padding (default 960 width)
constexpr int kContentW = 828;
constexpr int kMinClientW = 800;
constexpr int kMinClientH = 620;
constexpr int kHomeGridTop = 200;
constexpr int kHomeCardGap = 8;
constexpr int kHomeCardHMax = 84;

// Settings page geometry shared by paint_settings, rebuild_hot and scroll.
// All content rects are in content-local logical px; painting applies
// -settings_scroll_ and hots subtract it, fixed viewport chrome does neither.
constexpr int kSetLeftW = 456;
constexpr int kSetColGap = 16;
constexpr int kSetRightX = kContentX + kSetLeftW + kSetColGap; // 580
constexpr int kSetRightW = kContentW - kSetLeftW - kSetColGap; // 356
constexpr int kSetCardY = 100;
constexpr int kSetCardPadY = 8;
constexpr int kSetCardPadX = 16;
constexpr int kSetRowH = 56;
constexpr int kSetCardHeaderH = 50;
constexpr int kSetExpanderH = 44;
constexpr int kSetAppRowH = 36;
constexpr int kSetResetH = 40;
constexpr int kSetCardGap = 12;
constexpr int kSetUpdateH = 164;
constexpr int kSetReadyH = 156;
constexpr int kSetLinkH = 60;
constexpr int kSetSegH = 32;
constexpr int kSetSegGap = 6;
constexpr int kSetSegRadius = 4;
constexpr int kSetSegMinW = 64;
constexpr int kSetDropW = 156;
constexpr int kSetDropH = 32;
constexpr int kSetContentViewTop = 68;
constexpr int kSetContentViewBottom = kStripTop - 8; // 624
constexpr int kSetScrollStep = 48;
constexpr int kSetScrollbarX = kContentX + kContentW + 8; // 944
constexpr int kSetScrollbarW = 8;
constexpr int kSetScrollbarTop = 76;
constexpr int kSetScrollbarBottom = kStripTop - 8; // 624
// App start-mode dropdown popup (single line items, opens to the RIGHT of
// the control, Windows 11 ComboBox style accent bar on the selected item).
constexpr int kModeMenuMinW = 236;
constexpr int kModeMenuItemH = 32;
constexpr int kModeMenuPad = 4;
constexpr int kModeMenuGap = 6;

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

DWORD main_window_style()
{
    return WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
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
    if (foreground == hwnd)
        return;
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
    if (settings_tip_hwnd_ && IsWindow(settings_tip_hwnd_))
        DestroyWindow(settings_tip_hwnd_);
    settings_tip_hwnd_ = nullptr;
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
    RECT rc{ 0, 0, S(client_w_), S(client_h_) };
    AdjustWindowRectExForDpi(&rc, main_window_style(), FALSE, WS_EX_APPWINDOW,
                             static_cast<UINT>(std::max(96, monitor_dpi_)));
    return rc.right - rc.left;
}

int MainWindow::outer_window_height() const
{
    RECT rc{ 0, 0, S(client_w_), S(client_h_) };
    AdjustWindowRectExForDpi(&rc, main_window_style(), FALSE, WS_EX_APPWINDOW,
                             static_cast<UINT>(std::max(96, monitor_dpi_)));
    return rc.bottom - rc.top;
}

int MainWindow::content_x() const
{
    return kSidebarW + 24;
}

int MainWindow::content_w() const
{
    return std::max(320, client_w_ - content_x() - 24);
}

bool MainWindow::status_strip_visible() const
{
    return job_active_ || batch_active_ || notice_visible_;
}

int MainWindow::strip_top() const
{
    // Reserve the 66px status strip band only while a notice/job strip is
    // actually shown; otherwise the content viewport uses the full height.
    return client_h_ - (status_strip_visible() ? 66 : 16);
}

int MainWindow::strip_h() const
{
    return kStripH;
}

int MainWindow::set_view_bottom() const
{
    return strip_top() - 8;
}

int MainWindow::set_left_w() const
{
    const int cw = content_w();
    if (cw < 700)
        return cw; // stacked single-column layout
    if (cw >= kContentW)
        return kSetLeftW + (cw - kContentW) / 2;
    return std::max(356, cw - kSetColGap - kSetRightW);
}

int MainWindow::set_right_x() const
{
    if (content_w() < 700)
        return content_x();
    return content_x() + set_left_w() + kSetColGap;
}

int MainWindow::set_right_w() const
{
    if (content_w() < 700)
        return content_w();
    return content_x() + content_w() - set_right_x();
}

int MainWindow::home_columns() const
{
    const int cw = content_w();
    if (cw >= 1080)
        return 3;
    if (cw >= 620)
        return 2;
    return 1;
}

int MainWindow::home_card_w() const
{
    const int cols = home_columns();
    return std::max(200, (content_w() - (cols - 1) * 12) / cols);
}

int MainWindow::home_card_h() const
{
    const int cols = home_columns();
    const int rows = (kAppCount + cols - 1) / cols;
    const int avail = strip_top() - kHomeGridTop - 8 - (rows - 1) * kHomeCardGap;
    return std::clamp(rows > 0 ? avail / rows : kHomeCardHMax, 64, kHomeCardHMax);
}

int MainWindow::home_card_step() const
{
    return home_card_h() + kHomeCardGap;
}

int MainWindow::sidebar_step() const
{
    // 8 app rows + Settings row (item height = step - 4), gap 30, margins.
    const int step = (client_h_ - 168) / (kAppCount + 1);
    return std::clamp(step, 46, kSidebarItemStep);
}

int MainWindow::sidebar_item_h() const
{
    return sidebar_step() - 4;
}

int MainWindow::sidebar_settings_top() const
{
    return kSidebarAppTop + kAppCount * sidebar_step() + kSidebarSettingsGap;
}

int MainWindow::sidebar_settings_bottom() const
{
    return sidebar_settings_top() + sidebar_item_h();
}

void MainWindow::set_client_layout_size(int logical_w, int logical_h)
{
    logical_w = std::max(kMinClientW, logical_w);
    logical_h = std::max(kMinClientH, logical_h);
    if (logical_w == client_w_ && logical_h == client_h_)
        return;
    client_w_ = logical_w;
    client_h_ = logical_h;
    const SettingsLayout lay = settings_layout();
    if (settings_scroll_ > lay.max_scroll)
        settings_scroll_ = lay.max_scroll;
    if (settings_scroll_ < 0)
        settings_scroll_ = 0;
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::update_layout_size_from_hwnd()
{
    if (!hwnd_)
        return;
    RECT rc{};
    if (!GetClientRect(hwnd_, &rc) || rc.right <= 0 || rc.bottom <= 0)
        return;
    const int dpi = dpi_ > 0 ? dpi_ : 96;
    set_client_layout_size(MulDiv(rc.right, 96, dpi), MulDiv(rc.bottom, 96, dpi));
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

    const DWORD style = main_window_style();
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
    create_settings_tooltip();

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
    dock_sync();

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
    close_mode_menu(false);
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

void MainWindow::close_requested()
{
    if (shutting_down_)
        return;
    if (settings_.close_to_tray) {
        // Explicit opt-in: keep running in the tray with the dock following the
        // usual taskbar/foreground visibility rules; tray clicks reopen.
        hide_quick_panel();
        close_mode_menu(false);
        if (hwnd_)
            ShowWindow(hwnd_, SW_HIDE);
        return;
    }
    quit_app();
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
    // The dock runs in its own host process: closing/exiting the hub must
    // leave an enabled dock running (only Settings off / Exit dock stops it).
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
        return L"Check now";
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
    return L"Check now";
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
    const bool strip_was = status_strip_visible();
    notice_ = text;
    notice_error_ = error;
    notice_visible_ = true;
    if (!strip_was) {
        const SettingsLayout lay = settings_layout();
        if (settings_scroll_ > lay.max_scroll)
            settings_scroll_ = lay.max_scroll;
        rebuild_hot();
    }
    if (hwnd_)
        SetTimer(hwnd_, 1, 8000, nullptr);
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

void MainWindow::clear_notice()
{
    const bool strip_was = status_strip_visible();
    notice_visible_ = false;
    notice_.clear();
    if (hwnd_)
        KillTimer(hwnd_, 1);
    if (strip_was && !status_strip_visible()) {
        const SettingsLayout lay = settings_layout();
        if (settings_scroll_ > lay.max_scroll)
            settings_scroll_ = lay.max_scroll;
        rebuild_hot();
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
    }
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
    const int cx = content_x();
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
        if (st.window_visible) {
            // App window is open: the card/header action closes it.
            if (!platform::close_app(info))
                set_notice(std::wstring(L"Could not close ") + info.name + L".", true);
        } else if (platform::launch_app(info, st.installed)) {
            silent_running_[static_cast<size_t>(app)] = false;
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
        platform::save_settings_async(settings_);
    } else {
        settings_.check_updates_on_start = !settings_.check_updates_on_start;
        platform::save_settings_async(settings_);
    }
    rebuild_hot();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::toggle_close_to_tray()
{
    settings_.close_to_tray = !settings_.close_to_tray;
    platform::save_settings_async(settings_);
    rebuild_hot();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::set_start_mode(core::StartMode mode)
{
    if (settings_.start_mode == mode)
        return;
    settings_.start_mode = mode;
    platform::save_settings_async(settings_);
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

void MainWindow::close_mode_menu(bool keep_focus)
{
    dropdown_open_app_ = -1;
    dropdown_active_ = 0;
    if (!keep_focus)
        settings_focus_app_ = -1;
}

RECT MainWindow::settings_viewport_rect(const RECT& local) const
{
    return RECT{ local.left, local.top - settings_scroll_, local.right,
                 local.bottom - settings_scroll_ };
}

bool MainWindow::settings_menu_contains_logical(int lx, int ly) const
{
    const SettingsLayout lay = settings_layout();
    if (!lay.menu_open || lay.menu_app < 0)
        return false;
    const RECT m = settings_viewport_rect(lay.menu);
    return lx >= m.left && lx < m.right && ly >= m.top && ly < m.bottom;
}

bool MainWindow::settings_menu_press(int lx, int ly)
{
    if (dropdown_open_app_ < 0)
        return false;
    if (settings_menu_contains_logical(lx, ly))
        return false; // menu item: let the normal hot hit-test run
    // Any click outside an item (empty area, other row/control/dropdown,
    // menu's own button, title bar/NC handled separately) closes the popup
    // and is consumed so no underlying command fires from the dismiss click.
    settings_dismiss_popup();
    return true;
}

void MainWindow::settings_dismiss_popup()
{
    if (dropdown_open_app_ < 0)
        return;
    close_mode_menu(false);
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

namespace {
const wchar_t* start_mode_name(core::StartMode m)
{
    return m == core::StartMode::Silent ? L"Silent"
                                        : (m == core::StartMode::Minimized ? L"Minimized" : L"Off");
}

std::wstring app_mode_default_label(core::StartMode global)
{
    return std::wstring(L"Default (") + start_mode_name(global) + L")";
}

std::wstring app_mode_control_label(const core::Settings& settings, int app)
{
    if (app < 0 || app >= static_cast<int>(core::AppId::Count))
        return std::wstring();
    const int override = settings.app_start_mode[static_cast<size_t>(app)];
    if (override < 0 || override > 2)
        return app_mode_default_label(settings.start_mode);
    return start_mode_name(static_cast<core::StartMode>(override));
}

const wchar_t* app_mode_menu_label(int choice)
{
    static const wchar_t* const kSilent = L"Silent \u00B7 Tray only";
    static const wchar_t* const kMinimized = L"Minimized \u00B7 Tray + taskbar";
    static const wchar_t* const kOff = L"Off \u00B7 Don't start";
    if (choice == 1) return kSilent;
    if (choice == 2) return kMinimized;
    return kOff;
}
} // namespace

MainWindow::SettingsLayout MainWindow::settings_layout() const
{
    SettingsLayout L;
    L.expander_open = settings_expander_open_;
    const int left_x = content_x();
    const int left_w = set_left_w();
    const int card_r = left_x + left_w;
    const int right_x = set_right_x();
    const int right_w = set_right_w();
    const int right_r = right_x + right_w;
    const bool stacked = content_w() < 700;
    const int inner_r = card_r - kSetCardPadX;

    for (int i = 0; i < kAppCount; ++i) {
        if (!apps_[static_cast<size_t>(i)].installed.installed)
            continue;
        L.installed[static_cast<size_t>(L.installed_count++)] = i;
        const int ov = settings_.app_start_mode[static_cast<size_t>(i)];
        if (ov >= 0 && ov <= 2)
            ++L.customized_count;
    }

    auto layout_seg = [&](const wchar_t* const labels[3], const RECT& row, RECT out[3]) -> int {
        int w = kSetSegMinW;
        for (int i = 0; i < 3; ++i)
            w = std::max(w, text_w(fonts_.small_strong, labels[i]) + 12);
        const int total = 3 * w + 2 * kSetSegGap;
        const int right = row.right - kSetCardPadX;
        const int l = right - total;
        const int top = row.top + (static_cast<int>(row.bottom - row.top) - kSetSegH) / 2;
        for (int i = 0; i < 3; ++i) {
            const int x = l + i * (w + kSetSegGap);
            out[i] = RECT{ x, top, x + w, top + kSetSegH };
        }
        return l;
    };
    auto layout_seg2 = [&](const wchar_t* const labels[2], const RECT& row, RECT out[2]) -> int {
        int w = kSetSegMinW;
        for (int i = 0; i < 2; ++i)
            w = std::max(w, text_w(fonts_.small_strong, labels[i]) + 12);
        w = std::max(w, 84);
        const int total = 2 * w + kSetSegGap;
        const int right = row.right - kSetCardPadX;
        const int l = right - total;
        const int top = row.top + (static_cast<int>(row.bottom - row.top) - kSetSegH) / 2;
        for (int i = 0; i < 2; ++i) {
            const int x = l + i * (w + kSetSegGap);
            out[i] = RECT{ x, top, x + w, top + kSetSegH };
        }
        return l;
    };

    // ---- Left column: Startup card ----------------------------------------
    int y = kSetCardY;
    const int startup_top = y;
    y += kSetCardHeaderH;
    int row_y = startup_top + kSetCardHeaderH + kSetCardPadY;
    L.startup_win_row = RECT{ left_x, row_y, card_r, row_y + kSetRowH };
    row_y += kSetRowH;
    L.checks_row = RECT{ left_x, row_y, card_r, row_y + kSetRowH };
    row_y += kSetRowH;
    L.close_tray_row = RECT{ left_x, row_y, card_r, row_y + kSetRowH };
    row_y += kSetRowH;
    L.startapps_row = RECT{ left_x, row_y, card_r, row_y + kSetRowH };
    static const wchar_t* const kStartLabels[3] = { L"Silent", L"Minimized", L"Off" };
    layout_seg(kStartLabels, L.startapps_row, L.start_mode_seg);
    row_y += kSetRowH;
    L.expander_row = RECT{ left_x, row_y, card_r, row_y + kSetExpanderH };
    row_y += kSetExpanderH;
    if (L.expander_open) {
        if (L.installed_count == 0) {
            L.empty_row = RECT{ left_x + 8, row_y, card_r - 8, row_y + kSetAppRowH };
            row_y += kSetAppRowH;
        }
        for (int k = 0; k < L.installed_count; ++k) {
            const int app = L.installed[static_cast<size_t>(k)];
            const RECT row{ left_x + 8, row_y, card_r - 8, row_y + kSetAppRowH };
            L.app_row[static_cast<size_t>(app)] = row;
            const int ctl_r = card_r - kSetCardPadX;
            L.app_ctl[static_cast<size_t>(app)] =
                RECT{ ctl_r - kSetDropW, row_y + (kSetAppRowH - kSetDropH) / 2, ctl_r,
                      row_y + (kSetAppRowH - kSetDropH) / 2 + kSetDropH };
            row_y += kSetAppRowH;
        }
        if (L.customized_count > 0) {
            L.reset_row = RECT{ left_x, row_y, card_r, row_y + kSetResetH };
            const int bw = std::max(96, text_w(fonts_.button, L"Reset all") + 24);
            L.reset_button = RECT{ inner_r - bw, row_y + 4, inner_r, row_y + 4 + 32 };
            row_y += kSetResetH;
        }
    }
    const int startup_bottom = row_y + kSetCardPadY;
    L.startup_card = RECT{ left_x, startup_top, card_r, startup_bottom };

    // ---- Left column: Appearance card -------------------------------------
    const int app_top = startup_bottom + kSetCardGap;
    row_y = app_top + kSetCardHeaderH + kSetCardPadY;
    L.dock_row = RECT{ left_x, row_y, card_r, row_y + kSetRowH };
    row_y += kSetRowH;
    L.dock_mode_row = RECT{ left_x, row_y, card_r, row_y + kSetRowH };
    static const wchar_t* const kDockModeLabels[2] = { L"Taskbar", L"Floating" };
    layout_seg2(kDockModeLabels, L.dock_mode_row, L.dock_mode_seg);
    row_y += kSetRowH;
    L.dock_bg_row = RECT{ left_x, row_y, card_r, row_y + kSetRowH };
    static const wchar_t* const kBgLabels[3] = { L"Clear", L"Subtle", L"Solid" };
    layout_seg(kBgLabels, L.dock_bg_row, L.dock_bg_seg);
    row_y += kSetRowH;
    L.appearance_card = RECT{ left_x, app_top, card_r, row_y + kSetCardPadY };

    // ---- Right column: unified cards (icon/title, status, action) ---------
    const int up_y = stacked ? L.appearance_card.bottom + kSetCardGap : kSetCardY;
    L.update_card = RECT{ right_x, up_y, right_r, up_y + kSetUpdateH };
    {
        const std::wstring label = suite_update_label();
        const int bw = std::max(120, text_w(fonts_.button, label) + 34);
        L.update_action = RECT{ right_r - 16 - bw, up_y + 118, right_r - 16, up_y + 150 };
    }
    const int rd_y = up_y + kSetUpdateH + 12;
    L.ready_card = RECT{ right_x, rd_y, right_r, rd_y + kSetReadyH };
    L.ready_install_path = RECT{ right_x + 16, rd_y + 104, right_r - 16, rd_y + 120 };
    L.ready_data_path = RECT{ right_x + 16, rd_y + 124, right_r - 16, rd_y + 140 };
    const int data_y = rd_y + kSetReadyH + 12;
    L.data_card = RECT{ right_x, data_y, right_r, data_y + kSetLinkH };
    {
        const int bw = std::max(76, text_w(fonts_.button, L"Open folder") + 34);
        L.data_action = RECT{ right_r - 16 - bw, data_y + 14, right_r - 16, data_y + 46 };
        L.data_path = RECT{ right_x + 64, data_y + 29, L.data_action.left - 10, data_y + 47 };
    }
    const int gh_y = data_y + kSetLinkH + 12;
    L.github_card = RECT{ right_x, gh_y, right_r, gh_y + kSetLinkH };
    {
        const int bw = std::max(72, text_w(fonts_.button, L"Open") + 34);
        L.github_action = RECT{ right_r - 16 - bw, gh_y + 14, right_r - 16, gh_y + 46 };
    }

    // ---- Dropdown popup (right side of the control, clamp on-screen) ------
    L.menu_app = -1;
    if (dropdown_open_app_ >= 0 && dropdown_open_app_ < kAppCount) {
        for (int k = 0; k < L.installed_count; ++k) {
            if (L.installed[static_cast<size_t>(k)] == dropdown_open_app_) {
                L.menu_app = dropdown_open_app_;
                break;
            }
        }
        if (L.menu_app >= 0) {
            L.menu_open = true;
            const std::wstring dflt = app_mode_default_label(settings_.start_mode);
            int menu_w = kModeMenuMinW;
            menu_w = std::max(menu_w, text_w(fonts_.body, dflt) + 34);
            for (int i = 1; i < 4; ++i)
                menu_w = std::max(menu_w, text_w(fonts_.body, app_mode_menu_label(i)) + 34);
            const int menu_h = kModeMenuPad * 2 + 4 * kModeMenuItemH;
            const RECT& ctl = L.app_ctl[static_cast<size_t>(L.menu_app)];
            int left = ctl.right + kModeMenuGap;
            const int max_left = content_x() + content_w() - 8 - menu_w;
            if (left > max_left)
                left = max_left;
            if (left < content_x() + 8)
                left = content_x() + 8;
            const int top = std::max(8, static_cast<int>(ctl.top));
            L.menu = RECT{ left, top, left + menu_w, top + menu_h };
            for (int i = 0; i < 4; ++i) {
                const int iy = top + kModeMenuPad + i * kModeMenuItemH;
                L.item[i] = RECT{ left + 4, iy, left + menu_w - 4, iy + kModeMenuItemH };
            }
        }
    }

    // ---- Scroll extent (left startup/appearance + right cards + menu) -----
    int content_bottom = std::max(L.appearance_card.bottom, L.github_card.bottom);
    if (L.menu_open)
        content_bottom = std::max(content_bottom, static_cast<int>(L.menu.bottom));
    L.viewport_top = kSetContentViewTop;
    L.viewport_bottom = set_view_bottom();
    L.content_h = content_bottom + 12 - kSetContentViewTop;
    const int view_h = std::max(1, L.viewport_bottom - L.viewport_top);
    L.max_scroll = std::max(0, L.content_h - view_h);
    const int scroll = std::clamp(settings_scroll_, 0, L.max_scroll);
    if (L.max_scroll > 0) {
        L.scrollbar_visible = true;
        L.scrollbar_x = content_x() + content_w() + 8;
        L.scrollbar_track_y = kSetScrollbarTop;
        L.scrollbar_track_h = L.viewport_bottom - kSetScrollbarTop;
        L.scrollbar_thumb_h = std::max(40, L.scrollbar_track_h * view_h / std::max(view_h, L.content_h));
        const int travel = L.scrollbar_track_h - L.scrollbar_thumb_h;
        L.scrollbar_thumb_y = L.scrollbar_track_y + (L.max_scroll > 0 ? travel * scroll / L.max_scroll : 0);
    }
    return L;
}

std::wstring MainWindow::middle_truncate(const UiFont& font, const std::wstring& value,
                                         int max_logical_w) const
{
    if (max_logical_w <= 0)
        return std::wstring();
    if (text_w(font, value) <= max_logical_w)
        return value;
    const std::wstring ell(1, static_cast<wchar_t>(0x2026));
    if (text_w(font, ell) > max_logical_w)
        return ell;
    int lo = 1;
    int hi = std::max(1, static_cast<int>(value.size()) - 1);
    std::wstring best = ell;
    while (lo <= hi) {
        const int keep = (lo + hi) / 2;
        const int pre = (keep + 1) / 2;
        const int suf = keep - pre;
        const std::wstring cand = value.substr(0, static_cast<size_t>(pre)) + ell +
                                  value.substr(value.size() - static_cast<size_t>(suf));
        if (text_w(font, cand) <= max_logical_w) {
            best = cand;
            lo = keep + 1;
        } else {
            hi = keep - 1;
        }
    }
    return best;
}

void MainWindow::draw_segmented(Canvas& c, const RECT seg[3], const wchar_t* const labels[3],
                                int selected, Action action, bool enabled) const
{
    for (int i = 0; i < 3; ++i) {
        const bool active = i == selected;
        const bool hover = enabled && !active && hover_ == Key{ action, i };
        const bool press = enabled && !active && pressed_ == Key{ action, i };
        COLORREF fill = theme_.control;
        COLORREF edge = theme_.border;
        COLORREF fg = theme_.text2;
        if (!enabled) {
            if (active) {
                fill = blend_color(theme_.accent, theme_.card, 0.55);
                edge = kNoEdge;
                fg = blend_color(theme_.on_accent, fill, 0.35);
            } else {
                fill = blend_color(theme_.control, theme_.card, 0.45);
                edge = blend_color(theme_.border, theme_.card, 0.5);
                fg = blend_color(theme_.text2, theme_.card, 0.45);
            }
        } else if (active) {
            fill = theme_.accent;
            edge = kNoEdge;
            fg = theme_.on_accent;
        } else if (press) {
            fill = style_press_fill(theme_);
            fg = theme_.text;
        } else if (hover) {
            fill = style_hover_fill(theme_);
            fg = theme_.text;
        }
        pill(c, seg[i].left, seg[i].top, seg[i].right, seg[i].bottom, kSetSegRadius, fill, edge);
        txt(c, fonts_.small_strong, labels[i], seg[i].left, seg[i].top, seg[i].right, seg[i].bottom,
            DT_CENTER, fg);
    }
}

void MainWindow::draw_segmented2(Canvas& c, const RECT seg[2], const wchar_t* const labels[2],
                                 int selected, Action action, bool enabled) const
{
    for (int i = 0; i < 2; ++i) {
        const bool active = i == selected;
        const bool hover = enabled && !active && hover_ == Key{ action, i };
        const bool press = enabled && !active && pressed_ == Key{ action, i };
        COLORREF fill = theme_.control;
        COLORREF edge = theme_.border;
        COLORREF fg = theme_.text2;
        if (!enabled) {
            if (active) {
                fill = blend_color(theme_.accent, theme_.card, 0.55);
                edge = kNoEdge;
                fg = blend_color(theme_.on_accent, fill, 0.35);
            } else {
                fill = blend_color(theme_.control, theme_.card, 0.45);
                edge = blend_color(theme_.border, theme_.card, 0.5);
                fg = blend_color(theme_.text2, theme_.card, 0.45);
            }
        } else if (active) {
            fill = theme_.accent;
            edge = kNoEdge;
            fg = theme_.on_accent;
        } else if (press) {
            fill = style_press_fill(theme_);
            fg = theme_.text;
        } else if (hover) {
            fill = style_hover_fill(theme_);
            fg = theme_.text;
        }
        pill(c, seg[i].left, seg[i].top, seg[i].right, seg[i].bottom, kSetSegRadius, fill, edge);
        txt(c, fonts_.small_strong, labels[i], seg[i].left, seg[i].top, seg[i].right,
            seg[i].bottom, DT_CENTER, fg);
    }
}

void MainWindow::set_settings_scroll(int value)
{
    const SettingsLayout lay = settings_layout();
    const int clamped = std::clamp(value, 0, lay.max_scroll);
    if (clamped == settings_scroll_)
        return;
    settings_scroll_ = clamped;
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::ensure_settings_visible(int local_top, int local_bottom)
{
    const SettingsLayout lay = settings_layout();
    const int vt = lay.viewport_top + 8;
    const int vb = lay.viewport_bottom;
    int s = settings_scroll_;
    if (local_bottom - s > vb)
        s = local_bottom - vb;
    if (local_top - s < vt)
        s = local_top - vt;
    s = std::clamp(s, 0, lay.max_scroll);
    if (s != settings_scroll_)
        set_settings_scroll(s);
}

void MainWindow::open_app_mode_menu(int app)
{
    if (app < 0 || app >= kAppCount)
        return;
    close_mode_menu(false);
    dropdown_open_app_ = app;
    settings_focus_app_ = app;
    dropdown_active_ = std::clamp(settings_.app_start_mode[static_cast<size_t>(app)] + 1, 0, 3);
    const SettingsLayout lay = settings_layout();
    if (lay.menu_open)
        ensure_settings_visible(lay.menu.top, lay.menu.bottom);
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::reset_app_start_modes()
{
    close_mode_menu(true);
    bool any = false;
    for (int i = 0; i < kAppCount; ++i) {
        if (settings_.app_start_mode[static_cast<size_t>(i)] != -1) {
            settings_.app_start_mode[static_cast<size_t>(i)] = -1;
            any = true;
        }
    }
    if (!any) {
        rebuild_hot();
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }
    platform::save_settings_async(settings_);
    for (int i = 0; i < kAppCount; ++i) {
        auto_silent_tried_[static_cast<size_t>(i)] = false;
        startup_wait_[static_cast<size_t>(i)] = false;
        minimize_phase_[static_cast<size_t>(i)] = 0;
        apply_mode_conversion(i);
    }
    finish_mode_change();
}

void MainWindow::create_settings_tooltip()
{
    if (settings_tip_hwnd_ || !hwnd_)
        return;
    settings_tip_hwnd_ = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, TOOLTIPS_CLASSW, nullptr,
                                         WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0, 0, 0, hwnd_,
                                         nullptr, instance_, nullptr);
    if (!settings_tip_hwnd_)
        return;
    SetWindowPos(settings_tip_hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SendMessageW(settings_tip_hwnd_, TTM_SETDELAYTIME, TTDT_INITIAL, MAKELPARAM(450, 0));
    SendMessageW(settings_tip_hwnd_, TTM_SETMAXTIPWIDTH, 0, 600);
}

void MainWindow::settings_clear_tooltips()
{
    if (!settings_tip_hwnd_ || !hwnd_)
        return;
    for (int i = 0; i < settings_tips_added_; ++i) {
        TOOLINFOW ti{};
        ti.cbSize = sizeof(ti);
        ti.hwnd = hwnd_;
        ti.uId = static_cast<UINT_PTR>(i + 1);
        SendMessageW(settings_tip_hwnd_, TTM_DELTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
    }
    settings_tips_added_ = 0;
}

void MainWindow::settings_update_tooltips(const SettingsLayout& lay)
{
    if (!settings_tip_hwnd_ || !hwnd_)
        return;
    settings_clear_tooltips();
    if (page_ != Page::Settings)
        return;
    const platform::SuiteReadiness ready = platform::inspect_suite_readiness();
    auto add = [&](const RECT& local, const std::wstring& text) {
        if (settings_tips_added_ >= static_cast<int>(settings_tip_texts_.size()) || text.empty())
            return;
        const int top = static_cast<int>(local.top) - settings_scroll_;
        const int bottom = static_cast<int>(local.bottom) - settings_scroll_;
        if (bottom <= kSetContentViewTop || top >= set_view_bottom())
            return;
        std::wstring& store = settings_tip_texts_[static_cast<size_t>(settings_tips_added_)];
        store = text;
        TOOLINFOW ti{};
        ti.cbSize = sizeof(ti);
        ti.uFlags = TTF_SUBCLASS;
        ti.hwnd = hwnd_;
        ti.uId = static_cast<UINT_PTR>(settings_tips_added_ + 1);
        ti.rect = RECT{ S(local.left), S(top), S(local.right), S(bottom) };
        ti.lpszText = store.data();
        if (SendMessageW(settings_tip_hwnd_, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti)))
            ++settings_tips_added_;
    };
    add(lay.ready_install_path, ready.exe_dir);
    add(lay.ready_data_path, ready.data_dir);
    add(lay.data_path, platform::suite_data_dir());
}

void MainWindow::set_app_start_mode(int app, int override_mode)
{
    close_mode_menu(true);
    if (app < 0 || app >= kAppCount)
        return;
    if (settings_.app_start_mode[static_cast<size_t>(app)] == override_mode) {
        rebuild_hot();
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }
    settings_.app_start_mode[static_cast<size_t>(app)] = override_mode;
    platform::save_settings_async(settings_);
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
    if (page_ == Page::Settings && settings_expander_open_) {
        const SettingsLayout lay = settings_layout();
        if (lay.customized_count > 0)
            ensure_settings_visible(lay.reset_button.top, lay.reset_button.bottom);
    }
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    if (quick_visible_ && quick_hwnd_)
        InvalidateRect(quick_hwnd_, nullptr, FALSE);
}

void MainWindow::activate(const Hot& hot)
{
    // Any action other than the start-mode dropdowns closes an open popup
    // first (and rebuilds hots so the action hits the real surface below).
    if (dropdown_open_app_ >= 0 && hot.action != Action::OpenAppStartMode &&
        hot.action != Action::SetAppStartMode) {
        close_mode_menu(false);
        rebuild_hot();
    }
    if (busy() && hot.action != Action::CancelJob && hot.action != Action::NavHome && hot.action != Action::NavApp &&
        hot.action != Action::NavSettings) {
        // While a job is active only navigation and cancel are accepted; hots
        // for other actions are not registered anyway.
    }
    switch (hot.action) {
    case Action::NavHome:
        page_ = Page::Home;
        close_mode_menu(false);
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
        close_mode_menu(false);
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
            if (platform::launch_app(core::app_info(static_cast<core::AppId>(hot.arg)), apps_[hot.arg].installed))
                silent_running_[static_cast<size_t>(hot.arg)] = false;
            else
                set_notice(L"Could not open the application.", true);
        }
        break;
    case Action::CloseApp:
        if (hot.arg >= 0 && hot.arg < kAppCount && apps_[hot.arg].installed.installed) {
            if (!platform::close_app(core::app_info(static_cast<core::AppId>(hot.arg))))
                set_notice(L"Could not close the application.", true);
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
    case Action::ToggleCloseToTray:
        toggle_close_to_tray();
        break;
    case Action::ToggleDock:
        toggle_dock();
        break;
    case Action::SetDockBackground:
        set_dock_background(hot.arg);
        break;
    case Action::SetDockMode:
        set_dock_mode(hot.arg);
        break;
    case Action::ToggleCustomizeApps: {
        settings_expander_open_ = !settings_expander_open_;
        const SettingsLayout lay = settings_layout();
        if (settings_expander_open_) {
            int expander_bottom = lay.empty_row.bottom;
            if (lay.installed_count > 0) {
                const int last_app = lay.installed[static_cast<size_t>(lay.installed_count - 1)];
                expander_bottom = lay.app_row[static_cast<size_t>(last_app)].bottom;
                if (lay.customized_count > 0)
                    expander_bottom = lay.reset_row.bottom;
            }
            ensure_settings_visible(lay.expander_row.top, expander_bottom);
        } else {
            set_settings_scroll(std::min(settings_scroll_, lay.max_scroll));
        }
        rebuild_hot();
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    }
    case Action::ResetAppStartModes:
        reset_app_start_modes();
        break;
    case Action::SetStartMode:
        set_start_mode(static_cast<core::StartMode>(std::max(0, std::min(2, hot.arg))));
        break;
    case Action::OpenAppStartMode: {
        const int app = hot.arg;
        if (app < 0 || app >= kAppCount)
            break;
        if (dropdown_open_app_ == app) {
            close_mode_menu(false);
            rebuild_hot();
        } else {
            open_app_mode_menu(app);
        }
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
        break;
    }
    case Action::SetAppStartMode: {
        // arg encodes app * 4 + choice (0=Auto, 1=Silent, 2=Minimized, 3=Off).
        const int app = hot.arg / 4;
        const int choice = hot.arg % 4;
        settings_focus_app_ = app;
        dropdown_open_app_ = -1;
        dropdown_active_ = choice;
        set_app_start_mode(app, choice == 0 ? -1 : choice - 1);
        break;
    }
    case Action::OpenDataFolder:
        platform::shell_open(platform::suite_data_dir());
        break;
    case Action::OpenGithub:
        platform::shell_open_url(L"https://github.com/LightSuite");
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
    const int sb_step = sidebar_step();
    const int sb_item_h = sidebar_item_h();
    for (int i = 0; i < kAppCount; ++i) {
        const int y = kSidebarAppTop + i * sb_step;
        add_hot(6, y, 78, y + sb_item_h, Action::NavApp, i);
    }
    add_hot(6, sidebar_settings_top(), 78, sidebar_settings_bottom(), Action::NavSettings, 0);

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
        const int cols = home_columns();
        const int card_w = home_card_w();
        const int card_h = home_card_h();
        const int card_step = home_card_step();
        const int cx = content_x();
        for (int i = 0; i < kAppCount; ++i) {
            const int col = i % cols;
            const int row = i / cols;
            const int x = cx + col * (card_w + 12);
            const int y = grid_top + row * card_step;
            add_hot(x, y, x + card_w, y + card_h, Action::CardOpen, i);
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
                const std::wstring label = installed ? (st.window_visible ? L"Close" : L"Open") : L"Install";
                const int bw = std::max(104, text_w(fonts_.button, label) + 44);
                const int bl = content_x() + content_w() - bw;
                const Action action = installed ? (st.window_visible ? Action::CloseApp : Action::OpenApp)
                                                : Action::InstallApp;
                add_hot(bl, 20, bl + bw, 58, action, app);
            }
        }
        y += 72;
        // Updates row
        {
            const RowBtn rb = row_update_button(app);
            if (rb.visible && rb.enabled) {
                const int bw = std::max(76, text_w(fonts_.button, rb.label) + 34);
                const int bl = content_x() + content_w() - 16 - bw;
                add_hot(bl, y + 17, bl + bw, y + 47, rb.action, app);
            }
        }
        y += 72;
        if (st.installed.installed && !st.installed.install_dir.empty()) {
            const std::wstring label = L"Open folder";
            const int bw = std::max(76, text_w(fonts_.button, label) + 34);
            const int bl = content_x() + content_w() - 16 - bw;
            add_hot(bl, y + 17, bl + bw, y + 47, Action::OpenFolder, app);
            y += 72;
        }
        if (st.installed.installed) {
            const int rowR = content_x() + content_w() - 16;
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
        SettingsLayout L = settings_layout();
        if (settings_scroll_ > L.max_scroll)
            settings_scroll_ = L.max_scroll;
        if (settings_scroll_ < 0)
            settings_scroll_ = 0;
        auto add_content = [&](const RECT& r, Action action, int arg = 0) {
            int top = static_cast<int>(r.top) - settings_scroll_;
            int bottom = static_cast<int>(r.bottom) - settings_scroll_;
            if (bottom <= L.viewport_top || top >= L.viewport_bottom)
                return;
            top = std::max(top, L.viewport_top);
            bottom = std::min(bottom, L.viewport_bottom);
            if (bottom > top)
                add_hot(r.left, top, r.right, bottom, action, arg);
        };
        add_content(L.startup_win_row, Action::ToggleStartup);
        add_content(L.checks_row, Action::ToggleStartupChecks);
        add_content(L.close_tray_row, Action::ToggleCloseToTray);
        for (int i = 0; i < 3; ++i)
            add_content(L.start_mode_seg[i], Action::SetStartMode, i);
        add_content(L.expander_row, Action::ToggleCustomizeApps);
        if (L.expander_open) {
            for (int k = 0; k < L.installed_count; ++k) {
                const int app = L.installed[static_cast<size_t>(k)];
                const RECT& row = L.app_row[static_cast<size_t>(app)];
                const RECT& ctl = L.app_ctl[static_cast<size_t>(app)];
                add_content(ctl, Action::OpenAppStartMode, app);
                add_content(RECT{ row.left, row.top, ctl.left - 4, row.bottom },
                            Action::OpenAppStartMode, app);
            }
            if (L.customized_count > 0)
                add_content(L.reset_button, Action::ResetAppStartModes);
        }
        add_content(L.dock_row, Action::ToggleDock);
        if (settings_.show_dock) {
            for (int i = 0; i < 2; ++i)
                add_content(L.dock_mode_seg[i], Action::SetDockMode, i);
            for (int i = 0; i < 3; ++i)
                add_content(L.dock_bg_seg[i], Action::SetDockBackground, i);
        }
        if (suite_update_enabled())
            add_content(L.update_action, Action::SuiteUpdateAction);
        add_content(L.data_action, Action::OpenDataFolder);
        add_content(L.github_action, Action::OpenGithub);
        if (L.menu_open) {
            // Popup items are registered last so they win over the rows
            // underneath the overlay.
            for (int choice = 0; choice < 4; ++choice)
                add_content(L.item[choice], Action::SetAppStartMode, L.menu_app * 4 + choice);
        }
        settings_update_tooltips(L);
    }
    if (page_ != Page::Settings)
        settings_clear_tooltips();

    if (job_active_ && job_type_ == JobType::Install && job_percent_ >= 0 && !job_cancel_.load()) {
        const int bw = 70;
        const int bl = content_x() + content_w() - 16 - bw;
        add_hot(bl, strip_top() + 8, bl + bw, strip_top() + 36, Action::CancelJob, 0);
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
    const int right = content_x() + content_w() - 20;
    bool is_check = false;
    p_enabled = true;
    label = hero_primary_label(p_enabled, is_check);
    pw = std::max(104, text_w(fonts_.button, label) + 42);
    pl = right - pw;
    has_secondary = !is_check;
    if (has_secondary) {
        const std::wstring check = L"Check";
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
    return L"Check now";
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
    const int cx = content_x();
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
    const int step = sidebar_step();
    const int item_h = sidebar_item_h();
    for (int i = 0; i < kAppCount; ++i) {
        const int y = kSidebarAppTop + i * step;
        paint_sidebar_item(c, 6, y, 78, y + item_h, i, kShort[i], -1,
                           page_ == Page::App && page_app_ == i, hover_ == Key{ Action::NavApp, i });
    }
    paint_sidebar_item(c, 6, sidebar_settings_top(), 78, sidebar_settings_bottom(), -1, L"Settings", 1,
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
    const int h = b - t;
    const bool compact = h < 52;
    if (app >= 0) {
        const int cx = (l + r) / 2;
        const int isz = compact ? 20 : 26;
        const int iy = compact ? t + 4 : t + 8;
        icons_.draw(c, AppIcons::app_resource(app), S(cx - isz / 2), S(iy), S(isz),
                    apps_[app].installed.installed);
    } else if (icon_kind == 0) {
        txt(c, fonts_.icons_large, kGlyphHome, l, compact ? t + 3 : t + 9, r,
            compact ? t + 27 : t + 33, DT_CENTER, fg);
    } else {
        txt(c, fonts_.icons_large, kGlyphSettings, l, compact ? t + 3 : t + 9, r,
            compact ? t + 27 : t + 33, DT_CENTER, fg);
    }
    txt(c, fonts_.label, label, l, compact ? t + 28 : t + 35, r,
        compact ? t + h - 2 : t + 49, DT_CENTER, fg);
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
    const int cx = content_x();
    const int cw = content_w();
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
        draw_button(c, sl, st, sw, sh, L"Check", ButtonStyle::Secondary, Key{ Action::CheckUpdates, 0 }, !s_en);

    // App cards (responsive grid: 1/2/3 columns fit the current client width
    // and height above the status strip)
    const int grid_top = kHomeGridTop;
    const int cols = home_columns();
    const int card_w = home_card_w();
    const int card_h = home_card_h();
    const int card_step = home_card_step();
    for (int i = 0; i < kAppCount; ++i) {
        const core::AppInfo& info = core::app_at(i);
        const AppState& st = apps_[i];
        const int col = i % cols;
        const int row = i / cols;
        const int x = cx + col * (card_w + 12);
        const int y = grid_top + row * card_step;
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
        const bool window_open = installed && st.window_visible;
        const std::wstring blabel =
            st.update_available ? L"Update" : (window_open ? L"Close" : (installed ? L"Open" : L"Install"));
        const ButtonStyle bstyle = (installed && !st.update_available) ? ButtonStyle::Secondary : ButtonStyle::Primary;
        draw_button(c, btn_l, btn_t, 82, 30, blabel, bstyle, Key{ Action::CardAction, i }, !enabled);
    }
}

void MainWindow::paint_app_page(Canvas& c)
{
    const int cx = content_x();
    const int cw = content_w();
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
    const bool window_open = installed && st.window_visible;
    const std::wstring header_label = window_open ? L"Close" : (installed ? L"Open" : L"Install");
    const bool header_enabled = installed || (release_ready(st) && !busy());
    const int header_bw = std::max(104, text_w(fonts_.button, header_label) + 44);
    const int header_bl = cx + cw - header_bw;
    const Action header_action =
        window_open ? Action::CloseApp : (installed ? Action::OpenApp : Action::InstallApp);
    draw_button(c, header_bl, 20, header_bw, 38, header_label,
                window_open ? ButtonStyle::Secondary : ButtonStyle::Primary, Key{ header_action, app },
                !header_enabled);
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
    const SettingsLayout L = settings_layout();
    const int left_x = content_x();
    const int right_x = static_cast<int>(L.update_card.left);
    const bool stacked = set_right_x() == left_x;
    const int scroll = std::clamp(settings_scroll_, 0, L.max_scroll);

    auto draw_header = [&]() {
        txt(c, fonts_.page_title, L"Settings", left_x, 16, left_x + 400, 44, DT_LEFT, theme_.text);
        txt(c, fonts_.small,
            core::suite_identity(platform::suite_dev_mode()).version_label +
                L" \u00B7 Preferences, updates and readiness",
            left_x, 42, left_x + std::min(620, content_w()), 60, DT_LEFT | DT_END_ELLIPSIS,
            theme_.text2);
    };
    auto draw_switch = [&](int x, int y, bool on) {
        const COLORREF track = on ? theme_.accent : blend_color(theme_.control, theme_.text2, 0.55);
        pill(c, x, y, x + 42, y + 24, 12, track, on ? kNoEdge : theme_.border);
        c.fill_circle(S(x + (on ? 30 : 12)), S(y + 12), S(8), kOnSolid);
    };
    auto draw_card_header = [&](const RECT& card, const wchar_t* glyph, const wchar_t* title) {
        draw_glyph_tile(c, static_cast<int>(card.left) + 16, static_cast<int>(card.top) + 8, glyph);
        txt(c, fonts_.card_title, title, static_cast<int>(card.left) + 64,
            static_cast<int>(card.top) + 16, static_cast<int>(card.right) - 16,
            static_cast<int>(card.top) + 38, DT_LEFT | DT_END_ELLIPSIS, theme_.text);
    };
    auto row_hover = [&](const RECT& row, Key key) {
        if (hover_ == key)
            pill(c, static_cast<int>(row.left) + 6, static_cast<int>(row.top) + 4,
                 static_cast<int>(row.right) - 6, static_cast<int>(row.bottom) - 4, 8,
                 style_hover_card(theme_), kNoEdge);
    };
    auto row_label = [&](const RECT& row, const wchar_t* glyph, const wchar_t* title, const wchar_t* line,
                         int text_r) {
        const int ry = static_cast<int>(row.top);
        draw_glyph_tile(c, static_cast<int>(row.left) + 16, ry + (kSetRowH - 34) / 2, glyph);
        txt(c, fonts_.card_title, title, static_cast<int>(row.left) + 64, ry + 8, text_r, ry + 28,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        txt(c, fonts_.small, line, static_cast<int>(row.left) + 64, ry + 30, text_r, ry + 46,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
    };
    auto row_divider = [&](const RECT& row) {
        c.fill_rect(S(row.left + 16), S(row.bottom - 1), S(row.right - 16), S(row.bottom),
                    blend_color(theme_.card, theme_.border, 0.65));
    };

    draw_header();
    c.set_scroll_px(0, S(scroll));

    txt(c, fonts_.label, L"PREFERENCES", left_x + 4, 76, left_x + set_left_w() - 4, 90, DT_LEFT,
        theme_.text2);
    const int right_label_y = stacked ? static_cast<int>(L.update_card.top) - 24 : 76;
    txt(c, fonts_.label, L"LIGHTSUITE", right_x + 4, right_label_y, right_x + set_right_w() - 4,
        right_label_y + 14, DT_LEFT, theme_.text2);

    // ---- Left column: Startup card ----------------------------------------
    {
        const RECT& card = L.startup_card;
        const int card_l = static_cast<int>(card.left);
        const int card_r = static_cast<int>(card.right);
        const int inner_r = card_r - kSetCardPadX;
        pill(c, card_l, static_cast<int>(card.top), card_r, static_cast<int>(card.bottom), 12,
             theme_.card, theme_.border);
        draw_card_header(card, kGlyphStartup, L"Startup");

        // Start with Windows
        {
            const RECT& row = L.startup_win_row;
            row_hover(row, Key{ Action::ToggleStartup, 0 });
            const int toggle_x = inner_r - 42;
            const int text_r = toggle_x - 12;
            row_label(row, kGlyphStartup, L"Start with Windows",
                      L"Open LightSuite minimized to the tray when you sign in.", text_r);
            draw_switch(toggle_x, static_cast<int>(row.top) + (kSetRowH - 24) / 2,
                        settings_.start_with_windows);
        }
        row_divider(L.startup_win_row);
        // Check for updates on start
        {
            const RECT& row = L.checks_row;
            row_hover(row, Key{ Action::ToggleStartupChecks, 0 });
            const int toggle_x = inner_r - 42;
            const int text_r = toggle_x - 12;
            row_label(row, kGlyphSync, L"Check for updates on start",
                      L"Look for new app and LightSuite releases on start.", text_r);
            draw_switch(toggle_x, static_cast<int>(row.top) + (kSetRowH - 24) / 2,
                        settings_.check_updates_on_start);
        }
        row_divider(L.checks_row);
        // Close to tray (explicit opt-in; default off = close exits)
        {
            const RECT& row = L.close_tray_row;
            row_hover(row, Key{ Action::ToggleCloseToTray, 0 });
            const int toggle_x = inner_r - 42;
            const int text_r = toggle_x - 12;
            row_label(row, kGlyphSettings, L"Close to tray",
                      L"Keep LightSuite running in the tray when you close the window.", text_r);
            draw_switch(toggle_x, static_cast<int>(row.top) + (kSetRowH - 24) / 2,
                        settings_.close_to_tray);
        }
        row_divider(L.close_tray_row);
        // Start installed apps (single global segmented control)
        {
            const RECT& row = L.startapps_row;
            static const wchar_t* const kLabels[3] = { L"Silent", L"Minimized", L"Off" };
            const int selected = settings_.start_mode == core::StartMode::Minimized
                                     ? 1
                                     : (settings_.start_mode == core::StartMode::Off ? 2 : 0);
            const int text_r = static_cast<int>(L.start_mode_seg[0].left) - 10;
            row_label(row, kGlyphApp, L"Start installed apps", L"Tray, taskbar, or off.", text_r);
            draw_segmented(c, L.start_mode_seg, kLabels, selected, Action::SetStartMode, true);
        }
        row_divider(L.startapps_row);
        // Collapsed-by-default per-app expander
        {
            const RECT& row = L.expander_row;
            const int rl = static_cast<int>(row.left);
            const int rr = static_cast<int>(row.right);
            const int rt = static_cast<int>(row.top);
            const int rb = static_cast<int>(row.bottom);
            if (hover_ == Key{ Action::ToggleCustomizeApps, 0 })
                pill(c, rl + 6, rt + 2, rr - 6, rb - 2, 4, style_hover_fill(theme_), kNoEdge);
            const wchar_t* chev = L.expander_open ? L"\uE70D" : L"\uE76C";
            txt(c, fonts_.icons_small, chev, rl + 20, rt, rl + 38, rb, DT_CENTER, theme_.accent);
            txt(c, fonts_.body_strong, L"Customize per app", rl + 46, rt, rr - 140, rb,
                DT_LEFT | DT_END_ELLIPSIS, theme_.text);
            const std::wstring summary =
                L.customized_count > 0
                    ? std::to_wstring(L.customized_count) + L" customized"
                    : std::wstring(L"All use the default");
            txt(c, fonts_.small, summary, rl + 180, rt, rr - 16, rb, DT_RIGHT | DT_END_ELLIPSIS,
                L.customized_count > 0 ? theme_.accent : theme_.text2);
        }
        if (L.expander_open) {
            if (L.installed_count == 0) {
                txt(c, fonts_.small, L"No installed apps.", static_cast<int>(L.empty_row.left) + 64,
                    static_cast<int>(L.empty_row.top), static_cast<int>(L.empty_row.right) - 16,
                    static_cast<int>(L.empty_row.bottom), DT_LEFT, theme_.text2);
            }
            for (int k = 0; k < L.installed_count; ++k) {
                const int app = L.installed[static_cast<size_t>(k)];
                const RECT& row = L.app_row[static_cast<size_t>(app)];
                const RECT& ctl = L.app_ctl[static_cast<size_t>(app)];
                const int rl = static_cast<int>(row.left);
                const int rt = static_cast<int>(row.top);
                const int rr = static_cast<int>(row.right);
                const int rb = static_cast<int>(row.bottom);
                const int ov = settings_.app_start_mode[static_cast<size_t>(app)];
                const bool customized = ov >= 0 && ov <= 2;
                const bool open = L.menu_open && L.menu_app == app;
                const bool hover = hover_ == Key{ Action::OpenAppStartMode, app };
                if (customized)
                    pill(c, rl, rt + 1, rr, rb - 1, 4,
                         hover ? style_selected_focus_card(theme_) : style_current_row(theme_), kNoEdge);
                else if (hover)
                    pill(c, rl, rt + 1, rr, rb - 1, 4, style_hover_fill(theme_), kNoEdge);
                if (customized)
                    c.round_fill(S(rl + 2), S(rt + 8), S(rl + 5), S(rb - 8), S(1.5), theme_.accent);
                icons_.draw(c, AppIcons::app_resource(app), S(rl + 14), S(rt + (kSetAppRowH - 20) / 2),
                            S(20), true);
                const core::AppInfo& info = core::app_at(app);
                txt(c, fonts_.body_strong, info.name, rl + 44, rt, static_cast<int>(ctl.left) - 10, rb,
                    DT_LEFT | DT_END_ELLIPSIS, theme_.text);
                const COLORREF fill = (open || hover) ? style_hover_fill(theme_) : theme_.control;
                const COLORREF edge = (open || settings_focus_app_ == app) ? theme_.accent : theme_.border;
                pill(c, ctl.left, ctl.top, ctl.right, ctl.bottom, kSetSegRadius, fill, edge);
                txt(c, fonts_.small_strong, app_mode_control_label(settings_, app),
                    static_cast<int>(ctl.left) + 10, static_cast<int>(ctl.top),
                    static_cast<int>(ctl.right) - 24, static_cast<int>(ctl.bottom),
                    DT_LEFT | DT_END_ELLIPSIS, theme_.text);
                txt(c, fonts_.icons_small, kGlyphChevronDown, static_cast<int>(ctl.right) - 24,
                    static_cast<int>(ctl.top), static_cast<int>(ctl.right) - 8,
                    static_cast<int>(ctl.bottom), DT_CENTER,
                    (open || settings_focus_app_ == app) ? theme_.accent : theme_.text2);
            }
            if (L.customized_count > 0) {
                const int bw = static_cast<int>(L.reset_button.right - L.reset_button.left);
                draw_button(c, static_cast<int>(L.reset_button.left),
                            static_cast<int>(L.reset_button.top), bw, 32, L"Reset all",
                            ButtonStyle::Secondary, Key{ Action::ResetAppStartModes, 0 }, false);
            }
        }
    }

    // ---- Left column: Appearance card -------------------------------------
    {
        const RECT& card = L.appearance_card;
        const int card_l = static_cast<int>(card.left);
        const int card_r = static_cast<int>(card.right);
        const int inner_r = card_r - kSetCardPadX;
        pill(c, card_l, static_cast<int>(card.top), card_r, static_cast<int>(card.bottom), 12,
             theme_.card, theme_.border);
        draw_card_header(card, kGlyphDisplay, L"Appearance");
        {
            const RECT& row = L.dock_row;
            row_hover(row, Key{ Action::ToggleDock, 0 });
            const int toggle_x = inner_r - 42;
            const int text_r = toggle_x - 12;
            row_label(row, kGlyphDisplay, L"Show suite dock", L"Icons over the taskbar.", text_r);
            draw_switch(toggle_x, static_cast<int>(row.top) + (kSetRowH - 24) / 2,
                        settings_.show_dock);
        }
        row_divider(L.dock_row);
        {
            const RECT& row = L.dock_mode_row;
            static const wchar_t* const kModeLabels[2] = { L"Taskbar", L"Floating" };
            const int mode = std::clamp(settings_.dock_mode, 0, 1);
            const int text_r = static_cast<int>(L.dock_mode_seg[0].left) - 10;
            row_label(row, kGlyphDisplay, L"Dock position",
                      L"Taskbar slot or floating above the tray.", text_r);
            draw_segmented2(c, L.dock_mode_seg, kModeLabels, mode, Action::SetDockMode,
                            settings_.show_dock);
        }
        row_divider(L.dock_mode_row);
        {
            const RECT& row = L.dock_bg_row;
            static const wchar_t* const kBgLabels[3] = { L"Clear", L"Subtle", L"Solid" };
            const int mode = std::clamp(settings_.dock_background, 0, 2);
            const int text_r = static_cast<int>(L.dock_bg_seg[0].left) - 10;
            row_label(row, kGlyphInfo, L"Dock background", L"Behind the dock icons.", text_r);
            draw_segmented(c, L.dock_bg_seg, kBgLabels, mode, Action::SetDockBackground,
                           settings_.show_dock);
        }
    }

    // ---- Right column: cards share icon + title header, status, action ----
    const int right_w = static_cast<int>(L.update_card.right - L.update_card.left);
    const int right_r = right_x + right_w;
    {
        const RECT& card = L.update_card;
        const int up_y = static_cast<int>(card.top);
        pill(c, right_x, up_y, right_r, static_cast<int>(card.bottom), 12, theme_.card, theme_.border);
        draw_glyph_tile(c, right_x + 16, up_y + 16, kGlyphSync);
        txt(c, fonts_.card_title, L"LightSuite updates", right_x + 64, up_y + 18, right_r - 16,
            up_y + 40, DT_LEFT | DT_END_ELLIPSIS, theme_.text);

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
            status_color = theme_.warn;
            hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Click the button to retry the update.";
        } else if (available) {
            status = L"Update available: v" + core::format_version(suite_release_.version);
            status_color = theme_.accent;
            hint = L"Installed v" LIGHTSUITE_VERSION_WIDE L". Downloads, verifies SHA-256, then installs.";
        } else if (suite_checked_ && suite_release_error_ && !suite_release_ok_) {
            status = L"Could not check for updates";
            status_color = theme_.warn;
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
        txt(c, fonts_.body_strong, status, right_x + 16, up_y + 56, right_r - 16, up_y + 78,
            DT_LEFT | DT_END_ELLIPSIS, status_color);
        txt(c, fonts_.small, hint, right_x + 16, up_y + 80, right_r - 16, up_y + 96,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        if (show_progress) {
            const int bar_l = right_x + 16;
            const int bar_r = right_r - 16;
            const int pct = std::max(0, std::min(100, progress));
            c.round_fill(S(bar_l), S(up_y + 106), S(bar_r), S(up_y + 111), S(2),
                         blend_color(theme_.control, theme_.border, 0.5));
            if (pct > 0) {
                const int fill_r = bar_l + std::max(4, (bar_r - bar_l) * pct / 100);
                c.round_fill(S(bar_l), S(up_y + 106), S(fill_r), S(up_y + 111), S(2), theme_.accent);
            }
        }
        const std::wstring label = suite_update_label();
        const int bw = static_cast<int>(L.update_action.right - L.update_action.left);
        const bool enabled = suite_update_enabled();
        const ButtonStyle bs = (available && enabled) ? ButtonStyle::Primary : ButtonStyle::Secondary;
        draw_button(c, static_cast<int>(L.update_action.left), static_cast<int>(L.update_action.top),
                    bw, 32, label, bs, Key{ Action::SuiteUpdateAction, 0 }, !enabled);
    }

    // Installation & readiness card (same icon + title header structure).
    {
        const platform::SuiteReadiness ready = platform::inspect_suite_readiness();
        const RECT& card = L.ready_card;
        const int rd_y = static_cast<int>(card.top);
        pill(c, right_x, rd_y, right_r, static_cast<int>(card.bottom), 12, theme_.card, theme_.border);
        draw_glyph_tile(c, right_x + 16, rd_y + 14, kGlyphInfo);
        txt(c, fonts_.card_title, L"Installation & readiness", right_x + 64, rd_y + 18, right_r - 16,
            rd_y + 40, DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        std::wstring summary;
        COLORREF summary_color = theme_.text2;
        if (ready.dev_mode) {
            summary = L"DEV build \u00B7 isolated data";
        } else if (ready.installed_for_all_users && ready.uninstaller_present) {
            summary = L"Ready \u00B7 installed for all users";
            summary_color = theme_.good;
        } else if (ready.installed_for_all_users) {
            summary = L"Attention \u00B7 uninstaller missing";
            summary_color = theme_.warn;
        } else {
            summary = L"Ready \u00B7 portable or custom folder";
            summary_color = theme_.warn;
        }
        txt(c, fonts_.body_strong, summary, right_x + 16, rd_y + 56, right_r - 16, rd_y + 78,
            DT_LEFT | DT_END_ELLIPSIS, summary_color);
        const std::wstring details = L"v" + ready.version + L" \u00B7 " +
                                     (ready.uninstaller_present ? L"Uninstaller present" : L"No uninstaller") +
                                     L" \u00B7 " + (ready.data_dir_exists ? L"Data ready" : L"Data not created");
        txt(c, fonts_.small, details, right_x + 16, rd_y + 80, right_r - 16, rd_y + 96,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        const int path_w = right_w - 32;
        const std::wstring install_prefix = L"Install: ";
        const std::wstring data_prefix = L"Data: ";
        const std::wstring install_line =
            install_prefix +
            middle_truncate(fonts_.small, ready.exe_dir,
                            path_w - text_w(fonts_.small, install_prefix));
        const std::wstring data_line =
            data_prefix +
            middle_truncate(fonts_.small, ready.data_dir,
                            path_w - text_w(fonts_.small, data_prefix));
        txt(c, fonts_.small, install_line, right_x + 16, rd_y + 104, right_r - 16, rd_y + 120,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        txt(c, fonts_.small, data_line, right_x + 16, rd_y + 124, right_r - 16, rd_y + 140,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
    }

    // Right column bottom cards: Data folder + GitHub (same structure).
    {
        const RECT& card = L.data_card;
        const int y = static_cast<int>(card.top);
        pill(c, right_x, y, right_r, static_cast<int>(card.bottom), 12, theme_.card, theme_.border);
        draw_glyph_tile(c, right_x + 16, y + 13, kGlyphFolder);
        txt(c, fonts_.card_title, L"Data folder", right_x + 64, y + 10, right_r - 24, y + 27,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        const std::wstring path = platform::suite_data_dir();
        const int path_w = static_cast<int>(L.data_path.right - L.data_path.left);
        txt(c, fonts_.small, middle_truncate(fonts_.small, path, path_w),
            static_cast<int>(L.data_path.left), y + 29, static_cast<int>(L.data_path.right), y + 47,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text2);
        const int bw = static_cast<int>(L.data_action.right - L.data_action.left);
        draw_button(c, static_cast<int>(L.data_action.left), y + 14, bw, 32, L"Open folder",
                    ButtonStyle::Secondary, Key{ Action::OpenDataFolder, 0 }, false);
    }
    {
        const RECT& card = L.github_card;
        const int y = static_cast<int>(card.top);
        pill(c, right_x, y, right_r, static_cast<int>(card.bottom), 12, theme_.card, theme_.border);
        draw_glyph_tile(c, right_x + 16, y + 13, kGlyphLink);
        txt(c, fonts_.card_title, L"LightSuite on GitHub", right_x + 64, y + 10, right_r - 24, y + 27,
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
        txt(c, fonts_.small, L"github.com/LightSuite", right_x + 64, y + 29,
            static_cast<int>(L.github_action.left) - 10, y + 47, DT_LEFT | DT_END_ELLIPSIS,
            theme_.text2);
        const int bw = static_cast<int>(L.github_action.right - L.github_action.left);
        draw_button(c, static_cast<int>(L.github_action.left), y + 14, bw, 32, L"Open",
                    ButtonStyle::Secondary, Key{ Action::OpenGithub, 0 }, false);
    }

    // Themed popup painted last inside the scrolled content.
    paint_app_mode_menu(c, L);

    // Fixed chrome: opaque header/footer mask + scrollbar.
    c.set_scroll_px(0, 0);
    c.fill_rect(S(kSidebarW), 0, S(client_w_), S(kSetContentViewTop), theme_.bg);
    c.fill_rect(S(kSidebarW), S(strip_top()), S(client_w_), S(client_h_), theme_.bg);
    draw_header();
    if (L.scrollbar_visible) {
        const int sx = L.scrollbar_x;
        c.round_fill(S(sx), S(L.scrollbar_track_y), S(sx + kSetScrollbarW),
                     S(L.scrollbar_track_y + L.scrollbar_track_h), S(kSetScrollbarW / 2),
                     blend_color(theme_.control, theme_.bg, 0.35));
        c.round_fill(S(sx), S(L.scrollbar_thumb_y), S(sx + kSetScrollbarW),
                     S(L.scrollbar_thumb_y + L.scrollbar_thumb_h), S(kSetScrollbarW / 2),
                     blend_color(theme_.text2, theme_.bg, 0.25));
    }
}

void MainWindow::paint_app_mode_menu(Canvas& c, const SettingsLayout& lay)
{
    if (!lay.menu_open)
        return;
    const RECT& m = lay.menu;
    pill(c, m.left, m.top, m.right, m.bottom, 8, theme_.card, theme_.border);
    const int current = lay.menu_app >= 0
                            ? [&] {
                                  const int ov = settings_.app_start_mode[static_cast<size_t>(lay.menu_app)];
                                  return (ov >= 0 && ov <= 2) ? ov + 1 : 0;
                              }()
                            : 0;
    for (int i = 0; i < 4; ++i) {
        const RECT& r = lay.item[i];
        if (i == dropdown_active_)
            pill(c, r.left, r.top, r.right, r.bottom, 4, style_hover_fill(theme_), kNoEdge);
        if (i == current) {
            c.round_fill(S(static_cast<int>(r.left) + 2), S(static_cast<int>(r.top) + 9),
                         S(static_cast<int>(r.left) + 5), S(static_cast<int>(r.bottom) - 9),
                         S(1.5), theme_.accent);
        }
        const std::wstring label =
            i == 0 ? app_mode_default_label(settings_.start_mode) : std::wstring(app_mode_menu_label(i));
        txt(c, fonts_.body, label, static_cast<int>(r.left) + 14, static_cast<int>(r.top),
            static_cast<int>(r.right) - 8, static_cast<int>(r.bottom),
            DT_LEFT | DT_END_ELLIPSIS, theme_.text);
    }
}

void MainWindow::paint_strip(Canvas& c)
{
    const int cx = content_x();
    const int cw = content_w();
    const int top = strip_top();
    const int h = strip_h();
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


// ------------------------------------------------------------- Suite Dock ----

void MainWindow::toggle_dock()
{
    using Clock = std::chrono::steady_clock;
    const auto t0 = Clock::now();
    settings_.show_dock = !settings_.show_dock;
    // Persist off the UI thread: no FlushFileBuffers/AV/disk stall on toggle.
    platform::save_settings_async(settings_);
    const auto t1 = Clock::now();
    dock_sync();
    const auto t2 = Clock::now();
    rebuild_hot();
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
    const auto t3 = Clock::now();
    dock_last_toggle_save_ms_ = std::chrono::duration<double, std::milli>(t1 - t0).count();
    dock_last_toggle_sync_ms_ = std::chrono::duration<double, std::milli>(t2 - t1).count();
    dock_last_toggle_ui_ms_ = std::chrono::duration<double, std::milli>(t3 - t2).count();
    dock_last_toggle_ms_ = std::chrono::duration<double, std::milli>(t3 - t0).count();
}

void MainWindow::set_dock_mode(int mode)
{
    mode = std::max(0, std::min(1, mode));
    if (settings_.dock_mode == mode) {
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }
    settings_.dock_mode = mode;
    platform::save_settings_async(settings_);
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::set_dock_background(int mode)
{
    mode = std::max(0, std::min(2, mode));
    if (settings_.dock_background == mode) {
        if (hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
        return;
    }
    settings_.dock_background = mode;
    platform::save_settings_async(settings_);
    // The dock host watches settings.ini and repaints live (~250 ms).
    if (hwnd_)
        InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::dock_sync()
{
    // DEV is a read-only observer: the helper is never spawned there.
    dock_enabled_ = settings_.show_dock && !platform::suite_dev_mode() && platform::suite_can_mutate();
    if (!hwnd_)
        return; // windowless harness: state only, never spawn/kill a real process
    const bool running = platform::dock_host_running();
    const core::DockHostAction action =
        core::dock_host_action(dock_enabled_, platform::suite_dev_mode(), running);
    if (action == core::DockHostAction::Start) {
        // Ensure show_dock=1 is on disk before the helper loads settings.
        platform::flush_settings();
        platform::start_dock_host();
    } else if (action == core::DockHostAction::Stop) {
        platform::stop_dock_host();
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
    HMENU menu = CreatePopupMenu();
    if (!menu)
        return;
    AppendMenuW(menu, MF_STRING, 1, L"Open LightSuite");
    AppendMenuW(menu, MF_STRING | ((busy() || checking_) ? MF_GRAYED : 0), 2, L"Check for updates");
    if (suite_update_available() && suite_update_ready()) {
        const std::wstring label = L"Update LightSuite to v" + core::format_version(suite_release_.version);
        AppendMenuW(menu, MF_STRING | (busy() ? MF_GRAYED : 0), 4, label.c_str());
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 3, L"Quit LightSuite");
    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd_);
    const int cmd = TrackPopupMenuEx(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, hwnd_, nullptr);
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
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
        const bool opens_only = apps_[app].installed.installed && !apps_[app].update_available;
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
        const bool window_open = installed && st.window_visible;
        const std::wstring blabel =
            st.update_available ? L"Update" : (window_open ? L"Close" : (installed ? L"Open" : L"Install"));
        const ButtonStyle bstyle = (installed && !st.update_available) ? ButtonStyle::Secondary : ButtonStyle::Primary;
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
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lp);
        if (mmi) {
            RECT rc{ 0, 0, S(kMinClientW), S(kMinClientH) };
            AdjustWindowRectExForDpi(&rc, main_window_style(), FALSE, WS_EX_APPWINDOW,
                                     static_cast<UINT>(std::max(96, dpi_)));
            mmi->ptMinTrackSize.x = rc.right - rc.left;
            mmi->ptMinTrackSize.y = rc.bottom - rc.top;
        }
        return 0;
    }
    case WM_SIZE:
        settings_dismiss_popup();
        if (wp != SIZE_MINIMIZED) {
            update_layout_size_from_hwnd();
            if (!hwnd_ || client_w_ > 0) {
                rebuild_hot();
                if (hwnd_)
                    InvalidateRect(hwnd_, nullptr, FALSE);
            }
        }
        return 0;
    case WM_DPICHANGED:
        settings_dismiss_popup();
        sync_resolution_scale(static_cast<int>(HIWORD(wp)), hwnd_,
                              reinterpret_cast<const RECT*>(lp), false);
        update_layout_size_from_hwnd();
        return 0;
    case WM_DISPLAYCHANGE:
        settings_dismiss_popup();
        sync_resolution_scale(0, hwnd_, nullptr, false);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE)
            settings_dismiss_popup();
        break;
    case WM_KILLFOCUS:
    case WM_CANCELMODE:
        settings_dismiss_popup();
        return 0;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCRBUTTONDOWN:
    case WM_NCMBUTTONDOWN:
        settings_dismiss_popup();
        return DefWindowProcW(hwnd_, msg, wp, lp);
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        if (dropdown_open_app_ >= 0) {
            settings_dismiss_popup();
            return 0;
        }
        break;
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
    case WM_MOUSEWHEEL: {
        if (page_ == Page::Settings && dropdown_open_app_ >= 0) {
            // Wheel while a dropdown is open closes it (no scroll/command).
            settings_dismiss_popup();
            return 0;
        }
        if (page_ == Page::Settings) {
            const SettingsLayout lay = settings_layout();
            if (lay.max_scroll > 0) {
                const int delta = GET_WHEEL_DELTA_WPARAM(wp);
                if (delta != 0) {
                    const int steps = delta > 0 ? -1 : 1;
                    set_settings_scroll(settings_scroll_ + steps * kSetScrollStep);
                    return 0;
                }
            }
        }
        break;
    }
    case WM_MOUSEMOVE: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        if (settings_scroll_drag_ && page_ == Page::Settings) {
            const SettingsLayout lay = settings_layout();
            if (lay.max_scroll > 0 && lay.scrollbar_visible) {
                const int ly = MulDiv(y, 96, dpi_);
                const int travel = lay.scrollbar_track_h - lay.scrollbar_thumb_h;
                if (travel > 0) {
                    const int top = ly - settings_scroll_drag_offset_;
                    const int s = (top - lay.scrollbar_track_y) * lay.max_scroll / travel;
                    set_settings_scroll(std::clamp(s, 0, lay.max_scroll));
                }
            }
            return 0;
        }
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
        if (dropdown_open_app_ >= 0 && k.action == Action::SetAppStartMode &&
            k.arg / 4 == dropdown_open_app_) {
            const int active = k.arg % 4;
            if (active != dropdown_active_) {
                dropdown_active_ = active;
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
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
        const int lx = MulDiv(x, 96, dpi_);
        const int ly = MulDiv(y, 96, dpi_);
        if (settings_menu_press(lx, ly))
            return 0;
        if (page_ == Page::Settings) {
            const SettingsLayout sl = settings_layout();
            if (sl.scrollbar_visible && lx >= sl.scrollbar_x && lx < sl.scrollbar_x + kSetScrollbarW &&
                ly >= sl.scrollbar_track_y && ly < sl.scrollbar_track_y + sl.scrollbar_track_h) {
                settings_scroll_drag_ = true;
                if (ly >= sl.scrollbar_thumb_y && ly < sl.scrollbar_thumb_y + sl.scrollbar_thumb_h) {
                    settings_scroll_drag_offset_ = ly - sl.scrollbar_thumb_y;
                } else {
                    settings_scroll_drag_offset_ = sl.scrollbar_thumb_h / 2;
                    const int travel = sl.scrollbar_track_h - sl.scrollbar_thumb_h;
                    if (travel > 0) {
                        const int s = (ly - sl.scrollbar_track_y - settings_scroll_drag_offset_) *
                                      sl.max_scroll / travel;
                        set_settings_scroll(std::clamp(s, 0, sl.max_scroll));
                    }
                }
                SetCapture(hwnd_);
                return 0;
            }
        }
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
        if (settings_scroll_drag_) {
            settings_scroll_drag_ = false;
            if (GetCapture() == hwnd_)
                ReleaseCapture();
            return 0;
        }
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
        settings_scroll_drag_ = false;
        if (pressed_.valid() || drag_slider_ >= 0) {
            pressed_ = Key{};
            drag_slider_ = -1;
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if (dropdown_open_app_ >= 0) {
            const int app = dropdown_open_app_;
            if (wp == VK_UP || wp == VK_DOWN) {
                dropdown_active_ = (dropdown_active_ + (wp == VK_DOWN ? 1 : 3)) % 4;
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (wp == VK_RETURN) {
                const int choice = dropdown_active_;
                settings_focus_app_ = app;
                dropdown_open_app_ = -1;
                set_app_start_mode(app, choice == 0 ? -1 : choice - 1);
                return 0;
            }
            if (wp == VK_ESCAPE) {
                close_mode_menu(true);
                rebuild_hot();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
        } else if (page_ == Page::Settings && settings_focus_app_ >= 0 &&
                   settings_focus_app_ < kAppCount) {
            // Keyboard-focused dropdown (after a click or Esc): Up/Down cycles
            // the mode in place, Enter/Space opens the popup, Esc drops focus.
            const int app = settings_focus_app_;
            if (wp == VK_UP || wp == VK_DOWN) {
                const int cur =
                    std::clamp(settings_.app_start_mode[static_cast<size_t>(app)] + 1, 0, 3);
                const int next = (cur + (wp == VK_DOWN ? 1 : 3)) % 4;
                set_app_start_mode(app, next == 0 ? -1 : next - 1);
                return 0;
            }
            if (wp == VK_RETURN || wp == VK_SPACE) {
                open_app_mode_menu(app);
                return 0;
            }
            if (wp == VK_ESCAPE) {
                close_mode_menu(false);
                rebuild_hot();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
        }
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
            RECT strip{ S(content_x()), S(strip_top()), S(content_x() + content_w()),
                        S(strip_top() + strip_h()) };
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
    case WM_APP_DOCK_SETTINGS_CHANGED:
        settings_ = platform::load_settings();
        dock_sync();
        rebuild_hot();
        InvalidateRect(hwnd_, nullptr, FALSE);
        return 0;
    case WM_CLOSE:
        // Default (Close to tray off): closing exits the hub completely. With
        // "Close to tray" enabled the window hides in the tray and keeps
        // running. An enabled Suite Dock keeps running in its own process in
        // both cases. Busy jobs refuse through quit_app and keep the window open.
        if (!shutting_down_)
            close_requested();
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
        if (settings_tip_hwnd_ && IsWindow(settings_tip_hwnd_)) {
            DestroyWindow(settings_tip_hwnd_);
            settings_tip_hwnd_ = nullptr;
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
