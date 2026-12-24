#pragma once
#include <string>
#include <mutex>
#include <fstream>
#include <memory>

namespace axonix {

enum class LogLevel { Debug, Info, Warn, Error };

// Simple thread-safe file logger. Writes to the per-user app data directory
// (spec section 11: local data, no telemetry/network). One instance per
// process, injected where needed rather than a hidden global singleton used
// implicitly by every module.
class Logger {
public:
    explicit Logger(std::wstring log_file_path);

    void log(LogLevel level, const std::wstring& message);
    void debug(const std::wstring& m) { log(LogLevel::Debug, m); }
    void info(const std::wstring& m)  { log(LogLevel::Info, m); }
    void warn(const std::wstring& m)  { log(LogLevel::Warn, m); }
    void error(const std::wstring& m) { log(LogLevel::Error, m); }

    [[nodiscard]] const std::wstring& path() const noexcept { return path_; }

private:
    std::wstring path_;
    std::wofstream stream_;
    std::mutex mutex_;
};

// Returns "%LOCALAPPDATA%\AxonixTweaks" (created if missing), per spec
// section 11's "appropriate per-user application data directory".
std::wstring app_data_directory();

} // namespace axonix
