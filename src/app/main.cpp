#include "axonix/settings_engine.hpp"
#include "axonix/session_manager.hpp"
#include "axonix/main_window.hpp"
#include "axonix/adapters.hpp"
#include "axonix/change_log.hpp"
#include "axonix/logger.hpp"
#include <windows.h>
#include <filesystem>

using namespace axonix;

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show_command) {
    auto data_dir = app_data_directory();
    Logger logger(data_dir + L"\\axonix.log");
    ChangeLog change_log(data_dir + L"\\change_log.txt");

    logger.info(L"Axonix Tweaks starting up.");

    SettingsEngine engine;
    if (auto a = make_power_plan_adapter()) engine.register_adapter(std::move(a));
    if (auto a = make_game_dvr_adapter()) engine.register_adapter(std::move(a));
    if (auto a = make_hags_adapter()) engine.register_adapter(std::move(a));
    if (auto a = make_visual_fx_adapter()) engine.register_adapter(std::move(a));
    if (auto a = make_service_adapter(L"SysMain")) engine.register_adapter(std::move(a));
    if (auto a = make_service_adapter(L"DiagTrack")) engine.register_adapter(std::move(a));

    SessionManager sessions(engine, change_log, logger);

    if (sessions.has_interrupted_session()) {
        logger.warn(L"Interrupted session detected from a prior run; recovering.");
        sessions.recover_interrupted_session();
        MessageBoxW(nullptr,
            L"Axonix Tweaks found settings left applied from an interrupted session "
            L"and restored them to their original values.",
            L"Session Recovered", MB_OK | MB_ICONINFORMATION);
    }

    ui::MainWindow window(instance, engine, sessions);
    int code = window.run(show_command);

    if (sessions.state() == SessionState::Active) {
        sessions.end_session();
    }

    logger.info(L"Axonix Tweaks shutting down cleanly.");
    return code;
}
