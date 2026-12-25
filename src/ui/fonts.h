#pragma once

#include "text.h"

// Font set for the LightSuite window, scaled from logical pixels at the
// current DPI. Built once per DPI change.
struct SuiteFonts {
    UiFont page_title;   // 22 display semibold
    UiFont hero_title;   // 16 display semibold
    UiFont app_title;    // 24 display semibold
    UiFont brand;        // 14 display semibold
    UiFont card_title;   // 13 text semibold
    UiFont body;         // 12 text regular
    UiFont body_strong;  // 12 text semibold
    UiFont small;        // 11 text regular
    UiFont small_strong; // 11 text semibold
    UiFont button;       // 12 text semibold
    UiFont label;        // 10 text semibold
    UiFont metric;       // 22 display semibold
    UiFont icons;        // 15 icon font
    UiFont icons_small;  // 11 icon font
    UiFont icons_large;  // 20 icon font
};

inline SuiteFonts make_suite_fonts(int dpi)
{
    const wchar_t* display = L"Segoe UI Variable Display";
    const wchar_t* text = L"Segoe UI Variable Text";
    SuiteFonts f;
    f.page_title = make_ui_font(22, 600, display, dpi);
    f.hero_title = make_ui_font(16, 600, display, dpi);
    f.app_title = make_ui_font(24, 600, display, dpi);
    f.brand = make_ui_font(14, 600, display, dpi);
    f.card_title = make_ui_font(13, 600, text, dpi);
    f.body = make_ui_font(12, 400, text, dpi);
    f.body_strong = make_ui_font(12, 600, text, dpi);
    f.small = make_ui_font(11, 400, text, dpi);
    f.small_strong = make_ui_font(11, 600, text, dpi);
    f.button = make_ui_font(12, 600, text, dpi);
    f.label = make_ui_font(10, 600, text, dpi);
    f.metric = make_ui_font(22, 600, display, dpi);
    f.icons = make_icon_font(15, dpi);
    f.icons_small = make_icon_font(11, dpi);
    f.icons_large = make_icon_font(20, dpi);
    return f;
}
