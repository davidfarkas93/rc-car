#include "../rc_car_serial/MotorControl.h"
#include <cstdio>

bool stopped() { return !(mockDuty[25] || mockDuty[26] || mockDuty[27] || mockDuty[14]); }
int main() {
  MotorControl m;
  assert(m.begin() && stopped());
  assert(m.command(30, 0, 300));
  assert(mockDuty[25] && !mockDuty[26]);
  mockNow = 299; m.update(); assert(mockDuty[25]);
  mockNow = 300; m.update(); assert(stopped());

  // Reversal and STOP followed immediately by reverse both enforce coast time.
  mockNow = 400; assert(m.command(30, 0, 300));
  mockNow = 410; assert(m.command(-30, 0, 300)); assert(stopped());
  mockNow = 429; m.update(); assert(stopped());
  mockNow = 430; m.update(); assert(mockDuty[26] && !mockDuty[25]);
  m.stop(); assert(stopped());
  assert(m.command(30, 0, 300)); assert(stopped());
  mockNow = 450; m.update(); assert(mockDuty[25]);

  // Steering remains capped at 200ms even if same-direction commands repeat.
  m.stop(); mockNow = 500; assert(m.command(0, -30, 1000));
  assert(mockDuty[14]);
  mockNow = 650; assert(m.command(0, -30, 1000));
  mockNow = 700; m.update(); assert(stopped());
  mockNow = 800; assert(m.command(0, -30, 1000)); assert(stopped());
  m.stop(); mockNow = 900; assert(m.command(0, -30, 120)); assert(mockDuty[14]);
  mockNow = 1020; m.update(); assert(stopped());

  // Driver boundaries. Serial limits are covered by serial_limits_test.cpp.
  assert(m.command(100, 0, 2000));
  assert(!m.command(101, 0, 100)); assert(stopped());
  assert(!m.command(0, 51, 100)); assert(stopped());
  assert(!m.command(10, 0, 0)); assert(stopped());
  assert(!m.command(10, 0, 2001)); assert(stopped());

  // Unsigned elapsed time is valid across the millis() wraparound.
  mockNow = UINT32_MAX - 49; assert(m.command(30, 0, 100));
  mockNow = 49; m.update(); assert(mockDuty[25]);
  mockNow = 50; m.update(); assert(stopped());

  failedPin = 27;
  MotorControl failed;
  assert(!failed.begin()); assert(stopped());
  assert(!failed.command(30, 0, 100)); assert(stopped());
  std::puts("PASS: boot, pulse timeout, reversal, steering latch, limits, millis wrap, PWM init failure; no dual-high bridge inputs.");
}
