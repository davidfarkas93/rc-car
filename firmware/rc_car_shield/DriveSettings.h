#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "ControlConfig.h"

struct DriveSettings {
  uint32_t forward = ControlConfig::kMaxDrivePercent, reverse = ControlConfig::kMaxDrivePercent;
  uint32_t steerMin = ControlConfig::kMinSteerPercent, steerMax = ControlConfig::kMaxSteerPercent;
  uint32_t triggerDeadzone = 60, steerDeadzone = 80, curve = 0, mode = 2, brake = 50;
  bool valid() const {
    return forward <= 100 && reverse <= 100 && steerMin <= steerMax && steerMax <= 100 &&
           triggerDeadzone <= 300 && steerDeadzone <= 250 && curve <= 100 && mode <= 2 && brake >= 1 && brake <= 100;
  }
  uint32_t checksum() const {
    uint32_t hash = 2166136261u;
    const uint32_t values[] = {forward, reverse, steerMin, steerMax, triggerDeadzone, steerDeadzone, curve, mode, brake};
    for (uint32_t value : values) { hash ^= value; hash *= 16777619u; }
    return hash;
  }
  int modeScale() const { return mode == 0 ? 40 : mode == 1 ? 75 : 100; }
  const char* modeName() const { return mode == 0 ? "Finom" : mode == 1 ? "Normal" : "Teljes"; }
};

// Strict, bounded form parser: exactly nine unsigned integer fields;
// duplicate, unknown, missing, fractional and out-of-range values are rejected.
inline bool parseDriveSettings(const char* form, DriveSettings& result) {
  DriveSettings parsed;
  const char* keys[] = {"forward", "reverse", "steerMin", "steerMax", "triggerDeadzone", "steerDeadzone", "curve", "mode", "brake"};
  uint32_t* fields[] = {&parsed.forward, &parsed.reverse, &parsed.steerMin, &parsed.steerMax,
                       &parsed.triggerDeadzone, &parsed.steerDeadzone, &parsed.curve, &parsed.mode, &parsed.brake};
  unsigned seen = 0;
  while (*form) {
    const char* equals = strchr(form, '=');
    if (!equals) return false;
    int index = -1;
    for (int i = 0; i < 9; ++i)
      if (static_cast<size_t>(equals - form) == strlen(keys[i]) && !strncmp(form, keys[i], equals - form)) index = i;
    if (index < 0 || (seen & (1u << index))) return false;
    form = equals + 1;
    if (*form < '0' || *form > '9') return false;
    uint32_t value = 0;
    while (*form >= '0' && *form <= '9') {
      value = value * 10 + (*form++ - '0');
      if (value > 1023) return false;
    }
    *fields[index] = value;
    seen |= 1u << index;
    if (!*form) break;
    if (*form++ != '&' || !*form) return false;
  }
  if (seen != 511 || !parsed.valid()) return false;
  result = parsed;
  return true;
}
