#include <cassert>
#include <cstdio>
#include "../rc_car_shield/MotorControl.h"
#include "../rc_car_shield/RemoteInput.h"

int main() {
  MotorControl motors;
  assert(motors.begin());
  RemoteInput remote;
  RemoteFrame frame;
  auto packet = [&](uint32_t now) {
    mockNow = now; remote.receive(frame, now);
    const auto output = remote.output(now);
    if (output.enabled) assert(motors.command(output.drive, output.steer, 250, output.brake));
    else motors.stop();
  };
  frame.rb = true; frame.forward = 1023; packet(0);
  assert(!motors.appliedBrake() && !mockDuty[25] && !mockDuty[26]); // Not armed.
  frame = {}; packet(1); frame.arm = true; packet(2);
  frame.arm = false; frame.forward = 1023; frame.x = 512; packet(3);
  assert(mockDuty[25] == 255 && !mockDuty[26] && mockDuty[27] == 255);
  frame.rb = true; packet(4);
  assert(motors.appliedBrake() == 50 && motors.appliedDrive() == 0);
  assert(mockPinChannels[25] == 0 && mockPinChannels[26] == 0);
  assert(mockDuty[25] == 128 && mockDuty[26] == 128 && mockDuty[27] == 255); // Steering still available.
  frame.reverse = 1023; packet(5); // Even conflicting triggers cannot override RB.
  assert(remote.output(5).drive == 0 && motors.appliedBrake() == 50);
  frame.rb = false; frame.lb = true; packet(6); // LB alone brakes.
  assert(motors.appliedBrake() == 50 && remote.output(6).drive == 0);
  frame.rb = true; packet(7); // Both held.
  frame.lb = false; packet(8); assert(motors.appliedBrake() == 50); // RB remains.
  frame.lb = true; frame.rb = false; packet(9); assert(motors.appliedBrake() == 50); // LB remains.
  frame.lb = false; packet(10); assert(!motors.appliedBrake());
  frame.lb = true; packet(11); assert(motors.appliedBrake() == 50);
  mockNow = 200; motors.update(); assert(motors.appliedBrake() == 50);
  mockNow = 261; motors.update(); // Lease expires even while the controller's state is latched.
  assert(motors.appliedBrake() == 0);
  for (auto pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  frame.forward = 0; frame.reverse = 0; packet(300);
  assert(motors.appliedBrake() == 50);
  frame.stop = true; packet(301);
  assert(!remote.output(301).armed && !motors.appliedBrake());
  for (auto pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  DriveSettings config; config.brake = 100;
  remote.configure(config); frame = {}; packet(320); frame.arm = true; packet(321);
  frame.arm = false; frame.reverse = 1023; packet(322);
  assert(mockDuty[26] == 255 && !mockDuty[25]);
  frame.rb = true; packet(323);
  assert(motors.appliedBrake() == 100 && mockDuty[25] == 255 && mockDuty[26] == 255);
  frame.rb = false; packet(324);
  assert(!mockDuty[25] && !mockDuty[26]);
  assert(mockPinChannels[26] == 1 && !motors.appliedBrake());
  mockNow = 343; motors.update(); assert(!mockDuty[26]);
  mockNow = 344; motors.update(); assert(mockDuty[26] == 255 && !mockDuty[25]);
  assert(!motors.command(100,0,250,100)); // Driving and braking are mutually exclusive.
  for (auto pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  assert(motors.command(0,0,250,1)); assert(mockDuty[25] == mockDuty[26] && mockDuty[25] > 0);
  motors.stop();
  assert(!motors.command(0,0,250,101));
  for (auto pin : MotorControl::kPins) assert(mockDuty[pin] == 0);
  std::puts("Brake: shared PWM, priority, forward/reverse transitions, steering, expiry, B and invalid commands passed");
}
