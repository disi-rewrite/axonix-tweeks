# Axonix Tweaks

A native Windows desktop app for managing documented, reversible gaming
performance settings. Every change it applies is tracked and can be rolled
back individually or all at once.

## What this is NOT

- Not a benchmarking tool — it never claims or measures an FPS improvement.
- Not an anti-cheat bypass, driver patcher, or game-file modifier.
- Not a telemetry product — everything stays on your machine (see Privacy).

## Build instructions

Requires: CMake 3.20+, a C++23 compiler (MSVC 2022 17.8+ recommended on
Windows; this repo's core logic also builds and tests on Linux/GCC 13+ for
CI purposes — the GUI executable only builds on Windows).

```powershell
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build
```

Debug build:
```powershell
cmake -B build-debug -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug --config Debug
```

The GUI executable is `build/Release/AxonixTweaks.exe` on Windows. On any
platform, `build/tests/axonix_tests` runs the automated test suite without
needing Windows at all (it exercises the engine against mocked adapters).

## Architecture

```
src/
  app/         composition root (main.cpp): wires adapters -> engine -> UI
  ui/          Win32 native UI: MainWindow, DashboardView, FeatureCard, theme
  hardware/    CPU/GPU/RAM/OS query via WMI + Win32 (read-only, informational)
  settings/    ISettingAdapter implementations + the SettingsEngine
  sessions/    SessionManager: start/end session, graceful app close, recovery
  persistence/ ChangeLog: append-only operation history + CSV export
  logging/     Logger: per-user app-data log file
```

`ISettingAdapter` is the single seam between business logic and the OS: the
engine, session manager, and UI all depend on this interface, never on
`RegOpenKeyEx`/`PowerSetActiveScheme`/service-control calls directly. That's
what let the engine and session manager be unit-tested on a machine with no
registry at all (see `tests/mock_adapter.*`).

## Feature compatibility matrix

| Feature | Setting ID | Windows 10 | Windows 11 | Admin | Restart |
|---|---|---|---|---|---|
| Power Plan (High performance) | `power.plan` | Yes | Yes | Yes | No |
| Background Game Recording (Game DVR) | `capture.game_dvr` | Yes | Yes | No | No |
| Hardware-accelerated GPU Scheduling | `graphics.hags` | 2004+ only | Yes | Yes | **Yes** |
| Visual Effects (Best performance) | `ui.visual_effects` | Yes | Yes | No | No |
| SysMain service | `service.SysMain` | Yes | Yes | Yes | No |
| DiagTrack service | `service.DiagTrack` | Yes | Yes | Yes | No |

Availability is also re-checked live at runtime via each adapter's
`is_available()` — this table is a starting expectation, not a substitute
for that check.

## Known limitations (unimplemented or partial vs. the full spec)

This submission implements and tests the engine, session manager, hardware
query, persistence, and a working (if visually minimal) dashboard. The
following from the original spec are **not** implemented yet:

- **Proposed-changes confirmation dialog** (spec 7, step 2): the Start
  Session button currently starts a session with an empty settings batch
  rather than showing a dialog of proposed changes first. The engine and
  session manager both support passing a real batch; only the confirmation
  UI is missing.
- **Per-setting value pickers in the UI**: FeatureCard's Enable/Disable
  toggle applies a generic on/off value; it doesn't yet expose
  setting-specific choices (e.g. choosing *which* power plan, not just
  high-performance vs. whatever was there before).
- **Startup app management UI**: `Get-CimInstance`-equivalent enumeration
  exists in spirit (the PowerShell precursor to this app had it), but no
  Win32 API call for it is wired into this C++ build yet.
- **Mouse acceleration / keyboard repeat preferences, temporary storage
  reporting**: listed as potential features in the spec; not yet built.
- **Full navigation tabs** (Performance/Input/Storage/Sessions/Settings):
  only the Dashboard view is implemented; the others are not present.
- **Qt 6 UI**: the spec allowed Win32 *or* Qt; this build uses Win32 to keep
  the dependency footprint at zero. Swapping in Qt later would only touch
  `src/ui/*` and `CMakeLists.txt` — the engine/session/hardware/persistence
  layers are UI-framework-agnostic.
- **Reduced-motion support / subtle transitions**: not implemented; the
  current UI has no animation to reduce.

Everything else in spec sections 6-9 (adapters, transaction/rollback model,
RAII, interrupted-session recovery) is implemented and covered by the
automated tests in `tests/`.

## Manual tests to run on a real Windows machine (not executed here)

- [ ] Standard (non-admin) user: confirm admin-required settings report
      `PermissionDenied` cleanly instead of crashing.
- [ ] Administrator: confirm Power Plan, HAGS, and service adapters apply
      and restore correctly.
- [ ] High-DPI display (150%/200% scaling): confirm `enable_dpi_awareness()`
      keeps text/controls crisp and correctly sized.
- [ ] Force-kill the app (Task Manager) mid-session, relaunch: confirm the
      "Session Recovered" dialog appears and settings are restored.
- [ ] Apply a setting via this app, change it externally (e.g. via Windows
      Settings), confirm `still_matches_applied()` reports false.

None of these were run as part of this submission — this environment has no
Windows machine to run them on. The automated suite in `tests/` is the only
test evidence currently available.

## Measured performance

Not measured in this environment (no Windows machine available to run the
built .exe). The spec's "<2s startup" target is a goal to validate on a real
machine, not a verified result — reporting a number here without having run
it would violate the "never fabricate benchmark results" directive in
spec section 2.

## Privacy

All state (`axonix.log`, `change_log.txt`) lives under
`%LOCALAPPDATA%\AxonixTweaks`. No network calls, no telemetry, no accounts.

## Three practical future improvements

1. **Proposed-changes confirmation dialog** before a session applies
   anything — the highest-value missing piece relative to spec section 7.
2. **Startup app enumeration + toggle UI**, surfaced read-only first (as the
   spec requires: "user-reviewed", never auto-disabled).
3. **Crash-safe atomic writes** for `change_log.txt` (currently
   append-only text; a torn write during an actual OS crash — not just an
   app crash — could leave a malformed last line, which `load_all()`
   already tolerates by skipping it, but a checksum per line would make
   that detection explicit rather than incidental).
