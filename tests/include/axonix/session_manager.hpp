#pragma once
#include "settings_engine.hpp"
#include "change_log.hpp"
#include "logger.hpp"
#include <string>
#include <vector>
#include <functional>

namespace axonix {

enum class SessionState { Inactive, Starting, Active, Ending, Interrupted };

struct SessionRecord {
    std::wstring session_id;
    std::chrono::system_clock::time_point started_at;
    std::vector<std::wstring> applied_setting_ids;
    std::vector<std::wstring> closed_app_names; // apps the user explicitly chose to close
    SessionState state = SessionState::Inactive;
};

// SessionManager implements spec section 7 (Gaming Session Manager):
// capture originals -> show proposed changes -> apply approved settings ->
// optionally close explicitly selected apps -> restore on end.
//
// It never force-closes anything the caller didn't explicitly select, and
// it never force-closes a process at all if that process reports unsaved
// work via the documented WM_CLOSE/"end task" negotiation (we send a
// graceful close request, not TerminateProcess).
class SessionManager {
public:
    SessionManager(SettingsEngine& engine, ChangeLog& change_log, Logger& logger);

    // Returns the session id. `requested_settings` and `apps_to_close` are
    // both something the UI must have shown the user and gotten approval
    // for (spec 7, steps 2 and 4) before calling this.
    [[nodiscard]] std::wstring start_session(
        const std::unordered_map<std::wstring, SettingValue>& requested_settings,
        const std::vector<std::wstring>& apps_to_close);

    void end_session(); // restores all settings applied by the active session

    [[nodiscard]] SessionState state() const noexcept { return state_; }
    [[nodiscard]] const SessionRecord* current() const noexcept {
        return state_ == SessionState::Inactive ? nullptr : &current_;
    }

    // Called once at startup. If a prior session's record shows settings
    // applied but never restored, surfaces it so the UI can offer recovery
    // (spec 7: "persistent session record... recovered after unexpected
    // shutdown").
    [[nodiscard]] bool has_interrupted_session() const;
    void recover_interrupted_session(); // restores whatever that session left applied

private:
    // Attempts a graceful close (WM_CLOSE / documented API) of each named
    // process. Never calls TerminateProcess. Returns the subset that did
    // not close within the timeout, so the UI can tell the user which apps
    // need manual attention.
    [[nodiscard]] std::vector<std::wstring> request_graceful_close(const std::vector<std::wstring>& app_names);

    SettingsEngine& engine_;
    ChangeLog& change_log_;
    Logger& logger_;
    SessionRecord current_;
    SessionState state_ = SessionState::Inactive;
    uint64_t session_counter_ = 0;
};

} // namespace axonix
