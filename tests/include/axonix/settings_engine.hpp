#pragma once
#include "setting_adapter.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <string>
#include <expected>

namespace axonix {

enum class OperationResult { Success, Failed, RolledBack };

struct SettingOperation {
    std::wstring operation_id;     // GUID-like unique id
    std::wstring setting_id;
    SettingValue original_value;
    SettingValue requested_value;
    std::chrono::system_clock::time_point timestamp;
    OperationResult result = OperationResult::Failed;
    bool restored = false;
};

// SettingsEngine: owns the registered adapters and the transaction log.
// Implements spec section 8 (transaction/rollback model):
//   - capture original value before applying
//   - verify via read-back
//   - on failure, stop the sequence and roll back what was already applied
//   - support both single-setting restore and Restore All
class SettingsEngine {
public:
    void register_adapter(std::unique_ptr<ISettingAdapter> adapter);

    [[nodiscard]] std::vector<const SettingDescriptor*> available_settings() const;

    // Applies settings in order; stops and rolls back already-applied changes
    // in this batch on the first failure. Returns the operations performed.
    [[nodiscard]] std::vector<SettingOperation> apply_batch(
        const std::unordered_map<std::wstring, SettingValue>& requested);

    [[nodiscard]] std::expected<void, ApplyError> restore_one(const std::wstring& setting_id);

    [[nodiscard]] std::vector<std::wstring> restore_all();

    [[nodiscard]] const std::vector<SettingOperation>& history() const noexcept { return history_; }

    // Checks whether the live value still matches what we last applied, so an
    // external change (user, other tool) isn't silently clobbered or assumed
    // reverted. Spec section 8, "preserve external changes".
    [[nodiscard]] bool still_matches_applied(const std::wstring& setting_id) const;

private:
    ISettingAdapter* find(const std::wstring& setting_id);
    std::wstring new_operation_id();

    std::vector<std::unique_ptr<ISettingAdapter>> adapters_;
    std::vector<SettingOperation> history_;
    uint64_t operation_counter_ = 0;
};

} // namespace axonix
