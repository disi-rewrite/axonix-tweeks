#pragma once
#include "setting_adapter.hpp"
#include "win32_registry.hpp"

namespace axonix {

#if AXONIX_PLATFORM_WINDOWS
// Shared base for the common case: a single DWORD value under a single
// registry key (HKCU or HKLM). GameDVR, HAGS, and VisualFX are all this
// shape; writing the read/apply boilerplate once avoids near-duplicate
// adapters per spec section 14 ("small focused components").
class DwordRegistryAdapter : public ISettingAdapter {
public:
    DwordRegistryAdapter(SettingDescriptor desc, HKEY root, std::wstring subkey,
                          std::wstring value_name, bool required_on_create = false)
        : desc_(std::move(desc)), root_(root), subkey_(std::move(subkey)),
          value_name_(std::move(value_name)), create_if_missing_(required_on_create) {}

    [[nodiscard]] const SettingDescriptor& descriptor() const noexcept override { return desc_; }

    [[nodiscard]] bool is_available() const override {
        // Available if we can at least open (or would be able to create) the key.
        auto k = win32::RegistryKey::open_read(root_, subkey_);
        if (k) return true;
        return create_if_missing_; // key may not exist yet but we're allowed to make it
    }

    [[nodiscard]] std::expected<SettingValue, ApplyError> read_current() const override {
        auto k = win32::RegistryKey::open_read(root_, subkey_);
        if (!k) {
            // Missing key with a "create if missing" policy reads as "not yet set".
            if (create_if_missing_) return SettingValue{std::monostate{}};
            return std::unexpected(k.error());
        }
        auto v = k->read_dword(value_name_);
        if (!v) {
            if (create_if_missing_) return SettingValue{std::monostate{}};
            return std::unexpected(v.error());
        }
        return SettingValue{*v};
    }

    [[nodiscard]] std::expected<void, ApplyError> apply(const SettingValue& value) override {
        auto k = win32::RegistryKey::open_or_create(root_, subkey_);
        if (!k) return std::unexpected(k.error());

        if (std::holds_alternative<std::monostate>(value)) {
            // Restoring to "unset" — best effort: we don't delete the value
            // (deleting can be surprising to the user); instead we no-op,
            // since an unset original means the OS default already applies.
            return {};
        }
        if (!std::holds_alternative<int64_t>(value)) return std::unexpected(ApplyError::WriteFailed);
        return k->write_dword(value_name_, std::get<int64_t>(value));
    }

private:
    SettingDescriptor desc_;
    HKEY root_;
    std::wstring subkey_;
    std::wstring value_name_;
    bool create_if_missing_;
};
#endif

} // namespace axonix
