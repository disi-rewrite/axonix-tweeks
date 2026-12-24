#include "axonix/dword_registry_adapter.hpp"

namespace axonix {

std::unique_ptr<ISettingAdapter> make_hags_adapter() {
#if AXONIX_PLATFORM_WINDOWS
    SettingDescriptor desc{
        .id = L"graphics.hags",
        .display_name = L"Hardware-accelerated GPU Scheduling",
        .description = L"Lets the GPU manage its own memory scheduling, which can reduce frame latency on supported drivers. Requires a restart to take effect.",
        .requires_admin = true,
        .requires_restart = true,
    };
    return std::make_unique<DwordRegistryAdapter>(
        std::move(desc), HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", L"HwSchMode",
        /*create_if_missing=*/true);
#else
    return nullptr;
#endif
}

} // namespace axonix
