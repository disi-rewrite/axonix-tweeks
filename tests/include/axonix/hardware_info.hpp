#pragma once
#include <string>
#include <cstdint>

namespace axonix {

struct HardwareSummary {
    std::wstring cpu_name;
    std::wstring gpu_name;
    uint64_t total_ram_bytes = 0;
    std::wstring os_version; // e.g. "Windows 11 (Build 22631)"
    bool hags_driver_support = false; // best-effort guess; not guaranteed
};

// Queries documented Win32/WMI APIs for a hardware summary shown on the
// dashboard (spec section 10). Never fabricates values: a field that can't
// be determined is left as an empty string / zero rather than guessed.
[[nodiscard]] HardwareSummary query_hardware_summary();

} // namespace axonix
