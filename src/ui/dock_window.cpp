#include "dock_window.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include <windowsx.h>

#include "core/catalog.h"
#include "core/dock.h"
#include "core/identity.h"
#include "dock_art.h"
#include "platform/platform.h"

namespace {

DockWindow* g_dock_window = nullptr;

bool is_desktop_layer_window(HWND hwnd)
{
    wchar_t cls[128] = {};
    if (!hwnd || !GetClassNameW(hwnd, cls, 128))
        return false;
    return _wcsicmp(cls, L"Progman") == 0 || _wcsicmp(cls, L"WorkerW") == 0;
}

// Root window actually on top at a screen pixel (uses real hit-testing, so it
// stays correct even when the shell's z-order chain cannot be walked during
// Start/Search/Task View or Show Desktop).
HWND root_window_at(int x, int y)
{
    POINT pt{ x, y };
    HWND h = WindowFromPoint(pt);
    if (!h)
        return nullptr;
    HWND root = GetAncestor(h, GA_ROOT);
    return root ? root : h;
}

BOOL CALLBACK desktop_topmost_enum(HWND h, LPARAM lp)
{
    if (!IsWindowVisible(h))
        return TRUE;
    wchar_t cls[64] = {};
    if (!GetClassNameW(h, cls, 64))
        return TRUE;
    if (_wcsicmp(cls, L"Progman") != 0 && _wcsicmp(cls, L"WorkerW") != 0)
        return TRUE;
    if ((GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0) {
        *reinterpret_cast<bool*>(lp) = true;
        return FALSE;
    }
    return TRUE;
}

// True while Show Desktop / desk peek raised any desktop shell window into the
// topmost band.
bool desktop_shell_topmost()
{
    bool found = false;
    EnumWindows(desktop_topmost_enum, reinterpret_cast<LPARAM>(&found));
    return found;
}

bool window_cloaked_now(HWND hwnd);

bool class_is_shell_or_system(const wchar_t* cls)
{
    if (!cls || !*cls)
        return false;
    static const wchar_t* const kShell[] = {
        L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd",
        L"NotifyIconOverflowWindow", L"TopLevelWindowForOverflowXamlIsland",
        L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow",
        L"Xaml_WindowedPopupClass", L"MultitaskingViewFrame", L"ForegroundStaging",
        L"ApplicationManager_DesktopShellWindow", L"TaskListThumbnailWnd",
        L"Shell_InputSwitchTopLevelWindow", L"#32768",
    };
    for (const wchar_t* s : kShell) {
        if (_wcsicmp(cls, s) == 0)
            return true;
    }
    return false;
}

// Desktop host = Progman/WorkerW that actually owns SHELLDLL_DefView (desktop
// icons), as in open-dock's is_desktop_host.
bool is_desktop_host(HWND hwnd)
{
    if (!hwnd || !IsWindow(hwnd) || !is_desktop_layer_window(hwnd))
        return false;
    for (HWND c = GetWindow(hwnd, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[64] = {};
        if (GetClassNameW(c, cls, 64) && _wcsicmp(cls, L"SHELLDLL_DefView") == 0)
            return true;
    }
    return false;
}

bool is_blocking_app_window(HWND h, HWND dock)
{
    if (!h || h == dock || !IsWindowVisible(h) || IsIconic(h))
        return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == GetCurrentProcessId())
        return false;
    if (window_cloaked_now(h))
        return false;
    wchar_t cls[128] = {};
    GetClassNameW(h, cls, 128);
    if (class_is_shell_or_system(cls))
        return false;
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    // Ignore tool windows and topmost apps when scanning for Show Desktop.
    if ((ex & WS_EX_TOOLWINDOW) != 0 || (ex & WS_EX_TOPMOST) != 0)
        return false;
    return true;
}

// True when the desktop host is the first non-blocked window in z-order (Show
// Desktop: all normal app windows minimized/hidden) — robust vs plain click on
// desktop with app windows still open.
bool desktop_is_front(HWND dock)
{
    int guard = 0;
    for (HWND h = GetTopWindow(nullptr); h && guard++ < 4096; h = GetWindow(h, GW_HWNDNEXT)) {
        if (is_desktop_host(h))
            return true;
        if (is_blocking_app_window(h, dock))
            return false;
    }
    return false;
}

bool window_cloaked_now(HWND hwnd)
{
    using DwmGetWindowAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, PVOID, DWORD);
    static DwmGetWindowAttributeFn fn = []() -> DwmGetWindowAttributeFn {
        HMODULE module = LoadLibraryW(L"dwmapi.dll");
        if (!module)
            return nullptr;
        return reinterpret_cast<DwmGetWindowAttributeFn>(
            reinterpret_cast<void*>(GetProcAddress(module, "DwmGetWindowAttribute")));
    }();
    if (!fn)
        return false;
    DWORD cloaked = 0;
    return SUCCEEDED(fn(hwnd, 14 /*DWMWA_CLOAKED*/, &cloaked, sizeof(cloaked))) && cloaked != 0;
}

bool window_above_dock(HWND hwnd, HWND dock)
{
    for (HWND cur = GetWindow(dock, GW_HWNDPREV); cur; cur = GetWindow(cur, GW_HWNDPREV)) {
        if (cur == hwnd)
            return true;
    }
    return false;
}

// True while a latched fullscreen app window still exists, is visible and
// actually covers its monitor (so transient shell-foreground blips keep it
// hidden, but exiting/minimizing fullscreen releases the latch).
bool window_covers_monitor_now(HWND hwnd)
{
    if (!hwnd || !IsWindow(hwnd) || !IsWindowVisible(hwnd) || IsIconic(hwnd) ||
        window_cloaked_now(hwnd))
        return false;
    RECT wr{};
    if (!GetWindowRect(hwnd, &wr))
        return false;
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!mon || !GetMonitorInfoW(mon, &mi))
        return false;
    return wr.left <= mi.rcMonitor.left && wr.top <= mi.rcMonitor.top &&
           wr.right >= mi.rcMonitor.right && wr.bottom >= mi.rcMonitor.bottom;
}

// Desktops peek/Show Desktop fades normal windows via DWM. Marking the dock
// excluded from Peek keeps the layered surface fully visible while the desk
// peek animation or Win+D raise runs. Attribute id 12 = DWMWA_EXCLUDED_FROM_PEEK.
void exclude_window_from_peek(HWND hwnd)
{
    if (!hwnd)
        return;
    using DwmSetWindowAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    static DwmSetWindowAttributeFn fn = []() -> DwmSetWindowAttributeFn {
        HMODULE module = LoadLibraryW(L"dwmapi.dll");
        if (!module)
            return nullptr;
        return reinterpret_cast<DwmSetWindowAttributeFn>(
            reinterpret_cast<void*>(GetProcAddress(module, "DwmSetWindowAttribute")));
    }();
    if (!fn)
        return;
    BOOL excluded = TRUE;
    fn(hwnd, 12 /*DWMWA_EXCLUDED_FROM_PEEK*/, &excluded, sizeof(excluded));
}

int drag_distance(POINT a, int x, int y)
{
    const int dx = a.x - x;
    const int dy = a.y - y;
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

} // namespace

DockWindow::DockWindow(HINSTANCE instance, bool dev_mode)
    : instance_(instance), dev_mode_(dev_mode), icons_(instance)
{
}

