#include "axonix/dword_registry_adapter.hpp"

namespace axonix {

std::unique_ptr<ISettingAdapter> make_game_dvr_adapter() {
#if AXONIX_PLATFORM_WINDOWS
    SettingDescriptor desc{
        .id = L"capture.game_dvr",
        .display_name = L"Background Game Recording",
        .description = L"Disables Xbox Game Bar's background recording, which can add overlay overhead during play.",
        .requires_admin = false,
        .requires_restart = false,
    };
    return std::make_unique<DwordRegistryAdapter>(
        std::move(desc), HKEY_CURRENT_USER, L"System\\GameConfigStore", L"GameDVR_Enabled",
        /*create_if_missing=*/true);
#else
    return nullptr;
#endif
}

} // namespace axonix
