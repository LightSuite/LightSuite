#pragma once

#include <map>
#include <tuple>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "gfx.h"

namespace Gdiplus {
class Bitmap;
}

// Draws the embedded suite and app icons into the UI canvas. Icons are
// downscaled once from the largest embedded source frame into premultiplied
// BGRA buffers and composited pixel-exactly, so small sizes stay crisp and
// alpha edges never pick up a dark fringe. The source frame is extracted via
// GetIconInfo/GetDIBits (not Bitmap::FromHICON, which discards DIB-icon
// alpha and would paint an opaque black square) and resampled in
// premultiplied space so transparent pixels bleed no colour.
class AppIcons {
public:
    explicit AppIcons(HINSTANCE instance);
    ~AppIcons();
    AppIcons(const AppIcons&) = delete;
    AppIcons& operator=(const AppIcons&) = delete;

    // Resource ids: 101 suite icon, 201..208 apps in core::AppId order.
    static constexpr int kSuite = 101;
    static int app_resource(int app_index) { return 201 + app_index; }

    // x, y and size_px are physical client pixels.
    void draw(Canvas& canvas, int resource_id, int x, int y, int size_px, bool enabled);

    // Cached premultiplied BGRA pixels (size_px * size_px, top-down) for
    // callers that composite into their own alpha buffer (Suite Dock layered
    // window). Returns nullptr when the resource is missing or size <= 0.
    const std::vector<uint32_t>* pixels(int resource_id, int size_px, bool enabled);
    // Number of cached rendered icon bitmaps (bounded cache diagnostics/tests).
    size_t cache_size() const { return rendered_.size(); }

private:
    struct Image {
        std::vector<uint32_t> pixels; // premultiplied BGRA
    };

    Gdiplus::Bitmap* source(int resource_id);
    const Image* image(int resource_id, int size_px, bool enabled);

    HINSTANCE instance_ = nullptr;
    std::map<int, Gdiplus::Bitmap*> sources_;
    std::map<std::tuple<int, int, bool>, Image> rendered_;
};
