#pragma once

#include <Arduino.h>

// HS-005 / HESTORE 10044679 / MOTH-5A. J2: D0, D1, D2, D3, GND.
class MotorControl {
 public:
  static constexpr uint8_t kPins[4] = {25, 26, 27, 14};
  static constexpr int kMaxDrivePercent = 100;
  static constexpr int kMaxSteerPercent = 50;
  static constexpr uint32_t kMaxDriveMs = 2000;
  static constexpr uint32_t kMaxSteerMs = 200;
  static constexpr uint32_t kDirectionPauseMs = 20;
  static constexpr bool kInvertDrive = false;
  static constexpr bool kInvertSteering = false;

  bool begin() {
    for (uint8_t pin : kPins) {
      digitalWrite(pin, LOW);
      pinMode(pin, OUTPUT);
    }
    for (int i = 0; i < 4; ++i) {
      attached_[i] = ledcAttach(kPins[i], 1000, 8);
      if (!attached_[i]) {
        stop();
        return false;
      }
      ledcWrite(kPins[i], 0);
    }
    ready_ = true;
    stop();
    return true;
  }

  // Signed PWM percent, not measured speed or steering position.
  bool command(int drive, int steer, uint32_t durationMs) {
    if (!ready_ || drive < -kMaxDrivePercent || drive > kMaxDrivePercent ||
        steer < -kMaxSteerPercent || steer > kMaxSteerPercent ||
        durationMs == 0 || durationMs > kMaxDriveMs) {
      stop();
      return false;
    }
    const uint32_t now = millis();
    drive_.requested = kInvertDrive ? -drive : drive;
    drive_.started = now;
    drive_.duration = durationMs;

    const int direction = sign(steer);
    if (direction == 0) {
      steeringLocked_ = false;
      lastSteerInput_ = 0;
      steer_.requested = 0;
    } else {
      if (direction != lastSteerInput_) {
        steeringLocked_ = false;
        steer_.started = now;
        steer_.duration = durationMs < kMaxSteerMs ? durationMs : kMaxSteerMs;
      }
      lastSteerInput_ = direction;
      steer_.requested = steeringLocked_ ? 0 : (kInvertSteering ? -steer : steer);
    }
    update();
    return true;
  }

  void update() {
    const uint32_t now = millis();
    updateAxis(drive_, 0, now, false);
    updateAxis(steer_, 2, now, true);
  }

  void stop() {
    const uint32_t now = millis();
    drive_.requested = 0;
    steer_.requested = 0;
    coast(drive_, 0, now);
    coast(steer_, 2, now);
    lastSteerInput_ = 0;
    steeringLocked_ = false;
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

  static int sign(int value) { return (value > 0) - (value < 0); }

  void output(int index, uint8_t duty) {
    if (attached_[index]) ledcWrite(kPins[index], duty);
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

  void updateAxis(Axis& axis, int first, uint32_t now, bool steering) {
    if (axis.requested != 0 && uint32_t(now - axis.started) >= axis.duration) {
      axis.requested = 0;
      if (steering) steeringLocked_ = true;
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
    // Inactive input LOW first: never drive both H-bridge inputs high.
    if (axis.requested > 0) {
      output(first + 1, 0);
      output(first, duty);
    } else {
      output(first, 0);
      output(first + 1, duty);
    }
    axis.applied = axis.requested;
  }

  bool attached_[4] = {};
  bool ready_ = false;
  bool steeringLocked_ = false;
  int lastSteerInput_ = 0;
  Axis drive_;
  Axis steer_;
};
