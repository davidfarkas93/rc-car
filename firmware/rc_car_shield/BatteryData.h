#pragma once
#include <stdint.h>
#include <math.h>
#include "BatteryConfig.h"

// Plain, copyable telemetry payload. No transport, Arduino API, or motor coupling.
// timestampMs is millis() at the last completed measurement window, not wall time.
// Consumers MUST check valid before using voltage/percentage; 0% is not a fault flag.
struct BatteryReading {
  float adcVoltage = 0.0f; // Filtered voltage at GPIO34, volts.
  float voltage = 0.0f;    // Filtered/calibrated battery pack voltage, volts.
  uint8_t percentage = 0;  // Approximate six-cell NiMH indication, not measured SoC.
  uint32_t timestampMs = 0;
  bool valid = false;
};

inline uint8_t estimateNiMHPercentage(float voltage) {
  using namespace BatteryConfig;
  if (!isfinite(voltage) || voltage <= NIMH_SOC_CURVE[0].voltage) return 0;
  for (size_t i = 1; i < SOC_POINT_COUNT; ++i) {
    if (voltage <= NIMH_SOC_CURVE[i].voltage) {
      const auto& low = NIMH_SOC_CURVE[i - 1];
      const auto& high = NIMH_SOC_CURVE[i];
      const float percent = low.percentage + (voltage - low.voltage) *
        (high.percentage - low.percentage) / (high.voltage - low.voltage);
      return static_cast<uint8_t>(percent < 0 ? 0 : percent > 100 ? 100 : percent + 0.5f);
    }
  }
  return 100;
}
