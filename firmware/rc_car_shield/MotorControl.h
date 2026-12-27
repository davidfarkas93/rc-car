#pragma once

#include <Arduino.h>
#include "ControlConfig.h"
#ifdef ARDUINO_ARCH_ESP32
#include <esp_arduino_version.h>
#include <driver/ledc.h>
#include <esp_rom_gpio.h>
#include <soc/gpio_sig_map.h>
#endif

// HS-005 / HESTORE 10044679 / MOTH-5A. J2: D0, D1, D2, D3, GND.
class MotorControl {
 public:
  static constexpr uint8_t kPins[4] = {25, 26, 27, 14};
  static constexpr int kMaxDrivePercent = ControlConfig::kPwmLimitPercent;
  static constexpr int kMaxSteerPercent = ControlConfig::kPwmLimitPercent;
  static constexpr uint32_t kMaxDriveMs = 2000;
  static constexpr uint32_t kDirectionPauseMs = 20;
  static constexpr bool kInvertDrive = false;
  static constexpr bool kInvertSteering = false;

  bool begin() {
    for (uint8_t pin : kPins) {
      digitalWrite(pin, LOW);
      pinMode(pin, OUTPUT);
    }
    for (int i = 0; i < 4; ++i) {
      #if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR < 3
      attached_[i] = ledcSetup(i, 1000, 8) > 0;
      if (attached_[i]) ledcAttachPin(kPins[i], i);
#else
      attached_[i] = ledcAttachChannel(kPins[i], 1000, 8, i);
#endif
      if (!attached_[i]) {
        stop();
        return false;
      }
      writeDuty(i, 0);
    }
    ready_ = true;
    stop();
    return true;
  }

  // Signed PWM percent, not measured speed or steering position.
  bool command(int drive, int steer, uint32_t durationMs, int brake = 0) {
    if (!ready_ || brake < 0 || brake > 100 || (brake > 0 && drive != 0) || drive < -kMaxDrivePercent || drive > kMaxDrivePercent ||
        steer < -kMaxSteerPercent || steer > kMaxSteerPercent ||
        durationMs == 0 || durationMs > kMaxDriveMs) {
      stop();
      return false;
    }
    const uint32_t now = millis();
    brakeRequested_ = brake;
    drive_.requested = kInvertDrive ? -drive : drive;
    drive_.started = now;
    drive_.duration = durationMs;

    // The control loop renews the lease from the connected HID state.
    // Both axes expire if the control loop stops renewing commands.
    steer_.requested = kInvertSteering ? -steer : steer;
    steer_.started = now;
    steer_.duration = durationMs;
    update();
    return true;
  }

  void update() {
    const uint32_t now = millis();
    if (brakeRequested_ && uint32_t(now - drive_.started) >= drive_.duration) brakeRequested_ = 0;
    if (brakeRequested_) {
      if (!brakeMapped_) {
        coast(drive_, 0, now);
        forceDriveLow();
        routeBrake(true);
      }
      // Both drive GPIOs share ONE LEDC signal: only 00 (coast) and 11
      // (TA6586 brake), never out-of-phase forward/reverse PWM pulses.
      writeDuty(0, (brakeRequested_ * 255 + 50) / 100);
      brakeApplied_ = brakeRequested_;
    } else {
      releaseBrake(now);
      updateAxis(drive_, 0, now);
    }
    updateAxis(steer_, 2, now);
  }

  int appliedBrake() const { return brakeApplied_; }
  int appliedDrive() const { return drive_.applied; }
  int appliedSteer() const { return steer_.applied; }

  void stop() {
    const uint32_t now = millis();
    brakeRequested_ = 0;
    releaseBrake(now);
    drive_.requested = 0;
    steer_.requested = 0;
    coast(drive_, 0, now);
    coast(steer_, 2, now);
  }

 private:
  struct Axis {
    int requested = 0;
    int applied = 0;
    uint32_t started = 0;
    uint32_t duration = 0;
    uint32_t stopped = 0;
    bool waiting = false;
  };

  void forceDriveLow() {
    // Duty updates take effect on PWM boundaries. Stop the signals immediately
    // before changing the GPIO matrix so there is no one-cycle drive pulse.
    writeDuty(0, 0); writeDuty(1, 0);
#ifdef ARDUINO_ARCH_ESP32
    ledc_stop(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0, 0);
    ledc_stop(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_1, 0);
#else
    mockLedcStop(0); mockLedcStop(1);
#endif
  }
  void routeBrake(bool enabled) {
#ifdef ARDUINO_ARCH_ESP32
    // Original ESP32: explicitly allocated channels 0 and 1 are high-speed.
    esp_rom_gpio_connect_out_signal(kPins[1], LEDC_HS_SIG_OUT0_IDX + (enabled ? 0 : 1), false, false);
#else
    mockRoute(kPins[1], enabled ? 0 : 1);
#endif
    brakeMapped_ = enabled;
  }
  void releaseBrake(uint32_t now) {
    if (!brakeMapped_) return;
    forceDriveLow();
    routeBrake(false);
    brakeApplied_ = 0;
    drive_.applied = 0;
    drive_.stopped = now;
    drive_.waiting = true;
  }

  static int sign(int value) { return (value > 0) - (value < 0); }

  void writeDuty(int index, uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR < 3
    ledcWrite(index, duty);
#else
    ledcWrite(kPins[index], duty);
#endif
  }

  void output(int index, uint8_t duty) {
    if (attached_[index]) writeDuty(index, duty);
    else digitalWrite(kPins[index], LOW);
  }

  void coast(Axis& axis, int first, uint32_t now) {
    output(first, 0);
    output(first + 1, 0);
    if (axis.applied != 0) {
      axis.stopped = now;
      axis.waiting = true;
    }
    axis.applied = 0;
  }

  void updateAxis(Axis& axis, int first, uint32_t now) {
    if (axis.requested != 0 && uint32_t(now - axis.started) >= axis.duration) {
      axis.requested = 0;
    }
    if (axis.requested == 0) {
      coast(axis, first, now);
      return;
    }
    if (axis.applied != 0 && sign(axis.applied) != sign(axis.requested)) {
      coast(axis, first, now);
      return;
    }
    if (axis.waiting && uint32_t(now - axis.stopped) < kDirectionPauseMs) return;
    axis.waiting = false;
    const int magnitude = axis.requested < 0 ? -axis.requested : axis.requested;
    const uint8_t duty = (magnitude * 255 + 50) / 100;
    // Normal drive: inactive input LOW first. HIGH/HIGH is reserved for synchronized braking.
    if (axis.requested > 0) {
      output(first + 1, 0);
      output(first, duty);
    } else {
      output(first, 0);
      output(first + 1, duty);
    }
    axis.applied = axis.requested;
  }

  int brakeRequested_ = 0, brakeApplied_ = 0;
  bool brakeMapped_ = false;
  bool attached_[4] = {};
  bool ready_ = false;
  Axis drive_;
  Axis steer_;
};

#if __cplusplus < 201703L
// Arduino core 2.x uses C++11; arrays need an out-of-class definition.
constexpr uint8_t MotorControl::kPins[4];
#endif
