#include "axonix/logger.hpp"
#include <chrono>
#include <filesystem>

#if AXONIX_PLATFORM_WINDOWS
#include <windows.h>
#include <shlobj.h>
#pragma comment(lib, "shell32.lib")
#endif

namespace axonix {

std::wstring app_data_directory() {
#if AXONIX_PLATFORM_WINDOWS
    PWSTR path = nullptr;
    std::wstring result;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path))) {
        result = std::wstring(path) + L"\\AxonixTweaks";
        CoTaskMemFree(path);
    } else {
        result = L".\\AxonixTweaksData";
    }
#else
    std::wstring result = L"./AxonixTweaksData";
#endif
    std::error_code ec;
    std::filesystem::create_directories(result, ec); // best-effort; logger falls back silently
    return result;
}

Logger::Logger(std::wstring log_file_path) : path_(std::move(log_file_path)) {
    // std::filesystem::path (not the raw wstring) is what basic_ofstream's
    // path-aware open() overload binds to; this also makes the path
    // correctly native on both Windows (UTF-16) and POSIX (converted to the
    // narrow encoding) builds.
    stream_.open(std::filesystem::path(path_), std::ios::app);
}

void Logger::log(LogLevel level, const std::wstring& message) {
    std::scoped_lock lock(mutex_);
    if (!stream_.is_open()) return;

    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif

    const wchar_t* level_str = L"INFO";
    switch (level) {
        case LogLevel::Debug: level_str = L"DEBUG"; break;
        case LogLevel::Info:  level_str = L"INFO";  break;
        case LogLevel::Warn:  level_str = L"WARN";  break;
        case LogLevel::Error: level_str = L"ERROR"; break;
    }

    stream_ << L"[" << std::put_time(&tm, L"%Y-%m-%d %H:%M:%S") << L"] ["
            << level_str << L"] " << message << L"\n";
    stream_.flush();
}

} // namespace axonix
