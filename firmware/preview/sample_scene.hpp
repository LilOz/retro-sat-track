#pragma once

#include "orbit_ui.hpp"

namespace orbit {

inline constexpr int64_t sampleStartUtc = 14 * 3600 + 23 * 60 + 28;
// Fill a freshly initialized scene without a full-sized temporary on the ESP32 stack.
void loadSampleScene(Scene& scene);

} // namespace orbit
