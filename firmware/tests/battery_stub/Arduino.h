#pragma once
#include <cstdint>
#include <cassert>
#include <vector>
constexpr int INPUT = 0, ADC_11db = 3;
inline uint32_t mockNow = 0;
inline uint32_t mockAdcMillivolts = 1940, mockAdcCalls = 0;
inline int mockInputPin = -1, mockResolution = -1, mockAttenuation = -1;
inline std::vector<uint32_t> mockAdcValues;
inline size_t mockAdcIndex = 0;
inline uint32_t millis() { return mockNow; }
inline void pinMode(uint8_t pin, int mode) { assert(mode == INPUT); mockInputPin = pin; }
inline void analogReadResolution(int bits) { mockResolution = bits; }
inline void analogSetPinAttenuation(uint8_t pin, int attenuation) {
  assert(pin == 34); mockAttenuation = attenuation;
}
inline uint32_t analogReadMilliVolts(uint8_t pin) {
  assert(pin == 34); ++mockAdcCalls;
  return mockAdcIndex < mockAdcValues.size() ? mockAdcValues[mockAdcIndex++] : mockAdcMillivolts;
}
