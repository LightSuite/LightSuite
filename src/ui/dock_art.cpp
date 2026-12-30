#include "dock_art.h"

#include <algorithm>
#include <cmath>

#include "icons.h"

namespace {

struct LocalRect {
    int left = 0, top = 0, right = 0, bottom = 0;
};

bool inside_round(double x, double y, const LocalRect& r, double radius)
{
    if (x < r.left || x >= r.right || y < r.top || y >= r.bottom)
        return false;
    if (radius <= 0.0)
        return true;
    const double cx = x < r.left + radius ? r.left + radius
                                          : (x >= r.right - radius ? r.right - radius : x);
    const double cy = y < r.top + radius ? r.top + radius
                                         : (y >= r.bottom - radius ? r.bottom - radius : y);
    const double dx = x - cx;
    const double dy = y - cy;
    return dx * dx + dy * dy <= radius * radius;
}

double round_coverage(int px, int py, const LocalRect& r, double radius)
{
    if (px < r.left - 1 || px > r.right || py < r.top - 1 || py > r.bottom)
        return 0.0;
    int hits = 0;
    for (int sy = 0; sy < 4; ++sy) {
        for (int sx = 0; sx < 4; ++sx) {
            const double x = px + (sx + 0.5) / 4.0;
            const double y = py + (sy + 0.5) / 4.0;
            if (inside_round(x, y, r, radius))
                ++hits;
        }
    }
    return hits / 16.0;
}

inline uint32_t pack(int a, int r, int g, int b)
{
    auto clamp8 = [](int v) { return static_cast<uint32_t>(std::max(0, std::min(255, v))); };
    return (clamp8(a) << 24) | (clamp8(r) << 16) | (clamp8(g) << 8) | clamp8(b);
}

inline void over_pixel(uint32_t& dst, uint32_t sr, uint32_t sg, uint32_t sb, uint32_t sa)
{
    if (sa == 0)
        return;
    const uint32_t inv = 255 - sa;
    const uint32_t dr = (dst >> 16) & 0xFF;
    const uint32_t dg = (dst >> 8) & 0xFF;
    const uint32_t db = dst & 0xFF;
    const uint32_t da = (dst >> 24) & 0xFF;
    const uint32_t r = sr + (dr * inv + 127) / 255;
    const uint32_t g = sg + (dg * inv + 127) / 255;
    const uint32_t b = sb + (db * inv + 127) / 255;
    const uint32_t a = sa + (da * inv + 127) / 255;
    dst = pack(static_cast<int>(a), static_cast<int>(r), static_cast<int>(g), static_cast<int>(b));
}

void blend_round(std::vector<uint32_t>& buf, int w, int h, const LocalRect& r, double radius,
                 COLORREF color, double alpha)
{
    if (r.right <= r.left || r.bottom <= r.top || alpha <= 0.0)
        return;
    const int cr = GetRValue(color), cg = GetGValue(color), cb = GetBValue(color);
    const int x0 = std::max(0, r.left), x1 = std::min(w, r.right);
    const int y0 = std::max(0, r.top), y1 = std::min(h, r.bottom);
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const double cov = round_coverage(x, y, r, radius);
            if (cov <= 0.0)
                continue;
            const double a = std::min(1.0, cov * alpha);
            const uint32_t sa = static_cast<uint32_t>(std::lround(a * 255.0));
            if (sa == 0)
                continue;
            over_pixel(buf[static_cast<size_t>(y) * w + x],
                       static_cast<uint32_t>(std::lround(cr * a)),
                       static_cast<uint32_t>(std::lround(cg * a)),
                       static_cast<uint32_t>(std::lround(cb * a)), sa);
        }
    }
}

void blend_icon(std::vector<uint32_t>& buf, int w, int h, AppIcons& icons, int resource_id,
                int left, int top, int size, bool enabled)
{
    if (resource_id <= 0 || size <= 0 || top >= h || left >= w || top + size <= 0 || left + size <= 0)
        return;
    const std::vector<uint32_t>* src = icons.pixels(resource_id, size, enabled);
    if (!src)
        return;
    for (int sy = 0; sy < size; ++sy) {
        const int dy = top + sy;
        if (dy < 0 || dy >= h)
            continue;
        const uint32_t* row = src->data() + static_cast<size_t>(sy) * size;
        uint32_t* dst_row = buf.data() + static_cast<size_t>(dy) * w;
        for (int sx = 0; sx < size; ++sx) {
            const int dx = left + sx;
            if (dx < 0 || dx >= w)
                continue;
            const uint32_t s = row[sx];
            const uint32_t a = s >> 24;
            if (a == 0)
                continue;
            over_pixel(dst_row[dx], (s >> 16) & 0xFF, (s >> 8) & 0xFF, s & 0xFF, a);
        }
    }
}

