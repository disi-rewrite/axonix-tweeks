#include "mock_adapter.hpp"

namespace axonix::test {

MockAdapter::MockAdapter(SettingDescriptor desc, SettingValue initial_value)
    : desc_(std::move(desc)), value_(std::move(initial_value)) {}

const SettingDescriptor& MockAdapter::descriptor() const noexcept { return desc_; }
bool MockAdapter::is_available() const { return available_; }

std::expected<SettingValue, ApplyError> MockAdapter::read_current() const {
    if (mismatch_on_next_read_) {
        // Return something that will never equal what the engine just
        // requested, to simulate a verify failure.
        return SettingValue{std::wstring{L"__mismatch__"}};
    }
    return value_;
}

std::expected<void, ApplyError> MockAdapter::apply(const SettingValue& value) {
    if (next_apply_error_) {
        auto err = *next_apply_error_;
        next_apply_error_.reset();
        return std::unexpected(err);
    }
    value_ = value;
    return {};
}

void MockAdapter::set_available(bool available) { available_ = available; }
void MockAdapter::fail_next_apply(ApplyError error) { next_apply_error_ = error; }
void MockAdapter::fail_verification(bool mismatch) { mismatch_on_next_read_ = mismatch; }

} // namespace axonix::test
