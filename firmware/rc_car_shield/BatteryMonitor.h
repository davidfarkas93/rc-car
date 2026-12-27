#pragma once
#include <Arduino.h>
#include "BatteryData.h"

class BatteryMonitor {
 public:
  void begin() {
    pinMode(BatteryConfig::ADC_PIN, INPUT); // GPIO34 has no internal pull-up/down.
    analogReadResolution(12);
    analogSetPinAttenuation(BatteryConfig::ADC_PIN, ADC_11db);
    // Warm Arduino's ADC calibration before Bluetooth/control-loop startup.
    // Discard this first conversion; regular samples start after 50 ms.
    analogReadMilliVolts(BatteryConfig::ADC_PIN);
    reading_ = BatteryReading{};
    count_ = 0; sum_ = 0; min_ = UINT32_MAX; max_ = 0;
    lastSampleMs_ = millis();
    started_ = true;
  }

  // At most ONE calibrated ADC conversion per call. No delay(), catch-up loop,
  // allocation, Serial output, or battery-driven motor action. Call after motor handling.
  bool update(uint32_t now) {
    if (!started_ || uint32_t(now - lastSampleMs_) < BatteryConfig::SAMPLE_INTERVAL_MS) return false;
    // Do not combine old partial windows with fresh data after a long pause.
    if (uint32_t(now - lastSampleMs_) >= BatteryConfig::STALE_AFTER_MS ||
        (count_ && uint32_t(now - firstSampleMs_) >= BatteryConfig::STALE_AFTER_MS)) {
      count_ = 0; sum_ = 0; min_ = UINT32_MAX; max_ = 0;
    }
    lastSampleMs_ = now; // Missed intervals are skipped, never read in a blocking burst.
    if (!count_) firstSampleMs_ = now;
    const uint32_t millivolts = analogReadMilliVolts(BatteryConfig::ADC_PIN);
    sum_ += millivolts;
    if (millivolts < min_) min_ = millivolts;
    if (millivolts > max_) max_ = millivolts;
    if (++count_ < BatteryConfig::SAMPLES_PER_READING) return false;
    const float filteredMv = static_cast<float>(sum_ - min_ - max_) /
                             (BatteryConfig::SAMPLES_PER_READING - 2);
    reading_.adcVoltage = filteredMv * 0.001f;
    reading_.voltage = reading_.adcVoltage * BatteryConfig::BATTERY_VOLTAGE_MULTIPLIER;
    reading_.valid = isfinite(reading_.voltage) &&
                     filteredMv >= BatteryConfig::MIN_ADC_MILLIVOLTS &&
                     filteredMv <= BatteryConfig::MAX_ADC_MILLIVOLTS;
    reading_.percentage = reading_.valid ? estimateNiMHPercentage(reading_.voltage) : 0;
    reading_.timestampMs = now;
    count_ = 0; sum_ = 0; min_ = UINT32_MAX; max_ = 0;
    return true;
  }

  BatteryReading reading(uint32_t now) const {
    BatteryReading result = reading_;
    if (uint32_t(now - result.timestampMs) >= BatteryConfig::STALE_AFTER_MS) result.valid = false;
    return result;
  }

 private:
  BatteryReading reading_;
  uint32_t lastSampleMs_ = 0, firstSampleMs_ = 0;
  uint64_t sum_ = 0; // Bounded window; wide accumulation also tolerates bad API returns.
  uint32_t min_ = UINT32_MAX, max_ = 0;
  uint8_t count_ = 0;
  bool started_ = false;
};
