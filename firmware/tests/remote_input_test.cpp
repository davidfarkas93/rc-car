#include <cassert>
#include <cstdio>
#include "../rc_car_shield/RemoteInput.h"

int main() {
  RemoteInput remote;
  RemoteFrame f;
  assert(!remote.output(0).enabled);
  f.arm = true; f.forward = 1023; remote.receive(f, 0);
  assert(!remote.output(0).armed);
  f = {}; remote.receive(f, 1);
  f.arm = true; f.rb = true; remote.receive(f, 2);
  assert(remote.output(2).armed);  // RB does not prevent neutral arming.
  remote.disconnect();
  f = {}; remote.receive(f, 3); f.arm = true; remote.receive(f, 10000);
  assert(remote.output(20000).armed && remote.output(20000).enabled);
  f.arm = false; f.rb = false; f.forward = 1023; f.x = -512;
  remote.receive(f, 30000);
  assert(remote.output(30000).drive == 100 && remote.output(30000).steer == -100);
  assert(remote.output(90000).enabled);  // Unchanged held state survives 60s silence.
  assert(remote.output(90000).drive == 100 && remote.output(90000).steer == -100);
  f.x = 80; remote.receive(f, 90001); assert(remote.output(90001).steer == 0);
  f.x = 81; remote.receive(f, 90002); assert(remote.output(90002).steer == 25);
  f.x = 296; remote.receive(f, 90003); assert(remote.output(90003).steer == 62);
  f.x = 512; remote.receive(f, 90004); assert(remote.output(90004).steer == 100);
  f.x = -296; remote.receive(f, 90005); assert(remote.output(90005).steer == -62);
  f.reverse = 1023; remote.receive(f, 90006); assert(remote.output(90006).drive == 0);
  f.reverse = 0; f.rb = false; remote.receive(f, 90007);
  assert(remote.output(90007).enabled && remote.output(90007).drive == 100); // RB is optional.
  f.rb = true; remote.receive(f, 90008); assert(remote.output(90008).enabled);
  assert(remote.output(90008).drive == 0 && remote.output(90008).brake == 50);
  f.stop = true; remote.receive(f, 90009); assert(!remote.output(90009).armed);
  f.stop = false; remote.receive(f, 90010); assert(!remote.output(90010).enabled);
  remote.disconnect();
  f = {}; f.arm = true; remote.receive(f, 100000);
  assert(!remote.output(100000).armed);  // Held A on reconnect cannot arm.
  f.arm = false; remote.receive(f, 100001); f.arm = true; remote.receive(f, 100002);
  f.x = 513; remote.receive(f, 100003); assert(!remote.output(100003).armed);
  remote.disconnect();
  f = {}; remote.receive(f, UINT32_MAX - 100);
  f.arm = true; remote.receive(f, UINT32_MAX - 99);
  f.arm = false; f.rb = false; f.reverse = 1023; remote.receive(f, UINT32_MAX - 98);
  assert(remote.output(20000).enabled && remote.output(20000).drive == -100);
  remote.disconnect();
  assert(!remote.output(20001).enabled && !remote.output(20001).armed);
  remote.receive(f, 20002); assert(!remote.output(20002).enabled);
  std::puts("Remote state input: all checks passed");
}
