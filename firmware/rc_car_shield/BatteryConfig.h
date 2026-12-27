#pragma once
#include <stdint.h>
#include <stddef.h>

namespace BatteryConfig {
constexpr uint8_t ADC_PIN = 34; // Original ESP32 ADC1_CH6, input-only, Wi-Fi compatible.
// BAT+ -> 30 kohm -> GPIO34 -> 10 kohm -> GND; 100 nF GPIO34-to-GND.
// Calibrate with a multimeter: new multiplier = old * meterVoltage / reportedVoltage.
constexpr float BATTERY_VOLTAGE_MULTIPLIER = 4.0f;
constexpr uint32_t SAMPLE_INTERVAL_MS = 50;
constexpr uint8_t SAMPLES_PER_READING = 16; // One sample per service call; ~800 ms per reading.
constexpr uint32_t STALE_AFTER_MS = 2500;
constexpr uint32_t SERIAL_INTERVAL_MS = 5000;
// ADC_11db on original ESP32: keep away from the calibrated range endpoints.
// These flag unusable ADC measurements, not battery discharge cutoff limits.
constexpr float MIN_ADC_MILLIVOLTS = 150.0f;
constexpr float MAX_ADC_MILLIVOLTS = 3050.0f;

struct SocPoint { float voltage; float percentage; };
// Illustrative SIX-CELL NiMH pack curve, not a manufacturer-calibrated SoC model.
// NiMH has a flat discharge plateau. Load/sag, temperature, age and recent
// charging change voltage substantially: percentage is ONLY a rough indicator.
// Voltage remains primary; no motor action is based on this estimate.
// Edit the ascending pack-voltage knots after measurements on the actual pack.
constexpr SocPoint NIMH_SOC_CURVE[] = {
  {6.0f, 0.0f}, {6.6f, 10.0f}, {7.0f, 25.0f}, {7.2f, 50.0f},
  {7.5f, 75.0f}, {7.8f, 90.0f}, {8.4f, 100.0f}
};
constexpr size_t SOC_POINT_COUNT = sizeof(NIMH_SOC_CURVE) / sizeof(NIMH_SOC_CURVE[0]);
static_assert(BATTERY_VOLTAGE_MULTIPLIER > 0.0f, "Battery multiplier must be positive");
static_assert(SAMPLES_PER_READING >= 3, "Trimmed averaging requires at least three samples");
static_assert(SAMPLE_INTERVAL_MS > 0 &&
              STALE_AFTER_MS > SAMPLE_INTERVAL_MS * SAMPLES_PER_READING,
              "Stale timeout must exceed one measurement window");
static_assert(SOC_POINT_COUNT >= 2, "SoC approximation needs at least two points");
}
