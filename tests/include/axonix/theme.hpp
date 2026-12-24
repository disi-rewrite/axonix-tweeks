#pragma once
#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>

namespace axonix::ui {

// Dark neutral palette with a single restrained accent (spec section 10).
// Centralized here so every window/control draws from one source instead of
// hardcoded colors scattered across UI files.
struct Theme {
    static constexpr COLORREF background      = RGB(18, 18, 20);
    static constexpr COLORREF surface         = RGB(28, 28, 31);
    static constexpr COLORREF surface_raised  = RGB(38, 38, 42);
    static constexpr COLORREF text_primary    = RGB(235, 235, 238);
    static constexpr COLORREF text_secondary  = RGB(160, 160, 168);
    static constexpr COLORREF accent          = RGB(90, 150, 255); // restrained blue
    static constexpr COLORREF success         = RGB(90, 200, 140);
    static constexpr COLORREF warning         = RGB(230, 180, 90);
    static constexpr COLORREF danger          = RGB(220, 100, 100);
};

void apply_dark_titlebar(HWND hwnd);
void enable_dpi_awareness();

} // namespace axonix::ui
#endif
