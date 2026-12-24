cmake_minimum_required(VERSION 3.20)
project(AxonixTweaks VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

option(AXONIX_BUILD_TESTS "Build unit tests" ON)

# ---- Core library (platform-agnostic business logic + Win32 adapters) ----
add_library(axonix_core STATIC
  src/settings/setting_adapter.cpp
  src/settings/power_plan_adapter.cpp
  src/settings/game_dvr_adapter.cpp
  src/settings/hags_adapter.cpp
  src/settings/visual_fx_adapter.cpp
  src/settings/service_adapter.cpp
  src/settings/settings_engine.cpp
  src/sessions/session_manager.cpp
  src/hardware/hardware_info.cpp
  src/persistence/change_log.cpp
  src/logging/logger.cpp
)
target_include_directories(axonix_core PUBLIC include)

if (WIN32)
  target_link_libraries(axonix_core PUBLIC advapi32 powrprof wbemuuid ole32 oleaut32)
  target_compile_definitions(axonix_core PUBLIC AXONIX_PLATFORM_WINDOWS=1)
endif()

# ---- GUI executable (Win32 native UI) ----
if (WIN32)
  add_executable(AxonixTweaks WIN32
    src/app/main.cpp
    src/ui/main_window.cpp
    src/ui/dashboard_view.cpp
    src/ui/feature_card.cpp
    src/ui/theme.cpp
  )
  target_link_libraries(AxonixTweaks PRIVATE axonix_core comctl32 uxtheme dwmapi)
  target_compile_definitions(AxonixTweaks PRIVATE UNICODE _UNICODE)
endif()

# ---- Tests ----
if (AXONIX_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
