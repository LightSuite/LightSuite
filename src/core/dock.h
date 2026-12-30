#pragma once

#include <array>
#include <cstdint>
#include <string>

// Pure Suite Dock model (no Win32): taskbar-metric icon sizing, dock/folder
// split with an overflow stack, drag-reorder arrangement and popup geometry.
// Shared by the layered dock window, the windowless render harness and tests.
namespace core {

// Item ids: 0 = LightSuite itself, 1..8 = catalog apps (AppId + 1). The
// arrangement order is a permutation of 0..kDockItemCount-1 whose first
// dock_count entries belong to the dock row and the rest to the folder.
constexpr int kDockItemCount = 9;
constexpr int kDockMaxVisible = 6; // max selectable icons + folder button (1..6)
constexpr int kDockDefaultDockCount = 5; // default: 5 icons + folder badge

struct DockRect {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

inline int dock_rect_w(const DockRect& r) { return r.right - r.left; }
inline int dock_rect_h(const DockRect& r) { return r.bottom - r.top; }

enum class DockPlacement { Hidden, Docked, Floating };
// User-selectable dock mode: Taskbar = docked right-aligned in the taskbar's
// free left slot with automatic floating fallback when space is insufficient;
// Floating = always pinned bottom-right above the taskbar/system tray.
enum class DockMode { Taskbar = 0, Floating = 1 };

enum class DockHideReason { None, Disabled, Fullscreen, AutoHideTaskbar, TaskbarNotVisible, NoSpace };

// QUERY_USER_NOTIFICATION_STATE values mirrored as plain ints so core stays
// Win32-free. Shell UI states must never be mistaken for fullscreen apps.
constexpr int kDockQunsNotPresent = 1;
constexpr int kDockQunsBusy = 2;
constexpr int kDockQunsRunningD3dFullScreen = 3;
constexpr int kDockQunsPresentationMode = 4;
constexpr int kDockQunsAcceptsNotifications = 5;
constexpr int kDockQunsQuietTime = 6;
constexpr int kDockQunsApp = 7;

// Physical-pixel environment measured from the shell (absolute screen coords).
struct DockEnv {
    DockRect monitor{};
    DockRect work{};
    DockRect taskbar{};
    int taskbar_edge = 0; // 0 bottom, 1 left, 2 top, 3 right
    bool taskbar_valid = false;
    bool taskbar_auto_hide = false;
    // widgets_right: right edge of the left widgets/weather area (or taskbar
    // left when widgets are absent). center_left: left edge of the centered
    // taskbar icons group. Both absolute physical screen x.
    bool widgets_measured = false;
    int widgets_right = 0;
    int center_left = 0;
    int dpi = 96;        // DPI of the monitor that owns the taskbar
    int icon_metric = 0; // SM_CXSMICON for that DPI (0 -> 24 * dpi / 96)
    bool fullscreen = false;
    // Root HWND of the genuine non-shell fullscreen app that triggered
    // `fullscreen` (0 when none / QUNS without a window). Used to keep the dock
    // latched hidden across transient shell-foreground blips (notifications,
    // volume/IME, Start) while the fullscreen window still covers its monitor.
    uintptr_t fullscreen_window = 0;
    // False when the taskbar is not actually visible: Shell_TrayWnd hidden or
    // off its monitor (auto-hide slid away), or covered by the foreground.
    bool taskbar_visible = true;
    int dock_mode = 0; // core::DockMode value (0 Taskbar, 1 Floating)
    bool enabled = true;
    int dock_count = kDockDefaultDockCount; // items assigned to the dock prefix
    // Shell UI (Start/Search/taskbar/Quick Settings/notification center/Task
    // View/menus/desktop) is active in the foreground or QUNS_APP is reported.
    // Shell overlays never count as fullscreen and keep the taskbar-level dock
    // present even if Explorer transiently hides/restyles Shell_TrayWnd.
    bool shell_overlay = false;
    // Show desktop / desk peek: the desktop shell is foreground or raised into
    // the topmost band (Progman/WorkerW). Keeps the dock visible and triggers a
    // one-shot z-order re-anchor instead of hide/show churn.
    bool desktop_active = false;
};

// Physical-pixel sizes derived for one layout. Icons follow the native
// taskbar icon metric (24px at 96 DPI) so the dock stays taskbar-compact.
struct DockSizes {
    int icon = 0;          // rest icon edge (taskbar icon metric)
    int hover_icon = 0;    // fully magnified icon edge (tasteful 1.3x)
    int gap = 0;           // space between slots
    int pad_x = 0;         // horizontal padding inside the pill
    int pad_y = 0;         // vertical padding inside the pill
    int pill_h = 0;        // rounded background height
    int window_h = 0;      // dock row window height (includes hover headroom)
    int radius = 0;        // pill corner radius
    int border = 1;
    int indicator_h = 0;   // running indicator bar height
    int indicator_w = 0;
    int hover_scale_pct = 130;
    int dpi = 96;
};

struct DockLayout {
    DockPlacement placement = DockPlacement::Hidden;
    DockHideReason hide_reason = DockHideReason::Disabled;
    DockSizes sizes{};
    DockRect window{}; // absolute physical screen rect of the dock row
    DockRect pill{};   // absolute physical screen rect (rounded background)
    DockRect work{};   // work area of the taskbar monitor (clamps popups)
    int width = 0;     // dock row window width
    int height = 0;    // dock row window height
    int visible_count = 0; // app icons shown in the dock row (0..kDockMaxVisible)
    int folder_slot = 0;   // dock slot index of the overflow folder button (= visible_count)
    int slot_count = 0;    // visible_count + 1 (folder button always present)
    int fit_capacity = 0;  // max icons that fit while the folder button is reserved
    int slot_x[kDockItemCount]{}; // slot left x for 0..slot_count-1 (dock-window local)
};

bool dock_rect_valid(const DockRect& r);
bool dock_rect_intersects(const DockRect& a, const DockRect& b);
bool dock_rect_contains(const DockRect& outer, const DockRect& inner);

// Whether the Windows taskbar is actually visible to the user: the shell
// window exists and is visible, its current rect intersects the monitor (for
// auto-hide, the taskbar band must be mostly on-monitor, i.e. hovered or
// revealed; a slid-away taskbar is hidden). Foreground/shell clicks never
// affect this. An active shell overlay (Start/Search/taskbar UI) keeps the
// taskbar visually present even if Shell_TrayWnd is transiently hidden or
// restyled; an auto-hidden taskbar still hides once fully off-monitor.
bool dock_taskbar_is_visible(bool exists, bool window_visible, bool auto_hide,
                             const DockRect& tray_window, const DockRect& monitor,
                             bool shell_overlay_active = false);

// True when SHQueryUserNotificationState reports QUNS_APP (Start/Search/shell
// app UI with focus); that state is never a fullscreen app.
bool dock_quns_is_shell_overlay_state(int quns_state);

// Combined fullscreen presence: shell overlays/locked/screensaver sessions
// never hide the dock; an exclusive D3D fullscreen game hides even if the
// window geometry probe misses it; any other non-shell foreground window must
// still cover the ENTIRE monitor (geometry check) to hide.
bool dock_fullscreen_should_hide(bool foreground_covers_monitor, bool shell_overlay,
                                 int quns_state);

// Fullscreen latch (pure): fresh detection always wins; otherwise a latched
// fullscreen window that still covers its monitor stays hidden across
// transient shell/desktop foreground overlays, and releases once the
// foreground is a normal app or the window no longer covers.
bool dock_fullscreen_latch_holds(bool latched_window_covers, bool fresh_fullscreen,
                                 bool shell_overlay, bool desktop_active);

// True for taskbar/Start/Search/tray/menu/desktop shell window classes whose
// foreground changes must never hide the dock.
bool dock_class_is_shell_overlay(const wchar_t* cls);

// Foreground window decision (pure): only a visible, non-iconic, non-cloaked
// foreign app window (not own process, not shell/desktop) that covers the
// ENTIRE taskbar monitor hides the dock (exclusive or borderless fullscreen
// game/video). A normal maximized window that respects the work area keeps the
// dock, and taskbar/Start/Search/tray/menu/shell overlays are ignored.
bool dock_window_hides_dock(bool visible, bool iconic, bool cloaked, bool own_process,
                            bool shell_window, const DockRect& window,
                            const DockRect& monitor);

// Z-order layer (pure): docked-in-taskbar windows sit in the taskbar's topmost
// band; floating windows are normal non-topmost desktop-layer windows placed
// just above the desktop shell so normal app windows naturally cover them.
bool dock_uses_topmost_layer(DockPlacement placement);

// Dock-host lifecycle (pure): the dock runs in its own lightweight process so
// its lifetime is independent from the hub window/tray. The hub starts it when
// enabled and stops it when disabled; DEV never spawns a helper.
enum class DockHostAction { None, Start, Stop };
DockHostAction dock_host_action(bool show_dock, bool dev_mode, bool host_running);
std::wstring dock_host_command_line(const std::wstring& exe_path, bool dev_mode);

// Stabilizes a freshly measured DockEnv against the last good one: a
// transient taskbar rect/monitor/widgets failure keeps the previous geometry
// instead of moving/hiding the dock. enabled/fullscreen/auto-hide always come
// from fresh, so returning from fullscreen re-shows reliably and settings are
// never auto-flipped here.
DockEnv stabilize_dock_env(const DockEnv& fresh, const DockEnv* previous);

// Computes the dock row placement/sizes. Deterministic and side-effect free.
DockLayout compute_dock_layout(const DockEnv& env);

// Slot (0..slot_count-1, folder at folder_slot) under dock-window-local px.
int dock_hit_test(const DockLayout& layout, int lx, int ly);

// Icon rectangle of a dock slot (dock-window local px). scale 1.0 = rest, up
// to hover_scale_pct/100 = magnified; the icon grows upward from its base.
DockRect dock_icon_rect(const DockLayout& layout, int slot, double scale);

// Hit band of a dock slot (dock-window local px, full window height).
DockRect dock_slot_band(const DockLayout& layout, int slot);

// Overflow folder popup geometry (final rects, screen px) plus the current
// slide-down offset / fade for an upward open animation (progress 0..1).
struct DockOverflowLayout {
    bool valid = false;
    int count = 0;
    int cols = 0;
    int rows = 0;
    int icon = 0;
    int gap = 0;
    int pad = 0;
    DockRect panel{};             // final panel rect (screen px)
    DockRect item[kDockItemCount]{}; // final item rects (screen px)
    int slide_offset = 0;         // downward offset while progress < 1
    double fade = 1.0;            // alpha factor 0..1
};

DockOverflowLayout compute_dock_overflow(const DockLayout& dock, int count, double progress);
// Overflow item under absolute screen px (includes the current slide offset).
int dock_overflow_hit_test(const DockOverflowLayout& ov, int sx, int sy);
// Union rect the layered window must cover to paint the dock plus the open
// overflow popup at the given animation progress (dock.window when closed).
DockRect dock_paint_rect(const DockLayout& dock, int overflow_count, double progress);

// Pure animation stepping (dock hover magnification + overflow slide/fade),
// shared by the app and the fake-clock tests. elapsed_ms may be 0/negative.
void dock_advance_animation(int elapsed_ms, bool overflow_open, bool hover_active,
                            double& hover_t, double& overflow_t, bool& changed, bool& active);

// Arrangement (full order + dock prefix length 0..9).
struct DockArrangement {
    std::array<int, kDockItemCount> order{};
    int dock_count = kDockDefaultDockCount;
};

bool dock_order_valid(const std::array<int, kDockItemCount>& order);
std::array<int, kDockItemCount> dock_default_order();
std::array<int, kDockItemCount> dock_move_item(const std::array<int, kDockItemCount>& order,
                                               int from, int to);
DockArrangement dock_arrange_validate(const std::array<int, kDockItemCount>& order, int dock_count);
DockArrangement dock_default_arrangement();

// Drag/drop and menu move operations. Slots are dock slots (0..visible_count-1
// app icons, folder_slot = visible_count). Overflow indices address the
// popup list, which maps to order[visible_count + index].
int dock_drag_target(const DockLayout& layout, int cursor_x); // 0..slot_count-1 (clamped)
DockArrangement dock_drop_in_dock(const DockArrangement& a, const DockLayout& lay, int from_slot,
                                  int to_slot);
DockArrangement dock_drop_to_folder(const DockArrangement& a, const DockLayout& lay, int from_slot);
DockArrangement dock_drop_to_dock(const DockArrangement& a, const DockLayout& lay,
                                  int from_overflow, int to_slot);
DockArrangement dock_drop_in_overflow(const DockArrangement& a, const DockLayout& lay,
                                      int from_overflow, int to_overflow);
// Accessible alternative (context menu): move a dock slot to the folder end
// (from_overflow=false) or an overflow item to the dock end (from_overflow=true).
DockArrangement dock_toggle_folder(const DockArrangement& a, const DockLayout& lay,
                                   bool from_overflow, int index);

} // namespace core
