#include "icons.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include <objidl.h>
#include <gdiplus.h>

namespace {

constexpr int kSourceSize = 256;
constexpr float kDisabledAlpha = 0.40f;

// Builds a premultiplied (32bppPARGB) bitmap from an icon's colour DIB,
// preserving the per-pixel alpha. Bitmap::FromHICON must not be used here:
// GdipCreateBitmapFromHICON discards the alpha channel of DIB-framed icons
// (every pixel comes back opaque, with transparent areas as black), which
// paints a black square behind the glyph. Same extraction LightMusic uses
// in app_icon.cpp: GetIconInfo + GetDIBits, with the AND mask as fallback
// for icons whose colour bitmap carries no alpha at all.
Gdiplus::Bitmap* bitmap_from_icon(HICON icon)
{
    ICONINFO info{};
    if (!GetIconInfo(icon, &info))
        return nullptr;
    struct IconInfoGuard {
        ICONINFO* info;
        ~IconInfoGuard()
        {
            if (info->hbmColor)
                DeleteObject(info->hbmColor);
            if (info->hbmMask)
                DeleteObject(info->hbmMask);
        }
    } guard{ &info };

    if (!info.hbmColor)
        return nullptr;
    BITMAP bm{};
    if (GetObjectW(info.hbmColor, sizeof(bm), &bm) == 0 || bm.bmWidth <= 0 || bm.bmHeight <= 0 ||
        bm.bmBitsPixel != 32)
        return nullptr;
    const int width = bm.bmWidth;
    const int height = bm.bmHeight;

    std::vector<uint8_t> straight(static_cast<size_t>(width) * static_cast<size_t>(height) * 4, 0);
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height; // top-down rows
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    HDC dc = GetDC(nullptr);
    const int got = GetDIBits(dc, info.hbmColor, 0, static_cast<UINT>(height), straight.data(), &bmi,
                              DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    if (got != height)
        return nullptr;

    bool has_alpha = false;
    for (size_t i = 3; i < straight.size(); i += 4) {
        if (straight[i] != 0) {
            has_alpha = true;
            break;
        }
    }
    if (!has_alpha && info.hbmMask) {
        // 1bpp AND mask: bit set means transparent.
        struct MaskBitmapInfo {
            BITMAPINFOHEADER header;
            RGBQUAD colors[2];
        };
        const int stride = ((width + 31) / 32) * 4;
        std::vector<uint8_t> bits(static_cast<size_t>(stride) * static_cast<size_t>(height), 0);
        MaskBitmapInfo obi{};
        obi.header.biSize = sizeof(BITMAPINFOHEADER);
        obi.header.biWidth = width;
        obi.header.biHeight = -height;
        obi.header.biPlanes = 1;
        obi.header.biBitCount = 1;
        obi.header.biCompression = BI_RGB;
        HDC odc = GetDC(nullptr);
        const int ogot = GetDIBits(odc, info.hbmMask, 0, static_cast<UINT>(height), bits.data(),
                                   reinterpret_cast<BITMAPINFO*>(&obi), DIB_RGB_COLORS);
        ReleaseDC(nullptr, odc);
        if (ogot == height) {
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    const uint8_t byte = bits[static_cast<size_t>(y) * static_cast<size_t>(stride) + (x / 8)];
                    const bool transparent = ((byte >> (7 - (x % 8))) & 1) != 0;
                    straight[(static_cast<size_t>(y) * width + x) * 4 + 3] = transparent ? 0 : 255;
                }
            }
        }
    }

    auto* bmp = new Gdiplus::Bitmap(width, height, PixelFormat32bppPARGB);
    if (bmp->GetLastStatus() != Gdiplus::Ok) {
        delete bmp;
        return nullptr;
    }
    Gdiplus::BitmapData data{};
    const Gdiplus::Rect lock_rect(0, 0, width, height);
    if (bmp->LockBits(&lock_rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppPARGB, &data) !=
        Gdiplus::Ok) {
        delete bmp;
        return nullptr;
    }
    for (int y = 0; y < height; ++y) {
        uint8_t* dst = static_cast<uint8_t*>(data.Scan0) + static_cast<ptrdiff_t>(y) * data.Stride;
        const uint8_t* src_row = &straight[static_cast<size_t>(y) * static_cast<size_t>(width) * 4];
        for (int x = 0; x < width; ++x) {
            const uint32_t a = src_row[x * 4 + 3];
            dst[x * 4 + 0] = static_cast<uint8_t>((src_row[x * 4 + 0] * a + 127) / 255);
            dst[x * 4 + 1] = static_cast<uint8_t>((src_row[x * 4 + 1] * a + 127) / 255);
            dst[x * 4 + 2] = static_cast<uint8_t>((src_row[x * 4 + 2] * a + 127) / 255);
            dst[x * 4 + 3] = static_cast<uint8_t>(a);
        }
    }
    bmp->UnlockBits(&data);
    return bmp;
}

} // namespace

