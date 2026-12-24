#pragma once
#include "setting_adapter.hpp"
#include <memory>
#include <string>

// Factory functions for the shipped adapters. Declared separately from the
// engine/interface headers so the app's composition root (main.cpp) is the
// only place that needs to know the concrete list of settings this build
// supports (spec 5: separate presentation/business-logic/OS-integration).
namespace axonix {

std::unique_ptr<ISettingAdapter> make_power_plan_adapter();
std::wstring high_performance_power_plan_id();

std::unique_ptr<ISettingAdapter> make_game_dvr_adapter();
std::unique_ptr<ISettingAdapter> make_hags_adapter();
std::unique_ptr<ISettingAdapter> make_visual_fx_adapter();
std::unique_ptr<ISettingAdapter> make_service_adapter(std::wstring service_name);

} // namespace axonix
