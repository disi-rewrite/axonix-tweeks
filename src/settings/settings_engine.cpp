#include "axonix/settings_engine.hpp"
#include <algorithm>
#include <random>
#include <sstream>

namespace axonix {

void SettingsEngine::register_adapter(std::unique_ptr<ISettingAdapter> adapter) {
    adapters_.push_back(std::move(adapter));
}

std::vector<const SettingDescriptor*> SettingsEngine::available_settings() const {
    std::vector<const SettingDescriptor*> out;
    for (auto& a : adapters_) {
        if (a->is_available()) out.push_back(&a->descriptor());
    }
    return out;
}

ISettingAdapter* SettingsEngine::find(const std::wstring& setting_id) {
    auto it = std::find_if(adapters_.begin(), adapters_.end(), [&](auto& a) {
        return a->descriptor().id == setting_id;
    });
    return it == adapters_.end() ? nullptr : it->get();
}

std::wstring SettingsEngine::new_operation_id() {
    std::wostringstream os;
    os << L"op-" << ++operation_counter_;
    return os.str();
}

std::vector<SettingOperation> SettingsEngine::apply_batch(
    const std::unordered_map<std::wstring, SettingValue>& requested) {

    std::vector<SettingOperation> applied_this_batch;

    for (auto& [setting_id, requested_value] : requested) {
        auto* adapter = find(setting_id);
        SettingOperation op{
            .operation_id = new_operation_id(),
            .setting_id = setting_id,
            .original_value = {},
            .requested_value = requested_value,
            .timestamp = std::chrono::system_clock::now(),
            .result = OperationResult::Failed,
            .restored = false,
        };

        if (!adapter || !adapter->is_available()) {
            history_.push_back(op);
            // Not supported: stop the sequence (spec 8), roll back what we
            // already did in this batch.
            for (auto& done : applied_this_batch) (void)restore_one(done.setting_id);
            break;
        }

        auto original = adapter->read_current();
        if (!original) {
            history_.push_back(op);
            for (auto& done : applied_this_batch) (void)restore_one(done.setting_id);
            break;
        }
        op.original_value = *original;

        auto applied = adapter->apply(requested_value);
        if (!applied) {
            history_.push_back(op);
            for (auto& done : applied_this_batch) (void)restore_one(done.setting_id);
            break;
        }

        // Verify via read-back.
        auto verify = adapter->read_current();
        if (!verify || *verify != requested_value) {
            op.result = OperationResult::Failed;
            history_.push_back(op);
            for (auto& done : applied_this_batch) (void)restore_one(done.setting_id);
            break;
        }

        op.result = OperationResult::Success;
        history_.push_back(op);
        applied_this_batch.push_back(op);
    }

    return applied_this_batch;
}

std::expected<void, ApplyError> SettingsEngine::restore_one(const std::wstring& setting_id) {
    auto* adapter = find(setting_id);
    if (!adapter) return std::unexpected(ApplyError::NotSupported);

    // Find the most recent successful, not-yet-restored operation for this
    // setting so we restore to the right original value.
    auto it = std::find_if(history_.rbegin(), history_.rend(), [&](const SettingOperation& op) {
        return op.setting_id == setting_id && op.result == OperationResult::Success && !op.restored;
    });
    if (it == history_.rend()) return std::unexpected(ApplyError::NotSupported);

    auto result = adapter->apply(it->original_value);
    if (!result) return result;

    it->restored = true;
    it->result = OperationResult::RolledBack;
    return {};
}

std::vector<std::wstring> SettingsEngine::restore_all() {
    std::vector<std::wstring> failed;
    // Restore in reverse chronological order, most recent first, one setting
    // at a time so each restore uses the correct original value.
    std::vector<std::wstring> ids;
    for (auto it = history_.rbegin(); it != history_.rend(); ++it) {
        if (it->result == OperationResult::Success && !it->restored) {
            if (std::find(ids.begin(), ids.end(), it->setting_id) == ids.end()) {
                ids.push_back(it->setting_id);
            }
        }
    }
    for (auto& id : ids) {
        if (!restore_one(id)) failed.push_back(id);
    }
    return failed;
}

bool SettingsEngine::still_matches_applied(const std::wstring& setting_id) const {
    auto it = std::find_if(history_.rbegin(), history_.rend(), [&](const SettingOperation& op) {
        return op.setting_id == setting_id && op.result == OperationResult::Success;
    });
    if (it == history_.rend()) return false;

    auto adapter_it = std::find_if(adapters_.begin(), adapters_.end(), [&](auto& a) {
        return a->descriptor().id == setting_id;
    });
    if (adapter_it == adapters_.end()) return false;

    auto current = (*adapter_it)->read_current();
    return current && *current == it->requested_value;
}

} // namespace axonix
