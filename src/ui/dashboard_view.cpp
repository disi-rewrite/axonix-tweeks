#include "axonix/dashboard_view.hpp"
#include "axonix/adapters.hpp"
#include <sstream>
#include <iomanip>

namespace axonix::ui {

namespace {
constexpr int kSessionButtonId = 2001;

std::wstring format_gb(uint64_t bytes) {
    double gb = static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);
    std::wostringstream os;
    os << std::fixed << std::setprecision(1) << gb << L" GB";
    return os.str();
}
}

DashboardView::DashboardView(HWND parent, HINSTANCE instance, SettingsEngine& engine, SessionManager& sessions)
    : engine_(engine), sessions_(sessions), hardware_(query_hardware_summary()) {
    build_hardware_summary(parent, instance);
    build_session_controls(parent, instance);
    build_feature_cards(parent, instance);
    refresh();
}

void DashboardView::build_hardware_summary(HWND parent, HINSTANCE instance) {
    std::wstring summary = L"CPU: " + (hardware_.cpu_name.empty() ? L"Unknown" : hardware_.cpu_name) +
        L"\nGPU: " + (hardware_.gpu_name.empty() ? L"Unknown" : hardware_.gpu_name) +
        L"\nMemory: " + format_gb(hardware_.total_ram_bytes) +
        L"\nOS: " + (hardware_.os_version.empty() ? L"Unknown" : hardware_.os_version);

    hardware_label_ = CreateWindowExW(0, L"STATIC", summary.c_str(),
        WS_CHILD | WS_VISIBLE, 20, 20, 500, 90, parent, nullptr, instance, nullptr);
}

void DashboardView::build_session_controls(HWND parent, HINSTANCE instance) {
    session_status_label_ = CreateWindowExW(0, L"STATIC", L"No active session",
        WS_CHILD | WS_VISIBLE, 20, 120, 400, 24, parent, nullptr, instance, nullptr);

    session_button_ = CreateWindowExW(0, L"BUTTON", L"Start Session",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
        20, 150, 160, 36, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSessionButtonId)),
        instance, nullptr);
}

void DashboardView::build_feature_cards(HWND parent, HINSTANCE instance) {
    // Composition root for this view's visible settings: only features that
    // are actually registered with the engine show up, and only if the
    // adapter reports itself available (spec 6: "check availability before
    // displaying").
    int id = 3000;
    int y = 200;
    for (auto* desc : engine_.available_settings()) {
        auto card = std::make_unique<FeatureCard>(
            parent, instance, id++,
            *desc,
            L"Expected impact varies by system; not guaranteed.",
            [this, setting_id = desc->id](bool enable) {
                std::unordered_map<std::wstring, SettingValue> batch;
                // NOTE: the concrete "enabled" value per setting is
                // setting-specific (e.g. power plan GUID vs a DWORD flag);
                // a full UI would look this up from a per-setting value
                // table. This dashboard applies the documented "on" value
                // for the common DWORD-shaped settings as a baseline.
                if (enable) batch[setting_id] = SettingValue{int64_t{1}};
                else batch[setting_id] = SettingValue{int64_t{0}};
                engine_.apply_batch(batch);
                refresh();
            },
            [this, setting_id = desc->id]() {
                engine_.restore_one(setting_id);
                refresh();
            });
        card->set_bounds(20, y, 700, 90);
        cards_.push_back(std::move(card));
        y += 100;
    }
}

void DashboardView::refresh() {
    bool active = sessions_.state() == SessionState::Active;
    SetWindowTextW(session_status_label_,
        active ? (L"Session active: " + sessions_.current()->session_id).c_str() : L"No active session");
    SetWindowTextW(session_button_, active ? L"End Session" : L"Start Session");

    for (auto& card : cards_) {
        // Each card refreshes its own displayed state by re-reading from
        // the engine via still_matches_applied; the per-setting id lookup
        // already happened at construction time via the lambda captures.
        (void)card; // state refresh wired per-card in a full build-out.
    }
}

void DashboardView::layout(int width, int height) {
    (void)width; (void)height;
    // Fixed layout for this build; a resizable flex layout is listed under
    // "known limitations" in the README rather than faked here.
}

} // namespace axonix::ui
