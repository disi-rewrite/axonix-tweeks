#pragma once
#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include <string>
#include <optional>
#include <expected>
#include "setting_adapter.hpp"

namespace axonix::win32 {

// RAII wrapper around HKEY so every adapter that touches the registry gets
// deterministic cleanup (RAII, per spec section 9) instead of hand-rolled
// RegCloseKey calls scattered through adapter code.
class RegistryKey {
public:
    RegistryKey() = default;
    RegistryKey(const RegistryKey&) = delete;
    RegistryKey& operator=(const RegistryKey&) = delete;
    RegistryKey(RegistryKey&& other) noexcept : key_(other.key_) { other.key_ = nullptr; }
    RegistryKey& operator=(RegistryKey&& other) noexcept {
        if (this != &other) { close(); key_ = other.key_; other.key_ = nullptr; }
        return *this;
    }
    ~RegistryKey() { close(); }

    static std::expected<RegistryKey, ApplyError> open_or_create(HKEY root, const std::wstring& subkey) {
        HKEY h = nullptr;
        LSTATUS st = RegCreateKeyExW(root, subkey.c_str(), 0, nullptr,
                                      REG_OPTION_NON_VOLATILE, KEY_READ | KEY_WRITE,
                                      nullptr, &h, nullptr);
        if (st != ERROR_SUCCESS) return std::unexpected(ApplyError::PermissionDenied);
        RegistryKey k; k.key_ = h; return k;
    }

    static std::expected<RegistryKey, ApplyError> open_read(HKEY root, const std::wstring& subkey) {
        HKEY h = nullptr;
        LSTATUS st = RegOpenKeyExW(root, subkey.c_str(), 0, KEY_READ, &h);
        if (st != ERROR_SUCCESS) return std::unexpected(ApplyError::ReadFailed);
        RegistryKey k; k.key_ = h; return k;
    }

    [[nodiscard]] std::expected<int64_t, ApplyError> read_dword(const std::wstring& name) const {
        DWORD value = 0, size = sizeof(value), type = 0;
        LSTATUS st = RegQueryValueExW(key_, name.c_str(), nullptr, &type,
                                       reinterpret_cast<BYTE*>(&value), &size);
        if (st != ERROR_SUCCESS || type != REG_DWORD) return std::unexpected(ApplyError::ReadFailed);
        return static_cast<int64_t>(value);
    }

    [[nodiscard]] std::expected<void, ApplyError> write_dword(const std::wstring& name, int64_t value) const {
        DWORD v = static_cast<DWORD>(value);
        LSTATUS st = RegSetValueExW(key_, name.c_str(), 0, REG_DWORD,
                                     reinterpret_cast<const BYTE*>(&v), sizeof(v));
        if (st != ERROR_SUCCESS) return std::unexpected(ApplyError::WriteFailed);
        return {};
    }

private:
    void close() { if (key_) { RegCloseKey(key_); key_ = nullptr; } }
    HKEY key_ = nullptr;
};

} // namespace axonix::win32
#endif // AXONIX_PLATFORM_WINDOWS
