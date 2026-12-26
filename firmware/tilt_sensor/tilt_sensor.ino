// Tilt sensor for racks, poles, masts and slopes: Seeed XIAO nRF52840 + Wio-SX1262 + an ADXL355
// accelerometer, which feels which way is down. It looks every two minutes and warns when it has
// leaned away from its zero for some minutes. The angles and the warning are in tilt_math.h, the chip
// in tilt_chip.h. Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which every product shares.
//
// It is an early hint for people. It must not stop machines or stand in for a certified alarm.
#include "sensor_node.h"

#include "tilt_chip.h"
#include "tilt_math.h"

constexpr uint32_t TEST_EVERY_MS = 24UL * 3600 * 1000;  // the chip tests itself after a start and once a day
constexpr const char* ZERO_FILE = "/zero";

// The position that counts as zero, kept through a restart
struct Zero {
  uint32_t mark;    // says that this is a zero, written by this version of the program
  int32_t number;   // the setting zero_again that asked for it
  tilt::Vec gravity;
};
constexpr uint32_t ZERO_MARK = 0x54494C31;
struct SavedZero {
  Zero zero;
  uint64_t check;
};

TiltChip chip(D7, D6);  // SDA, SCL
tilt::Watch watch;
Zero zero = {ZERO_MARK, 0, tilt::kUpright};
bool zeroRead = false;
bool toldAlarm = false, toldFault = false;      // what the last report that arrived said
bool sentAlarm = false, sentFault = false;
uint32_t lookedAt = 0, testedAt = 0;
bool tested = false;

uint64_t checkOfZero(const Zero& z) {
  const uint8_t key[16] = {};  // only finds damage, so it needs no secret
  return sensorlink::siphash24(key, reinterpret_cast<const uint8_t*>(&z), sizeof(z));
}

void readZero() {
  zeroRead = true;
  SavedZero saved;
  if (readFile(ZERO_FILE, &saved, sizeof(saved)) && saved.zero.mark == ZERO_MARK && saved.check == checkOfZero(saved.zero)) zero = saved.zero;
}

bool keepZero(int32_t number, const tilt::Vec& gravity) {
  SavedZero saved;
  memset(static_cast<void*>(&saved), 0, sizeof(saved));
  saved.zero = {ZERO_MARK, number, gravity};
  saved.check = checkOfZero(saved.zero);
  if (!writeFile(ZERO_FILE, &saved, sizeof(saved))) return false;
  zero = saved.zero;
  watch.newZero();
  return true;
}

void startLook() {
  const bool test = !tested || millis() - testedAt >= TEST_EVERY_MS;
  chip.start(test, millis());
  if (test) testedAt = millis();
  tested = true;
}

void endLook() {
  lookedAt = millis();
  // After a failed look, the next one tests again
  if (!chip.result().good) tested = false;
  watch.took(chip.result(), zero.gravity, setting(sensorlink::kHighTilt) / 100.0f, setting(sensorlink::kAlarmDelayMin) * 60000UL, millis());
}

// A look that the program waits for, after a start and for a new zero
bool lookNow() {
  if (!chip.busy()) startLook();
  while (!chip.step(millis())) {
    stillRunning();
    delay(500);
  }
  endLook();
  return chip.result().good;
}

void prepareSensor() {}

// sensor_node.h asks this every two seconds while the sensor sleeps.
bool reportNow() {
  if (chip.busy()) {
    if (chip.step(millis())) endLook();
  } else if (millis() - lookedAt >= watch.waitMs()) {
    lookedAt = millis();
    if (readBatteryMv() >= BATTERY_STOP_MV) {
      startLook();
      if (!chip.busy()) endLook();  // no answer from the chip
    }
  }
  return watch.alarm() != toldAlarm || watch.fault() != toldFault;
}

void measure(sensorlink::Report& report, float) {
  if (!zeroRead) readZero();
  // After a start: try a few times before calling it a fault
  for (uint8_t i = 0; i < tilt::Watch::kFailures && watch.fault() && !toldFault; i++) lookNow();

  const int32_t wanted = setting(sensorlink::kZeroAgain);
  if (wanted != zero.number) {
    if (wanted == 0) {
      keepZero(0, tilt::kUpright);
    } else {
      // Only a look that began after the wish counts, so an unfinished one is thrown away.
      // If it fails, the next round tries again.
      while (chip.busy() && !chip.step(millis())) delay(500);
      if (lookNow()) keepZero(wanted, chip.result().gravity);
    }
  }

  const bool fault = watch.fault();
  sentAlarm = watch.alarm();
  sentFault = fault;
  const tilt::Vec& g = watch.last().gravity;
  // Without a good look there is no angle: an old or invented one could pass for "all is well"
  if (!fault) report.values.add(sensorlink::kTiltChange, lroundf(tilt::between(g, zero.gravity) * 100));
  report.values.add(sensorlink::kAlarm, sentAlarm);
  report.values.add(sensorlink::kSensorFault, fault);
  if (fault) return;
  report.values.add(sensorlink::kTilt, lroundf(tilt::between(g, tilt::kUpright) * 100));
  // An axis that points down reads less, so these are positive when it leans toward the arrow
  report.values.add(sensorlink::kLeanX, lroundf((tilt::rise(zero.gravity.x) - tilt::rise(g.x)) * 100));
  report.values.add(sensorlink::kLeanY, lroundf((tilt::rise(zero.gravity.y) - tilt::rise(g.y)) * 100));
  report.values.add(sensorlink::kTemperature, lroundf(watch.last().celsius * 10));
}

void reported(bool delivered) {
  if (!delivered) return;
  toldAlarm = sentAlarm;
  toldFault = sentFault;
}

void setup() { beginNode(); }
void loop() { runNode(); }
