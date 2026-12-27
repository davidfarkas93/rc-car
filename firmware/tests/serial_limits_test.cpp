// Serial commands have tighter limits than the general motor driver.
#include "../rc_car_serial/rc_car_serial.ino"
#include <cassert>

static void send(const char* line) {
  Serial.input = line;
  Serial.input += '\n';
  loop();
}

int main() {
  setup();
  for (const char* invalid : {"f 51 100", "m -51 0 100", "m 0 51 100", "f 10 1001"}) {
    mockNow += 20;  // Finish the enforced coast interval between test cases.
    send("f 50 1000");
    assert(mockDuty[25] > 0);
    send(invalid);
    for (int pin : {25, 26, 27, 14}) assert(mockDuty[pin] == 0);
  }
}