void draw_indicator_bar(std::vector<uint32_t>& buf, int w, int h, int center_x, int top, int bw,
                        int bh, COLORREF color)
{
    const LocalRect r{ center_x - bw / 2, top, center_x - bw / 2 + bw, top + bh };
    blend_round(buf, w, h, r, bh / 2.0, color, 1.0);
}

void draw_folder_button(std::vector<uint32_t>& buf, int w, int h, const LocalRect& cell,
                        const LocalRect& slot_area, bool highlighted, bool drop_target,
                        const Theme& theme)
{
    const int s = std::min(cell.right - cell.left, cell.bottom - cell.top);
    if (s <= 0)
        return;
    const double x = cell.left, y = cell.top;
    if (highlighted || drop_target) {
        const double a = drop_target ? 0.30 : 0.16;
        blend_round(buf, w, h, slot_area, std::max(4.0, s * 0.24), theme.accent, a);
        if (drop_target) {
            const LocalRect ring{ slot_area.left, slot_area.top, slot_area.right, slot_area.bottom };
            const double rad = std::max(4.0, s * 0.24);
            // 1px accent contour
            for (int py = ring.top; py < ring.bottom; ++py) {
                for (int px = ring.left; px < ring.right; ++px) {
                    if (px < 0 || py < 0 || px >= w || py >= h)
                        continue;
                    const double outer = round_coverage(px, py, ring, rad);
                    const LocalRect in{ ring.left + 1, ring.top + 1, ring.right - 1, ring.bottom - 1 };
                    const double inner = round_coverage(px, py, in, std::max(0.0, rad - 1.0));
                    const double cov = std::max(0.0, outer - inner);
                    if (cov > 0.0) {
                        const uint32_t sa = static_cast<uint32_t>(std::lround(cov * 255.0));
                        over_pixel(buf[static_cast<size_t>(py) * w + px],
                                   static_cast<uint32_t>(std::lround(GetRValue(theme.accent) * cov)),
                                   static_cast<uint32_t>(std::lround(GetGValue(theme.accent) * cov)),
                                   static_cast<uint32_t>(std::lround(GetBValue(theme.accent) * cov)), sa);
                    }
                }
            }
        }
    }
    const COLORREF body = theme.accent;
    const COLORREF tab = blend_color(theme.accent, theme.card, 0.28);
    const COLORREF sheet = blend_color(theme.accent, theme.card, 0.55);
    // Back sheet peeking out of the folder.
    blend_round(buf, w, h,
                LocalRect{ static_cast<int>(std::lround(x + 0.24 * s)), static_cast<int>(std::lround(y + 0.12 * s)),
                           static_cast<int>(std::lround(x + 0.86 * s)), static_cast<int>(std::lround(y + 0.46 * s)) },
                s * 0.10, sheet, 1.0);
    // Tab + front body.
    blend_round(buf, w, h,
                LocalRect{ static_cast<int>(std::lround(x + 0.08 * s)), static_cast<int>(std::lround(y + 0.24 * s)),
                           static_cast<int>(std::lround(x + 0.56 * s)), static_cast<int>(std::lround(y + 0.46 * s)) },
                s * 0.07, tab, 1.0);
    blend_round(buf, w, h,
                LocalRect{ static_cast<int>(std::lround(x + 0.04 * s)), static_cast<int>(std::lround(y + 0.35 * s)),
                           static_cast<int>(std::lround(x + 0.96 * s)), static_cast<int>(std::lround(y + 0.88 * s)) },
                s * 0.11, body, 1.0);
}

} // namespace