DockWindow::~DockWindow()
{
    if (fg_hook_) {
        UnhookWinEvent(fg_hook_);
        fg_hook_ = nullptr;
    }
    if (minimize_hook_) {
        UnhookWinEvent(minimize_hook_);
        minimize_hook_ = nullptr;
    }
    if (zorder_hook_) {
        UnhookWinEvent(zorder_hook_);
        zorder_hook_ = nullptr;
    }
    if (g_dock_window == this)
        g_dock_window = nullptr;
    if (hwnd_ && IsWindow(hwnd_)) {
        KillTimer(hwnd_, kTimerWatch);
        KillTimer(hwnd_, kTimerAnim);
        KillTimer(hwnd_, kTimerOverflowDismiss);
        DestroyWindow(hwnd_);
    }
    hwnd_ = nullptr;
    release_surface();
}

bool DockWindow::create()
{
    if (hwnd_)
        return true;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc_static;
    wc.hInstance = instance_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = core::suite_identity(dev_mode_).dock_class;
    RegisterClassExW(&wc);

    theme_ = load_theme(0);
    reload_settings_if_changed(true);
    if (exiting_ || !settings_.show_dock)
        return false;
    refresh_items(false);
    g_dock_window = this;
    msg_shell_hook_ = RegisterWindowMessageW(L"SHELLHOOK");
    msg_taskbar_created_ = RegisterWindowMessageW(L"TaskbarCreated");
    // Create topmost (docked default); floating mode clears topmost with
    // SetWindowPos(HWND_NOTOPMOST) and inserts at the desktop layer.
    hwnd_ = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_LAYERED,
        core::suite_identity(dev_mode_).dock_class, L"LightSuite Dock", WS_POPUP, 0, 0, 1, 1,
        nullptr, nullptr, instance_, this);
    if (!hwnd_) {
        g_dock_window = nullptr;
        return false;
    }
    exclude_window_from_peek(hwnd_);
    shell_hook_registered_ = RegisterShellHookWindow(hwnd_) != FALSE;
    SetTimer(hwnd_, kTimerWatch, 250, nullptr);
    // Observe foreground/minimize/desktop-taskbar z-order changes for prompt
    // revalidation; no menu hooks, no input hooks, no pause-on-overlay state.
    fg_hook_ = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
                               win_event_proc, 0, 0,
                               WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    minimize_hook_ = SetWinEventHook(EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZEEND, nullptr,
                                     win_event_proc, 0, 0,
                                     WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    zorder_hook_ = SetWinEventHook(EVENT_OBJECT_REORDER, EVENT_OBJECT_REORDER, nullptr,
                                   win_event_proc, 0, 0,
                                   WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    revalidate(true);
    return true;
}

int DockWindow::run()
{
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void DockWindow::request_exit()
{
    if (exiting_)
        return;
    exiting_ = true;
    if (hwnd_ && IsWindow(hwnd_))
        DestroyWindow(hwnd_);
}

void DockWindow::win_event_proc(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG, LONG, DWORD, DWORD)
{
    DockWindow* self = g_dock_window;
    if (!self || !self->hwnd_ || self->exiting_)
        return;
    bool post = false;
    if (event == EVENT_SYSTEM_FOREGROUND) {
        // Only external foreground changes close the overflow/drag (focus
        // loss); our own context menu / popup windows must not dismiss it.
        DWORD fg_pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &fg_pid);
        if (fg_pid == GetCurrentProcessId())
            return;
        post = true;
    } else if (event == EVENT_SYSTEM_MINIMIZESTART || event == EVENT_SYSTEM_MINIMIZEEND) {
        DWORD pid = 0;
        if (hwnd)
            GetWindowThreadProcessId(hwnd, &pid);
        if (pid == GetCurrentProcessId())
            return;
        post = true;
    } else if (event == EVENT_OBJECT_REORDER) {
        if (!hwnd)
            return;
        if (!is_desktop_layer_window(hwnd)) {
            wchar_t cls[128] = {};
            if (!GetClassNameW(hwnd, cls, 128))
                return;
            if (_wcsicmp(cls, L"Shell_TrayWnd") != 0 &&
                _wcsicmp(cls, L"Shell_SecondaryTrayWnd") != 0)
                return;
        }
        post = true;
    }
    if (!post || self->revalidate_posted_)
        return;
    self->revalidate_posted_ = true;
    PostMessageW(self->hwnd_, WM_APP_REVALIDATE, 0, 0);
}

void DockWindow::reload_settings_if_changed(bool force)
{
    const std::wstring path = platform::settings_path();
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    bool changed = force || !settings_stamp_valid_;
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) {
        if (!settings_stamp_valid_ ||
            fad.ftLastWriteTime.dwLowDateTime != settings_mtime_.dwLowDateTime ||
            fad.ftLastWriteTime.dwHighDateTime != settings_mtime_.dwHighDateTime ||
            fad.nFileSizeLow != settings_size_) {
            changed = true;
        }
        settings_mtime_ = fad.ftLastWriteTime;
        settings_size_ = fad.nFileSizeLow;
        settings_stamp_valid_ = true;
    } else if (!force && settings_stamp_valid_) {
        return;
    }
    if (!changed)
        return;
    // Never swap arrangement/background settings mid-interaction.
    if (!force && (dragging_ || press_slot_ >= 0 || press_overflow_ >= 0))
        return;
    settings_ = platform::load_settings();
    if (!settings_.show_dock) {
        request_exit();
        return;
    }
    state_hash_valid_ = false;
    if (hwnd_) {
        revalidate(true);
        update_items();
    }
}

void DockWindow::refresh_items(bool runtime_only)
{
    if (!runtime_only) {
        for (int i = 0; i < kAppCount; ++i) {
            const core::AppInfo& info = core::app_at(i);
            apps_[static_cast<size_t>(i)].installed = platform::detect_installed(info);
        }
    }
    const std::vector<platform::AppRuntimeState> rt = platform::apps_runtime_states();
    for (int i = 0; i < kAppCount; ++i) {
        AppState& st = apps_[static_cast<size_t>(i)];
        if (static_cast<size_t>(i) < rt.size()) {
            st.running = rt[static_cast<size_t>(i)].running;
            st.window_visible = rt[static_cast<size_t>(i)].window_visible;
            st.installed.running = st.running;
        } else {
            st.running = st.installed.running;
        }
    }
}

void DockWindow::update_items()
{
    if (!hwnd_ || !shown_ || exiting_)
        return;
    uint64_t h = 1469598103934665603ull;
    auto mix = [&h](uint64_t v) {
        h ^= v;
        h *= 1099511628211ull;
    };
    mix(static_cast<uint64_t>(layout_.placement));
    mix(static_cast<uint64_t>(layout_.visible_count));
    mix(static_cast<uint64_t>(layout_.folder_slot));
    mix(static_cast<uint64_t>(settings_.dock_count));
    mix(static_cast<uint64_t>(settings_.dock_background));
    for (int i = 0; i < core::kDockItemCount; ++i)
        mix(static_cast<uint64_t>(settings_.dock_order[i] + 1));
    for (int i = 0; i < kAppCount; ++i) {
        const AppState& a = apps_[static_cast<size_t>(i)];
        mix((a.installed.installed ? 1u : 0u) | (a.running ? 2u : 0u) |
            (a.window_visible ? 4u : 0u));
    }
    if (state_hash_valid_ && h == state_hash_)
        return;
    state_hash_ = h;
    state_hash_valid_ = true;
    paint();
}

