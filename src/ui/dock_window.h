#pragma once

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "core/catalog.h"
#include "core/dock.h"
#include "gfx.h"
#include "icons.h"
#include "platform/platform.h"
#include "theme.h"

// Dedicated Suite Dock host window: owns the layered taskbar overlay, its
// settings/arrangement, app icon state and launch actions in an independent
// process (LightSuite.exe --dock-host). The hub only starts/stops it; closing
// the hub or hiding it to the tray never affects the dock.
class DockWindow {
public:
    DockWindow(HINSTANCE instance, bool dev_mode);
    ~DockWindow();

    bool create();
    int run();
    HWND hwnd() const { return hwnd_; }

    static constexpr UINT kTimerWatch = 1;
    static constexpr UINT kTimerAnim = 2;
    static constexpr UINT kTimerOverflowDismiss = 3;
    static constexpr UINT kTimerDesktopConfirm = 4;
    static constexpr UINT WM_APP_REVALIDATE = WM_APP + 1;

private:
    static constexpr int kAppCount = static_cast<int>(core::AppId::Count);

    struct AppState {
        platform::InstalledInfo installed;
        bool window_visible = false;
        bool running = false;
    };

    static LRESULT CALLBACK wnd_proc_static(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static void CALLBACK win_event_proc(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG idObject,
                                        LONG idChild, DWORD thread, DWORD time);
    LRESULT wnd_proc(UINT msg, WPARAM wp, LPARAM lp);

    void request_exit();
    void reload_settings_if_changed(bool force);
    void refresh_items(bool runtime_only);
    void update_items();
    void revalidate(bool force = false);
    void ensure_window_layer();
    void watch_tick();
    void dismiss_tick();
    core::DockArrangement arrangement() const;
    void apply_arrangement(const core::DockArrangement& arrangement);
    void apply_dock_count(int count);
    void reset_hover();
    void primary_item(int item);
    void primary_action(int slot);
    void open_in_suite_item(int item);
    void exit_dock();
    void paint();
    void release_surface();
    void animate();
    void set_hover(int slot);
    void open_overflow();
    void close_overflow();
    void cancel_interaction(bool close_overflow);
    void capture(bool want);
    void show_menu(int slot, int overflow_index, bool from_overflow);

    HINSTANCE instance_ = nullptr;
    bool dev_mode_ = false;
    HWND hwnd_ = nullptr;
    HWINEVENTHOOK fg_hook_ = nullptr;
    HWINEVENTHOOK minimize_hook_ = nullptr;
    HWINEVENTHOOK zorder_hook_ = nullptr;
    UINT msg_shell_hook_ = 0;
    UINT msg_taskbar_created_ = 0;
    bool shell_hook_registered_ = false;
    bool revalidate_posted_ = false;
    bool floating_topmost_ = false;
    bool menu_open_ = false;
    bool fullscreen_active_ = false;
    bool hide_pending_ = false;
    ULONGLONG hide_pending_since_ = 0;
    core::DockHideReason hide_pending_reason_ = core::DockHideReason::None;
    bool placement_pending_ = false;
    core::DockPlacement placement_pending_target_ = core::DockPlacement::Hidden;
    ULONGLONG placement_pending_since_ = 0;
    bool show_pending_ = false;
    ULONGLONG show_pending_since_ = 0;
    bool fullscreen_latched_ = false;
    HWND fullscreen_hwnd_ = nullptr;
    bool show_desktop_ = false;
    ULONGLONG desktop_since_ = 0;
    AppIcons icons_;
    Theme theme_{};
    core::Settings settings_{};
    std::array<AppState, kAppCount> apps_{};
    bool exiting_ = false;

    core::DockLayout layout_{};
    core::DockRect paint_rect_{};
    bool shown_ = false;
    int hover_slot_ = -1;
    int hover_overflow_ = -1;
    double hover_t_ = 0.0;
    DWORD hover_tick_ = 0;
    bool tracking_ = false;
    bool overflow_open_ = false;
    double overflow_t_ = 0.0;
    int press_slot_ = -1;
    int press_overflow_ = -1;
    POINT press_pt_{};
    bool dragging_ = false;
    int drag_region_ = 0; // 0 = dock row, 1 = overflow popup
    int drag_from_ = -1;  // dock slot or overflow index
    int drag_to_ = -1;    // dock slot or overflow index
    bool drag_over_folder_ = false;
    bool has_preview_ = false;
    bool preview_valid_overflow_ = false;
    bool ignore_capture_change_ = false;
    bool ignore_rbutton_up_ = false;
    core::DockArrangement preview_{};
    core::DockEnv last_env_{};
    bool env_valid_ = false;
    uint64_t state_hash_ = 0;
    bool state_hash_valid_ = false;
    HDC mem_dc_ = nullptr;
    HBITMAP dib_ = nullptr;
    HGDIOBJ dib_old_ = nullptr;
    void* dib_bits_ = nullptr;
    int surface_w_ = 0;
    int surface_h_ = 0;
    int watch_ticks_ = 0;

    // Settings file change detection (mtime + size) so hub changes (show_dock,
    // dock_background) reach the helper without a polling storm.
    FILETIME settings_mtime_{};
    DWORD settings_size_ = 0;
    bool settings_stamp_valid_ = false;
};
