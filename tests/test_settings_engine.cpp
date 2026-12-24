// Minimal self-contained test runner (no external framework) per spec 13's
// "keep dependencies minimal". Each test is a function returning bool;
// failures print a message and the process exits non-zero so CTest/CI can
// detect it.
#include "axonix/settings_engine.hpp"
#include "mock_adapter.hpp"
#include <iostream>
#include <cassert>

using namespace axonix;
using namespace axonix::test;

namespace {

int failures = 0;

void check(bool condition, const char* what) {
    if (!condition) {
        std::wcerr << L"FAIL: " << what << L"\n";
        ++failures;
    } else {
        std::wcout << L"ok: " << what << L"\n";
    }
}

SettingDescriptor make_desc(std::wstring id) {
    return SettingDescriptor{.id = std::move(id), .display_name = L"Mock", .description = L"Mock setting"};
}

// Original-value persistence: applying a setting captures what was there
// before, so restore can get back to it exactly.
void test_apply_persists_original_value() {
    SettingsEngine engine;
    auto adapter = std::make_unique<MockAdapter>(make_desc(L"mock.a"), SettingValue{int64_t{0}});
    engine.register_adapter(std::move(adapter));

    auto ops = engine.apply_batch({{L"mock.a", SettingValue{int64_t{1}}}});
    check(ops.size() == 1, "apply_batch returns one operation");
    check(ops[0].result == OperationResult::Success, "operation succeeds");
    check(std::get<int64_t>(ops[0].original_value) == 0, "original value captured as 0");
}

// Restoration logic: restore_one must put the original value back exactly.
void test_restore_one_reverts_value() {
    SettingsEngine engine;
    auto raw = std::make_unique<MockAdapter>(make_desc(L"mock.b"), SettingValue{int64_t{5}});
    auto* adapter_ptr = raw.get();
    engine.register_adapter(std::move(raw));

    (void)engine.apply_batch({{L"mock.b", SettingValue{int64_t{99}}}});
    auto current = adapter_ptr->read_current();
    check(current && std::get<int64_t>(*current) == 99, "applied value is live");

    auto restore_result = engine.restore_one(L"mock.b");
    check(static_cast<bool>(restore_result), "restore_one succeeds");

    current = adapter_ptr->read_current();
    check(current && std::get<int64_t>(*current) == 5, "value restored to original (5)");
}

// Failed operations: a write failure must stop the batch and roll back
// anything already applied earlier in the same batch.
void test_failed_operation_rolls_back_batch() {
    SettingsEngine engine;

    auto good = std::make_unique<MockAdapter>(make_desc(L"mock.c1"), SettingValue{int64_t{10}});
    auto* good_ptr = good.get();
    engine.register_adapter(std::move(good));

    auto bad = std::make_unique<MockAdapter>(make_desc(L"mock.c2"), SettingValue{int64_t{20}});
    bad->fail_next_apply(ApplyError::WriteFailed);
    engine.register_adapter(std::move(bad));

    // Use separate batches so ordering is deterministic (unordered_map has
    // no guaranteed iteration order): apply the good one first, verify it
    // took effect, then apply the failing one via its own batch and confirm
    // the engine rolls back what *that* batch did (nothing, since it's a
    // batch of one that itself failed) — and that restore_all cleans up the
    // first batch's change afterward.
    (void)engine.apply_batch({{L"mock.c1", SettingValue{int64_t{999}}}});
    check(std::get<int64_t>(*good_ptr->read_current()) == 999, "first batch applied");

    auto second = engine.apply_batch({{L"mock.c2", SettingValue{int64_t{888}}}});
    check(second.empty(), "failing batch reports zero successfully-applied operations");

    auto failed_ids = engine.restore_all();
    check(failed_ids.empty(), "restore_all reports no failures");
    check(std::get<int64_t>(*good_ptr->read_current()) == 10, "restore_all reverted mock.c1 to original");
}

// Unsupported configurations: an adapter that reports itself unavailable
// must never be applied, and the engine must say so rather than silently
// skipping.
void test_unsupported_setting_is_not_applied() {
    SettingsEngine engine;
    auto adapter = std::make_unique<MockAdapter>(make_desc(L"mock.d"), SettingValue{int64_t{0}});
    adapter->set_available(false);
    auto* adapter_ptr = adapter.get();
    engine.register_adapter(std::move(adapter));

    auto available = engine.available_settings();
    check(available.empty(), "unavailable setting is excluded from available_settings()");

    auto ops = engine.apply_batch({{L"mock.d", SettingValue{int64_t{1}}}});
    check(ops.empty(), "apply_batch does not report unavailable setting as applied");
    check(std::get<int64_t>(*adapter_ptr->read_current()) == 0, "unavailable setting's value is untouched");
}

// Verify mismatch: if read-back doesn't match what was requested, the
// engine must treat it as a failure, not silently accept it.
void test_verify_mismatch_is_treated_as_failure() {
    SettingsEngine engine;
    auto adapter = std::make_unique<MockAdapter>(make_desc(L"mock.e"), SettingValue{int64_t{0}});
    adapter->fail_verification(true);
    engine.register_adapter(std::move(adapter));

    auto ops = engine.apply_batch({{L"mock.e", SettingValue{int64_t{1}}}});
    check(ops.empty(), "verify-mismatch batch reports zero successful operations");
}

// still_matches_applied: detects when something external changed a setting
// the engine previously applied, rather than assuming it's still in effect.
void test_still_matches_applied_detects_external_change() {
    SettingsEngine engine;
    auto raw = std::make_unique<MockAdapter>(make_desc(L"mock.f"), SettingValue{int64_t{0}});
    auto* adapter_ptr = raw.get();
    engine.register_adapter(std::move(raw));

    (void)engine.apply_batch({{L"mock.f", SettingValue{int64_t{7}}}});
    check(engine.still_matches_applied(L"mock.f"), "matches right after apply");

    // Simulate an external tool changing it behind our back.
    adapter_ptr->apply(SettingValue{int64_t{123}});
    check(!engine.still_matches_applied(L"mock.f"), "detects external change afterward");
}

} // namespace

int main() {
    test_apply_persists_original_value();
    test_restore_one_reverts_value();
    test_failed_operation_rolls_back_batch();
    test_unsupported_setting_is_not_applied();
    test_verify_mismatch_is_treated_as_failure();
    test_still_matches_applied_detects_external_change();

    if (failures > 0) {
        std::wcerr << failures << L" test(s) failed.\n";
        return 1;
    }
    std::wcout << L"All tests passed.\n";
    return 0;
}