void DockWindow::release_surface()
{
    if (mem_dc_ && dib_ && dib_old_)
        SelectObject(mem_dc_, dib_old_);
    if (dib_)
        DeleteObject(dib_);
    if (mem_dc_)
        DeleteDC(mem_dc_);
    mem_dc_ = nullptr;
    dib_ = nullptr;
    dib_old_ = nullptr;
    dib_bits_ = nullptr;
    surface_w_ = 0;
    surface_h_ = 0;
}

void DockWindow::ensure_window_layer()
{
    if (!hwnd_ || !shown_ || menu_open_)
        return;
    if (layout_.placement == core::DockPlacement::Hidden)
        return;
    LONG_PTR ex = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    const bool is_topmost = (ex & WS_EX_TOPMOST) != 0;
    // Sample the first dock icon center: WindowFromPoint performs real
    // hit-testing on what is actually visible there, so it stays correct even
    // when Shell_TrayWnd drops out of the enumerable z-order chain during
    // Start/Search/Task View or when the desktop is raised for Show Desktop.
    const core::DockRect icon = core::dock_icon_rect(layout_, 0, 1.0);
    const HWND cover_root = core::dock_rect_valid(icon)
                                ? root_window_at(layout_.window.left + (icon.left + icon.right) / 2,
                                                 layout_.window.top + (icon.top + icon.bottom) / 2)
                                : nullptr;
    const bool cover_above =
        cover_root && cover_root != hwnd_ && window_above_dock(cover_root, hwnd_);
    const bool covered_by_desktop = cover_above && is_desktop_layer_window(cover_root);

    if (core::dock_uses_topmost_layer(layout_.placement)) {
        // Docked in the taskbar band: keep the dock at the front of the topmost
        // band. The taskbar/Start can transiently raise above it (and disappear
        // from the enumerable z-order chain); unconditional topmost-front is
        // cheap, idempotent for layered windows and matches classic always-on-
        // top docks. Skipped only while our own context menu is open.
        floating_topmost_ = false;
        if (!is_topmost) {
            SetWindowPos(hwnd_, HWND_TOP, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
                             SWP_NOSENDCHANGING);
        }
        SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
                         SWP_NOSENDCHANGING);
        return;
    }
    // Floating desktop layer: normal apps naturally occlude the dock. Only
    // Show Desktop (explicit desktop-front state, open-dock style) or a raised
    // desktop shell promotes it into the topmost band.
    if (show_desktop_ || desktop_shell_topmost()) {
        if (!is_topmost || !floating_topmost_ || (covered_by_desktop && !fullscreen_active_)) {
            floating_topmost_ = true;
            SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
                             SWP_NOSENDCHANGING);
        }
        return;
    }
    // Desktop not topmost: pin above the desktop shell at the bottom of the
    // normal band (normal apps stay above the dock). Re-pin if the desktop
    // itself rose over the dock pixels.
    if (is_topmost || floating_topmost_ || covered_by_desktop) {
        floating_topmost_ = false;
        if (is_topmost) {
            SetWindowPos(hwnd_, HWND_NOTOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
                             SWP_NOSENDCHANGING);
        }
        SetWindowPos(hwnd_, HWND_BOTTOM, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
                         SWP_NOSENDCHANGING);
    }
}

core::DockArrangement DockWindow::arrangement() const
{
    if (dragging_ && has_preview_)
        return preview_;
    std::array<int, core::kDockItemCount> order{};
    for (int i = 0; i < core::kDockItemCount; ++i)
        order[static_cast<size_t>(i)] = settings_.dock_order[i];
    return core::dock_arrange_validate(order, settings_.dock_count);
}

void DockWindow::apply_arrangement(const core::DockArrangement& arrangement)
{
    const core::DockArrangement clean =
        core::dock_arrange_validate(arrangement.order, arrangement.dock_count);
    bool same = settings_.dock_count == clean.dock_count;
    for (int i = 0; i < core::kDockItemCount && same; ++i) {
        if (settings_.dock_order[i] != clean.order[static_cast<size_t>(i)])
            same = false;
    }
    if (same)
        return;
    // Merge with the latest disk settings (hub owns show_dock/background/etc.)
    // so neither process can clobber the other's fields.
    core::Settings merged = platform::load_settings();
    merged.dock_count = clean.dock_count;
    for (int i = 0; i < core::kDockItemCount; ++i)
        merged.dock_order[i] = clean.order[static_cast<size_t>(i)];
    platform::save_settings(merged);
    settings_ = merged;
    settings_stamp_valid_ = false;
    if (!settings_.show_dock) {
        request_exit();
        return;
    }
    state_hash_valid_ = false;
    revalidate();
    update_items();
}

void DockWindow::apply_dock_count(int count)
{
    count = std::clamp(count, 1, core::kDockMaxVisible);
    if (settings_.dock_count == count)
        return;
    // Merge with latest hub-owned settings before persisting immediately.
    core::Settings merged = platform::load_settings();
    merged.dock_count = count;
    platform::save_settings(merged);
    settings_ = merged;
    settings_stamp_valid_ = false;
    state_hash_valid_ = false;
    if (!settings_.show_dock) {
        request_exit();
        return;
    }
    revalidate();
    update_items();
    HWND hub = FindWindowW(core::suite_identity(dev_mode_).main_class, nullptr);
    if (hub)
        PostMessageW(hub, WM_APP_DOCK_SETTINGS_CHANGED, 0, 0);
}

void DockWindow::reset_hover()
{
    hover_slot_ = -1;
    hover_overflow_ = -1;
    hover_t_ = 0.0;
    tracking_ = false;
    if (hwnd_ && !overflow_open_)
        KillTimer(hwnd_, kTimerAnim);
}

