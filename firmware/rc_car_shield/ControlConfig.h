#pragma once

// Compiled defaults for first boot; saved web tuning overrides them.
// The physical PWM bound is independent of the adjustable defaults.
namespace ControlConfig {
constexpr int kPwmLimitPercent = 100;
constexpr int kMaxDrivePercent = 100;
constexpr int kMaxSteerPercent = 100;
constexpr int kMinSteerPercent = 25;

static_assert(kMaxDrivePercent >= 0 && kMaxDrivePercent <= 100,
              "Drive PWM must be between 0 and 100");
static_assert(kMinSteerPercent >= 0 && kMinSteerPercent <= kMaxSteerPercent &&
                  kMaxSteerPercent <= 100,
              "Steering PWM must satisfy 0 <= min <= max <= 100");
}
