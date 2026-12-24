#include "axonix/dword_registry_adapter.hpp"

namespace axonix {

std::unique_ptr<ISettingAdapter> make_visual_fx_adapter() {
#if AXONIX_PLATFORM_WINDOWS
    SettingDescriptor desc{
        .id = L"ui.visual_effects",
        .display_name = L"Visual Effects",
        .description = L"Switches Windows visual effects to 'best performance', trading desktop polish for lower idle compositor load.",
        .requires_admin = false,
        .requires_restart = false,
    };
    return std::make_unique<DwordRegistryAdapter>(
        std::move(desc), HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VisualEffects", L"VisualFXSetting",
        /*create_if_missing=*/true);
#else
    return nullptr;
#endif
}

} // namespace axonix
