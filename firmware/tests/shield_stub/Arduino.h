#pragma once
#include "../Arduino.h"
#include <string>
#include <cstdio>
struct SerialStub {
  std::string output;
  std::string input;
  int txBufferSize = -1;
  void setTxBufferSize(int size) { txBufferSize = size; }
  void begin(int) {}
  void println(const char* s) { output += s; output += '\n'; }
  template <class... Args> void printf(const char* format, Args... args) {
    char buffer[512]; std::snprintf(buffer,sizeof(buffer),format,args...); output += buffer;
  }
  int availableForWrite() { return 127; }
  int available() { return static_cast<int>(input.size()); }
  int read() {
    if (input.empty()) return -1;
    const unsigned char c = input.front();
    input.erase(0, 1);
    return c;
  }
};
inline SerialStub Serial;
inline void delay(int ms) { mockNow += ms; }

constexpr int INPUT = 2;
constexpr int ADC_11db = 3;
inline unsigned mockAdcMillivolts = 1940;
inline unsigned mockAdcCalls = 0;
inline int mockAdcPin = -1, mockAdcResolution = -1, mockAdcAttenuation = -1;
inline void analogReadResolution(int bits) { mockAdcResolution = bits; }
inline void analogSetPinAttenuation(uint8_t pin, int attenuation) {
  mockAdcPin = pin; mockAdcAttenuation = attenuation;
}
inline uint32_t analogReadMilliVolts(uint8_t pin) {
  assert(pin == 34); ++mockAdcCalls; return mockAdcMillivolts;
}
