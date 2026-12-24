#pragma once
#include <string>
#include <variant>
#include <optional>
#include <chrono>
#include <expected>

namespace axonix {

// A setting's value is one of a small closed set of types. Keeping this
// closed (rather than std::any) is what lets the engine serialize and
// compare values generically without per-setting glue code.
using SettingValue = std::variant<std::monostate, bool, int64_t, std::wstring>;

enum class ApplyError {
    NotSupported,       // documented API/feature unavailable on this OS/hardware
    PermissionDenied,   // needs elevation and the process isn't elevated
    ReadFailed,         // could not read current/original value
    WriteFailed,        // could not write the new value
    VerifyMismatch,     // write succeeded but read-back doesn't match requested value
};

[[nodiscard]] constexpr std::wstring_view to_wstring(ApplyError e) noexcept {
    switch (e) {
        case ApplyError::NotSupported:   return L"Not supported on this system";
        case ApplyError::PermissionDenied: return L"Administrator privileges required";
        case ApplyError::ReadFailed:     return L"Failed to read current setting";
        case ApplyError::WriteFailed:    return L"Failed to apply setting";
        case ApplyError::VerifyMismatch: return L"Setting did not verify after apply";
    }
    return L"Unknown error";
}

struct SettingDescriptor {
    std::wstring id;                  // stable identifier, e.g. "power.plan"
    std::wstring display_name;
    std::wstring description;
    bool requires_admin = false;
    bool requires_restart = false;
};

// ISettingAdapter: the seam between business logic and the OS. Every adapter
// must be able to read the live value, apply a new one, and read it back for
// verification. Mocked in tests; backed by real Win32/registry calls in the
// shipped adapters.
class ISettingAdapter {
public:
    virtual ~ISettingAdapter() = default;

    [[nodiscard]] virtual const SettingDescriptor& descriptor() const noexcept = 0;

    // True if this setting is available on the current OS/hardware. Checked
    // before the setting is ever shown or applied (spec section 6).
    [[nodiscard]] virtual bool is_available() const = 0;

    [[nodiscard]] virtual std::expected<SettingValue, ApplyError> read_current() const = 0;

    [[nodiscard]] virtual std::expected<void, ApplyError> apply(const SettingValue& value) = 0;
};

} // namespace axonix
