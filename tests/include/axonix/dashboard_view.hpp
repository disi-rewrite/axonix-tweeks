#pragma once
#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include "axonix/settings_engine.hpp"
#include "axonix/session_manager.hpp"
#include "axonix/hardware_info.hpp"
#include "axonix/feature_card.hpp"
#include <vector>
#include <memory>

namespace axonix::ui {

// The Dashboard tab from spec section 10: hardware summary, session
// status, Start/End Session, active preferences as feature cards, recent
// activity. Other nav tabs (Performance/Input/Storage/Sessions/Settings)
// are organizational groupings of the same underlying feature-card list;
// this view renders whichever subset it's constructed with.
class DashboardView {
public:
    DashboardView(HWND parent, HINSTANCE instance, SettingsEngine& engine, SessionManager& sessions);

    void layout(int width, int height);
    void refresh(); // re-reads current state from the engine and updates all cards

private:
    void build_hardware_summary(HWND parent, HINSTANCE instance);
    void build_session_controls(HWND parent, HINSTANCE instance);
    void build_feature_cards(HWND parent, HINSTANCE instance);

    SettingsEngine& engine_;
    SessionManager& sessions_;
    HardwareSummary hardware_;

    HWND hardware_label_ = nullptr;
    HWND session_status_label_ = nullptr;
    HWND session_button_ = nullptr;

    std::vector<std::unique_ptr<FeatureCard>> cards_;
};

} // namespace axonix::ui
#endif
