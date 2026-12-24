#include "axonix/setting_adapter.hpp"
// Intentionally minimal: SettingDescriptor and the error-to-string helper are
// header-only (constexpr). This translation unit exists so the interface has
// a stable compiled home and future shared helpers (logging hooks, metrics)
// have somewhere to live without every adapter including extra headers.

namespace axonix {
} // namespace axonix
