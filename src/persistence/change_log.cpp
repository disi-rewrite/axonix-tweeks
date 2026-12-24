#include "axonix/change_log.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>

namespace axonix {
namespace {

// Minimal escaping for our pipe-delimited line format: no external JSON
// dependency (spec 13: "keep dependencies minimal"). Not general-purpose
// JSON — just enough to round-trip our own fields safely.
std::wstring escape_field(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) {
        if (c == L'|' || c == L'\n' || c == L'\\') out += L'\\';
        out += c;
    }
    return out;
}

std::wstring value_to_string(const SettingValue& v) {
    if (std::holds_alternative<bool>(v)) return std::get<bool>(v) ? L"true" : L"false";
    if (std::holds_alternative<int64_t>(v)) return std::to_wstring(std::get<int64_t>(v));
    if (std::holds_alternative<std::wstring>(v)) return L"s:" + std::get<std::wstring>(v);
    return L"none";
}

SettingValue string_to_value(const std::wstring& s) {
    if (s == L"none") return SettingValue{std::monostate{}};
    if (s == L"true") return SettingValue{true};
    if (s == L"false") return SettingValue{false};
    if (s.rfind(L"s:", 0) == 0) return SettingValue{s.substr(2)};
    try { return SettingValue{static_cast<int64_t>(std::stoll(s))}; } catch (...) { return SettingValue{std::monostate{}}; }
}

const wchar_t* result_to_string(OperationResult r) {
    switch (r) {
        case OperationResult::Success: return L"Success";
        case OperationResult::Failed: return L"Failed";
        case OperationResult::RolledBack: return L"RolledBack";
    }
    return L"Failed";
}

OperationResult string_to_result(const std::wstring& s) {
    if (s == L"Success") return OperationResult::Success;
    if (s == L"RolledBack") return OperationResult::RolledBack;
    return OperationResult::Failed;
}

} // namespace

ChangeLog::ChangeLog(std::wstring file_path) : path_(std::move(file_path)) {}

void ChangeLog::append(const SettingOperation& op) {
    std::wofstream out(std::filesystem::path(path_), std::ios::app);
    if (!out.is_open()) return;

    auto ts = std::chrono::duration_cast<std::chrono::seconds>(op.timestamp.time_since_epoch()).count();

    out << escape_field(op.operation_id) << L'|'
        << escape_field(op.setting_id) << L'|'
        << escape_field(value_to_string(op.original_value)) << L'|'
        << escape_field(value_to_string(op.requested_value)) << L'|'
        << ts << L'|'
        << result_to_string(op.result) << L'|'
        << (op.restored ? L"1" : L"0") << L'\n';
}

std::vector<SettingOperation> ChangeLog::load_all() const {
    std::vector<SettingOperation> ops;
    std::wifstream in{std::filesystem::path(path_)};
    if (!in.is_open()) return ops;

    std::wstring line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::wstring> fields;
        std::wstring field;
        bool escaping = false;
        for (wchar_t c : line) {
            if (escaping) { field += c; escaping = false; continue; }
            if (c == L'\\') { escaping = true; continue; }
            if (c == L'|') { fields.push_back(field); field.clear(); continue; }
            field += c;
        }
        fields.push_back(field);
        if (fields.size() != 7) continue; // skip malformed lines rather than throw

        SettingOperation op;
        op.operation_id = fields[0];
        op.setting_id = fields[1];
        op.original_value = string_to_value(fields[2]);
        op.requested_value = string_to_value(fields[3]);
        op.timestamp = std::chrono::system_clock::time_point(std::chrono::seconds(std::stoll(fields[4])));
        op.result = string_to_result(fields[5]);
        op.restored = fields[6] == L"1";
        ops.push_back(std::move(op));
    }
    return ops;
}

bool ChangeLog::export_csv(const std::wstring& destination_path) const {
    auto ops = load_all();
    std::wofstream out(std::filesystem::path(destination_path), std::ios::trunc);
    if (!out.is_open()) return false;

    out << L"OperationId,SettingId,OriginalValue,RequestedValue,TimestampUnix,Result,Restored\n";
    for (auto& op : ops) {
        out << op.operation_id << L',' << op.setting_id << L','
            << value_to_string(op.original_value) << L',' << value_to_string(op.requested_value) << L','
            << std::chrono::duration_cast<std::chrono::seconds>(op.timestamp.time_since_epoch()).count() << L','
            << result_to_string(op.result) << L',' << (op.restored ? L"1" : L"0") << L'\n';
    }
    return true;
}

} // namespace axonix
