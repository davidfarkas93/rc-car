#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "../rc_car_shield/RemoteInput.h"
#include "../rc_car_shield/EventLog.h"
#include "../rc_car_shield/OtaRecovery.h"
#include "../rc_car_shield/DebugJson.h"

int main() {
  DriveSettings settings;
  const char* full = "forward=90&reverse=40&steerMin=20&steerMax=80&triggerDeadzone=70&steerDeadzone=100&curve=60&mode=1&brake=50";
  assert(parseDriveSettings(full, settings));
  assert(settings.forward == 90 && settings.reverse == 40 && settings.curve == 60 && settings.mode == 1);
  const uint32_t original = settings.checksum();
  for (const char* invalid : {"forward=40", "forward=-1", "", "mode=1&mode=2", "forward=1.5", "forward=42949672960", "x=5"}) {
    assert(!parseDriveSettings(invalid, settings)); assert(settings.checksum() == original);
  }
  assert(!parseDriveSettings("forward=101&reverse=40&steerMin=20&steerMax=80&triggerDeadzone=70&steerDeadzone=100&curve=60&mode=1&brake=50", settings));
  assert(!parseDriveSettings("forward=90&reverse=40&steerMin=81&steerMax=80&triggerDeadzone=70&steerDeadzone=100&curve=60&mode=1&brake=50", settings));
  assert(!parseDriveSettings("forward=90&reverse=40&steerMin=20&steerMax=80&triggerDeadzone=70&steerDeadzone=100&curve=60&mode=1&brake=0", settings));
  assert(!parseDriveSettings("forward=90&reverse=40&steerMin=20&steerMax=80&triggerDeadzone=70&steerDeadzone=100&curve=60&mode=1&brake=101", settings));
  RemoteInput remote;
  settings = DriveSettings{}; settings.reverse = 45;
  assert(remote.configure(settings));
  RemoteFrame f;
  auto receive = [&] { remote.receive(f, 0); };
  receive(); f.arm = true; receive(); f.arm = false; f.forward = 1023; receive();
  assert(remote.output(0).drive == 100);
  for (int value = 0; value <= 1023; ++value) {
    f.forward = value; receive();
    assert(remote.output(0).drive == (value <= 60 ? 0 : (value - 60) * 100 / 963));
  }
  f.forward = 0; f.reverse = 1023; receive(); assert(remote.output(0).drive == -45);
  // Nonlinear curve is monotonic, preserves zero and full-scale cap.
  settings.curve = 100; remote.configure(settings);
  f = {}; receive(); f.arm = true; receive(); f.arm = false;
  int previous = -1;
  for (int trigger = 0; trigger <= 1023; ++trigger) {
    f.forward = trigger; receive(); const int output = remote.output(0).drive;
    assert(output >= previous && output <= 100); previous = output;
  }
  assert(previous == 100);
  f.forward = 541; receive(); assert(remote.output(0).drive >= 24 && remote.output(0).drive <= 25);
  // Changing tuning always clears arming; invalid tuning changes nothing.
  settings.forward = 50; remote.configure(settings); assert(!remote.output(0).armed);
  settings.forward = 101; assert(!remote.configure(settings)); assert(remote.settings().forward == 50);
  settings = DriveSettings{}; remote.configure(settings);
  f = {}; f.cycleMode = true; receive(); assert(remote.mode() == 2); // Held on connect ignored.
  f.cycleMode = false; receive(); f.arm = true; receive(); assert(remote.output(0).armed);
  f.arm = false; f.forward = 100; f.cycleMode = true; receive(); assert(remote.mode() == 2); // No change at throttle.
  f.forward = 0; receive(); assert(remote.mode() == 2); // Must release/repress X.
  f.cycleMode = false; receive(); f.cycleMode = true; receive();
  assert(remote.mode() == 0 && !remote.output(0).armed);
  receive(); assert(remote.mode() == 0); // Held X does not cycle repeatedly.
  f = {}; receive(); f.arm = true; receive(); f.arm = false; f.forward = 1023; receive();
  assert(remote.output(0).drive == 40);
  f.forward = 0; f.cycleMode = false; receive(); f.cycleMode = true; receive();
  assert(remote.mode() == 1 && !remote.output(0).armed);
  EventLog log;
  for (size_t i = 0; i < 200; ++i) log.append(i, EventCode::Mode, i%3);
  assert(log.size() == 96 && log.at(0).sequence == 105 && log.at(95).sequence == 200);
  TrialHealth health;
  assert(!health.healthy(100, true)); assert(!health.healthy(30099, true)); assert(health.healthy(30100, true));
  assert(!health.healthy(30101, false)); assert(!health.healthy(30102, true));
  TrialHealth overflow;
  assert(!overflow.healthy(UINT32_MAX-100, true)); assert(overflow.healthy(30000, true));
  DebugSnapshot snapshot; snapshot.lb = true; snapshot.lastStop = StopReason::SettingsChanged; snapshot.settings = settings;
  char json[2600]; assert(formatDebugJson(json, sizeof(json), snapshot, "test", "192.0.2.1", -50, 100000, 1));
  char small[8]; assert(!formatDebugJson(small, sizeof(small), snapshot, "test", "192.0.2.1", -50, 100000, 1));
  std::puts(json);
  std::fprintf(stderr, "Tuning, parser, mode switching, event ring and boot-health tests passed\n");
}
