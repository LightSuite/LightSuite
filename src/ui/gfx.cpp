#include "gfx.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace {

inline uint32_t pixel_value(COLORREF color)
{
    return (static_cast<uint32_t>(GetRValue(color)) << 16) |
           (static_cast<uint32_t>(GetGValue(color)) << 8) |
           static_cast<uint32_t>(GetBValue(color));
}

/* Per-radius corner coverage LUT (0..16 per pixel, indexed by pixel offset
   from the corner center in [-radius, radius)^2), ported from LightMusic.
   Radii above 64 fall back to direct supersampling. */
const std::vector<uint8_t>* corner_cover_lut(int radius)
{
    if (radius <= 0 || radius > 64)
        return nullptr;
    thread_local std::unordered_map<int, std::vector<uint8_t>> cache;
    auto it = cache.find(radius);
    if (it != cache.end())
        return &it->second;
    const int n = 2 * radius;
    const double r2 = static_cast<double>(radius) * static_cast<double>(radius);
    std::vector<uint8_t> lut(static_cast<size_t>(n) * static_cast<size_t>(n), 0);
    for (int oy = -radius; oy < radius; ++oy) {
        for (int ox = -radius; ox < radius; ++ox) {
            int cover = 0;
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 4; ++j) {
                    const double dx = ox + (i + 0.5) / 4.0;
                    const double dy = oy + (j + 0.5) / 4.0;
                    if (dx * dx + dy * dy <= r2)
                        ++cover;
                }
            }
            lut[static_cast<size_t>(oy + radius) * static_cast<size_t>(n) +
                static_cast<size_t>(ox + radius)] = static_cast<uint8_t>(cover);
        }
    }
    auto inserted = cache.emplace(radius, std::move(lut));
    return &inserted.first->second;
}

inline int corner_cover(const std::vector<uint8_t>* lut, int radius, int ox, int oy)
{
    if (lut && ox >= -radius && ox < radius && oy >= -radius && oy < radius) {
        const int n = 2 * radius;
        return (*lut)[static_cast<size_t>(oy + radius) * static_cast<size_t>(n) +
                      static_cast<size_t>(ox + radius)];
    }
    const double r2 = static_cast<double>(radius) * static_cast<double>(radius);
    int cover = 0;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            const double dx = ox + (i + 0.5) / 4.0;
            const double dy = oy + (j + 0.5) / 4.0;
            if (dx * dx + dy * dy <= r2)
                ++cover;
        }
    }
    return cover;
}

void release_gdi(HDC& dc, HBITMAP& bitmap, HGDIOBJ& old_bitmap, uint32_t*& pixels,
                 IDWriteBitmapRenderTarget*& target)
{
    if (target) {
        text_release_render_target(target);
        target = nullptr;
    }
    if (dc) {
        if (old_bitmap)
            SelectObject(dc, old_bitmap);
        if (bitmap)
            DeleteObject(bitmap);
        DeleteDC(dc);
    }
    dc = nullptr;
    bitmap = nullptr;
    old_bitmap = nullptr;
    pixels = nullptr;
}

// Owns one GDI DIB surface and its DirectWrite render target. The thread-local
// cache keeps the common case alive across begin/end calls of the same size.
struct Surface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ old_bitmap = nullptr;
    uint32_t* pixels = nullptr;
    IDWriteBitmapRenderTarget* target = nullptr;
    int width = 0;
    int height = 0;

    void release()
    {
        release_gdi(dc, bitmap, old_bitmap, pixels, target);
        width = 0;
        height = 0;
    }

    bool create(HDC reference, int w, int h)
    {
        release();

        HDC new_dc = CreateCompatibleDC(reference);
        if (!new_dc)
            return false;

        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        HBITMAP new_bitmap = CreateDIBSection(reference, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!new_bitmap) {
            DeleteDC(new_dc);
            return false;
        }

        dc = new_dc;
        bitmap = new_bitmap;
        pixels = static_cast<uint32_t*>(bits);
        old_bitmap = SelectObject(dc, bitmap);
        target = text_create_render_target(dc, w, h);
        width = w;
        height = h;
        return true;
    }

    bool prepare(HDC reference, int w, int h)
    {
        // Grow-only surface: small dirty-rect repaints reuse the existing DIB
        // and DirectWrite render target instead of recreating them each paint.
        if (dc && width >= w && height >= h) {
            if (!target && pixels)
                target = text_create_render_target(dc, width, height);
            return true;
        }
        return create(reference, std::max(w, width), std::max(h, height));
    }
};