bool dock_compose(const DockPaintState& st, const Theme& theme, AppIcons& icons,
                  std::vector<uint32_t>& out_argb)
{
    const core::DockLayout& lay = st.layout;
    if (lay.placement == core::DockPlacement::Hidden)
        return false;
    const int width = core::dock_rect_w(st.paint_rect);
    const int height = core::dock_rect_h(st.paint_rect);
    if (width <= 0 || height <= 0 || width < lay.width || height < lay.height)
        return false;
    out_argb.assign(static_cast<size_t>(width) * static_cast<size_t>(height), 0u);
    const int ox = lay.window.left - st.paint_rect.left;
    const int oy = lay.window.top - st.paint_rect.top;

    // ---- dock surface (dock window coords) ----------------------------------
    // Default background = None: the layered buffer stays fully transparent
    // over the native taskbar, so only icons, running dots and hover/drag
    // highlights are visible (matching the Windows 11 taskbar). Subtle/Solid
    // add a translucent/opaque taskbar-tinted pill only when the user opts in.
    const LocalRect pill{ ox + lay.pill.left - lay.window.left, oy + lay.pill.top - lay.window.top,
                          ox + lay.pill.right - lay.window.left, oy + lay.pill.bottom - lay.window.top };
    const double radius = static_cast<double>(lay.sizes.radius);
    const int border = std::max(1, lay.sizes.border);
    const LocalRect inner{ pill.left + border, pill.top + border, pill.right - border,
                           pill.bottom - border };
    const double inner_radius = std::max(0.0, radius - border);
    const int bg_mode = std::max(0, std::min(2, st.background));
    const COLORREF fill = theme.taskbar;
    const COLORREF edge = theme.taskbar_edge;
    const double fill_alpha = bg_mode == 2 ? 1.0 : (bg_mode == 1 ? 0.34 : 0.0);
    const double edge_alpha = bg_mode == 2 ? 0.85 : (bg_mode == 1 ? 0.30 : 0.0);
    const int fr = GetRValue(fill), fg = GetGValue(fill), fb = GetBValue(fill);
    const int er = GetRValue(edge), eg = GetGValue(edge), eb = GetBValue(edge);
    if (bg_mode != 0) {
        const int x0 = std::max(0, pill.left), x1 = std::min(width, pill.right);
        const int y0 = std::max(0, pill.top), y1 = std::min(height, pill.bottom);
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                const double a = round_coverage(x, y, pill, radius);
                if (a <= 0.0)
                    continue;
                const double b = inner.right > inner.left && inner.bottom > inner.top
                                     ? round_coverage(x, y, inner, inner_radius)
                                     : 0.0;
                const double fa = fill_alpha * b;
                const double ea = edge_alpha * std::max(0.0, a - b);
                const double out_a = std::min(1.0, fa + ea);
                // Premultiplied channels: straight colour (0..255) * fractional alpha.
                const double r = fr * fa + er * ea;
                const double g = fg * fa + eg * ea;
                const double bl = fb * fa + eb * ea;
                out_argb[static_cast<size_t>(y) * width + x] =
                    pack(static_cast<int>(std::lround(out_a * 255.0)),
                         static_cast<int>(std::lround(r)), static_cast<int>(std::lround(g)),
                         static_cast<int>(std::lround(bl)));
            }
        }
    }

    // Native taskbar-style hover tile behind the hovered app icon (fades in
    // with the hover magnification; neutral tint in both themes).
    if (bg_mode == 0 && !st.dragging && st.hover_slot >= 0 &&
        st.hover_slot < lay.visible_count && st.hover_t > 0.0) {
        const core::DockRect band = core::dock_slot_band(lay, st.hover_slot);
        const LocalRect tile{ ox + band.left + 2,
                              oy + lay.pill.top - lay.window.top + 2,
                              ox + band.right - 2,
                              oy + lay.pill.bottom - lay.window.top - 2 };
        blend_round(out_argb, width, height, tile, std::max(4.0, radius * 0.8), theme.text,
                    0.10 * std::clamp(st.hover_t, 0.0, 1.0));
    }

    // ---- dock row icons -----------------------------------------------------
    const double max_scale = lay.sizes.hover_scale_pct / 100.0;
    auto slot_icon_pos = [&](int slot, double scale, int& size) {
        const core::DockRect r = core::dock_icon_rect(lay, slot, scale);
        size = core::dock_rect_w(r);
        // Quantize to 2px steps so the icon cache stays small while animating.
        size = std::max(2, (size + 1) & ~1);
        const int center_x = ox + lay.slot_x[slot] + lay.sizes.icon / 2;
        const int bottom = oy + lay.height - lay.sizes.pad_y;
        return POINT{ center_x - size / 2, bottom - size };
    };
    for (int slot = 0; slot < lay.visible_count; ++slot) {
        const DockPaintItem& item = st.items[slot];
        if (item.resource_id <= 0)
            continue;
        double scale = 1.0;
        if (slot == st.hover_slot && !st.dragging) {
            const double t = std::max(0.0, std::min(1.0, st.hover_t));
            const double eased = 1.0 - (1.0 - t) * (1.0 - t);
            scale = 1.0 + (max_scale - 1.0) * eased;
        }
        int size = 0;
        const POINT pos = slot_icon_pos(slot, scale, size);
        blend_icon(out_argb, width, height, icons, item.resource_id, pos.x, pos.y, size,
                   item.installed);
    }

    // ---- overflow folder button (folder_slot = visible_count) ---------------
    {
        const int slot = lay.folder_slot;
        int size = lay.sizes.icon;
        const POINT pos = slot_icon_pos(slot, 1.0, size);
        const LocalRect cell{ pos.x, pos.y, pos.x + size, pos.y + size };
        const int gap = lay.sizes.gap;
        const LocalRect slot_area{ ox + lay.slot_x[slot] - gap / 2 - 2,
                                   oy + lay.pill.top - lay.window.top + 3,
                                   ox + lay.slot_x[slot] + lay.sizes.icon + (gap - gap / 2) + 2,
                                   oy + lay.pill.bottom - lay.window.top - 3 };
        const bool highlighted = st.folder_open || st.hover_slot == slot;
        draw_folder_button(out_argb, width, height, cell, slot_area, highlighted,
                           st.drag_over_folder, theme);
    }

    // ---- running indicator bars (dock row) ----------------------------------
    const COLORREF accent = theme.icon_accent;
    const int ind_w = lay.sizes.indicator_w;
    const int ind_h = lay.sizes.indicator_h;
    const int ind_top =
        oy + lay.height - lay.sizes.pad_y + std::max(0, (lay.sizes.pad_y - ind_h) / 2);
    for (int slot = 0; slot < lay.visible_count; ++slot) {
        if (!st.items[slot].running)
            continue;
        const int cx = ox + lay.slot_x[slot] + lay.sizes.icon / 2;
        draw_indicator_bar(out_argb, width, height, cx, ind_top, ind_w, ind_h, accent);
    }

    // ---- drag drop target highlight -----------------------------------------
    if (st.dragging && !st.drag_over_folder && st.drag_slot >= 0 &&
        st.drag_slot < lay.visible_count) {
        const int slot = st.drag_slot;
        const int gap = lay.sizes.gap;
        const int left = ox + lay.slot_x[slot] - gap / 2 - 2;
        const int right = ox + lay.slot_x[slot] + lay.sizes.icon + gap / 2 + 2;
        blend_round(out_argb, width, height,
                    LocalRect{ left, oy + lay.pill.top - lay.window.top + 2, right,
                               oy + lay.pill.bottom - lay.window.top - 2 },
                    std::max(4.0, lay.sizes.radius * 0.8), theme.accent, 0.16);
        const int bar_w = std::max(2, lay.sizes.icon / 10);
        blend_round(out_argb, width, height,
                    LocalRect{ ox + lay.slot_x[slot] - gap / 2 - bar_w / 2 + 1,
                               oy + lay.pill.top - lay.window.top + 4,
                               ox + lay.slot_x[slot] - gap / 2 - bar_w / 2 + 1 + bar_w,
                               oy + lay.pill.bottom - lay.window.top - 4 },
                    bar_w / 2.0, theme.accent, 1.0);
    }

    // ---- overflow popup (upward slide + fade) -------------------------------
    if (st.overflow_count > 0 && st.overflow_t > 0.0 && st.overflow_count <= core::kDockItemCount) {
        const core::DockOverflowLayout ov =
            core::compute_dock_overflow(lay, st.overflow_count, st.overflow_t);
        if (ov.valid) {
            const int pw = core::dock_rect_w(ov.panel);
            const int ph = core::dock_rect_h(ov.panel);
            std::vector<uint32_t> panel(static_cast<size_t>(pw) * static_cast<size_t>(ph), 0u);
            const double panel_radius = std::max(6.0, lay.sizes.radius * 1.4);
            const LocalRect outer{ 0, 0, pw, ph };
            const LocalRect inner{ 1, 1, pw - 1, ph - 1 };
            const double panel_fill_alpha = std::clamp(theme.popup_alpha, 0, 255) / 255.0;
            const double panel_edge_alpha = 0.95;
            for (int py = 0; py < ph; ++py) {
                for (int px = 0; px < pw; ++px) {
                    const double a = round_coverage(px, py, outer, panel_radius);
                    if (a <= 0.0)
                        continue;
                    const double b = round_coverage(px, py, inner, std::max(0.0, panel_radius - 1.0));
                    const double fa = panel_fill_alpha * b;
                    const double ea = panel_edge_alpha * std::max(0.0, a - b);
                    const double out_a = std::min(1.0, fa + ea);
                    const double r = fr * fa + er * ea;
                    const double g = fg * fa + eg * ea;
                    const double bl = fb * fa + eb * ea;
                    panel[static_cast<size_t>(py) * pw + px] =
                        pack(static_cast<int>(std::lround(out_a * 255.0)), static_cast<int>(std::lround(r)),
                             static_cast<int>(std::lround(g)), static_cast<int>(std::lround(bl)));
                }
            }
            const int icon = ov.icon;
            const double popup_hover_scale = 1.12;
            for (int i = 0; i < st.overflow_count && i < ov.count; ++i) {
                const DockPaintItem& item = st.overflow_items[i];
                const core::DockRect& r = ov.item[i];
                const int cx = r.left - ov.panel.left;
                const int cy = r.top - ov.panel.top;
                const bool drag_target = st.dragging && i == st.drag_overflow_slot;
                if (i == st.hover_overflow || drag_target) {
                    blend_round(panel, pw, ph, LocalRect{ cx - 2, cy - 2, cx + icon + 2, cy + icon + 2 },
                                std::max(4.0, lay.sizes.radius * 0.8), theme.accent,
                                drag_target ? 0.28 : 0.20);
                }
                if (item.resource_id > 0) {
                    int size = icon;
                    if (i == st.hover_overflow) {
                        size = static_cast<int>(std::lround(icon * popup_hover_scale));
                        size = std::max(icon, (size + 1) & ~1);
                    }
                    const int ix = cx + (icon - size) / 2;
                    const int iy = cy + (icon - size) / 2;
                    blend_icon(panel, pw, ph, icons, item.resource_id, ix, iy, size, item.installed);
                }
                if (item.running) {
                    const int bar_top = cy + icon - std::max(2, ind_h);
                    draw_indicator_bar(panel, pw, ph, cx + icon / 2, bar_top, ind_w, ind_h, accent);
                }
            }
            // Composite the popup onto the main buffer with the fade alpha and
            // the upward slide offset.
            const int dst_x = ov.panel.left - st.paint_rect.left;
            const int dst_y = ov.panel.top - st.paint_rect.top + ov.slide_offset;
            const int fade = static_cast<int>(std::lround(std::clamp(ov.fade, 0.0, 1.0) * 255.0));
            for (int py = 0; py < ph; ++py) {
                const int dy = dst_y + py;
                if (dy < 0 || dy >= height)
                    continue;
                const uint32_t* src_row = panel.data() + static_cast<size_t>(py) * pw;
                uint32_t* dst_row = out_argb.data() + static_cast<size_t>(dy) * width;
                for (int px = 0; px < pw; ++px) {
                    const int dx = dst_x + px;
                    if (dx < 0 || dx >= width)
                        continue;
                    const uint32_t s = src_row[px];
                    const uint32_t a = ((s >> 24) & 0xFF) * static_cast<uint32_t>(fade) / 255;
                    if (a == 0)
                        continue;
                    const uint32_t sr = ((s >> 16) & 0xFF) * static_cast<uint32_t>(fade) / 255;
                    const uint32_t sg = ((s >> 8) & 0xFF) * static_cast<uint32_t>(fade) / 255;
                    const uint32_t sb = (s & 0xFF) * static_cast<uint32_t>(fade) / 255;
                    over_pixel(dst_row[dx], sr, sg, sb, a);
                }
            }
        }
    }

    // ---- floating dragged icon ghost (follows cursor over dock/popup) -------
    if (st.dragging && st.drag_ghost && st.drag_ghost_item.resource_id > 0) {
        int size = static_cast<int>(std::lround(lay.sizes.icon * 1.25));
        size = std::max(2, (size + 1) & ~1);
        int gx = st.drag_ghost_x - size / 2;
        int gy = st.drag_ghost_y - size / 2;
        gx = std::max(0, std::min(width - size, gx));
        gy = std::max(0, std::min(height - size, gy));
        blend_round(out_argb, width, height,
                    LocalRect{ gx - 3, gy - 3, gx + size + 3, gy + size + 3 },
                    std::max(4.0, lay.sizes.radius * 0.8), theme.accent, 0.18);
        blend_icon(out_argb, width, height, icons, st.drag_ghost_item.resource_id, gx, gy,
                   size, st.drag_ghost_item.installed);
    }
    return true;
}

void paint_dock_canvas(Canvas& c, const DockPaintState& st, const Theme& theme, AppIcons& icons,
                       int origin_x, int origin_y)
{
    const int w = core::dock_rect_w(st.paint_rect);
    const int h = core::dock_rect_h(st.paint_rect);
    if (w <= 0 || h <= 0)
        return;
    std::vector<uint32_t> buffer;
    if (!dock_compose(st, theme, icons, buffer))
        return;
    c.blend_premul(origin_x, origin_y, w, h, buffer.data(), w * 4);
}
