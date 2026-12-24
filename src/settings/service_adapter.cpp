#include "axonix/setting_adapter.hpp"
#include <memory>
#include <array>
#include <algorithm>

#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>

namespace axonix {
namespace {

// Services the user can choose to disable. Deliberately an explicit
// allowlist (spec 6/14: "no hardcoded... silent reach", "user-reviewed"):
// we never let this adapter touch an arbitrary service name supplied at
// runtime, only one of these vetted, non-security-relevant services.
constexpr std::array<std::wstring_view, 2> kAllowedServices = {
    L"SysMain",   // Superfetch: prefetches app data into RAM; optional
    L"DiagTrack", // Connected User Experiences and Telemetry
};

bool is_allowed(std::wstring_view name) {
    return std::find(kAllowedServices.begin(), kAllowedServices.end(), name) != kAllowedServices.end();
}

class ServiceAdapter final : public ISettingAdapter {
public:
    explicit ServiceAdapter(std::wstring service_name)
        : service_name_(std::move(service_name)),
          desc_{
              .id = L"service." + service_name_,
              .display_name = service_name_,
              .description = L"Enables or disables the " + service_name_ + L" Windows service.",
              .requires_admin = true,
              .requires_restart = false,
          } {}

    const SettingDescriptor& descriptor() const noexcept override { return desc_; }

    bool is_available() const override {
        if (!is_allowed(service_name_)) return false;
        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm) return false;
        SC_HANDLE svc = OpenServiceW(scm, service_name_.c_str(), SERVICE_QUERY_CONFIG);
        bool ok = svc != nullptr;
        if (svc) CloseServiceHandle(svc);
        CloseServiceHandle(scm);
        return ok;
    }

    std::expected<SettingValue, ApplyError> read_current() const override {
        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm) return std::unexpected(ApplyError::ReadFailed);
        SC_HANDLE svc = OpenServiceW(scm, service_name_.c_str(), SERVICE_QUERY_CONFIG);
        if (!svc) { CloseServiceHandle(scm); return std::unexpected(ApplyError::ReadFailed); }

        DWORD bytes_needed = 0;
        QueryServiceConfigW(svc, nullptr, 0, &bytes_needed);
        std::vector<BYTE> buf(bytes_needed);
        auto* cfg = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buf.data());
        bool ok = QueryServiceConfigW(svc, cfg, bytes_needed, &bytes_needed);
        DWORD start_type = ok ? cfg->dwStartType : SERVICE_DEMAND_START;

        CloseServiceHandle(svc);
        CloseServiceHandle(scm);
        if (!ok) return std::unexpected(ApplyError::ReadFailed);
        return SettingValue{static_cast<int64_t>(start_type)};
    }

    std::expected<void, ApplyError> apply(const SettingValue& value) override {
        if (!std::holds_alternative<int64_t>(value)) return std::unexpected(ApplyError::WriteFailed);
        DWORD start_type = static_cast<DWORD>(std::get<int64_t>(value));

        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm) return std::unexpected(ApplyError::PermissionDenied);
        SC_HANDLE svc = OpenServiceW(scm, service_name_.c_str(), SERVICE_CHANGE_CONFIG | SERVICE_STOP | SERVICE_QUERY_STATUS);
        if (!svc) { CloseServiceHandle(scm); return std::unexpected(ApplyError::PermissionDenied); }

        bool ok = ChangeServiceConfigW(svc, SERVICE_NO_CHANGE, start_type, SERVICE_NO_CHANGE,
                                        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);

        if (ok && start_type == SERVICE_DISABLED) {
            SERVICE_STATUS status{};
            ControlService(svc, SERVICE_CONTROL_STOP, &status); // best-effort; ignore result
        }

        CloseServiceHandle(svc);
        CloseServiceHandle(scm);
        return ok ? std::expected<void, ApplyError>{} : std::unexpected(ApplyError::WriteFailed);
    }

private:
    std::wstring service_name_;
    SettingDescriptor desc_;
};

} // namespace

std::unique_ptr<ISettingAdapter> make_service_adapter(std::wstring service_name) {
    if (!is_allowed(service_name)) return nullptr;
    return std::make_unique<ServiceAdapter>(std::move(service_name));
}

} // namespace axonix

#else

namespace axonix {
std::unique_ptr<ISettingAdapter> make_service_adapter(std::wstring) { return nullptr; }
} // namespace axonix

#endif
