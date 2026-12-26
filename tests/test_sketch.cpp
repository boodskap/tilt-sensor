// Runs the sketch itself against a pretend accelerometer. Runs on a computer: tests/run.sh
#include <cstdio>

#include "tilt_sensor.ino"

uint32_t fakeMs = 0;
bool fakeWireStuck = false;
uint16_t fakeBatteryMv = 4000;
std::map<uint8_t, int32_t> fakeSettings;
std::map<std::string, std::string> fakeFiles;
PretendChip pretend;
TwoWire Wire;
void delay(uint32_t ms) {
  fakeMs += ms;
  pretend.pass(ms);
}

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

using namespace sensorlink;
static bool receiverThere = true;
static int early = 0;
static Report last;
static void round() {
  last = Report();
  measure(last, 25);
  delay(400);  // the radio
  reported(receiverThere);
}
static void sleepS(uint32_t s) {
  for (const uint32_t start = millis(); millis() - start < s * 1000;) {
    if (reportNow()) early++, round();
    CHECK(!Wire.on);
    delay(2000);
  }
}
static int get(uint8_t code) { return last.values.get(code, -99999); }
static bool near(int a, int b) { return a >= b - 1 && a <= b + 1; }
// Leans toward x and y by these degrees, which is what the axes read then
static void lean(double x, double y) {
  pretend.x = -sin(x / 57.29578);
  pretend.y = -sin(y / 57.29578);
  pretend.z = sqrt(1 - pretend.x * pretend.x - pretend.y * pretend.y);
}
// Forgets what a restart forgets
static void restart() {
  chip.~TiltChip();
  new (&chip) TiltChip(D7, D6);
  watch = tilt::Watch();
  zero = {ZERO_MARK, 0, tilt::kUpright};
  zeroRead = tested = toldAlarm = toldFault = false;
}

