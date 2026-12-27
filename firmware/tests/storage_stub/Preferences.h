#pragma once
#include <vector>
#include <cstring>
inline std::vector<unsigned char> stored;
inline std::vector<unsigned char> legacyStored;
inline std::vector<unsigned char>& blob(const char* key) { return std::strcmp(key,"settings")==0 ? legacyStored : stored; }
inline bool failOpen = false, failSave = false;
class Preferences {
 public:
  bool begin(const char*, bool) { return !failOpen; }
  void end() {}
  size_t getBytesLength(const char* key) { return blob(key).size(); }
  size_t getBytes(const char* key, void* output, size_t length) {
    if (length > blob(key).size()) return 0;
    std::memcpy(output, blob(key).data(), length); return length;
  }
  size_t putBytes(const char* key, const void* input, size_t length) {
    if (failSave) return 0;
    const auto bytes = static_cast<const unsigned char*>(input);
    blob(key).assign(bytes, bytes + length); return length;
  }
};
