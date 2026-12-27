#pragma once
#include <stdio.h>
#include "DebugState.h"

inline void formatDriveSettingsJson(char* output, size_t size, const DriveSettings& settings) {
  snprintf(output, size,
    "{\"forward\":%lu,\"reverse\":%lu,\"steerMin\":%lu,\"steerMax\":%lu,"
    "\"triggerDeadzone\":%lu,\"steerDeadzone\":%lu,\"curve\":%lu,\"mode\":%lu,\"brake\":%lu}",
    (unsigned long)settings.forward, (unsigned long)settings.reverse,
    (unsigned long)settings.steerMin, (unsigned long)settings.steerMax,
    (unsigned long)settings.triggerDeadzone, (unsigned long)settings.steerDeadzone,
    (unsigned long)settings.curve, (unsigned long)settings.mode, (unsigned long)settings.brake);
}
inline void formatBatteryJson(char* output, size_t size, const BatteryReading& battery) {
  if (battery.valid && isfinite(battery.voltage) && isfinite(battery.adcVoltage))
    snprintf(output, size,
      "{\"voltage\":%.3f,\"adcVoltage\":%.3f,\"percentage\":%u,\"timestampMs\":%lu,\"valid\":true}",
      battery.voltage, battery.adcVoltage, static_cast<unsigned>(battery.percentage),
      static_cast<unsigned long>(battery.timestampMs));
  else
    snprintf(output, size,
      "{\"voltage\":null,\"adcVoltage\":null,\"percentage\":null,\"timestampMs\":%lu,\"valid\":false}",
      static_cast<unsigned long>(battery.timestampMs));
}
inline bool formatDebugJson(char* output, size_t size, const DebugSnapshot& s,
                            const char* token, const char* ip, int rssi, uint32_t heap, int resetReason) {
  char current[260], defaults[260], battery[220];
  formatBatteryJson(battery, sizeof(battery), s.battery);
  formatDriveSettingsJson(current, sizeof(current), s.settings);
  formatDriveSettingsJson(defaults, sizeof(defaults), DriveSettings{});
  const int count = snprintf(output, size,
    "{\"version\":\"%s\",\"token\":\"%s\",\"uptime\":%lu,\"connected\":%d,\"gamepad\":%d,"
    "\"reports\":%lu,\"otherReports\":%lu,\"hasReport\":%d,\"age\":%lu,\"gap\":%lu,\"maxGap\":%lu,\"maxLoop\":%lu,"
    "\"motorReady\":%d,\"motorsAllowed\":%d,\"armed\":%d,\"enabled\":%d,\"maintenance\":%d,"
    "\"x\":%d,\"rt\":%d,\"lt\":%d,\"a\":%d,\"b\":%d,\"rb\":%d,\"lb\":%d,"
    "\"requestedDrive\":%d,\"requestedSteer\":%d,\"appliedDrive\":%d,\"appliedSteer\":%d,\"requestedBrake\":%d,\"appliedBrake\":%d,"
    "\"ip\":\"%s\",\"rssi\":%d,\"heap\":%lu,\"resetReason\":%d,\"maxDrive\":%lu,\"maxSteer\":%lu,"
    "\"lastStop\":\"%s\",\"otaPending\":%d,\"canRollback\":%d,\"settings\":%s,\"defaults\":%s,\"battery\":%s}",
    kFirmwareVersion, token, (unsigned long)s.uptime, s.connected, s.gamepad,
    (unsigned long)s.reports, (unsigned long)s.otherReports, s.hasReport, (unsigned long)s.age,
    (unsigned long)s.gap, (unsigned long)s.maxGap, (unsigned long)s.maxLoop,
    s.motorReady, s.motorsAllowed, s.armed, s.enabled, s.maintenance,
    s.x, s.rt, s.lt, s.a, s.b, s.rb, s.lb,
    s.requestedDrive, s.requestedSteer, s.appliedDrive, s.appliedSteer, s.requestedBrake, s.appliedBrake,
    ip, rssi, (unsigned long)heap, resetReason,
    (unsigned long)(s.settings.forward * s.settings.modeScale() / 100), (unsigned long)s.settings.steerMax,
    stopReasonName(s.lastStop), s.otaPending, s.canRollback, current, defaults, battery);
  return count >= 0 && static_cast<size_t>(count) < size;
}
