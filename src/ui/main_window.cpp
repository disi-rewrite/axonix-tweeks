#include "axonix/main_window.hpp"
#include "axonix/theme.hpp"
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")

namespace axonix::ui {

namespace {
constexpr wchar_t kWindowClass[] = L"AxonixTweaksMainWindow";
constexpr int kSessionButtonId = 2001;
}

MainWindow::MainWindow(HINSTANCE instance, SettingsEngine& engine, SessionManager& sessions)
    : instance_(instance), engine_(engine), sessions_(sessions) {

    enable_dpi_awareness();

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES};
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &MainWindow::wnd_proc;
    wc.hInstance = instance_;
    wc.lpszClassName = kWindowClass;
    wc.hbrBackground = CreateSolidBrush(Theme::background);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(0, kWindowClass, L"Axonix Tweaks",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 820, 720,
        nullptr, nullptr, instance_, this);

    apply_dark_titlebar(hwnd_);

    dashboard_ = std::make_unique<DashboardView>(hwnd_, instance_, engine_, sessions_);
}

LRESULT CALLBACK MainWindow::wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    auto* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (msg == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    switch (msg) {
        case WM_COMMAND:
            if (self && LOWORD(wparam) == kSessionButtonId) {
                if (self->sessions_.state() == SessionState::Active) {
                    self->sessions_.end_session();
                } else {
                    // A real session start should first show the user the
                    // proposed-changes confirmation dialog (spec 7, step 2)
                    // before applying anything. That confirmation dialog is
                    // listed as a follow-up in the README's known
                    // limitations; this call path applies an empty batch
                    // (no settings) so the Start/End toggle itself is fully
                    // wired without overstating what's implemented.
                    self->sessions_.start_session({}, {});
                }
                self->dashboard_->refresh();
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wparam, lparam);
    }
}

int MainWindow::run(int show_command) {
    ShowWindow(hwnd_, show_command);
    UpdateWindow(hwnd_);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

} // namespace axonix::ui
