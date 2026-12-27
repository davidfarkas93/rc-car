#pragma once
#include <stdint.h>
#include <stddef.h>

enum class StopReason { Boot, ButtonB, SerialStop, WebStop, Disabled, Disconnected,
                        InvalidInput, OtherInput, SettingsChanged, ModeChanged, Maintenance, PwmError };
inline const char* stopReasonName(StopReason reason) {
  switch (reason) {
    case StopReason::Boot: return "BOOT";
    case StopReason::ButtonB: return "B_BUTTON";
    case StopReason::SerialStop: return "SERIAL_STOP";
    case StopReason::WebStop: return "WEB_STOP";
    case StopReason::Disabled: return "MOTORS_DISABLED";
    case StopReason::Disconnected: return "BLUETOOTH_DISCONNECTED";
    case StopReason::InvalidInput: return "INVALID_INPUT";
    case StopReason::OtherInput: return "NON_GAMEPAD_INPUT";
    case StopReason::SettingsChanged: return "SETTINGS_CHANGED";
    case StopReason::ModeChanged: return "MODE_CHANGED";
    case StopReason::Maintenance: return "MAINTENANCE";
    case StopReason::PwmError: return "PWM_ERROR";
  }
  return "UNKNOWN";
}
enum class EventCode { Boot, Stop, Connected, Armed, Mode, Settings, OtaStart, OtaReady,
                       OtaError, Trial, Confirmed, Rollback, Brake };
inline const char* eventName(EventCode code) {
  switch (code) {
    case EventCode::Boot: return "BOOT";
    case EventCode::Stop: return "STOP";
    case EventCode::Connected: return "BLUETOOTH_CONNECTED";
    case EventCode::Armed: return "ARMED";
    case EventCode::Mode: return "MODE";
    case EventCode::Settings: return "SETTINGS_SAVED";
    case EventCode::OtaStart: return "OTA_START";
    case EventCode::OtaReady: return "OTA_READY";
    case EventCode::OtaError: return "OTA_ERROR";
    case EventCode::Trial: return "OTA_TRIAL";
    case EventCode::Confirmed: return "OTA_CONFIRMED";
    case EventCode::Brake: return "BRAKE_PWM";
    case EventCode::Rollback: return "ROLLBACK";
  }
  return "UNKNOWN";
}
struct LogEvent { uint32_t sequence = 0, ms = 0; EventCode code = EventCode::Boot; int value = 0; };
class EventLog {
 public:
  static constexpr size_t kCapacity = 96;
  void append(uint32_t ms, EventCode code, int value = 0) {
    LogEvent event; event.sequence = ++sequence_; event.ms = ms; event.code = code; event.value = value;
    events_[next_] = event;
    next_ = (next_ + 1) % kCapacity;
    if (count_ < kCapacity) ++count_;
  }
  size_t size() const { return count_; }
  LogEvent at(size_t index) const {
    return index < count_ ? events_[(next_ + kCapacity - count_ + index) % kCapacity] : LogEvent{};
  }
 private:
  LogEvent events_[kCapacity];
  size_t next_ = 0, count_ = 0;
  uint32_t sequence_ = 0;
};