struct ThreadSurfaceCache {
    Surface surface;
    bool in_use = false;

    ~ThreadSurfaceCache() { surface.release(); }
};

ThreadSurfaceCache& thread_cache()
{
    thread_local ThreadSurfaceCache cache;
    return cache;
}

} // namespace

Canvas::~Canvas()
{
    cleanup();
}

void Canvas::release_thread_cache()
{
    ThreadSurfaceCache& cache = thread_cache();
    if (!cache.in_use)
        cache.surface.release();
}

void Canvas::cleanup()
{
    if (using_cache_) {
        thread_cache().in_use = false;
        using_cache_ = false;
    }
    if (owns_surface_) {
        release_gdi(dc_, bitmap_, old_bitmap_, pixels_, text_target_);
        owns_surface_ = false;
    }
    target_ = nullptr;
    dc_ = nullptr;
    bitmap_ = nullptr;
    old_bitmap_ = nullptr;
    pixels_ = nullptr;
    text_target_ = nullptr;
    w_ = 0;
    h_ = 0;
    stride_ = 0;
    ox_ = 0;
    oy_ = 0;
    sx_ = 0;
    sy_ = 0;
}

bool Canvas::begin(HDC target, int width, int height, COLORREF background, int dpi,
                   int origin_x, int origin_y)
{
    if (width <= 0 || height <= 0)
        return false;

    cleanup();
    target_ = target;
    w_ = width;
    h_ = height;
    ox_ = origin_x;
    oy_ = origin_y;
    sx_ = 0;
    sy_ = 0;
    dpi_ = dpi > 0 ? dpi : 96;

    ThreadSurfaceCache& cache = thread_cache();
    if (!cache.in_use) {
        cache.in_use = true;
        using_cache_ = true;
        if (!cache.surface.prepare(target, width, height)) {
            cleanup();
            return false;
        }
        dc_ = cache.surface.dc;
        bitmap_ = cache.surface.bitmap;
        old_bitmap_ = cache.surface.old_bitmap;
        pixels_ = cache.surface.pixels;
        text_target_ = cache.surface.target;
        stride_ = cache.surface.width;
    } else {
        // Nested begin on the same thread: keep a private surface so the
        // outer Canvas's cached surface is not overwritten.
        Surface surface;
        if (!surface.prepare(target, width, height)) {
            cleanup();
            return false;
        }
        dc_ = surface.dc;
        bitmap_ = surface.bitmap;
        old_bitmap_ = surface.old_bitmap;
        pixels_ = surface.pixels;
        text_target_ = surface.target;
        stride_ = surface.width;
        surface.dc = nullptr;
        surface.bitmap = nullptr;
        surface.old_bitmap = nullptr;
        surface.pixels = nullptr;
        surface.target = nullptr;
        owns_surface_ = true;
    }

    const uint32_t value = pixel_value(background);
    for (int y = 0; y < height; ++y)
        std::fill_n(pixels_ + static_cast<size_t>(y) * static_cast<size_t>(stride_),
                    static_cast<size_t>(width), value);
    return true;
}

void Canvas::end(int x, int y)
{
    if (!dc_) {
        cleanup();
        return;
    }
    // One flush before the final blit; pixel writes need no flush between
    // Canvas calls (see fill_rect).
    GdiFlush();
    BitBlt(target_, x, y, w_, h_, dc_, 0, 0, SRCCOPY);
    // Flush after the blit so the cached surface is fully consumed before
    // a later begin() reuses it.
    GdiFlush();
    cleanup();
}

