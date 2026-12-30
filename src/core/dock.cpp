#include "dock.h"

#include <algorithm>
#include <cmath>

namespace core {

namespace {

int iabs(int v) { return v < 0 ? -v : v; }

DockSizes make_sizes(int icon_metric, int dpi)
{
    DockSizes s;
    s.dpi = dpi > 0 ? dpi : 96;
    const int fallback = static_cast<int>(std::lround(24.0 * s.dpi / 96.0));
    const int metric = icon_metric > 0 ? icon_metric : fallback;
    s.icon = std::clamp(metric, 12, 64);
    s.hover_scale_pct = 130;
    // Airy Windows 11 taskbar rhythm: a 24px icon sits in a 40px pitch button
    // (16px gap, 10px outer padding, 40px hover pill); compact icons scale the
    // same proportions.
    s.gap = std::max(5, static_cast<int>(std::lround(s.icon * 0.67)));
    s.pad_x = std::max(6, static_cast<int>(std::lround(s.icon * 0.42)));
    s.pad_y = std::max(4, static_cast<int>(std::lround(s.icon * 0.33)));
    s.hover_icon = std::max(s.icon, static_cast<int>(std::lround(s.icon * s.hover_scale_pct / 100.0)));
    s.pill_h = s.icon + 2 * s.pad_y;
    s.window_h = s.hover_icon + 2 * s.pad_y;
    s.radius = std::max(4, static_cast<int>(std::lround(s.icon * 0.30)));
    s.border = std::max(1, static_cast<int>(std::lround(s.icon * 0.04)));
    s.indicator_h = std::max(2, static_cast<int>(std::lround(s.icon * 0.09)));
    s.indicator_w = std::max(5, static_cast<int>(std::lround(s.icon * 0.35)));
    return s;
}

// Dock row width for `visible` app icons plus the folder button.
int dock_row_width(const DockSizes& s, int visible)
{
    const int slots = visible + 1; // folder button always present (9 > 4)
    return slots * s.icon + (slots - 1) * s.gap + 2 * s.pad_x;
}

// Maximum uniform slots that fit in avail_w.
int slots_fitting(const DockSizes& s, int avail_w)
{
    if (avail_w < s.icon + 2 * s.pad_x)
        return 0;
    const int pitch = s.icon + s.gap;
    const int usable = avail_w - 2 * s.pad_x + s.gap;
    return pitch > 0 ? usable / pitch : 0;
}

int scaled_margin(int dpi) { return std::max(4, static_cast<int>(std::lround(8.0 * dpi / 96.0))); }

DockLayout hidden_layout(DockHideReason reason)
{
    DockLayout lay;
    lay.placement = DockPlacement::Hidden;
    lay.hide_reason = reason;
    return lay;
}

void fill_dock(DockLayout& lay)
{
    lay.slot_count = lay.visible_count + 1;
    lay.folder_slot = lay.visible_count;
    lay.width = dock_row_width(lay.sizes, lay.visible_count);
    lay.height = lay.sizes.window_h;
    for (int i = 0; i < lay.slot_count && i < kDockItemCount; ++i)
        lay.slot_x[i] = lay.sizes.pad_x + i * (lay.sizes.icon + lay.sizes.gap);
}

} // namespace

bool dock_rect_valid(const DockRect& r)
{
    return r.right > r.left && r.bottom > r.top;
}

bool dock_rect_intersects(const DockRect& a, const DockRect& b)
{
    if (!dock_rect_valid(a) || !dock_rect_valid(b))
        return false;
    return a.left < b.right && a.right > b.left && a.top < b.bottom && a.bottom > b.top;
}

bool dock_rect_contains(const DockRect& outer, const DockRect& inner)
{
    if (!dock_rect_valid(outer) || !dock_rect_valid(inner))
        return false;
    return outer.left <= inner.left && outer.top <= inner.top && outer.right >= inner.right &&
           outer.bottom >= inner.bottom;
}

bool dock_taskbar_is_visible(bool exists, bool window_visible, bool auto_hide,
                             const DockRect& tray_window, const DockRect& monitor,
                             bool shell_overlay_active)
{
    if (!exists || !dock_rect_valid(tray_window) || !dock_rect_valid(monitor))
        return false;
    // Start/Search/Quick Settings/taskbar menus/task view: the taskbar is
    // still visually present under the shell overlay even if Explorer hides
    // or restyles Shell_TrayWnd for the duration of the flyout.
    if (shell_overlay_active && dock_rect_intersects(tray_window, monitor))
        return true;
    if (!window_visible)
        return false;
    if (!dock_rect_intersects(tray_window, monitor))
        return false;
    if (!auto_hide)
        return true;
    // With ABS_AUTOHIDE the shell keeps Shell_TrayWnd "visible" while sliding
    // it off the monitor; the taskbar band must be mostly on-monitor
    // (hovered/revealed), not a thin slid-away sliver.
    const int overlap_w = std::min(tray_window.right, monitor.right) -
                          std::max(tray_window.left, monitor.left);
    const int overlap_h = std::min(tray_window.bottom, monitor.bottom) -
                          std::max(tray_window.top, monitor.top);
    return overlap_w * 2 >= dock_rect_w(tray_window) &&
           overlap_h * 2 >= dock_rect_h(tray_window);
}

bool dock_class_is_shell_overlay(const wchar_t* cls)
{
    if (!cls || !*cls)
        return false;
    std::wstring lower;
    for (const wchar_t* p = cls; *p; ++p)
        lower.push_back(*p >= L'A' && *p <= L'Z' ? static_cast<wchar_t>(*p - L'A' + L'a') : *p);
    static const wchar_t* const kExact[] = {
        L"#32768",
        L"progman",
        L"workerw",
        L"shelldll_defview",
        L"shell_traywnd",
        L"shell_secondarytraywnd",
        L"multitaskingviewframe",
        L"foregroundstaging",
        L"windows.ui.core.corewindow",
        L"applicationmanager_desktopshellwindow",
        L"startmenuexperiencehost",
        L"searchexperiencehost",
        L"searchhost",
        L"searchapp",
        L"start",
        L"searchbox",
        L"taskview",
        L"mstaskswwclass",
        L"tasklistbutton",
        L"notifyiconoverflowwindow",
        L"toplevelwindowforoverflowxamlisland",
        L"windows.ui.composition.desktopwindowcontentbridge",
        L"xamlexplorerhostislandwindow",
    };
    for (const wchar_t* exact : kExact) {
        if (lower == exact)
            return true;
    }
    return lower.find(L"xaml") != std::wstring::npos;
}

bool dock_quns_is_shell_overlay_state(int quns_state)
{
    return quns_state == kDockQunsApp;
}

bool dock_fullscreen_should_hide(bool foreground_covers_monitor, bool shell_overlay,
                                 int quns_state)
{
    // Shell UI overlays (Start/Search/taskbar/menus/desktop/Task View) are
    // never fullscreen apps; locked/screensaver sessions do not hide either.
    if (shell_overlay || quns_state == kDockQunsApp || quns_state == kDockQunsNotPresent)
        return false;
    // Exclusive Direct3D fullscreen games may report QUNS_RUNNING_D3D_FULL_SCREEN
    // even when the foreground rect probe cannot see the monitor cover.
    if (quns_state == kDockQunsRunningD3dFullScreen)
        return true;
    // Borderless/fullscreen videos and F11 windows: require the foreground
    // window to cover the entire monitor (QUNS_BUSY is heuristic).
    return foreground_covers_monitor;
}

bool dock_fullscreen_latch_holds(bool latched_window_covers, bool fresh_fullscreen,
                                 bool shell_overlay, bool desktop_active)
{
    if (fresh_fullscreen)
        return true;
    if (!latched_window_covers)
        return false;
    return shell_overlay || desktop_active;
}

bool dock_window_hides_dock(bool visible, bool iconic, bool cloaked, bool own_process,
                            bool shell_window, const DockRect& window,
                            const DockRect& monitor)
{
    if (!visible || iconic || cloaked || own_process || shell_window)
        return false;
    return dock_rect_contains(window, monitor);
}

bool dock_uses_topmost_layer(DockPlacement placement)
{
    return placement == DockPlacement::Docked;
}

DockHostAction dock_host_action(bool show_dock, bool dev_mode, bool host_running)
{
    if (dev_mode)
        return host_running ? DockHostAction::Stop : DockHostAction::None;
    if (show_dock && !host_running)
        return DockHostAction::Start;
    if (!show_dock && host_running)
        return DockHostAction::Stop;
    return DockHostAction::None;
}

std::wstring dock_host_command_line(const std::wstring& exe_path, bool dev_mode)
{
    if (exe_path.empty())
        return std::wstring();
    std::wstring cmd = L"\"" + exe_path + L"\" --dock-host";
    if (dev_mode)
        cmd += L" --dev";
    return cmd;
}

DockEnv stabilize_dock_env(const DockEnv& fresh, const DockEnv* previous)
{
    DockEnv out = fresh;
    if (!previous)
        return out;
    auto valid_rect = [](const DockRect& r) { return r.right > r.left && r.bottom > r.top; };
    // Shell overlays (Start/Search/Task View/Quick Settings/menus) and Show
    // Desktop transiently hide, restyle, reorder or fail to measure Shell_TrayWnd
    // and its centered icon group. Keep the last proven placement geometry and
    // visibility so the dock never hides, blinks or jumps to the floating
    // fallback during a shell transition; enabled/fullscreen still come from
    // fresh state so real fullscreen apps still hide the dock.
    if ((fresh.shell_overlay || fresh.desktop_active) && previous->enabled &&
        previous->taskbar_valid && valid_rect(previous->taskbar)) {
        out.monitor = previous->monitor;
        out.work = previous->work;
        out.taskbar = previous->taskbar;
        out.taskbar_edge = previous->taskbar_edge;
        out.taskbar_valid = previous->taskbar_valid;
        out.taskbar_auto_hide = previous->taskbar_auto_hide;
        out.dpi = previous->dpi;
        out.icon_metric = previous->icon_metric;
        out.widgets_measured = previous->widgets_measured;
        out.widgets_right = previous->widgets_right;
        out.center_left = previous->center_left;
        out.taskbar_visible = previous->taskbar_visible || fresh.shell_overlay;
        return out;
    }
    const bool fresh_geom = fresh.taskbar_valid && valid_rect(fresh.taskbar) &&
                            valid_rect(fresh.work) && valid_rect(fresh.monitor);
    const bool prev_geom = previous->taskbar_valid && valid_rect(previous->taskbar) &&
                           valid_rect(previous->work) && valid_rect(previous->monitor);
    if (!fresh_geom && prev_geom) {
        // Explorer/taskbar query hiccup: keep the last good slot geometry.
        out.monitor = previous->monitor;
        out.work = previous->work;
        out.taskbar = previous->taskbar;
        out.taskbar_edge = previous->taskbar_edge;
        out.taskbar_valid = previous->taskbar_valid;
        out.taskbar_auto_hide = previous->taskbar_auto_hide;
        out.dpi = previous->dpi;
        out.icon_metric = previous->icon_metric;
        out.widgets_measured = previous->widgets_measured;
        out.widgets_right = previous->widgets_right;
        out.center_left = previous->center_left;
        return out;
    }
    const bool same_taskbar =
        prev_geom && fresh_geom && fresh.taskbar_edge == previous->taskbar_edge &&
        fresh.taskbar.left == previous->taskbar.left && fresh.taskbar.top == previous->taskbar.top &&
        fresh.taskbar.right == previous->taskbar.right &&
        fresh.taskbar.bottom == previous->taskbar.bottom;
    if (same_taskbar && !fresh.widgets_measured && previous->widgets_measured) {
        // Structural measurement momentarily missing: keep the good bounds.
        out.widgets_measured = true;
        out.widgets_right = previous->widgets_right;
        out.center_left = previous->center_left;
    }
    return out;
}

DockLayout compute_dock_layout(const DockEnv& env)
{
    if (!env.enabled)
        return hidden_layout(DockHideReason::Disabled);
    if (env.fullscreen)
        return hidden_layout(DockHideReason::Fullscreen);
    if (!env.taskbar_visible)
        return hidden_layout(env.taskbar_auto_hide ? DockHideReason::AutoHideTaskbar
                                                   : DockHideReason::TaskbarNotVisible);

    const int dpi = env.dpi > 0 ? env.dpi : 96;
    const int margin = scaled_margin(dpi);
    const DockSizes sizes = make_sizes(env.icon_metric, dpi);
    const int want = std::clamp(env.dock_count, 0, kDockMaxVisible);

    auto make_candidate = [&](DockPlacement placement, int slots_fit, const DockRect& work) {
        DockLayout lay;
        lay.placement = placement;
        lay.hide_reason = DockHideReason::None;
        lay.work = work;
        lay.sizes = sizes;
        lay.fit_capacity = std::clamp(slots_fit - 1, 0, kDockMaxVisible);
        lay.visible_count = std::min(want, lay.fit_capacity);
        fill_dock(lay);
        return lay;
    };

    // 1) Docked right-aligned in the free left segment of a bottom taskbar:
    //    the right edge sits against the measured centered taskbar group minus
    //    the safe margin, so the dock uses the free space adaptively as taskbar
    //    buttons open/close. Requires the centered group to be measured and at
    //    least one app icon + folder (or the folder alone for count 0) to fit.
    if (env.dock_mode != static_cast<int>(DockMode::Floating) && env.taskbar_valid &&
        env.taskbar_edge == 0 && env.widgets_measured) {
        const int tb_h = env.taskbar.bottom - env.taskbar.top;
        const int avail_left = std::max(env.widgets_right, env.taskbar.left) + margin;
        const int avail_right = std::min(env.center_left, env.taskbar.right) - margin;
        const int avail_w = avail_right - avail_left;
        if (tb_h > 0 && avail_w > 0) {
            const int slots_fit = slots_fitting(sizes, avail_w);
            const int min_slots = want > 0 ? 2 : 1; // >= 1 icon + folder when requested
            if (slots_fit >= min_slots) {
                DockLayout lay = make_candidate(DockPlacement::Docked, slots_fit, env.work);
                const int x = std::max(avail_left, avail_right - lay.width);
                const int pill_top = env.taskbar.top + std::max(0, (tb_h - sizes.pill_h) / 2);
                const int pill_bottom = pill_top + sizes.pill_h;
                lay.pill = DockRect{ x, pill_top, x + lay.width, pill_bottom };
                lay.window = DockRect{ x, pill_bottom - sizes.window_h, x + lay.width, pill_bottom };
                return lay;
            }
        }
    }

    // 2) Floating fallback: bottom-right of the work area above the taskbar /
    //    system tray, right-aligned with the work-area margin. Keeps the full
    //    requested icon count (clamped to screen width / max 6) + folder.
    {
        const int work_w = dock_rect_w(env.work);
        const int work_h = dock_rect_h(env.work);
        const int avail_w = work_w - 2 * margin;
        const int slots_fit = slots_fitting(sizes, avail_w);
        if (slots_fit >= 1 && sizes.window_h <= std::max(0, work_h - 2 * margin)) {
            DockLayout lay = make_candidate(DockPlacement::Floating, slots_fit, env.work);
            int x = env.work.right - margin - lay.width;
            if (x < env.work.left + margin)
                x = env.work.left + margin;
            int bottom = env.work.bottom - margin;
            if (bottom - sizes.window_h < env.work.top + margin)
                bottom = env.work.top + margin + sizes.window_h;
            lay.window = DockRect{ x, bottom - sizes.window_h, x + lay.width, bottom };
            lay.pill = DockRect{ x, bottom - sizes.pill_h, x + lay.width, bottom };
            return lay;
        }
    }

    return hidden_layout(DockHideReason::NoSpace);
}

int dock_hit_test(const DockLayout& layout, int lx, int ly)
{
    if (layout.placement == DockPlacement::Hidden)
        return -1;
    if (lx < 0 || ly < 0 || lx >= layout.width || ly >= layout.height)
        return -1;
    const int icon = layout.sizes.icon;
    const int gap = layout.sizes.gap;
    for (int i = 0; i < layout.slot_count; ++i) {
        const int left = layout.slot_x[i] - gap / 2;
        const int right = layout.slot_x[i] + icon + (gap - gap / 2);
        if (lx >= left && lx < right)
            return i;
    }
    return -1;
}

DockRect dock_icon_rect(const DockLayout& layout, int slot, double scale)
{
    DockRect r{};
    if (slot < 0 || slot >= layout.slot_count || layout.placement == DockPlacement::Hidden)
        return r;
    const double max_scale = layout.sizes.hover_scale_pct / 100.0;
    if (scale < 1.0)
        scale = 1.0;
    if (scale > max_scale)
        scale = max_scale;
    const int base = layout.sizes.icon;
    const int size = std::max(base, static_cast<int>(std::lround(base * scale)));
    const int center_x = layout.slot_x[slot] + base / 2;
    const int bottom = layout.height - layout.sizes.pad_y;
    r.left = center_x - size / 2;
    r.top = bottom - size;
    r.right = r.left + size;
    r.bottom = bottom;
    return r;
}

DockRect dock_slot_band(const DockLayout& layout, int slot)
{
    DockRect r{};
    if (slot < 0 || slot >= layout.slot_count || layout.placement == DockPlacement::Hidden)
        return r;
    const int icon = layout.sizes.icon;
    const int gap = layout.sizes.gap;
    r.left = layout.slot_x[slot] - gap / 2;
    r.right = layout.slot_x[slot] + icon + (gap - gap / 2);
    r.top = 0;
    r.bottom = layout.height;
    return r;
}

DockOverflowLayout compute_dock_overflow(const DockLayout& dock, int count, double progress)
{
    DockOverflowLayout ov;
    if (dock.placement == DockPlacement::Hidden || count <= 0)
        return ov;
    count = std::min(count, kDockItemCount);
    progress = std::clamp(progress, 0.0, 1.0);
    ov.valid = true;
    ov.count = count;
    ov.cols = std::min(count, 5);
    ov.rows = (count + ov.cols - 1) / ov.cols;
    ov.icon = dock.sizes.icon;
    ov.gap = dock.sizes.gap;
    ov.pad = std::max(6, static_cast<int>(std::lround(dock.sizes.icon * 0.35)));
    const int panel_w = ov.cols * ov.icon + (ov.cols - 1) * ov.gap + 2 * ov.pad;
    const int panel_h = ov.rows * ov.icon + (ov.rows - 1) * ov.gap + 2 * ov.pad;
    const int dpi = dock.sizes.dpi > 0 ? dock.sizes.dpi : 96;
    const int margin = std::max(4, static_cast<int>(std::lround(8.0 * dpi / 96.0)));
    const int above_gap = std::max(4, static_cast<int>(std::lround(6.0 * dpi / 96.0)));

    // Anchor above the folder button, clamped on-screen inside the work area.
    const int folder_center = dock.window.left + dock.slot_x[dock.folder_slot] + dock.sizes.icon / 2;
    int left = folder_center - panel_w / 2;
    const int min_left = dock.work.left + margin;
    const int max_left = dock.work.right - margin - panel_w;
    if (max_left >= min_left)
        left = std::clamp(left, min_left, max_left);
    else
        left = min_left;
    int bottom = dock.window.top - above_gap;
    int top = bottom - panel_h;
    if (top < dock.work.top + margin)
        top = dock.work.top + margin;
    ov.panel = DockRect{ left, top, left + panel_w, top + panel_h };
    for (int i = 0; i < count; ++i) {
        const int col = i % ov.cols;
        const int row = i / ov.cols;
        const int ix = left + ov.pad + col * (ov.icon + ov.gap);
        const int iy = top + ov.pad + row * (ov.icon + ov.gap);
        ov.item[i] = DockRect{ ix, iy, ix + ov.icon, iy + ov.icon };
    }
    ov.slide_offset = static_cast<int>(std::lround((1.0 - progress) * 16.0 * dpi / 96.0));
    ov.fade = progress;
    return ov;
}

int dock_overflow_hit_test(const DockOverflowLayout& ov, int sx, int sy)
{
    if (!ov.valid)
        return -1;
    for (int i = 0; i < ov.count; ++i) {
        const DockRect& r = ov.item[i];
        if (sx >= r.left && sx < r.right && sy >= r.top + ov.slide_offset &&
            sy < r.bottom + ov.slide_offset)
            return i;
    }
    return -1;
}

DockRect dock_paint_rect(const DockLayout& dock, int overflow_count, double progress)
{
    if (dock.placement == DockPlacement::Hidden)
        return DockRect{};
    if (overflow_count <= 0 || progress <= 0.0)
        return dock.window;
    const DockOverflowLayout ov = compute_dock_overflow(dock, overflow_count, progress);
    if (!ov.valid)
        return dock.window;
    const int top = std::min(dock.window.top, ov.panel.top + ov.slide_offset);
    const int bottom = std::max(dock.window.bottom, ov.panel.bottom + ov.slide_offset);
    const int left = std::min(dock.window.left, ov.panel.left);
    const int right = std::max(dock.window.right, ov.panel.right);
    return DockRect{ left, top, right, bottom };
}

void dock_advance_animation(int elapsed_ms, bool overflow_open, bool hover_active,
                            double& hover_t, double& overflow_t, bool& changed, bool& active)
{
    changed = false;
    active = false;
    const double elapsed = elapsed_ms > 0 ? static_cast<double>(elapsed_ms) : 0.0;
    if (overflow_open && overflow_t < 1.0) {
        const double step = std::min(0.30, std::max(0.02, elapsed / 160.0));
        overflow_t = std::min(1.0, overflow_t + step);
        changed = true;
        active = true;
    }
    if (hover_active && hover_t < 1.0) {
        const double step = std::min(0.35, std::max(0.02, elapsed / 140.0));
        hover_t = std::min(1.0, hover_t + step);
        changed = true;
        if (hover_t < 1.0)
            active = true;
    }
    if (overflow_t >= 1.0)
        overflow_t = 1.0;
    if (hover_t >= 1.0)
        hover_t = 1.0;
}

bool dock_order_valid(const std::array<int, kDockItemCount>& order)
{
    bool seen[kDockItemCount] = {};
    for (int v : order) {
        if (v < 0 || v >= kDockItemCount || seen[v])
            return false;
        seen[v] = true;
    }
    return true;
}

std::array<int, kDockItemCount> dock_default_order()
{
    std::array<int, kDockItemCount> order{};
    for (int i = 0; i < kDockItemCount; ++i)
        order[static_cast<size_t>(i)] = i;
    return order;
}

std::array<int, kDockItemCount> dock_move_item(const std::array<int, kDockItemCount>& order,
                                               int from, int to)
{
    std::array<int, kDockItemCount> result = order;
    if (!dock_order_valid(order))
        result = dock_default_order();
    if (from < 0 || from >= kDockItemCount || to < 0 || to >= kDockItemCount || from == to)
        return result;
    const int item = result[static_cast<size_t>(from)];
    if (from < to) {
        for (int i = from; i < to; ++i)
            result[static_cast<size_t>(i)] = result[static_cast<size_t>(i + 1)];
    } else {
        for (int i = from; i > to; --i)
            result[static_cast<size_t>(i)] = result[static_cast<size_t>(i - 1)];
    }
    result[static_cast<size_t>(to)] = item;
    return result;
}

DockArrangement dock_arrange_validate(const std::array<int, kDockItemCount>& order, int dock_count)
{
    DockArrangement a;
    a.order = dock_order_valid(order) ? order : dock_default_order();
    a.dock_count = std::clamp(dock_count, 0, kDockMaxVisible);
    return a;
}

DockArrangement dock_default_arrangement()
{
    DockArrangement a;
    a.order = dock_default_order();
    a.dock_count = kDockDefaultDockCount;
    return a;
}

int dock_drag_target(const DockLayout& layout, int cursor_x)
{
    if (layout.placement == DockPlacement::Hidden || layout.slot_count <= 0)
        return -1;
    int best = 0;
    int best_dist = 1 << 30;
    for (int i = 0; i < layout.slot_count; ++i) {
        const int center = layout.slot_x[i] + layout.sizes.icon / 2;
        const int dist = iabs(cursor_x - center);
        if (dist < best_dist) {
            best_dist = dist;
            best = i;
        }
    }
    return best;
}

DockArrangement dock_drop_in_dock(const DockArrangement& a, const DockLayout& lay, int from_slot,
                                  int to_slot)
{
    DockArrangement result = dock_arrange_validate(a.order, a.dock_count);
    if (from_slot < 0 || from_slot >= lay.visible_count || to_slot < 0 ||
        to_slot >= lay.visible_count)
        return result;
    result.order = dock_move_item(result.order, from_slot, to_slot);
    return result;
}

DockArrangement dock_drop_to_folder(const DockArrangement& a, const DockLayout& lay, int from_slot)
{
    DockArrangement result = dock_arrange_validate(a.order, a.dock_count);
    if (from_slot < 0 || from_slot >= lay.visible_count)
        return result;
    result.order = dock_move_item(result.order, from_slot, kDockItemCount - 1);
    result.dock_count = std::max(0, result.dock_count - 1);
    return result;
}

DockArrangement dock_drop_to_dock(const DockArrangement& a, const DockLayout& lay,
                                  int from_overflow, int to_slot)
{
    DockArrangement result = dock_arrange_validate(a.order, a.dock_count);
    if (to_slot < 0 || to_slot >= lay.visible_count)
        return result;
    const int overflow_count = kDockItemCount - lay.visible_count;
    if (from_overflow < 0 || from_overflow >= overflow_count)
        return result;
    const int from_index = lay.visible_count + from_overflow;
    const int old_count = result.dock_count;
    result.order = dock_move_item(result.order, from_index, to_slot);
    if (from_index >= old_count && old_count < lay.fit_capacity)
        result.dock_count = old_count + 1;
    return result;
}

DockArrangement dock_drop_in_overflow(const DockArrangement& a, const DockLayout& lay,
                                      int from_overflow, int to_overflow)
{
    DockArrangement result = dock_arrange_validate(a.order, a.dock_count);
    const int overflow_count = kDockItemCount - lay.visible_count;
    if (from_overflow < 0 || from_overflow >= overflow_count || to_overflow < 0 ||
        to_overflow >= overflow_count)
        return result;
    const int from_index = lay.visible_count + from_overflow;
    const int to_index = lay.visible_count + to_overflow;
    const int old_count = result.dock_count;
    result.order = dock_move_item(result.order, from_index, to_index);
    const bool from_dock = from_index < old_count;
    const bool to_dock = to_index < old_count;
    if (from_dock && !to_dock)
        result.dock_count = std::max(0, old_count - 1);
    else if (!from_dock && to_dock)
        result.dock_count = std::min(kDockItemCount, old_count + 1);
    return result;
}

DockArrangement dock_toggle_folder(const DockArrangement& a, const DockLayout& lay,
                                   bool from_overflow, int index)
{
    DockArrangement result = dock_arrange_validate(a.order, a.dock_count);
    if (!from_overflow) {
        if (index < 0 || index >= lay.visible_count)
            return result;
        return dock_drop_to_folder(result, lay, index);
    }
    if (lay.visible_count <= 0)
        return result;
    const int overflow_count = kDockItemCount - lay.visible_count;
    if (index < 0 || index >= overflow_count)
        return result;
    // Free room: append at the end of the visible row; full dock: replace the
    // last visible icon (which moves to the folder).
    if (result.dock_count < lay.fit_capacity && lay.visible_count == result.dock_count) {
        const int from_index = lay.visible_count + index;
        result.order = dock_move_item(result.order, from_index, lay.visible_count);
        if (from_index >= result.dock_count)
            result.dock_count = std::min(kDockItemCount, result.dock_count + 1);
        return result;
    }
    return dock_drop_to_dock(result, lay, index, lay.visible_count - 1);
}

} // namespace core