AppIcons::AppIcons(HINSTANCE instance) : instance_(instance) {}

AppIcons::~AppIcons()
{
    rendered_.clear();
    for (auto& item : sources_)
        delete item.second;
    sources_.clear();
}

Gdiplus::Bitmap* AppIcons::source(int resource_id)
{
    auto found = sources_.find(resource_id);
    if (found != sources_.end())
        return found->second;

    static const int kTrySizes[] = { kSourceSize, 128, 64, 48, 32 };
    HICON icon = nullptr;
    for (int size : kTrySizes) {
        icon = static_cast<HICON>(LoadImageW(instance_, MAKEINTRESOURCEW(resource_id), IMAGE_ICON, size, size,
                                            LR_DEFAULTCOLOR));
        if (icon)
            break;
    }
    if (!icon)
        icon = LoadIconW(instance_, MAKEINTRESOURCEW(resource_id));
    if (!icon)
        return nullptr;

    Gdiplus::Bitmap* bmp = bitmap_from_icon(icon);
    if (!bmp)
        bmp = Gdiplus::Bitmap::FromHICON(icon);
    DestroyIcon(icon);
    if (!bmp)
        return nullptr;
    sources_[resource_id] = bmp;
    return bmp;
}

const AppIcons::Image* AppIcons::image(int resource_id, int size_px, bool enabled)
{
    if (size_px <= 0)
        return nullptr;
    const auto key = std::make_tuple(resource_id, size_px, enabled);
    auto found = rendered_.find(key);
    if (found != rendered_.end())
        return &found->second;

    Gdiplus::Bitmap* src = source(resource_id);
    if (!src)
        return nullptr;

    Image result;
    result.pixels.assign(static_cast<size_t>(size_px) * size_px, 0);

    // Render into a premultiplied target so the bicubic resample interpolates
    // premultiplied channels: transparent pixels carry no colour bleed into
    // the glyph edges (no dark fringe over the card/sidebar background).
    Gdiplus::Bitmap target(size_px, size_px, PixelFormat32bppPARGB);
    if (target.GetLastStatus() != Gdiplus::Ok)
        return nullptr;
    {
        Gdiplus::Graphics graphics(&target);
        graphics.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        graphics.DrawImage(src, Gdiplus::Rect(0, 0, size_px, size_px), 0, 0, src->GetWidth(), src->GetHeight(),
                           Gdiplus::UnitPixel);
        graphics.Flush(Gdiplus::FlushIntentionSync);
    }

    Gdiplus::BitmapData data{};
    const Gdiplus::Rect lock_rect(0, 0, size_px, size_px);
    if (target.LockBits(&lock_rect, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &data) != Gdiplus::Ok)
        return nullptr;

    for (int y = 0; y < size_px; ++y) {
        const uint8_t* row = static_cast<const uint8_t*>(data.Scan0) + static_cast<ptrdiff_t>(y) * data.Stride;
        for (int x = 0; x < size_px; ++x) {
            const uint32_t pb = row[x * 4 + 0];
            const uint32_t pg = row[x * 4 + 1];
            const uint32_t pr = row[x * 4 + 2];
            uint32_t a = row[x * 4 + 3];
            uint32_t rr = pr, gg = pg, bb = pb;
            if (!enabled) {
                // Premultiplied space: scaling luminance and alpha by the same
                // factor desaturates and dims without introducing a matte.
                const uint32_t gray =
                    static_cast<uint32_t>(std::lround((0.30 * pr + 0.59 * pg + 0.11 * pb) * kDisabledAlpha));
                rr = gg = bb = gray;
                a = static_cast<uint32_t>(std::lround(a * kDisabledAlpha));
            }
            result.pixels[static_cast<size_t>(y) * size_px + x] = (a << 24) | (rr << 16) | (gg << 8) | bb;
        }
    }
    target.UnlockBits(&data);

    auto inserted = rendered_.emplace(key, std::move(result));
    return &inserted.first->second;
}

void AppIcons::draw(Canvas& canvas, int resource_id, int x, int y, int size_px, bool enabled)
{
    if (size_px <= 0)
        return;
    const Image* img = image(resource_id, size_px, enabled);
    if (!img || img->pixels.empty())
        return;
    canvas.blend_premul(x, y, size_px, size_px, img->pixels.data(), size_px * 4);
}

const std::vector<uint32_t>* AppIcons::pixels(int resource_id, int size_px, bool enabled)
{
    if (size_px <= 0)
        return nullptr;
    const Image* img = image(resource_id, size_px, enabled);
    if (!img || img->pixels.empty())
        return nullptr;
    return &img->pixels;
}