void DockWindow::revalidate(bool force)
{
    if (!hwnd_ || exiting_)
        return;
    core::DockEnv fresh = platform::query_dock_env(hwnd_);
    fresh.enabled = settings_.show_dock;
    fresh.dock_count = settings_.dock_count;
    fresh.dock_mode = settings_.dock_mode;
    core::DockEnv env = core::stabilize_dock_env(fresh, env_valid_ ? &last_env_ : nullptr);
    const ULONGLONG now = GetTickCount64();
    // Show Desktop (open-dock style): the desktop host is frontmost with no
    // blocking normal app window above it; confirm after ~150 ms before
    // promoting the floating dock. Any normal window/focus cancels at once.
    if (desktop_is_front(hwnd_)) {
        if (!show_desktop_) {
            if (desktop_since_ == 0) {
                desktop_since_ = now;
                if (hwnd_)
                    SetTimer(hwnd_, kTimerDesktopConfirm, 160, nullptr);
            } else if (now - desktop_since_ >= 140) {
                show_desktop_ = true;
                if (hwnd_)
                    KillTimer(hwnd_, kTimerDesktopConfirm);
            }
        }
    } else {
        show_desktop_ = false;
        desktop_since_ = 0;
        if (hwnd_)
            KillTimer(hwnd_, kTimerDesktopConfirm);
    }
    // Fullscreen latch: once a genuine non-shell app covers its monitor, keep
    // the dock hidden while transient shell foreground overlays (notification,
    // volume/IME, Start) come and go, and release only when the foreground is
    // a normal app again or the fullscreen window stops covering its monitor.
    const bool latch_covers =
        fullscreen_latched_ && fullscreen_hwnd_ && window_covers_monitor_now(fullscreen_hwnd_);
    if (env.fullscreen) {
        if (env.fullscreen_window)
            fullscreen_hwnd_ = reinterpret_cast<HWND>(env.fullscreen_window);
        fullscreen_latched_ = fullscreen_hwnd_ != nullptr;
    } else if (core::dock_fullscreen_latch_holds(latch_covers, false, env.shell_overlay,
                                                 env.desktop_active)) {
        env.fullscreen = true;
    } else {
        fullscreen_latched_ = false;
        fullscreen_hwnd_ = nullptr;
    }
    last_env_ = env;
    env_valid_ = true;
    fullscreen_active_ = env.fullscreen;
    const core::DockLayout lay = core::compute_dock_layout(env);

    if (lay.placement == core::DockPlacement::Hidden) {
        placement_pending_ = false;
        show_pending_ = false;
        // Debounce transient hide conditions (one probe hiccup during shell or
        // monitor transitions must never hide/blink the dock). Disabled and a
        // latched fullscreen app are final.
        const bool immediate =
            force || lay.hide_reason == core::DockHideReason::Disabled ||
            lay.hide_reason == core::DockHideReason::Fullscreen;
        if (!immediate && shown_) {
            if (!hide_pending_ || hide_pending_reason_ != lay.hide_reason) {
                hide_pending_ = true;
                hide_pending_reason_ = lay.hide_reason;
                hide_pending_since_ = now;
                ensure_window_layer();
                return;
            }
            if (now - hide_pending_since_ < 150) {
                ensure_window_layer();
                return;
            }
        }
        hide_pending_ = false;
        cancel_interaction(true);
        if (shown_)
            ShowWindow(hwnd_, SW_HIDE);
        shown_ = false;
        floating_topmost_ = false;
        hover_slot_ = -1;
        hover_overflow_ = -1;
        hover_t_ = 0.0;
        tracking_ = false;
        KillTimer(hwnd_, kTimerAnim);
        release_surface();
        layout_ = lay;
        state_hash_valid_ = false;
        return;
    }
    hide_pending_ = false;
    // Symmetric show debounce: after being hidden (e.g. exiting fullscreen) the
    // visible state must persist before showing, so a one-tick probe blip or
    // shell transition can never make the dock flash.
    if (!force && !shown_) {
        if (!show_pending_) {
            show_pending_ = true;
            show_pending_since_ = now;
            return;
        }
        if (now - show_pending_since_ < 120)
            return;
    }
    show_pending_ = false;

    // Debounce placement changes between visible modes (docked taskbar vs
    // floating) so a transient measurement shift never teleports the dock.
    if (!force && shown_ && layout_.placement != core::DockPlacement::Hidden &&
        lay.placement != layout_.placement) {
        if (!placement_pending_ || placement_pending_target_ != lay.placement) {
            placement_pending_ = true;
            placement_pending_target_ = lay.placement;
            placement_pending_since_ = now;
            ensure_window_layer();
            return;
        }
        if (now - placement_pending_since_ < 350) {
            ensure_window_layer();
            return;
        }
    }
    placement_pending_ = false;

    const core::DockLayout& old = layout_;
    const bool same_layout =
        shown_ && lay.placement == old.placement && lay.hide_reason == old.hide_reason &&
        lay.window.left == old.window.left && lay.window.top == old.window.top &&
        lay.window.right == old.window.right && lay.window.bottom == old.window.bottom &&
        lay.pill.left == old.pill.left && lay.pill.top == old.pill.top &&
        lay.pill.right == old.pill.right && lay.pill.bottom == old.pill.bottom &&
        lay.visible_count == old.visible_count && lay.folder_slot == old.folder_slot &&
        lay.fit_capacity == old.fit_capacity && lay.sizes.icon == old.sizes.icon &&
        lay.work.left == old.work.left && lay.work.top == old.work.top &&
        lay.work.right == old.work.right && lay.work.bottom == old.work.bottom;
    if (same_layout && !force) {
        layout_.work = lay.work;
        ensure_window_layer();
        return;
    }
    const bool was_shown = shown_;
    const bool geometry_changed =
        !was_shown || lay.placement != old.placement || lay.window.left != old.window.left ||
        lay.window.top != old.window.top || lay.window.right != old.window.right ||
        lay.window.bottom != old.window.bottom;
    if (geometry_changed && was_shown)
        reset_hover();
    layout_ = lay;
    state_hash_valid_ = false;
    if (geometry_changed) {
        SetWindowPos(hwnd_, nullptr, lay.window.left, lay.window.top, lay.width, lay.height,
                     SWP_NOACTIVATE | SWP_NOZORDER);
    }
    shown_ = true;
    if (!was_shown)
        ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    // SetWindowPos(HWND_TOPMOST) is ignored on hidden windows, so apply the
    // layer after the first show (synchronously, before any frame is pumped).
    ensure_window_layer();
    paint();
}

void DockWindow::watch_tick()
{
    ++watch_ticks_;
    reload_settings_if_changed(false);
    if (!hwnd_ || exiting_)
        return;
    if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) &&
        (dragging_ || overflow_open_ || press_slot_ >= 0 || press_overflow_ >= 0)) {
        cancel_interaction(true);
        paint();
    }
    if (watch_ticks_ % 8 == 0) {
        refresh_items(watch_ticks_ % 24 != 0);
        update_items();
    }
    revalidate(false);
    ensure_window_layer();
}

void DockWindow::dismiss_tick()
{
    if (!hwnd_ || !overflow_open_) {
        if (hwnd_)
            KillTimer(hwnd_, kTimerOverflowDismiss);
        return;
    }
    if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000)) {
        cancel_interaction(true);
        paint();
        return;
    }
    const bool rdown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    const bool pressed = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) || rdown ||
                         (GetAsyncKeyState(VK_MBUTTON) & 0x8000);
    if (!pressed)
        return;
    // A popup click/drag in progress keeps the popup alive; any click outside
    // the popup (desktop, other apps, taskbar, elsewhere in the dock) closes it.
    if (dragging_ || press_slot_ >= 0 || press_overflow_ >= 0)
        return;
    POINT pt{};
    if (!GetCursorPos(&pt))
        return;
    const int lx = pt.x - layout_.window.left;
    const int ly = pt.y - layout_.window.top;
    if (core::dock_hit_test(layout_, lx, ly) == layout_.folder_slot)
        return;
    if (overflow_t_ > 0.05) {
        const core::DockOverflowLayout ov = core::compute_dock_overflow(
            layout_, core::kDockItemCount - layout_.visible_count, overflow_t_);
        if (core::dock_overflow_hit_test(ov, pt.x, pt.y) >= 0)
            return;
    }
    if (rdown)
        ignore_rbutton_up_ = true;
    cancel_interaction(true);
    paint();
}

