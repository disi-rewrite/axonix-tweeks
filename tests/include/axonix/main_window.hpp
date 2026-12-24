#pragma once
#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include "axonix/settings_engine.hpp"
#include "axonix/session_manager.hpp"
#include "axonix/dashboard_view.hpp"
#include <memory>

namespace axonix::ui {

class MainWindow {
public:
    MainWindow(HINSTANCE instance, SettingsEngine& engine, SessionManager& sessions);
    int run(int show_command);

private:
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    HINSTANCE instance_;
    HWND hwnd_ = nullptr;
    SettingsEngine& engine_;
    SessionManager& sessions_;
    std::unique_ptr<DashboardView> dashboard_;
};

} // namespace axonix::ui
#endif
