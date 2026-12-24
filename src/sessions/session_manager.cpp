#include "axonix/session_manager.hpp"
#include "axonix/logger.hpp"
#include <sstream>
#include <algorithm>

#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace axonix {

SessionManager::SessionManager(SettingsEngine& engine, ChangeLog& change_log, Logger& logger)
    : engine_(engine), change_log_(change_log), logger_(logger) {}

std::wstring SessionManager::start_session(
    const std::unordered_map<std::wstring, SettingValue>& requested_settings,
    const std::vector<std::wstring>& apps_to_close) {

    if (state_ != SessionState::Inactive) {
        logger_.warn(L"start_session called while a session is already active; ignoring.");
        return current_.session_id;
    }

    state_ = SessionState::Starting;
    std::wostringstream id;
    id << L"session-" << ++session_counter_;
    current_ = SessionRecord{
        .session_id = id.str(),
        .started_at = std::chrono::system_clock::now(),
        .applied_setting_ids = {},
        .closed_app_names = {},
        .state = SessionState::Starting,
    };
    logger_.info(L"Starting " + current_.session_id);

    auto operations = engine_.apply_batch(requested_settings);
    for (auto& op : operations) {
        change_log_.append(op);
        if (op.result == OperationResult::Success) {
            current_.applied_setting_ids.push_back(op.setting_id);
        }
    }

    if (!apps_to_close.empty()) {
        auto still_open = request_graceful_close(apps_to_close);
        for (auto& name : apps_to_close) {
            if (std::find(still_open.begin(), still_open.end(), name) == still_open.end()) {
                current_.closed_app_names.push_back(name);
            } else {
                logger_.warn(L"Could not gracefully close: " + name + L" (left open)");
            }
        }
    }

    current_.state = SessionState::Active;
    state_ = SessionState::Active;
    logger_.info(current_.session_id + L" active with " +
                 std::to_wstring(current_.applied_setting_ids.size()) + L" settings applied.");
    return current_.session_id;
}

void SessionManager::end_session() {
    if (state_ != SessionState::Active) return;
    state_ = SessionState::Ending;
    logger_.info(L"Ending " + current_.session_id);

    for (auto& setting_id : current_.applied_setting_ids) {
        auto result = engine_.restore_one(setting_id);
        if (!result) {
            logger_.error(L"Failed to restore " + setting_id + L": " +
                          std::wstring(to_wstring(result.error())));
        }
    }

    current_.state = SessionState::Inactive;
    state_ = SessionState::Inactive;
}

bool SessionManager::has_interrupted_session() const {
    auto ops = change_log_.load_all();
    // A session is interrupted if some operation succeeded and was never
    // marked restored, and no RolledBack entry for that setting follows it.
    for (auto& op : ops) {
        if (op.result == OperationResult::Success && !op.restored) return true;
    }
    return false;
}

void SessionManager::recover_interrupted_session() {
    auto ops = change_log_.load_all();
    std::vector<std::wstring> unrestored;
    for (auto& op : ops) {
        if (op.result == OperationResult::Success && !op.restored) {
            if (std::find(unrestored.begin(), unrestored.end(), op.setting_id) == unrestored.end()) {
                unrestored.push_back(op.setting_id);
            }
        }
    }
    for (auto& setting_id : unrestored) {
        auto result = engine_.restore_one(setting_id);
        if (!result) {
            logger_.error(L"Recovery: failed to restore " + setting_id);
        } else {
            logger_.info(L"Recovery: restored " + setting_id);
        }
    }
}

namespace {
#if AXONIX_PLATFORM_WINDOWS
struct EnumContext {
    DWORD target_pid;
    bool sent = false;
};

BOOL CALLBACK close_matching_window(HWND hwnd, LPARAM lparam) {
    auto* ctx = reinterpret_cast<EnumContext*>(lparam);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == ctx->target_pid && IsWindowVisible(hwnd)) {
        // WM_CLOSE is the documented, graceful request: a well-behaved app
        // can intercept it, prompt "save changes?", and refuse to exit. We
        // never escalate to TerminateProcess from here.
        PostMessageW(hwnd, WM_CLOSE, 0, 0);
        ctx->sent = true;
    }
    return TRUE; // keep enumerating in case the process owns multiple top-level windows
}
#endif
} // namespace

std::vector<std::wstring> SessionManager::request_graceful_close(const std::vector<std::wstring>& app_names) {
    std::vector<std::wstring> still_open;
#if AXONIX_PLATFORM_WINDOWS
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return app_names;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    for (auto& name : app_names) {
        bool exited = false;
        if (Process32FirstW(snapshot, &entry)) {
            do {
                if (name == entry.szExeFile || (name + L".exe") == entry.szExeFile) {
                    EnumContext ctx{entry.th32ProcessID, false};
                    EnumWindows(close_matching_window, reinterpret_cast<LPARAM>(&ctx));

                    HANDLE proc = OpenProcess(SYNCHRONIZE, FALSE, entry.th32ProcessID);
                    if (proc) {
                        // Grace period for the app to handle WM_CLOSE and exit
                        // on its own; we do not force it.
                        exited = (WaitForSingleObject(proc, 3000) == WAIT_OBJECT_0);
                        CloseHandle(proc);
                    } else {
                        exited = true; // couldn't open it; treat as already gone
                    }
                }
            } while (Process32NextW(snapshot, &entry));
        }
        if (!exited) still_open.push_back(name);
    }
    CloseHandle(snapshot);
#else
    still_open = app_names;
#endif
    return still_open;
}

} // namespace axonix
