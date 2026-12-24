#pragma once
#include "axonix/setting_adapter.hpp"

namespace axonix::test {

// In-memory fake adapter so engine logic (capture/apply/verify/rollback) is
// tested without touching the real registry/SCM (spec 12: "mocked OS
// adapters for automated tests").
class MockAdapter final : public ISettingAdapter {
public:
    MockAdapter(SettingDescriptor desc, SettingValue initial_value);

    const SettingDescriptor& descriptor() const noexcept override;
    bool is_available() const override;
    std::expected<SettingValue, ApplyError> read_current() const override;
    std::expected<void, ApplyError> apply(const SettingValue& value) override;

    // Test knobs to force specific failure modes.
    void set_available(bool available);
    void fail_next_apply(ApplyError error);
    void fail_verification(bool mismatch); // apply succeeds but read-back won't match

private:
    SettingDescriptor desc_;
    SettingValue value_;
    bool available_ = true;
    std::optional<ApplyError> next_apply_error_;
    bool mismatch_on_next_read_ = false;
};

} // namespace axonix::test
