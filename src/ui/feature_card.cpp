#include "axonix/feature_card.hpp"
#include "axonix/theme.hpp"

namespace axonix::ui {

namespace {
constexpr int kToggleButtonId = 1001;
constexpr int kRestoreButtonId = 1002;
}

FeatureCard::FeatureCard(HWND parent, HINSTANCE instance, int id,
                          const SettingDescriptor& descriptor,
                          std::wstring expected_impact,
                          std::function<void(bool)> on_toggle,
                          std::function<void()> on_restore)
    : on_toggle_(std::move(on_toggle)), on_restore_(std::move(on_restore)) {

    container_ = CreateWindowExW(0, L"STATIC", nullptr, WS_CHILD | WS_VISIBLE,
        0, 0, 10, 10, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);

    title_ = CreateWindowExW(0, L"STATIC", descriptor.display_name.c_str(),
        WS_CHILD | WS_VISIBLE, 12, 10, 300, 20, container_, nullptr, instance, nullptr);

    std::wstring desc = descriptor.description + L"  " + expected_impact;
    description_ = CreateWindowExW(0, L"STATIC", desc.c_str(),
        WS_CHILD | WS_VISIBLE, 12, 32, 400, 36, container_, nullptr, instance, nullptr);

    state_label_ = CreateWindowExW(0, L"STATIC", L"Not applied",
        WS_CHILD | WS_VISIBLE, 12, 70, 200, 18, container_, nullptr, instance, nullptr);

    toggle_button_ = CreateWindowExW(0, L"BUTTON", L"Enable",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        420, 10, 90, 28, container_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kToggleButtonId)), instance, nullptr);

    restore_button_ = CreateWindowExW(0, L"BUTTON", L"Restore",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        420, 44, 90, 28, container_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRestoreButtonId)), instance, nullptr);

    if (descriptor.requires_admin) {
        SetWindowTextW(state_label_, L"Requires administrator");
    }

    // Wire WM_COMMAND for the two buttons by subclassing the container so
    // each card owns its own click handling without a global switch
    // statement keyed by control id across the whole window.
    SetWindowLongPtrW(container_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    WNDPROC original = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(container_, GWLP_WNDPROC));
    SetPropW(container_, L"AxonixOriginalProc", reinterpret_cast<HANDLE>(original));

    SetWindowLongPtrW(container_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(
        +[](HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) -> LRESULT {
            auto* self = reinterpret_cast<FeatureCard*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            if (msg == WM_COMMAND && self) {
                int ctrl_id = LOWORD(wparam);
                if (ctrl_id == kToggleButtonId) {
                    self->enabled_ = !self->enabled_;
                    SetWindowTextW(self->toggle_button_, self->enabled_ ? L"Disable" : L"Enable");
                    self->on_toggle_(self->enabled_);
                    return 0;
                }
                if (ctrl_id == kRestoreButtonId) {
                    self->on_restore_();
                    return 0;
                }
            }
            auto original = reinterpret_cast<WNDPROC>(GetPropW(hwnd, L"AxonixOriginalProc"));
            return original ? CallWindowProcW(original, hwnd, msg, wparam, lparam)
                             : DefWindowProcW(hwnd, msg, wparam, lparam);
        }));
}

void FeatureCard::set_bounds(int x, int y, int width, int height) {
    SetWindowPos(container_, nullptr, x, y, width, height, SWP_NOZORDER);
}

void FeatureCard::set_current_state(bool enabled, bool matches_applied) {
    enabled_ = enabled;
    SetWindowTextW(toggle_button_, enabled ? L"Disable" : L"Enable");
    SetWindowTextW(state_label_,
        enabled ? (matches_applied ? L"Applied" : L"Applied (changed externally)") : L"Not applied");
}

void FeatureCard::set_compatible(bool compatible, const std::wstring& reason_if_not) {
    EnableWindow(toggle_button_, compatible);
    if (!compatible) SetWindowTextW(state_label_, (L"Unavailable: " + reason_if_not).c_str());
}

} // namespace axonix::ui