void Canvas::discard()
{
    cleanup();
}

void Canvas::fill_rect(int l, int t, int r, int b, COLORREF color)
{
    l -= ox_ + sx_;
    t -= oy_ + sy_;
    r -= ox_ + sx_;
    b -= oy_ + sy_;
    l = std::max(l, 0);
    t = std::max(t, 0);
    r = std::min(r, w_);
    b = std::min(b, h_);
    if (r <= l || b <= t || !pixels_)
        return;

    // Pure pixel writes: no GdiFlush needed between Canvas calls (GDI
    // ordering handles interleaved BitBlt/DrawIconEx in paint order).
    const uint32_t value = pixel_value(color);
    const size_t span = static_cast<size_t>(r - l);
    for (int y = t; y < b; ++y) {
        uint32_t* row = pixels_ + static_cast<size_t>(y) * static_cast<size_t>(stride_);
        std::fill_n(row + l, span, value);
    }
}

void Canvas::round_fill(int l, int t, int r, int b, int radius, COLORREF color)
{
    l -= ox_ + sx_;
    t -= oy_ + sy_;
    r -= ox_ + sx_;
    b -= oy_ + sy_;
    if (r <= l || b <= t || !pixels_)
        return;
    if (radius < 0)
        radius = 0;
    radius = std::min(radius, std::min((r - l) / 2, (b - t) / 2));
    if (radius == 0) {
        // l/t/r/b are already origin-relative; fill_rect subtracts again.
        fill_rect(l + ox_ + sx_, t + oy_ + sy_, r + ox_ + sx_, b + oy_ + sy_, color);
        return;
    }

    const int cr = GetRValue(color);
    const int cg = GetGValue(color);
    const int cb = GetBValue(color);

    const int y0 = std::max(t, 0);
    const int y1 = std::min(b, h_);
    const int x0 = std::max(l, 0);
    const int x1 = std::min(r, w_);
    if (x1 <= x0 || y1 <= y0)
        return; // fully off-canvas: spans below would underflow

    const uint32_t value = (static_cast<uint32_t>(cr) << 16) |
                           (static_cast<uint32_t>(cg) << 8) | static_cast<uint32_t>(cb);
    const std::vector<uint8_t>* lut = corner_cover_lut(radius);
    const int left_cx = l + radius;
    const int right_cx = r - radius;
    const int top_cy = t + radius;
    const int bottom_cy = b - radius;

    // Span-based fill: only corner squares need per-pixel coverage (LUT);
    // middle rows and middle spans are solid fills.
    auto corner_pixel = [&](uint32_t* row, int x, int y, int cx, int cy) {
        const int cover = corner_cover(lut, radius, x - cx, y - cy);
        uint32_t& px = row[x];
        if (cover == 16) {
            px = value;
            return;
        }
        if (cover == 0)
            return;
        const uint32_t old = px;
        const int nr = (cr * cover + static_cast<int>((old >> 16) & 255) * (16 - cover)) / 16;
        const int ng = (cg * cover + static_cast<int>((old >> 8) & 255) * (16 - cover)) / 16;
        const int nb = (cb * cover + static_cast<int>(old & 255) * (16 - cover)) / 16;
        px = (static_cast<uint32_t>(nr) << 16) | (static_cast<uint32_t>(ng) << 8) |
             static_cast<uint32_t>(nb);
    };

    for (int y = y0; y < y1; ++y) {
        uint32_t* row = pixels_ + static_cast<size_t>(y) * static_cast<size_t>(stride_);
        const bool top = y < top_cy;
        const bool bottom = y >= bottom_cy;
        if (!top && !bottom) {
            std::fill_n(row + x0, static_cast<size_t>(x1 - x0), value);
            continue;
        }
        const int cy = top ? top_cy : bottom_cy;
        const int mid_l = std::max(x0, left_cx);
        const int mid_r = std::min(x1, right_cx);
        if (mid_r > mid_l)
            std::fill_n(row + mid_l, static_cast<size_t>(mid_r - mid_l), value);
        for (int x = x0; x < std::min(x1, left_cx); ++x)
            corner_pixel(row, x, y, left_cx, cy);
        for (int x = std::max(x0, right_cx); x < x1; ++x)
            corner_pixel(row, x, y, right_cx, cy);
    }
}

