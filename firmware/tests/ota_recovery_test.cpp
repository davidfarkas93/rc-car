#define ARDUINO_ARCH_ESP32
#include <cassert>
#include <cstdint>
#include <cstdio>
inline uint32_t now = 0;
inline uint32_t millis() { return now; }
#include "../rc_car_shield/OtaRecovery.h"
int main() {
  assert(verifyRollbackLater()); // Prevent Arduino's unconditional early approval.
  OtaRecovery recovery; recovery.begin(); assert(recovery.pending());
  recovery.tick(0, true); recovery.tick(29999, true); assert(!confirmed && !rejected);
  recovery.tick(30000, true); assert(confirmed == 1 && !recovery.pending());
  assert(recovery.canRollback() && recovery.selectPrevious() && selected == 1);
  const auto before = imageChecks;
  for (int i = 0; i < 1000; ++i) assert(recovery.canRollback());
  assert(imageChecks == before); // Never verify an entire image per motor loop.
  recovery.tick(40000, true); assert(confirmed == 1 && watchdogResets >= 4);
  otaState = ESP_OTA_IMG_PENDING_VERIFY;
  OtaRecovery unstable; unstable.begin(); unstable.tick(0, true);
  unstable.tick(29000, false); unstable.tick(30000, true); unstable.tick(59000, true);
  assert(unstable.pending()); unstable.tick(60000, true); assert(confirmed == 2);
  otaState = ESP_OTA_IMG_PENDING_VERIFY;
  OtaRecovery failed; failed.begin(); failed.tick(0, false); failed.tick(120000, false);
  assert(failed.failed() && rejected == 1 && failed.pending());
  failed.tick(121000, false); assert(rejected == 1);
  otaState = ESP_OTA_IMG_VALID;
  OtaRecovery normal; normal.begin(); assert(!normal.pending());
  rollbackPossible = false; normal.begin(); assert(!normal.canRollback() && !normal.selectPrevious());
  std::puts("OTA recovery: delayed approval, continuous health, watchdog, failure rollback and manual selection passed");
}
