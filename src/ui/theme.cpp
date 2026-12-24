#include "axonix/theme.hpp"
#if AXONIX_PLATFORM_WINDOWS
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

namespace axonix::ui {

void apply_dark_titlebar(HWND hwnd) {
    BOOL dark = TRUE;
    // DWMWA_USE_IMMERSIVE_DARK_MODE = 20 on Windows 11 / recent Win10.
    // Documented but version-gated; failure is silently ignored (older OS
    // just keeps the default titlebar — a cosmetic, non-fatal fallback).
    DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
}

void enable_dpi_awareness() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

} // namespace axonix::ui
#endif
