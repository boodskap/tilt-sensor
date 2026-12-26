// Stands in for the shared sensor_node.h: settings, files, a battery, and no radio.
#pragma once
#include <map>
#include <string>

#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t fakeBatteryMv;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
extern std::map<uint8_t, int32_t> fakeSettings;
inline int32_t setting(uint8_t code) {
  if (fakeSettings.count(code)) return fakeSettings[code];
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) if (i.code == code) return i.value;
  return 0;
}
extern std::map<std::string, std::string> fakeFiles;
inline bool readFile(const char* name, void* data, size_t size) {
  if (!fakeFiles.count(name) || fakeFiles[name].size() != size) return false;
  memcpy(data, fakeFiles[name].data(), size);
  return true;
}
inline bool writeFile(const char* name, const void* data, size_t size) {
  fakeFiles[name] = std::string(static_cast<const char*>(data), size);
  return true;
}
inline void stillRunning() {}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
