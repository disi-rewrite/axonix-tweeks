#pragma once
#include "settings_engine.hpp"
#include <string>
#include <vector>

namespace axonix {

// Persists SettingOperation history to a JSON-lines file in the app data
// directory, so an interrupted session (crash, power loss) can be recovered
// on next launch (spec section 7: "persistent session record").
class ChangeLog {
public:
    explicit ChangeLog(std::wstring file_path);

    void append(const SettingOperation& op);

    // Loads all persisted operations, e.g. at startup to detect an
    // interrupted session (one with Success operations that were never
    // followed by a matching RolledBack entry).
    [[nodiscard]] std::vector<SettingOperation> load_all() const;

    // Exports the full change history to a user-chosen path, e.g. CSV, for
    // spec section 11's "Export Change History".
    [[nodiscard]] bool export_csv(const std::wstring& destination_path) const;

    [[nodiscard]] const std::wstring& path() const noexcept { return path_; }

private:
    std::wstring path_;
};

} // namespace axonix
