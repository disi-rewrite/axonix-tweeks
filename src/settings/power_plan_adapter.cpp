#include "axonix/setting_adapter.hpp"
#include <memory>

#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include <powrprof.h>
#include <objbase.h>
#include <sstream>
#include <iomanip>
#pragma comment(lib, "powrprof.lib")
#pragma comment(lib, "ole32.lib")

namespace axonix {
namespace {

// Documented well-known scheme GUID for the built-in "High performance" plan.
constexpr GUID kHighPerformance = {
    0x8c5e7fda, 0xe8bf, 0x4a96, {0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c}};

std::wstring guid_to_wstring(const GUID& g) {
    wchar_t buf[40]{};
    StringFromGUID2(g, buf, static_cast<int>(std::size(buf)));
    return buf; // includes surrounding braces, e.g. "{8C5E7FDA-...}"
}

bool wstring_to_guid(const std::wstring& s, GUID& out) {
    return CLSIDFromString(s.c_str(), &out) == NOERROR;
}

class PowerPlanAdapter final : public ISettingAdapter {
public:
    PowerPlanAdapter()
        : desc_{
              .id = L"power.plan",
              .display_name = L"Power Plan",
              .description = L"Switches the active Windows power scheme to High performance, reducing CPU throttling during play.",
              .requires_admin = true,
              .requires_restart = false,
          } {}

    const SettingDescriptor& descriptor() const noexcept override { return desc_; }

    bool is_available() const override {
        GUID* active = nullptr;
        if (PowerGetActiveScheme(nullptr, &active) != ERROR_SUCCESS) return false;
        LocalFree(active);
        return true;
    }

    std::expected<SettingValue, ApplyError> read_current() const override {
        GUID* active = nullptr;
        if (PowerGetActiveScheme(nullptr, &active) != ERROR_SUCCESS) {
            return std::unexpected(ApplyError::ReadFailed);
        }
        std::wstring current = guid_to_wstring(*active);
        LocalFree(active);
        return SettingValue{current};
    }

    std::expected<void, ApplyError> apply(const SettingValue& value) override {
        if (!std::holds_alternative<std::wstring>(value)) return std::unexpected(ApplyError::WriteFailed);
        GUID target{};
        if (!wstring_to_guid(std::get<std::wstring>(value), target)) {
            return std::unexpected(ApplyError::WriteFailed);
        }
        if (PowerSetActiveScheme(nullptr, &target) != ERROR_SUCCESS) {
            return std::unexpected(ApplyError::PermissionDenied);
        }
        return {};
    }

    static std::wstring high_performance_id() { return guid_to_wstring(kHighPerformance); }

private:
    SettingDescriptor desc_;
};

} // namespace

std::unique_ptr<ISettingAdapter> make_power_plan_adapter() {
    return std::make_unique<PowerPlanAdapter>();
}

std::wstring high_performance_power_plan_id() {
    return PowerPlanAdapter::high_performance_id();
}

} // namespace axonix

#else // non-Windows: no-op stub so the core library still builds elsewhere for tests

namespace axonix {
std::unique_ptr<ISettingAdapter> make_power_plan_adapter() { return nullptr; }
std::wstring high_performance_power_plan_id() { return L""; }
} // namespace axonix

#endif