void DockWindow::paint()
{
    if (!hwnd_ || !shown_ || layout_.placement == core::DockPlacement::Hidden)
        return;
    const core::DockArrangement arr = arrangement();
    const int visible = layout_.visible_count;
    const int overflow_count = core::kDockItemCount - visible;
    DockPaintState st;
    st.layout = layout_;
    auto fill_item = [&](DockPaintItem& pi, int item) {
        if (item == 0) {
            pi.resource_id = AppIcons::kSuite;
            pi.installed = true;
            pi.running = false;
            pi.window_visible = false;
        } else {
            const int app = std::max(0, std::min(kAppCount - 1, item - 1));
            const AppState& a = apps_[static_cast<size_t>(app)];
            pi.resource_id = AppIcons::app_resource(app);
            pi.installed = a.installed.installed;
            pi.running = a.running;
            pi.window_visible = a.window_visible;
        }
    };
    for (int slot = 0; slot < visible; ++slot)
        fill_item(st.items[slot], arr.order[static_cast<size_t>(slot)]);
    for (int i = 0; i < overflow_count; ++i)
        fill_item(st.overflow_items[i], arr.order[static_cast<size_t>(visible + i)]);
    st.overflow_count = overflow_count;
    st.overflow_t = overflow_open_ ? overflow_t_ : 0.0;
    st.hover_slot = hover_slot_;
    st.hover_overflow = hover_overflow_;
    st.hover_t = hover_t_;
    st.dragging = dragging_;
    st.drag_over_folder = drag_over_folder_;
    st.folder_open = overflow_open_;
    st.background = std::clamp(settings_.dock_background, 0, 2);
    const bool drag_over_popup =
        dragging_ && drag_region_ == 1 && preview_valid_overflow_ && !drag_over_folder_;
    st.drag_slot = (dragging_ && !drag_over_folder_ && !drag_over_popup && drag_to_ >= 0 &&
                    drag_to_ < visible)
                       ? drag_to_
                       : -1;
    st.drag_overflow_slot =
        (drag_over_popup && drag_to_ >= 0 && drag_to_ < overflow_count) ? drag_to_ : -1;
    const core::DockRect paint_rect = core::dock_paint_rect(
        layout_, overflow_open_ ? overflow_count : 0, st.overflow_t);
    st.paint_rect = paint_rect;
    paint_rect_ = paint_rect;
    if (dragging_) {
        // Floating dragged-icon ghost: source item comes from the stable base
        // arrangement (preview_ is only the live drop result).
        std::array<int, core::kDockItemCount> order{};
        for (int i = 0; i < core::kDockItemCount; ++i)
            order[static_cast<size_t>(i)] = settings_.dock_order[i];
        const core::DockArrangement base = core::dock_arrange_validate(order, settings_.dock_count);
        int item = -1;
        if (drag_region_ == 0 && drag_from_ >= 0 && drag_from_ < visible)
            item = base.order[static_cast<size_t>(drag_from_)];
        else if (drag_region_ == 1 && drag_from_ >= 0 && drag_from_ < overflow_count)
            item = base.order[static_cast<size_t>(visible + drag_from_)];
        if (item >= 0) {
            st.drag_ghost = true;
            fill_item(st.drag_ghost_item, item);
            POINT pt{};
            if (GetCursorPos(&pt)) {
                st.drag_ghost_x = pt.x - paint_rect.left;
                st.drag_ghost_y = pt.y - paint_rect.top;
            }
        }
    }
    const int w = core::dock_rect_w(paint_rect);
    const int h = core::dock_rect_h(paint_rect);
    std::vector<uint32_t> buffer;
    if (!dock_compose(st, theme_, icons_, buffer))
        return;
    HDC screen = GetDC(nullptr);
    if (!screen)
        return;
    if (!mem_dc_)
        mem_dc_ = CreateCompatibleDC(screen);
    if (!mem_dc_) {
        ReleaseDC(nullptr, screen);
        return;
    }
    if (!dib_ || surface_w_ != w || surface_h_ != h) {
        if (dib_ && dib_old_)
            SelectObject(mem_dc_, dib_old_);
        if (dib_)
            DeleteObject(dib_);
        dib_ = nullptr;
        dib_old_ = nullptr;
        dib_bits_ = nullptr;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h; // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        dib_ = CreateDIBSection(mem_dc_, &bi, DIB_RGB_COLORS, &dib_bits_, nullptr, 0);
        if (!dib_) {
            ReleaseDC(nullptr, screen);
            return;
        }
        dib_old_ = SelectObject(mem_dc_, dib_);
        surface_w_ = w;
        surface_h_ = h;
    }
    if (dib_bits_) {
        std::memcpy(dib_bits_, buffer.data(), buffer.size() * sizeof(uint32_t));
        POINT src{ 0, 0 };
        POINT dst{ paint_rect.left, paint_rect.top };
        SIZE size{ w, h };
        BLENDFUNCTION blend{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        UpdateLayeredWindow(hwnd_, screen, &dst, &size, mem_dc_, &src, 0, &blend, ULW_ALPHA);
    }
    ReleaseDC(nullptr, screen);
}

void DockWindow::capture(bool want)
{
    if (!hwnd_)
        return;
    if (want) {
        if (GetCapture() != hwnd_)
            SetCapture(hwnd_);
    } else if (GetCapture() == hwnd_) {
        ignore_capture_change_ = true;
        ReleaseCapture();
        ignore_capture_change_ = false;
    }
}

void DockWindow::cancel_interaction(bool close_overflow)
{
    dragging_ = false;
    has_preview_ = false;
    preview_valid_overflow_ = false;
    press_slot_ = -1;
    press_overflow_ = -1;
    drag_region_ = 0;
    drag_from_ = -1;
    drag_to_ = -1;
    drag_over_folder_ = false;
    if (close_overflow) {
        overflow_open_ = false;
        overflow_t_ = 0.0;
        if (hwnd_)
            KillTimer(hwnd_, kTimerOverflowDismiss);
    }
    reset_hover();
    if (!overflow_open_)
        capture(false);
}

void DockWindow::set_hover(int slot)
{
    if (slot == hover_slot_)
        return;
    hover_slot_ = slot;
    const bool animatable = slot >= 0 && slot < layout_.visible_count && !dragging_;
    if (animatable) {
        hover_overflow_ = -1;
        hover_t_ = 0.0;
        hover_tick_ = GetTickCount();
        if (hwnd_)
            SetTimer(hwnd_, kTimerAnim, 15, nullptr);
    } else {
        hover_t_ = 0.0;
        if (!overflow_open_ && hwnd_)
            KillTimer(hwnd_, kTimerAnim);
    }
    paint();
}

void DockWindow::animate()
{
    if (!hwnd_ || !shown_ || exiting_ ||
        layout_.placement == core::DockPlacement::Hidden) {
        if (hwnd_)
            KillTimer(hwnd_, kTimerAnim);
        return;
    }
    const DWORD now = GetTickCount();
    const DWORD elapsed = now - hover_tick_;
    hover_tick_ = now;
    const bool hover_active = hover_slot_ >= 0 && hover_slot_ < layout_.visible_count &&
                              !dragging_;
    bool changed = false;
    bool active = false;
    core::dock_advance_animation(static_cast<int>(elapsed), overflow_open_, hover_active,
                                 hover_t_, overflow_t_, changed, active);
    if (changed)
        paint();
    if (!active)
        KillTimer(hwnd_, kTimerAnim);
}

void DockWindow::open_overflow()
{
    if (overflow_open_ || !hwnd_ || !shown_)
        return;
    if (core::kDockItemCount - layout_.visible_count <= 0)
        return;
    overflow_open_ = true;
    overflow_t_ = 0.0;
    hover_overflow_ = -1;
    hover_slot_ = -1;
    hover_t_ = 0.0;
    capture(true);
    hover_tick_ = GetTickCount();
    SetTimer(hwnd_, kTimerAnim, 15, nullptr);
    SetTimer(hwnd_, kTimerOverflowDismiss, 30, nullptr);
    paint();
}

void DockWindow::close_overflow()
{
    if (!overflow_open_ && overflow_t_ <= 0.0)
        return;
    overflow_open_ = false;
    overflow_t_ = 0.0;
    hover_overflow_ = -1;
    if (hwnd_) {
        KillTimer(hwnd_, kTimerOverflowDismiss);
        if (hover_slot_ < 0)
            KillTimer(hwnd_, kTimerAnim);
    }
    if (!dragging_ && press_slot_ < 0 && press_overflow_ < 0)
        capture(false);
    paint();
}

void DockWindow::open_in_suite_item(int item)
{
    std::wstring page = L"home";
    if (item > 0 && item - 1 < kAppCount) {
        const int app = item - 1;
        page = core::app_at(app).key;
    }
    platform::launch_suite_page(page, dev_mode_);
}

void DockWindow::primary_item(int item)
{
    if (item == 0) {
        open_in_suite_item(0);
        return;
    }
    const int app = item - 1;
    if (app < 0 || app >= kAppCount)
        return;
    AppState& st = apps_[static_cast<size_t>(app)];
    if (!st.installed.installed) {
        // Not installed: open the app page where Install is offered.
        open_in_suite_item(item);
        return;
    }
    const core::AppInfo& info = core::app_info(static_cast<core::AppId>(app));
    if (platform::launch_app(info, st.installed)) {
        st.running = true;
    } else if (st.running) {
        platform::app_request_show(info);
    }
    state_hash_valid_ = false;
    update_items();
}

void DockWindow::primary_action(int slot)
{
    if (slot < 0 || slot >= layout_.visible_count)
        return;
    const core::DockArrangement arr = arrangement();
    primary_item(arr.order[static_cast<size_t>(slot)]);
}

void DockWindow::exit_dock()
{
    core::Settings merged = platform::load_settings();
    merged.show_dock = false;
    merged.dock_count = settings_.dock_count;
    for (int i = 0; i < core::kDockItemCount; ++i)
        merged.dock_order[i] = settings_.dock_order[i];
    merged.dock_background = settings_.dock_background;
    platform::save_settings(merged);
    settings_ = merged;
    HWND hub = FindWindowW(core::suite_identity(dev_mode_).main_class, nullptr);
    if (hub)
        PostMessageW(hub, WM_APP_DOCK_SETTINGS_CHANGED, 0, 0);
    cancel_interaction(true);
    request_exit();
}

void DockWindow::show_menu(int slot, int overflow_index, bool from_overflow)
{
    if (!hwnd_)
        return;
    const core::DockArrangement arr = arrangement();
    const int visible = layout_.visible_count;
    int item = -1;
    if (from_overflow) {
        if (overflow_index >= 0 && overflow_index < core::kDockItemCount - visible)
            item = arr.order[static_cast<size_t>(visible + overflow_index)];
    } else if (slot >= 0 && slot < visible) {
        item = arr.order[static_cast<size_t>(slot)];
    }
    if (item < 0)
        return;
    std::wstring primary;
    if (item == 0) {
        primary = L"Open LightSuite";
    } else {
        const int app = item - 1;
        const AppState& st = apps_[static_cast<size_t>(app)];
        const wchar_t* name = core::app_at(app).name;
        if (!st.installed.installed)
            primary = std::wstring(L"Install ") + name + L" in LightSuite";
        else if (st.running)
            primary = std::wstring(L"Show ") + name;
        else
            primary = std::wstring(L"Open ") + name;
    }
    HMENU menu = CreatePopupMenu();
    if (!menu)
        return;
    AppendMenuW(menu, MF_STRING, 1, primary.c_str());
    if (item != 0)
        AppendMenuW(menu, MF_STRING, 2, L"Open in LightSuite");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    if (from_overflow)
        AppendMenuW(menu, MF_STRING | (visible > 0 ? 0 : MF_GRAYED), 3, L"Move to dock");
    else
        AppendMenuW(menu, MF_STRING, 3, L"Move to folder");
    // "Show icons" radio submenu: 1..6 icons + folder (persists dock_count).
    const int cur_count = std::clamp(settings_.dock_count, 0, core::kDockMaxVisible);
    HMENU show_sub = CreatePopupMenu();
    if (show_sub) {
        for (int i = 1; i <= core::kDockMaxVisible; ++i) {
            const std::wstring label = std::to_wstring(i) + L" + folder";
            AppendMenuW(show_sub, MF_STRING, 20 + i, label.c_str());
        }
        if (cur_count >= 1 && cur_count <= core::kDockMaxVisible)
            CheckMenuRadioItem(show_sub, 21, 20 + core::kDockMaxVisible, 20 + cur_count,
                               MF_BYCOMMAND);
        const std::wstring show_label = L"Show icons (" + std::to_wstring(cur_count) + L")";
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(show_sub), show_label.c_str());
    }
    AppendMenuW(menu, MF_STRING, 5, L"Reset order");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 6, L"Exit dock");
    // Drop any hover magnification before/after the modal menu: the pointer
    // may not generate a move/leave event while the native menu owns input.
    reset_hover();
    paint();
    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd_);
    menu_open_ = true;
    const int cmd = TrackPopupMenuEx(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x,
                                     pt.y, hwnd_, nullptr);
    menu_open_ = false;
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (from_overflow && overflow_open_ && !exiting_)
        close_overflow();
    if (cmd == 1) {
        primary_item(item);
    } else if (cmd == 2) {
        open_in_suite_item(item);
    } else if (cmd == 3) {
        const core::DockArrangement moved =
            core::dock_toggle_folder(arr, layout_, from_overflow, from_overflow ? overflow_index : slot);
        apply_arrangement(moved);
    } else if (cmd >= 21 && cmd <= 20 + core::kDockMaxVisible) {
        apply_dock_count(cmd - 20);
    } else if (cmd == 5) {
        apply_arrangement(core::dock_default_arrangement());
    } else if (cmd == 6) {
        exit_dock();
    }
    reset_hover();
    if (hwnd_ && !exiting_ && shown_)
        paint();
}

