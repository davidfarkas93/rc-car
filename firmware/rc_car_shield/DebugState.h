#pragma once
#include <stdint.h>
#include "DriveSettings.h"
#include "EventLog.h"
#include "BatteryData.h"

constexpr const char* kFirmwareVersion = "shield-web-v10-battery";

// These are software states, not measured motor speed/current/steering angle.
struct DebugSnapshot {
  DriveSettings settings;
  BatteryReading battery;
  StopReason lastStop = StopReason::Boot;
  bool otaPending = false, canRollback = false, maintenance = false;
  uint32_t uptime = 0, reports = 0, otherReports = 0, age = 0;
  uint32_t gap = 0, maxGap = 0, maxLoop = 0;
  bool connected = false, gamepad = false, hasReport = false;
  bool motorReady = false, motorsAllowed = false, armed = false, enabled = false;
  int x = 0, rt = 0, lt = 0;
  bool a = false, b = false, rb = false, lb = false;
  int requestedDrive = 0, requestedSteer = 0, appliedDrive = 0, appliedSteer = 0;
  int requestedBrake = 0, appliedBrake = 0;
};

// All reads/writes are protected by WebDebug's short cross-core critical section.
class DebugRequests {
 public:
  enum Action { None, Stop, Disable, Enable };
  void request(Action action) {
    // A pending STOP/disable cannot be overwritten by enable before the loop sees it.
    if (action == Disable || pending_ == None ||
        (action == Stop && pending_ == Enable)) pending_ = action;
  }
  Action take() { const Action action = pending_; pending_ = None; return action; }
  void lockForMaintenance() { locked_ = true; acknowledged_ = false; request(Disable); }
  bool locked() const { return locked_; }
  void acknowledgeStopped() { if (locked_) acknowledged_ = true; }
  bool stopped() const { return acknowledged_; }
 private:
  Action pending_ = None;
  bool locked_ = false, acknowledged_ = false;
};