int main() {
  // Fitted a little crooked, and no zero set yet: the change is counted from upright
  lean(0.6, -0.3);
  setup();
  round();
  CHECK(last.values.list[0].code == kTiltChange && near(get(kTiltChange), 67) && near(get(kTilt), 67));
  CHECK(near(get(kLeanX), 60) && near(get(kLeanY), -30));
  CHECK(get(kAlarm) == 0 && get(kSensorFault) == 0 && get(kTemperature) == 250);
  CHECK(last.values.count == 7);
  sleepS(3600);
  CHECK(early == 0);

  // Zero set by a new number, and kept through a restart
  fakeSettings[kZeroAgain] = 1;
  round();
  CHECK(near(get(kTiltChange), 0) && near(get(kLeanX), 0) && near(get(kLeanY), 0) && near(get(kTilt), 67));
  restart();
  lean(0.6, 0.0);
  round();
  CHECK(near(get(kTiltChange), 30) && near(get(kLeanY), 30));
  // The same number again changes nothing
  round();
  CHECK(near(get(kTiltChange), 30));
  // A damaged file: back to upright, and the number asks for a new zero by itself. That is told below
  lean(0.6, -0.3);

  // A slow lean past the limit: warned once, after it has lasted, and not before
  lean(1.4, -0.3);
  early = 0;
  sleepS(3600);
  CHECK(early == 0);
  lean(1.8, -0.3);
  sleepS(120);
  CHECK(early == 0);
  sleepS(300);
  CHECK(early == 1 && get(kAlarm) == 1 && near(get(kTiltChange), 120) && near(get(kLeanX), 120));
  // Just below the limit is not enough to end it
  lean(1.5, -0.3);
  sleepS(3600);
  CHECK(early == 1);
  lean(0.7, -0.3);
  sleepS(600);
  CHECK(early == 2 && get(kAlarm) == 0);

  // Pushed over for a minute, and let go: no warning
  lean(8, 0);
  sleepS(60);
  lean(0.6, -0.3);
  sleepS(1800);
  CHECK(early == 2);

  // A mast that sways by 3 degrees every four seconds is still upright on average
  pretend.sway = [](double& x, double& y) {
    x += 0.05 * sin(fakeMs * 6.2832 / 4000.0);
    y += 0.03 * cos(fakeMs * 6.2832 / 5500.0);
  };
  sleepS(4 * 3600);
  CHECK(early == 2);
  round();
  std::printf("Swaying by 3 degrees: reads %.2f degrees of change\n", get(kTiltChange) / 100.0);
  CHECK(get(kTiltChange) < 30);
  pretend.sway = nullptr;
  sleepS(300);

  // The receiver is off when it leans: tried until it arrives
  receiverThere = false;
  early = 0;
  lean(4, 0);
  sleepS(600);
  CHECK(early > 2);
  receiverThere = true;
  sleepS(10);
  early = 0;
  sleepS(3600);
  CHECK(early == 0 && get(kAlarm) == 1);

  // A new zero in the leaning position ends the warning
  fakeSettings[kZeroAgain] = 2;
  round();
  CHECK(get(kAlarm) == 0 && near(get(kTiltChange), 0));
  // 0: from upright again
  fakeSettings[kZeroAgain] = 0;
  round();
  CHECK(near(get(kTiltChange), 400));
  sleepS(600);
  CHECK(get(kAlarm) == 1);
  lean(0, 0);
  sleepS(900);
  CHECK(get(kAlarm) == 0);

  // The board falls out: a fault after a few tries, and no angle that could pass for "all is well"
  early = 0;
  pretend.there = false;
  sleepS(600);
  CHECK(early == 1 && get(kSensorFault) == 1 && last.values.count == 2 && !last.values.find(kTiltChange));
  sleepS(3600);
  CHECK(early == 1);
  // A zero that is wished for meanwhile waits until the board is back
  fakeSettings[kZeroAgain] = 3;
  round();
  CHECK(zero.number == 0);
  pretend.there = true;
  pretend.reg[0x2D] = 1;
  lean(2, 0);
  sleepS(600);
  CHECK(get(kSensorFault) == 0 && zero.number == 3 && near(get(kTilt), 200) && near(get(kTiltChange), 0));

  // The board falls out during a warning: the warning stays
  lean(5, 0);
  sleepS(900);
  CHECK(get(kAlarm) == 1);
  pretend.there = false;
  sleepS(900);
  CHECK(get(kAlarm) == 1 && get(kSensorFault) == 1);
  pretend.there = true;
  lean(2, 0);
  sleepS(1800);
  CHECK(get(kAlarm) == 0 && get(kSensorFault) == 0);

  // A wire that is held LOW must not stop the program
  fakeWireStuck = true;
  sleepS(900);
  CHECK(get(kSensorFault) == 1);
  fakeWireStuck = false;
  sleepS(900);
  CHECK(get(kSensorFault) == 0);

  // An axis that no longer moves looks upright for ever. The daily test finds it
  fakeSettings[kZeroAgain] = 0;
  lean(0, 0);
  sleepS(900);
  pretend.stuck = true;
  sleepS(25 * 3600);
  CHECK(get(kSensorFault) == 1);
  pretend.stuck = false;
  sleepS(900);
  CHECK(get(kSensorFault) == 0);

  // Switched on without a board: said at once
  restart();
  pretend.there = false;
  round();
  CHECK(get(kSensorFault) == 1 && last.values.count == 2);
  pretend.there = true;
  sleepS(300);
  CHECK(get(kSensorFault) == 0);

  // A damaged zero file is not believed
  fakeSettings[kZeroAgain] = 7;
  round();
  CHECK(zero.number == 7);
  fakeFiles["/zero"][5] ^= 1;
  restart();
  round();
  CHECK(zero.number == 7 && near(get(kTiltChange), 0));

  // The clock starts again at 0 after seven weeks
  fakeMs = 0xFFFFFFFFu - 300000;
  sleepS(1);
  early = 0;
  sleepS(3600);
  lean(3, 0);
  sleepS(900);
  CHECK(early == 1 && get(kAlarm) == 1);

  // An empty battery starts no look
  sleepS(20);
  fakeBatteryMv = 3200;
  sleepS(20);
  uint32_t before = pretend.measuredMs;
  sleepS(3600);
  CHECK(pretend.measuredMs == before);
  fakeBatteryMv = 4000;

  // How long the chip works in a calm day, for the battery sum
  lean(0, 0);
  sleepS(1800);
  fakeSettings[kZeroAgain] = 8;
  round();
  before = pretend.measuredMs;
  sleepS(24 * 3600);
  std::printf("The chip measures for %.0f minutes a day\n", (pretend.measuredMs - before) / 60000.0);

  // Upside down or on its side: still the right angle
  CHECK(fabsf(tilt::between({0, 0, -1}, tilt::kUpright) - 180) < 0.01f && fabsf(tilt::between({1, 0, 0}, tilt::kUpright) - 90) < 0.01f);
  CHECK(fabsf(tilt::between({0.0001745f, 0, 1}, tilt::kUpright) - 0.01f) < 0.0001f);

  std::printf(failures ? "%d checks failed\n" : "All tilt sensor checks passed\n", failures);
  return failures != 0;
}