void Canvas::boxed(int l, int t, int r, int b, int radius, COLORREF fill, COLORREF edge)
{
    ring(l, t, r, b, radius, 1, edge, fill);
}

void Canvas::fill_circle(int cx, int cy, int radius, COLORREF color)
{
    if (radius <= 0)
        return;
    round_fill(cx - radius, cy - radius, cx + radius, cy + radius, radius, color);
}

void Canvas::ring(int l, int t, int r, int b, int radius, int thickness, COLORREF edge,
                  COLORREF fill)
{
    if (r <= l || b <= t)
        return;
    if (thickness < 1)
        thickness = 1;
    round_fill(l, t, r, b, radius, edge);
    const int inner_radius = radius > thickness ? radius - thickness : 0;
    round_fill(l + thickness, t + thickness, r - thickness, b - thickness, inner_radius, fill);
}

void Canvas::text(const UiFont& font, const std::wstring& value, RECT rect, UINT format,
                  COLORREF color)
{
    if (!dc_ || !pixels_ || !text_target_)
        return;
    const int cx0 = ox_ + sx_;
    const int cy0 = oy_ + sy_;
    if (rect.right <= cx0 || rect.left >= cx0 + w_ || rect.bottom <= cy0 ||
        rect.top >= cy0 + h_)
        return;
    rect.left -= cx0;
    rect.top -= cy0;
    rect.right -= cx0;
    rect.bottom -= cy0;
    text_draw(text_target_, dc_, w_, h_, pixels_, stride_, font, value, rect,
              format | DT_VCENTER | DT_SINGLELINE, color);
}

void Canvas::blend_premul(int l, int t, int w, int h, const uint32_t* bgra_premul, int src_stride_bytes)
{
    if (!pixels_ || !bgra_premul || w <= 0 || h <= 0)
        return;
    l -= ox_ + sx_;
    t -= oy_ + sy_;
    const int y0 = std::max(0, -t);
    const int y1 = std::min(h, h_ - t);
    const int x0 = std::max(0, -l);
    const int x1 = std::min(w, w_ - l);
    if (x1 <= x0 || y1 <= y0)
        return;

    // Flush so prior GDI/DirectWrite output in the DIB is ordered before
    // these pixel writes blend over it.
    GdiFlush();
    const int src_stride = src_stride_bytes / 4;
    for (int y = y0; y < y1; ++y) {
        const uint32_t* src_row = bgra_premul + static_cast<size_t>(y) * src_stride;
        uint32_t* dst_row = pixels_ + static_cast<size_t>(t + y) * stride_ + (l + x0);
        for (int x = x0; x < x1; ++x) {
            const uint32_t s = src_row[x];
            const uint32_t a = s >> 24;
            if (a == 0)
                continue;
            if (a == 255) {
                dst_row[x - x0] = (s & 0x00FFFFFFu) | 0xFF000000u;
                continue;
            }
            const uint32_t d = dst_row[x - x0];
            const uint32_t inv = 255 - a;
            const uint32_t sr = (s >> 16) & 0xFF, sg = (s >> 8) & 0xFF, sb = s & 0xFF;
            const uint32_t dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;
            const uint32_t r = sr + (dr * inv + 127) / 255;
            const uint32_t g = sg + (dg * inv + 127) / 255;
            const uint32_t b = sb + (db * inv + 127) / 255;
            dst_row[x - x0] = 0xFF000000u | (std::min(r, 255u) << 16) | (std::min(g, 255u) << 8) |
                              std::min(b, 255u);
        }
    }
}

SIZE Canvas::text_size(const UiFont& font, const std::wstring& value)
{
    return text_measure(font, value);
}
