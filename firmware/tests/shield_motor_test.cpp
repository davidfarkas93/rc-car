#include <cassert>
#include <cstdio>
#include "../rc_car_shield/MotorControl.h"
#include "../rc_car_shield/RemoteInput.h"

int main() {
  MotorControl motors;
  RemoteInput remote;
  assert(motors.begin());
  RemoteFrame f;
  auto packet = [&](uint32_t now) {
    mockNow = now;
    motors.update();
    remote.receive(f, now);
    auto out = remote.output(now);
    if (out.enabled) assert(motors.command(out.drive, out.steer, 250, out.brake));
    else motors.stop();
    motors.update();
  };
  packet(0);
  f.arm = true; packet(1);
  f.arm = false; f.rb = false; f.forward = 1023; f.x = 512;
  packet(2);
  assert(mockDuty[25] && mockDuty[27]);
  assert(mockDuty[25] == 255 && mockDuty[27] == 255);  // Full inputs reach 100% PWM.
  packet(100); packet(200); packet(202);
  assert(mockDuty[25] && mockDuty[27]);  // Held steering continues beyond 200 ms.
  packet(250);
  assert(mockDuty[27]);
  f.x = 0; packet(260);
  assert(!mockDuty[27] && !mockDuty[14]);  // Centering the stick stops steering.
  f.x = 512; packet(280);
  assert(mockDuty[27]);
  f.x = -512; packet(281);
  assert(!mockDuty[27] && !mockDuty[14]);
  mockNow = 300; motors.update(); assert(!mockDuty[14]);
  mockNow = 301; motors.update(); assert(mockDuty[14]);
  // The hardware lease still expires without control-loop renewal.
  mockNow = 531; motors.update();
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  assert(remote.output(mockNow).enabled);  // HID state itself is latched.
  remote.disconnect();
  packet(1282);
  assert(!mockDuty[25]);  // Disconnection clears arming; reports cannot restart.
  f = {}; packet(1283); f.arm = true; packet(1284);
  f.arm = false; f.rb = false; f.forward = 1023; packet(1301);
  assert(mockDuty[25]);
  f.forward = 0; f.reverse = 1023; packet(1302);
  assert(!mockDuty[25] && !mockDuty[26]);
  mockNow = 1321; motors.update(); assert(!mockDuty[26]);
  mockNow = 1322; motors.update(); assert(mockDuty[26]);
  remote.disconnect(); motors.stop();
  for (uint8_t pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  std::puts("SHIELD motor integration: all checks passed");
}
