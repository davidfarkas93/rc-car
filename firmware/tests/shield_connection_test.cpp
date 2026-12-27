#include <cassert>
#include <cstdio>
#include "../rc_car_shield/rc_car_shield.ino"

int main() {
  setup();
  assert(Serial.txBufferSize == 0);
  assert(mockAdcPin == 34 && mockAdcResolution == 12 && mockAdcAttenuation == ADC_11db);
  Controller pad;
  onConnectedController(&pad);
  // Generic Android devices can still have an unknown class on connection.
  assert(controller == &pad && !pad.rejected);
  assert(!receivedGamepadData && motorsAllowed);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  pad.data = true;
  BP32.updated = true;
  // Unknown/non-gamepad reports must not be interpreted as movement.
  pad.forward = 1023; pad.buttonA = true; pad.buttonRB = true;
  loop();
  assert(!remote.output(mockNow).armed);
  assert(!receivedGamepadData && !pad.rejected);
  assert(otherReports == 1 && gamepadReports == 0);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  // The first parsed report now identifies the device as a gamepad.
  pad.gamepad = true;
  pad.forward = 0; pad.buttonA = false; pad.buttonRB = false;
  loop();
  assert(receivedGamepadData);
  assert(gamepadReports == 1);
  assert(Serial.output.find("GAMEPAD_DATA_OK") != std::string::npos);
  mockNow += 5000;  // Idle P2920 sends no reports before the first A press.
  pad.buttonA = true; loop();
  assert(remote.output(mockNow).armed);
  BP32.updated = false;
  mockNow += 5000; loop();
  assert(remote.output(mockNow).armed && remote.output(mockNow).enabled);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  BP32.updated = true;
  pad.buttonA = false; pad.buttonRB = false; pad.forward = 1023; loop();
  assert(remote.output(mockNow).enabled);
  // Verified controller inputs now reach the motor outputs in the full sketch.
  assert(mockDuty[25] > 0 && mockDuty[26] == 0);
  pad.buttonLB = true; loop();
  assert(motors.appliedBrake() == 50 && motors.appliedDrive() == 0);
  pad.buttonRB = true; loop();
  pad.buttonLB = false; loop();
  assert(mockDuty[25] == mockDuty[26] && mockDuty[25] > 0);
  assert(motors.appliedBrake() == 50 && motors.appliedDrive() == 0);
  // A held brake survives report silence, like held throttle.
  BP32.updated = false; mockNow += 100; loop();
  assert(motors.appliedBrake() == 50);
  BP32.updated = true;
  pad.buttonRB = false; loop();
  assert(motors.appliedBrake() == 0 && mockDuty[25] == 0 && mockDuty[26] == 0);
  mockNow += MotorControl::kDirectionPauseMs; loop();
  assert(mockDuty[25] > 0 && mockDuty[26] == 0); // Held throttle resumes after brake release.
  pad.forward = 0; loop();
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  mockNow += MotorControl::kDirectionPauseMs;
  pad.forward = 1023; loop();
  assert(mockDuty[25] > 0);
  pad.buttonB = true; loop();
  assert(!remote.output(mockNow).armed);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  pad.buttonB = false; pad.buttonRB = false; pad.forward = 0; loop();
  mockNow += MotorControl::kDirectionPauseMs;
  pad.buttonA = true; loop();
  pad.buttonA = false; pad.buttonRB = false; pad.forward = 1023; loop();
  assert(mockDuty[25] > 0);
  BP32.updated = false;
  // No new reports for a minute: held drive remains powered while connected.
  for (int i = 0; i < 600; ++i) { mockNow += 100; loop(); }
  assert(mockDuty[25] > 0 && remote.output(mockNow).enabled);
  assert(Serial.output.find("Battery: 7.76 V (ADC: 1.94 V)") != std::string::npos);
  assert(battery.reading(mockNow).valid);
  // Link loss stops even without a new HID report or callback.
  pad.connected = false; loop();
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  assert(!remote.output(mockNow).armed);
  pad.connected = true; BP32.updated = true; loop();
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  // Serial diagnostic mode and re-enabling both stop and disarm the car.
  Serial.input = "d"; loop();
  assert(!motorsAllowed);
  pad.buttonRB = false; pad.forward = 0; loop();
  pad.buttonA = true; loop();
  pad.buttonA = false; pad.buttonRB = false; pad.forward = 1023; loop();
  assert(remote.output(mockNow).enabled);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  Serial.input = "e"; loop();
  assert(motorsAllowed && !remote.output(mockNow).armed);
  mockNow += MotorControl::kDirectionPauseMs;
  loop();
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  pad.buttonRB = false; pad.forward = 0; loop();
  pad.buttonA = true; loop();
  pad.buttonA = false; pad.buttonRB = false; pad.forward = 1023; loop();
  assert(mockDuty[25] > 0);
  Controller second;
  onConnectedController(&second);
  assert(second.rejected && controller == &pad);
  // A web STOP must stop both outputs and clear arming in the real loop.
  web.requestAction(DebugRequests::Stop); loop();
  assert(!remote.output(mockNow).armed);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  web.requestAction(DebugRequests::Disable); loop();
  assert(!motorsAllowed);
  web.requestAction(DebugRequests::Enable); loop();
  assert(motorsAllowed && !remote.output(mockNow).armed);
  // Settings persistence must happen with acknowledged zero output. Applying
  // a new configuration disarms, and an interrupted save preserves old tuning.
  DriveSettings tuning; tuning.forward = 55; tuning.reverse = 33;
  assert(web.beginSettingsChange());
  assert(web.controlLocked() && !web.settingsStopped());
  loop(); assert(web.settingsStopped());
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  web.finishSettingsChange(tuning, true); loop();
  assert(remote.settings().forward == 55 && !remote.output(mockNow).armed);
  assert(web.beginSettingsChange()); loop();
  tuning.forward = 20; web.finishSettingsChange(tuning, false); loop();
  assert(remote.settings().forward == 55 && !remote.output(mockNow).armed);
  // Re-arm and run, then request OTA from the HTTP task. No acknowledgement
  // is possible until the loop has physically written zero to all PWM pins.
  pad.buttonRB = false; pad.forward = 0; pad.buttonA = false; loop();
  pad.buttonA = true; loop();
  mockNow += MotorControl::kDirectionPauseMs;
  pad.buttonA = false; pad.buttonRB = false; pad.forward = 1023; loop();
  assert(mockDuty[25] > 0);
  pad.buttonRB = true; loop();
  assert(motors.appliedBrake() > 0);
  web.requestMaintenance();
  assert(web.maintenance() && !web.stoppedForMaintenance());
  loop();
  assert(web.stoppedForMaintenance() && !motorsAllowed && !remote.output(mockNow).armed);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  // Neither serial e, a web enable, nor subsequent A/RB reports can escape
  // the maintenance lock (also remains locked after an interrupted upload).
  Serial.input = "e"; web.requestAction(DebugRequests::Enable); loop();
  pad.buttonRB = false; pad.forward = 0; pad.buttonA = false; loop();
  pad.buttonA = true; loop();
  pad.buttonA = false; pad.buttonRB = false; pad.forward = 1023; loop();
  assert(!motorsAllowed && !remote.output(mockNow).armed);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  onDisconnectedController(&pad);
  assert(controller == nullptr && !receivedGamepadData);
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  std::puts("SHIELD connection regression: all checks passed");
}
