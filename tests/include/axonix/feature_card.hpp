#pragma once
#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include "setting_adapter.hpp"
#include <functional>

namespace axonix::ui {

// One feature card per spec section 10: name, description, current state,
// compatibility, expected impact, restore control. Implemented as a child
// HWND (a small composite control) rather than custom-drawn owner-draw list
// items, so each card can host a real toggle/restore button with normal
// keyboard navigation (spec 10's accessibility requirement) for free.
class FeatureCard {
public:
    FeatureCard(HWND parent, HINSTANCE instance, int id,
                const SettingDescriptor& descriptor,
                std::wstring expected_impact,
                std::function<void(bool enable)> on_toggle,
                std::function<void()> on_restore);

    void set_bounds(int x, int y, int width, int height);
    void set_current_state(bool enabled, bool matches_applied);
    void set_compatible(bool compatible, const std::wstring& reason_if_not);

    [[nodiscard]] HWND handle() const noexcept { return container_; }

private:
    HWND container_ = nullptr;
    HWND title_ = nullptr;
    HWND description_ = nullptr;
    HWND state_label_ = nullptr;
    HWND toggle_button_ = nullptr;
    HWND restore_button_ = nullptr;
    std::function<void(bool)> on_toggle_;
    std::function<void()> on_restore_;
    bool enabled_ = false;
};

} // namespace axonix::ui
#endif
