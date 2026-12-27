#pragma once
#include <stdint.h>
#include "ControlConfig.h"
#include "DriveSettings.h"

// Bluepad32 normalized inputs. No motor I/O in this class.
struct RemoteFrame {
  int x = 0;
  int forward = 0;
  int reverse = 0;
  bool arm = false;
  bool stop = false;
  bool rb = false;
  bool lb = false;
  bool cycleMode = false;
};

class RemoteInput {
 public:
  struct Output {
    int drive = 0;
    int steer = 0;
    int brake = 0;
    bool armed = false;
    bool enabled = false;
  };

  bool configure(const DriveSettings& settings) {
    if (!settings.valid()) return false;
    settings_ = settings;
    disconnect();
    return true;
  }
  DriveSettings settings() const { return settings_; }
  int mode() const { return settings_.mode; }

  void disconnect() {
    armed_ = false;
    received_ = false;
    previousArm_ = false;
    armReleased_ = false;
    modeReleased_ = false;
    previousMode_ = false;
  }

  // HID reports describe state changes. Hold the state until the next report;
  // the caller must disconnect() when Bluetooth reports link loss.
  void receive(const RemoteFrame& frame, uint32_t /*now*/) {
    received_ = true;
    frame_ = frame;
    valid_ = frame.x >= -512 && frame.x <= 512 &&
             frame.forward >= 0 && frame.forward <= 1023 &&
             frame.reverse >= 0 && frame.reverse <= 1023;
    const bool neutral = frame.forward <= static_cast<int>(settings_.triggerDeadzone) &&
                         frame.reverse <= static_cast<int>(settings_.triggerDeadzone) &&
                         frame.x >= -static_cast<int>(settings_.steerDeadzone) &&
                         frame.x <= static_cast<int>(settings_.steerDeadzone);
    const bool changeMode = valid_ && neutral && !frame.rb && !frame.lb && !frame.stop && frame.cycleMode && !previousMode_ && modeReleased_;
    previousMode_ = frame.cycleMode;
    if (valid_) modeReleased_ = !frame.cycleMode;
    if (changeMode) { settings_.mode = (settings_.mode + 1) % 3; armed_ = false; }
    if (!valid_ || frame.stop || changeMode) armed_ = false;
    else if (frame.arm && !previousArm_ && armReleased_ &&
             neutral) armed_ = true;
    previousArm_ = frame.arm;
    if (valid_) armReleased_ = !frame.arm;

  }

  Output output(uint32_t /*now*/) const {
    Output result;
    result.armed = armed_;
    if (!received_ || !valid_) return result;
    if (!armed_ || frame_.stop) return result;
    result.enabled = true;
    // Conflicting triggers mean no drive rather than selecting a direction.
    if (!(frame_.forward > static_cast<int>(settings_.triggerDeadzone) && frame_.reverse > static_cast<int>(settings_.triggerDeadzone)))
      result.drive = trigger(frame_.forward, settings_.forward) - trigger(frame_.reverse, settings_.reverse);
    if (frame_.rb || frame_.lb) { result.drive = 0; result.brake = settings_.brake; }
    const int magnitude = frame_.x < 0 ? -frame_.x : frame_.x;
    if (magnitude > static_cast<int>(settings_.steerDeadzone)) {
      // Latched state sustains a held stick; use the shared PWM limits.
      const int pwm = settings_.steerMin +
                      (magnitude - settings_.steerDeadzone) *
                          (settings_.steerMax - settings_.steerMin) /
                          (512 - settings_.steerDeadzone);
      result.steer = frame_.x < 0 ? -pwm : pwm;
    }
    return result;
  }

 private:
  int trigger(int value, int maximum) const {
    if (value <= static_cast<int>(settings_.triggerDeadzone)) return 0;
    const int64_t travel = value - settings_.triggerDeadzone;
    const int64_t range = 1023 - settings_.triggerDeadzone;
    // Blend linear/quadratic without intermediate rounding; default curve=0
    // exactly preserves v6's trigger mapping, including full-travel output.
    const int64_t shaped = travel * range * (100 - settings_.curve) + travel * travel * settings_.curve;
    return static_cast<int>(shaped * maximum * settings_.modeScale() / (range * range * 100 * 100));
  }
  DriveSettings settings_;
  bool previousMode_ = false, modeReleased_ = false;
  RemoteFrame frame_;
  bool previousArm_ = false;
  bool armReleased_ = false;
  bool armed_ = false;
  bool received_ = false;
  bool valid_ = false;
};
