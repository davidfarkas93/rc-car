#pragma once
#include <cstdint>
#include <cassert>
#include <array>
constexpr int LOW = 0;
constexpr int OUTPUT = 1;
inline uint32_t mockNow = 0;
inline unsigned mockDuty[40] = {};
inline unsigned mockChannelDuty[40] = {};
inline std::array<int,40> mockPinChannels = [] { std::array<int,40> a; a.fill(-1); return a; }();
inline int failedPin = -1;
inline uint32_t millis() { return mockNow; }
inline void pinMode(uint8_t, int) {}
inline void checkBridge() {
  if (mockDuty[25] && mockDuty[26]) {
    assert(mockPinChannels[25] == 0 && mockPinChannels[26] == 0);
    assert(mockDuty[25] == mockDuty[26]);
  }
  assert(!(mockDuty[27] && mockDuty[14]));
}
inline void digitalWrite(uint8_t pin, int value) { mockDuty[pin] = value; checkBridge(); }
inline bool ledcAttachChannel(uint8_t pin, uint32_t, uint8_t, int8_t channel) {
  if (pin == failedPin) return false;
  mockPinChannels[pin] = channel; mockDuty[pin] = mockChannelDuty[channel]; checkBridge(); return true;
}
inline bool ledcAttach(uint8_t pin, uint32_t f, uint8_t r) { return ledcAttachChannel(pin, f, r, pin); }
inline void mockWriteChannel(int channel, uint32_t duty) {
  mockChannelDuty[channel] = duty;
  for (int pin = 0; pin < 40; ++pin) if (mockPinChannels[pin] == channel) mockDuty[pin] = duty;
  checkBridge();
}
inline bool ledcWrite(uint8_t pin, uint32_t duty) {
  assert(mockPinChannels[pin] >= 0); mockWriteChannel(mockPinChannels[pin], duty); return true;
}
inline void mockLedcStop(int channel) { mockWriteChannel(channel, 0); }
inline void mockRoute(uint8_t pin, int channel) {
  mockPinChannels[pin] = channel; mockDuty[pin] = mockChannelDuty[channel]; checkBridge();
}
