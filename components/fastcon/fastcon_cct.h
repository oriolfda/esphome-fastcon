#pragma once
#include <algorithm>
#include <cstdint>

namespace esphome::fastcon::cct {
// DUSKTEC RGB+CCT. ESPHome mixes COLD_WARM_WHITE from these same limits.
constexpr float COLD_MIREDS = 1000000.0f / 6000.0f;
constexpr float WARM_MIREDS = 1000000.0f / 2700.0f;

// Direct COLOR_TEMPERATURE mode only. Channel 4 is warm, 5 is cold.
inline void mix(float mireds, uint8_t &warm, uint8_t &cold) {
  const float bounded = std::clamp(mireds, COLD_MIREDS, WARM_MIREDS);
  warm = static_cast<uint8_t>(255.0f * ((bounded - COLD_MIREDS) /
                                      (WARM_MIREDS - COLD_MIREDS)) + 0.5f);
  cold = 255 - warm;
}
}
