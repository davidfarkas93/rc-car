#pragma once
#include <string>
struct ControllerProperties {
  unsigned vendor_id = 0x0955, product_id = 0x7214;
  unsigned char btaddr[6] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xab};
};
struct Controller {
  bool gamepad = false, connected = true, data = false, rejected = false;
  int axis = 0, forward = 0, reverse = 0;
  bool buttonA = false, buttonB = false, buttonRB = false, buttonX = false, buttonLB = false;
  void disconnect() { rejected = true; connected = false; }
  bool isGamepad() { return gamepad; }
  bool isConnected() { return connected; }
  bool hasData() { return data; }
  ControllerProperties getProperties() { return {}; }
  std::string getModelName() { return "Android fallback"; }
  int axisX() { return axis; }
  int throttle() { return forward; }
  int brake() { return reverse; }
  bool a() { return buttonA; }
  bool b() { return buttonB; }
  bool x() { return buttonX; }
  bool l1() { return buttonLB; }
  bool r1() { return buttonRB; }
  unsigned buttons() { return 0; }
};
using ControllerPtr = Controller*;
struct BluepadStub {
  bool updated = false;
  void setup(void (*)(ControllerPtr), void (*)(ControllerPtr)) {}
  void enableVirtualDevice(bool) {}
  bool update() { return updated; }
  void forgetBluetoothKeys() {}
};
inline BluepadStub BP32;
