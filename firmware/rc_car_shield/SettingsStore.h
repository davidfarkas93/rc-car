#pragma once
#include "DriveSettings.h"
#ifdef ARDUINO_ARCH_ESP32
#include <Preferences.h>
#endif

class SettingsStore {
 public:
  DriveSettings load() {
    DriveSettings defaults;
#ifdef ARDUINO_ARCH_ESP32
    Preferences storage;
    if (!storage.begin("rc-tuning", true)) return defaults;
    Record record;
    const bool read = storage.getBytesLength("settings2") == sizeof(record) &&
                      storage.getBytes("settings2", &record, sizeof(record)) == sizeof(record);
    if (read && record.schema == 2 && record.settings.valid() && record.crc == record.settings.checksum()) {
      storage.end(); return record.settings;
    }
    // Preserve the v7 key for rollback. Import its exact 8-field v1 record
    // without writing during boot; brake strength gets the new 50% default.
    uint32_t legacy[10] = {};
    const bool oldRead = storage.getBytesLength("settings") == sizeof(legacy) &&
                         storage.getBytes("settings", legacy, sizeof(legacy)) == sizeof(legacy);
    storage.end();
    uint32_t hash = 2166136261u;
    for (int i = 1; i <= 8; ++i) { hash ^= legacy[i]; hash *= 16777619u; }
    if (oldRead && legacy[0] == 1 && hash == legacy[9]) {
      DriveSettings migrated;
      migrated.forward = legacy[1]; migrated.reverse = legacy[2];
      migrated.steerMin = legacy[3]; migrated.steerMax = legacy[4];
      migrated.triggerDeadzone = legacy[5]; migrated.steerDeadzone = legacy[6];
      migrated.curve = legacy[7]; migrated.mode = legacy[8];
      if (migrated.valid()) return migrated;
    }
#endif
    return defaults;
  }
  bool save(const DriveSettings& settings) {
    if (!settings.valid()) return false;
#ifdef ARDUINO_ARCH_ESP32
    Preferences storage;
    if (!storage.begin("rc-tuning", false)) return false;
    Record record;
    record.settings = settings;
    record.crc = settings.checksum();
    const bool saved = storage.putBytes("settings2", &record, sizeof(record)) == sizeof(record);
    storage.end();
    return saved;
#else
    return true;
#endif
  }
 private:
  struct Record { uint32_t schema = 2; DriveSettings settings; uint32_t crc = 0; };
};
