#pragma once
#include <algorithm>
#include <cmath>
#include <limits>

namespace sparkbot {
namespace battery {
inline float voltage(float adc_v, float scale) {
  float v = adc_v * scale;
  // Reject disconnected/invalid/out-of-range samples instead of inventing a SOC.
  if (!std::isfinite(adc_v) || !std::isfinite(scale) || scale <= 0 ||
      !std::isfinite(v) || v < 2.50f || v > 4.45f)
    return std::numeric_limits<float>::quiet_NaN();
  return v;
}
inline float percentage(float v) {
  if (!std::isfinite(v) || v < 2.50f || v > 4.45f)
    return std::numeric_limits<float>::quiet_NaN();
  return std::clamp((v - 3.30f) * (100.0f / 0.90f), 0.0f, 100.0f);
}
}  // namespace battery
}  // namespace sparkbot
