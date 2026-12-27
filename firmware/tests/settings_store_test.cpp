#define ARDUINO_ARCH_ESP32
#include <cassert>
#include <cstdio>
#include "../rc_car_shield/SettingsStore.h"
int main() {
  SettingsStore store;
  assert(store.load().forward == 100); // First boot defaults.
  DriveSettings settings; settings.forward = 63; settings.reverse = 37; settings.curve = 80; settings.mode = 0;
  assert(store.save(settings));
  SettingsStore reboot;
  assert(reboot.load().checksum() == settings.checksum());
  auto valid = stored;
  stored.back() ^= 1; assert(reboot.load().forward == 100); // Corrupt record.
  stored = valid; stored[0] = 3; assert(reboot.load().forward == 100); // Unknown schema.
  stored = valid; stored.pop_back(); assert(reboot.load().forward == 100); // Truncated.
  stored = valid; failSave = true; settings.forward = 12;
  assert(!store.save(settings)); assert(reboot.load().forward == 63); // Old value retained.
  failSave = false; failOpen = true; assert(!store.save(settings));
  assert(reboot.load().forward == 100);
  failOpen = false; stored.clear();
  uint32_t old[10] = {1,63,37,25,100,60,80,80,0,2166136261u};
  for (int i=1;i<=8;++i) { old[9] ^= old[i]; old[9] *= 16777619u; }
  const auto bytes = reinterpret_cast<const unsigned char*>(old);
  legacyStored.assign(bytes, bytes + sizeof(old));
  auto migrated = reboot.load();
  assert(migrated.forward == 63 && migrated.reverse == 37 && migrated.curve == 80 && migrated.brake == 50);
  auto oldCopy = legacyStored;
  migrated.brake = 75; assert(reboot.save(migrated));
  assert(reboot.load().brake == 75 && legacyStored == oldCopy); // v7 rollback key retained.
  std::puts("Settings persistence: reboot, corrupt/schema/truncated records, failed save checks passed");
}
