#pragma once

#include <cstdint>
#include <vector>

#include "core/dock.h"
#include "gfx.h"
#include "theme.h"

class AppIcons;

// Pure dock painting state: dock slots are already in visual order; the folder
// slot (layout.folder_slot) is drawn procedurally; overflow_items are in
// popup order (which maps to arrangement.order[layout.visible_count + i]).
struct DockPaintItem {
    int resource_id = 0;
    bool installed = true;
    bool running = false;
    bool window_visible = false;
};

struct DockPaintState {
    core::DockLayout layout{};
    DockPaintItem items[core::kDockItemCount]{};
    DockPaintItem overflow_items[core::kDockItemCount]{};
    int overflow_count = 0;
    double overflow_t = 0.0; // 0 closed .. 1 fully open (upward slide + fade)
    int hover_slot = -1;     // dock slot (including folder_slot) or -1
    int hover_overflow = -1; // overflow item index or -1
    double hover_t = 0.0;    // 0..1 toward hover magnification
    bool dragging = false;
    int drag_slot = -1;      // target dock slot while dragging in the dock row
    int drag_overflow_slot = -1; // target overflow index while dragging in popup
    bool drag_over_folder = false;
    bool drag_ghost = false; // floating dragged icon preview at the cursor
    DockPaintItem drag_ghost_item{};
    int drag_ghost_x = 0; // paint-local cursor center x
    int drag_ghost_y = 0; // paint-local cursor center y
    bool folder_open = false;
    int background = 0; // 0 = none/transparent over taskbar, 1 = subtle, 2 = solid
    core::DockRect paint_rect{}; // expanded layered window rect (screen px)
};

// Renders the dock (and the open overflow popup, if any) into a premultiplied
// ARGB buffer (0xAARRGGBB: alpha, red, green, blue; top-down rows) covering
// paint_rect. Pixels outside the pill/icons/popup stay transparent, which
// gives per-pixel click-through on the layered window. Returns false when the
// layout is hidden or the rect is empty/mismatched.
bool dock_compose(const DockPaintState& st, const Theme& theme, AppIcons& icons,
                  std::vector<uint32_t>& out_argb);

// Windowless harness helper: composes and blends the dock image onto a Canvas
// at (origin_x, origin_y); the existing background shows around the rounded
// pill and through the fading overflow popup.
void paint_dock_canvas(Canvas& c, const DockPaintState& st, const Theme& theme, AppIcons& icons,
                       int origin_x, int origin_y);