LRESULT CALLBACK DockWindow::wnd_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        auto* self = static_cast<DockWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    auto* self = reinterpret_cast<DockWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self)
        return DefWindowProcW(hwnd, msg, wp, lp);
    return self->wnd_proc(msg, wp, lp);
}

LRESULT DockWindow::wnd_proc(UINT msg, WPARAM wp, LPARAM lp)
{
    auto base_arr = [&]() {
        std::array<int, core::kDockItemCount> order{};
        for (int i = 0; i < core::kDockItemCount; ++i)
            order[static_cast<size_t>(i)] = settings_.dock_order[i];
        return core::dock_arrange_validate(order, settings_.dock_count);
    };
    auto dock_local = [&](int mx, int my, int& lx, int& ly) {
        lx = mx - (layout_.window.left - paint_rect_.left);
        ly = my - (layout_.window.top - paint_rect_.top);
    };
    auto hit_overflow_screen = [&](int sx, int sy) -> int {
        if (!overflow_open_ || overflow_t_ <= 0.05)
            return -1;
        const int visible = layout_.visible_count;
        const core::DockOverflowLayout ov = core::compute_dock_overflow(
            layout_, core::kDockItemCount - visible, overflow_t_);
        return core::dock_overflow_hit_test(ov, sx, sy);
    };
    auto hit_overflow = [&](int mx, int my) -> int {
        return hit_overflow_screen(paint_rect_.left + mx, paint_rect_.top + my);
    };
    if (msg != 0 && msg == msg_taskbar_created_) {
        if (!revalidate_posted_) {
            revalidate_posted_ = true;
            PostMessageW(hwnd_, WM_APP_REVALIDATE, 0, 0);
        }
        return 0;
    }
    if (msg != 0 && msg == msg_shell_hook_) {
        if (wp == HSHELL_WINDOWACTIVATED || wp == 0x8004 /*HSHELL_RUDEAPPACTIVATED*/) {
            if (!revalidate_posted_) {
                revalidate_posted_ = true;
                PostMessageW(hwnd_, WM_APP_REVALIDATE, 0, 0);
            }
        }
        return 0;
    }
    switch (msg) {
    case WM_NCHITTEST: {
        // Click-through outside the interactive icon/overflow rects: clicks
        // on the taskbar or any window behind transparent/background pixels
        // always pass through untouched (never stolen by the dock).
        if (layout_.placement == core::DockPlacement::Hidden)
            return HTTRANSPARENT;
        const int sx = GET_X_LPARAM(lp);
        const int sy = GET_Y_LPARAM(lp);
        const int lx = sx - layout_.window.left;
        const int ly = sy - layout_.window.top;
        const bool over = hit_overflow_screen(sx, sy) >= 0 ||
                          core::dock_hit_test(layout_, lx, ly) >= 0;
        return over ? HTCLIENT : HTTRANSPARENT;
    }
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd_, &ps);
        EndPaint(hwnd_, &ps);
        return 0;
    }
    case WM_TIMER:
        if (wp == kTimerAnim) {
            animate();
            return 0;
        }
        if (wp == kTimerWatch) {
            watch_tick();
            return 0;
        }
        if (wp == kTimerOverflowDismiss) {
            dismiss_tick();
            return 0;
        }
        if (wp == kTimerDesktopConfirm) {
            KillTimer(hwnd_, kTimerDesktopConfirm);
            revalidate();
            return 0;
        }
        break;
    case WM_WINDOWPOSCHANGING: {
        auto* wpos = reinterpret_cast<WINDOWPOS*>(lp);
        // Floating desktop layer: always pin to the bottom of the normal band
        // (Windows keeps it directly above the desktop shell) unless Show
        // Desktop promoted it into the topmost band. This is the standard
        // desktop-widget layer: normal apps naturally occlude it and the shell
        // reordering windows never moves it behind the desktop.
        if (wpos && layout_.placement == core::DockPlacement::Floating && !floating_topmost_ &&
            wpos->hwndInsertAfter != HWND_NOTOPMOST && wpos->hwndInsertAfter != HWND_TOPMOST) {
            wpos->hwndInsertAfter = HWND_BOTTOM;
            wpos->flags &= ~SWP_NOZORDER;
        }
        return 0;
    }
    case WM_APP_REVALIDATE: {
        revalidate_posted_ = false;
        // External focus change: close an open overflow / cancel a drag and
        // reset hover magnification (re-arms only on the next real mouse move).
        const bool had_hover = hover_slot_ >= 0 || hover_overflow_ >= 0 || hover_t_ > 0.0;
        if (dragging_ || press_slot_ >= 0 || press_overflow_ >= 0) {
            cancel_interaction(true);
        } else if (overflow_open_) {
            close_overflow();
        } else {
            reset_hover();
        }
        revalidate();
        ensure_window_layer();
        if (had_hover && hwnd_ && shown_)
            paint();
        return 0;
    }
    case WM_CLOSE:
        request_exit();
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd_, kTimerWatch);
        KillTimer(hwnd_, kTimerAnim);
        KillTimer(hwnd_, kTimerOverflowDismiss);
        KillTimer(hwnd_, kTimerDesktopConfirm);
        if (fg_hook_) {
            UnhookWinEvent(fg_hook_);
            fg_hook_ = nullptr;
        }
        if (minimize_hook_) {
            UnhookWinEvent(minimize_hook_);
            minimize_hook_ = nullptr;
        }
        if (zorder_hook_) {
            UnhookWinEvent(zorder_hook_);
            zorder_hook_ = nullptr;
        }
        if (shell_hook_registered_) {
            DeregisterShellHookWindow(hwnd_);
            shell_hook_registered_ = false;
        }
        release_surface();
        hwnd_ = nullptr;
        shown_ = false;
        if (g_dock_window == this)
            g_dock_window = nullptr;
        PostQuitMessage(0);
        return 0;
    case WM_MOUSEMOVE: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        int lx = 0, ly = 0;
        dock_local(x, y, lx, ly);
        if (dragging_) {
            const core::DockArrangement base = base_arr();
            bool changed = false;
            if (drag_region_ == 0) {
                const int target = std::max(0, core::dock_drag_target(layout_, lx));
                const bool over_folder = target >= layout_.visible_count;
                const core::DockArrangement prev =
                    over_folder ? core::dock_drop_to_folder(base, layout_, drag_from_)
                                : core::dock_drop_in_dock(base, layout_, drag_from_, target);
                if (over_folder != drag_over_folder_ || target != drag_to_ || !has_preview_) {
                    drag_over_folder_ = over_folder;
                    drag_to_ = target;
                    preview_ = prev;
                    has_preview_ = true;
                    changed = true;
                }
            } else {
                const int ov = hit_overflow(x, y);
                const int slot = core::dock_hit_test(layout_, lx, ly);
                if (ov >= 0) {
                    if (ov != drag_to_ || drag_over_folder_ || !has_preview_ ||
                        !preview_valid_overflow_) {
                        drag_to_ = ov;
                        drag_over_folder_ = false;
                        preview_ = core::dock_drop_in_overflow(base, layout_, drag_from_, ov);
                        has_preview_ = true;
                        preview_valid_overflow_ = true;
                        changed = true;
                    }
                } else if (slot == layout_.folder_slot) {
                    if (drag_over_folder_ || drag_to_ != -1 || has_preview_) {
                        drag_over_folder_ = true;
                        drag_to_ = slot;
                        has_preview_ = false;
                        preview_valid_overflow_ = false;
                        changed = true;
                    }
                } else if (slot >= 0 && slot < layout_.visible_count) {
                    if (slot != drag_to_ || drag_over_folder_ || !has_preview_ ||
                        preview_valid_overflow_) {
                        drag_to_ = slot;
                        drag_over_folder_ = false;
                        preview_ = core::dock_drop_to_dock(base, layout_, drag_from_, slot);
                        has_preview_ = true;
                        preview_valid_overflow_ = false;
                        changed = true;
                    }
                } else if (has_preview_ || drag_to_ != -1 || drag_over_folder_) {
                    drag_to_ = -1;
                    drag_over_folder_ = false;
                    has_preview_ = false;
                    preview_valid_overflow_ = false;
                    preview_ = base;
                    changed = true;
                }
            }
            (void)changed;
            // Always repaint while dragging so the floating ghost follows the
            // cursor even when the insertion target stays the same.
            paint();
            return 0;
        }
        // Start a drag once the pointer moves past the threshold.
        if ((press_slot_ >= 0 || press_overflow_ >= 0) && !dragging_) {
            const int threshold = std::max(4, MulDiv(4, layout_.sizes.dpi, 96));
            if (drag_distance(press_pt_, x, y) >= threshold) {
                if (press_overflow_ >= 0) {
                    dragging_ = true;
                    drag_region_ = 1;
                    drag_from_ = press_overflow_;
                } else if (press_slot_ >= 0 && press_slot_ < layout_.visible_count) {
                    dragging_ = true;
                    drag_region_ = 0;
                    drag_from_ = press_slot_;
                }
                if (dragging_) {
                    drag_to_ = -1;
                    drag_over_folder_ = false;
                    has_preview_ = false;
                    preview_valid_overflow_ = false;
                    preview_ = base_arr();
                    hover_slot_ = -1;
                    hover_overflow_ = -1;
                    hover_t_ = 0.0;
                    if (!overflow_open_)
                        capture(true);
                    paint();
                    return 0;
                }
            }
        }
        if (!tracking_) {
            TRACKMOUSEEVENT t{ sizeof(t), TME_LEAVE, hwnd_, 0 };
            TrackMouseEvent(&t);
            tracking_ = true;
        }
        const int ov = hit_overflow(x, y);
        if (ov != hover_overflow_) {
            hover_overflow_ = ov;
            if (ov >= 0) {
                hover_slot_ = -1;
                hover_t_ = 0.0;
            }
            paint();
        }
        if (ov < 0) {
            const int slot = core::dock_hit_test(layout_, lx, ly);
            if (slot != hover_slot_)
                set_hover(slot);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        tracking_ = false;
        if (GetCapture() != hwnd_ && !dragging_ &&
            (hover_slot_ >= 0 || hover_overflow_ >= 0)) {
            hover_overflow_ = -1;
            set_hover(-1);
        }
        return 0;
    case WM_LBUTTONDOWN: {
        ignore_rbutton_up_ = false;
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        int lx = 0, ly = 0;
        dock_local(x, y, lx, ly);
        const int slot = core::dock_hit_test(layout_, lx, ly);
        const int ov = hit_overflow(x, y);
        if (ov >= 0) {
            press_overflow_ = ov;
            press_slot_ = -1;
            press_pt_ = POINT{ x, y };
            capture(true);
            return 0;
        }
        if (overflow_open_) {
            if (slot == layout_.folder_slot) {
                press_slot_ = slot;
                press_overflow_ = -1;
                press_pt_ = POINT{ x, y };
                return 0;
            }
            close_overflow();
            cancel_interaction(false);
            return 0;
        }
        if (slot >= 0) {
            press_slot_ = slot;
            press_overflow_ = -1;
            press_pt_ = POINT{ x, y };
            capture(true);
        }
        // Outside any icon: never capture or repaint (WM_NCHITTEST already
        // made these pixels click-through/HTTRANSPARENT).
        return 0;
    }
    case WM_LBUTTONUP: {
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        int lx = 0, ly = 0;
        dock_local(x, y, lx, ly);
        const int slot = core::dock_hit_test(layout_, lx, ly);
        const int ov = hit_overflow(x, y);
        // Snapshot and clear interaction state before touching capture:
        // ReleaseCapture synchronously raises WM_CAPTURECHANGED.
        const bool was_drag = dragging_;
        const int region = drag_region_;
        const int from = drag_from_;
        const int to = drag_to_;
        const bool over_folder = drag_over_folder_;
        const bool preview = has_preview_;
        const core::DockArrangement prev = preview_;
        const int pressed_slot = press_slot_;
        const int pressed_ov = press_overflow_;
        const int preview_to = drag_to_;
        const bool preview_overflow = preview_valid_overflow_;
        dragging_ = false;
        press_slot_ = -1;
        press_overflow_ = -1;
        has_preview_ = false;
        preview_valid_overflow_ = false;
        drag_region_ = 0;
        drag_from_ = -1;
        drag_to_ = -1;
        drag_over_folder_ = false;
        if (!overflow_open_)
            capture(false);
        if (was_drag) {
            bool moved_to_dock = false;
            if (preview) {
                const core::DockArrangement cur = base_arr();
                bool differs = prev.dock_count != cur.dock_count;
                for (int i = 0; i < core::kDockItemCount && !differs; ++i) {
                    if (prev.order[static_cast<size_t>(i)] != cur.order[static_cast<size_t>(i)])
                        differs = true;
                }
                const bool no_op = region == 0 && !over_folder && from == to;
                if (differs && !no_op) {
                    if (region == 1 && !preview_overflow && !over_folder && ov < 0 &&
                        preview_to >= 0 && preview_to < layout_.visible_count)
                        moved_to_dock = true;
                    apply_arrangement(prev);
                }
            }
            if (region == 1 && (moved_to_dock || ov < 0) && overflow_open_)
                close_overflow();
            paint();
            return 0;
        }
        if (pressed_ov >= 0) {
            if (ov == pressed_ov) {
                const core::DockArrangement arr = base_arr();
                const int idx = layout_.visible_count + pressed_ov;
                if (idx >= 0 && idx < core::kDockItemCount)
                    primary_item(arr.order[static_cast<size_t>(idx)]);
                close_overflow();
            }
            return 0;
        }
        if (pressed_slot >= 0) {
            if (slot == pressed_slot) {
                if (pressed_slot == layout_.folder_slot) {
                    if (overflow_open_)
                        close_overflow();
                    else
                        open_overflow();
                } else if (pressed_slot < layout_.visible_count) {
                    const core::DockArrangement arr = base_arr();
                    primary_item(arr.order[static_cast<size_t>(pressed_slot)]);
                }
            }
            paint();
        }
        return 0;
    }
    case WM_RBUTTONDOWN: {
        ignore_rbutton_up_ = false;
        if (!overflow_open_)
            return 0;
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        int lx = 0, ly = 0;
        dock_local(x, y, lx, ly);
        const int slot = core::dock_hit_test(layout_, lx, ly);
        const int ov = hit_overflow(x, y);
        if (slot == layout_.folder_slot || ov >= 0)
            return 0;
        // Right-click outside the open overflow popup closes it.
        cancel_interaction(true);
        paint();
        ignore_rbutton_up_ = true;
        return 0;
    }
    case WM_RBUTTONUP: {
        if (ignore_rbutton_up_) {
            ignore_rbutton_up_ = false;
            return 0;
        }
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        int lx = 0, ly = 0;
        dock_local(x, y, lx, ly);
        const int ov = hit_overflow(x, y);
        const int slot = core::dock_hit_test(layout_, lx, ly);
        if (slot == layout_.folder_slot) {
            // Right-click on the folder button opens the same upward overflow
            // menu with the hidden app icons (never the item context menu).
            if (!overflow_open_)
                open_overflow();
            return 0;
        }
        if (overflow_open_) {
            if (ov >= 0) {
                show_menu(-1, ov, true);
            } else {
                cancel_interaction(true);
                paint();
            }
            return 0;
        }
        if (slot >= 0 && slot < layout_.visible_count)
            show_menu(slot, -1, false);
        return 0;
    }
    case WM_CAPTURECHANGED: {
        if (ignore_capture_change_)
            return 0;
        const bool had_hover = hover_slot_ >= 0 || hover_overflow_ >= 0 || hover_t_ > 0.0;
        if (dragging_ || press_slot_ >= 0 || press_overflow_ >= 0 || overflow_open_) {
            cancel_interaction(true);
            paint();
        } else if (had_hover) {
            reset_hover();
            paint();
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && (dragging_ || overflow_open_ || press_slot_ >= 0 ||
                                press_overflow_ >= 0)) {
            cancel_interaction(true);
            paint();
            return 0;
        }
        break;
    default:
        break;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}
