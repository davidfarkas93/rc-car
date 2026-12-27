#include <cassert>
#include <cmath>
#include <cstdio>
#include "../rc_car_shield/BatteryMonitor.h"
#include "../rc_car_shield/DebugJson.h"

int main() {
  BatteryMonitor battery;
  assert(!battery.reading(0).valid && !battery.update(1000) && mockAdcCalls == 0);
  battery.begin();
  assert(mockInputPin == 34 && mockResolution == 12 && mockAttenuation == ADC_11db);
  assert(mockAdcCalls == 1); // Startup warm-up only, before Bluetooth is started.
  assert(!battery.update(49) && mockAdcCalls == 1);
  // Sixteen spaced samples: one low and one high motor-noise spike are trimmed.
  mockAdcValues.assign(16,1940); mockAdcValues[3] = 0; mockAdcValues[11] = 3300;
  for (int i = 1; i <= 16; ++i) {
    mockNow = i * 50;
    const auto before = mockAdcCalls;
    assert(battery.update(mockNow) == (i == 16));
    assert(mockAdcCalls == before + 1);
    for (int j = 0; j < 100; ++j) assert(!battery.update(mockNow)); // No catch-up bursts.
    assert(mockAdcCalls == before + 1);
  }
  auto reading = battery.reading(mockNow);
  assert(reading.valid && reading.timestampMs == 800 && reading.percentage == 88);
  assert(std::fabs(reading.adcVoltage - 1.94f) < 0.0001f);
  assert(std::fabs(reading.voltage - 7.76f) < 0.0001f);
  assert(std::fabs(reading.voltage / reading.adcVoltage - BatteryConfig::BATTERY_VOLTAGE_MULTIPLIER) < 0.0001f);
  DebugSnapshot snapshot; snapshot.battery = reading;
  char json[2600]; assert(formatDebugJson(json,sizeof(json),snapshot,"test","192.0.2.1",-50,100000,1));
  std::puts(json);
  assert(battery.reading(3299).valid && !battery.reading(3300).valid);
  // A gap discards any old partial window; one fresh conversion cannot validate it.
  mockNow = 4000; assert(!battery.update(mockNow)); assert(!battery.reading(mockNow).valid);
  for (int i=1;i<=15;++i) { mockNow += 50; assert(battery.update(mockNow) == (i==15)); }
  assert(battery.reading(mockNow).valid);
  auto window = [&](uint32_t millivolts) {
    mockAdcMillivolts = millivolts;
    for (int i=0;i<16;++i) { mockNow += 50; assert(battery.update(mockNow) == (i==15)); }
    return battery.reading(mockNow);
  };
  assert(!window(0).valid); // Missing/below-range signal is not shown as an empty pack.
  snapshot.battery = battery.reading(mockNow);
  assert(formatDebugJson(json,sizeof(json),snapshot,"test","192.0.2.1",-50,100000,1)); std::puts(json);
  assert(!window(3300).valid); // Upper ADC rail / unusable calibration range.
  assert(window(1950).valid && std::fabs(battery.reading(mockNow).voltage-7.8f)<0.0001f);
  // Do not mix pre-pause partial samples into a newly completed block.
  mockAdcMillivolts = 1500;
  for (int i=0;i<15;++i) { mockNow+=50; assert(!battery.update(mockNow)); }
  mockNow += 3000; mockAdcMillivolts = 1950;
  assert(!battery.update(mockNow) && !battery.reading(mockNow).valid);
  for (int i=1;i<=15;++i) { mockNow+=50; assert(battery.update(mockNow)==(i==15)); }
  assert(std::fabs(battery.reading(mockNow).voltage-7.8f)<0.0001f);
  // Repeated long service intervals must not turn a many-second average into
  // a supposedly current reading, even when each individual gap is < stale timeout.
  battery.begin();
  for (int i=0;i<20;++i) { mockNow+=1000; assert(!battery.update(mockNow)); }
  assert(!battery.reading(mockNow).valid);
  // millis() rollover preserves the cadence and freshness calculation.
  mockNow = UINT32_MAX - 100; battery.begin();
  for (int i=0;i<16;++i) { mockNow+=50; assert(battery.update(mockNow)==(i==15)); }
  assert(battery.reading(mockNow).valid);
  assert(!battery.reading(mockNow+BatteryConfig::STALE_AFTER_MS).valid);
  assert(estimateNiMHPercentage(-1)==0 && estimateNiMHPercentage(6.0f)==0);
  assert(estimateNiMHPercentage(7.2f)==50 && estimateNiMHPercentage(7.8f)==90);
  assert(estimateNiMHPercentage(8.4f)==100 && estimateNiMHPercentage(20.0f)==100);
  assert(estimateNiMHPercentage(NAN)==0);
  int previous = 0;
  for (int mv=0;mv<=12000;++mv) {
    int percent=estimateNiMHPercentage(mv/1000.0f);
    assert(percent>=previous && percent<=100); previous=percent;
  }
  for (size_t i=1;i<BatteryConfig::SOC_POINT_COUNT;++i) {
    assert(BatteryConfig::NIMH_SOC_CURVE[i].voltage>BatteryConfig::NIMH_SOC_CURVE[i-1].voltage);
    assert(BatteryConfig::NIMH_SOC_CURVE[i].percentage>=BatteryConfig::NIMH_SOC_CURVE[i-1].percentage);
  }
  std::fprintf(stderr,"Battery: GPIO/ADC setup, single-read cadence, trimming, divider, stale/range validity, rollover, NiMH curve and JSON passed\n");
}
