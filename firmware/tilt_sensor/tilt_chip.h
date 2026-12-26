// Reads an ADXL355 accelerometer (board EVAL-ADXL355-PMDZ) over two wires, I2C.
// Its pins 3 and 4 have to be joined to GND: that chooses I2C, and the address below.
//
// A look takes about 11 seconds, because it averages out the swaying of a mast. The program doesn't wait
// for that: step() is called every two seconds and does the next small piece. In between the chip
// collects by itself, and after the look it rests.
//
// Register numbers and scales are from Analog Devices' own drivers (no-OS and Linux, adxl355).
#pragma once
#include <Arduino.h>
#include <Wire.h>

#include "tilt_math.h"

class TiltChip {
 public:
  TiltChip(uint8_t dataPin, uint8_t clockPin) : dataPin_(dataPin), clockPin_(clockPin) {}

  bool busy() const { return stage_ != kResting; }

  // Starts a look. test: also check afterwards that the chip's moving parts still move.
  void start(bool test, uint32_t now) {
    test_ = test;
    result_ = tilt::Look();
    stage_ = kSettling;
    since_ = now;
    if (!open()) return finish(false);
    uint8_t id[3];
    const bool good = read(kId, id, 3) && id[0] == 0xAD && id[1] == 0x1D && id[2] == 0xED &&
                      write(kPower, 1) && write(kSelfTest, 0) &&  // the settings may only change at rest
                      write(kFilter, 9) &&                        // 7.8 values a second, no high-pass
                      write(kRange, 1) &&                         // 2 g, ordinary I2C speed
                      write(kPower, 0);                           // measure
    close();
    if (!good) finish(false);
  }

  // Does what is due. True when the look has ended; result() then has it.
  bool step(uint32_t now) {
    if (stage_ == kResting) return true;
    const uint32_t passed = now - since_;
    if (stage_ == kSettling || stage_ == kPushing) {
      if (passed < kSettleMs) return false;
      if (!drop()) return finish(false), true;
      stage_ = stage_ == kSettling ? kCollecting : kTesting;
      since_ = now;
      sum_ = {0, 0, 0};
      count_ = 0;
      return false;
    }
    if (!collect()) return finish(false), true;
    if (stage_ == kCollecting) {
      if (passed < kCollectMs) return false;
      if (count_ < kLeastValues) return finish(false), true;
      average_ = {sum_.x / count_, sum_.y / count_, sum_.z / count_};
      const float g = average_.length();
      // Gravity is always there. A broken chip or wire often shows as too much or too little of it
      if (!(g > 0.85f && g < 1.15f) || !readTemperature()) return finish(false), true;
      result_.gravity = tilt::unit(average_);
      if (!test_) return finish(true), true;
      // The chip pushes its own moving parts with a small voltage. The values have to follow
      if (!writeOnce(kSelfTest, 3)) return finish(false), true;
      stage_ = kPushing;
      since_ = now;
      return false;
    }
    if (passed < kSettleMs) return false;
    const bool moved = count_ >= 8 && fabsf(sum_.x / count_ - average_.x) > 0.02f && fabsf(sum_.y / count_ - average_.y) > 0.02f &&
                       fabsf(sum_.z / count_ - average_.z) > 0.05f;
    return finish(moved), true;
  }

  const tilt::Look& result() const { return result_; }

 private:
  enum Stage : uint8_t { kResting, kSettling, kCollecting, kPushing, kTesting };
  enum Register : uint8_t { kId = 0x00, kFifoCount = 0x05, kTemperature = 0x06, kFifo = 0x11, kFilter = 0x28, kRange = 0x2C, kPower = 0x2D, kSelfTest = 0x2E };
  static constexpr uint8_t kAddress = 0x1D;
  static constexpr uint32_t kSettleMs = 2000, kCollectMs = 8000;
  static constexpr uint16_t kLeastValues = 40;
  static constexpr float kPerG = 256000;

  // With a wire pulled LOW, the Wire library would wait for ever and the sensor would fall silent.
  bool open() {
    pinMode(dataPin_, INPUT_PULLUP);
    pinMode(clockPin_, INPUT_PULLUP);
    delay(1);
    // A chip that was cut off in the middle of an answer lets go after nine clock pulses
    for (uint8_t i = 0; i < 9 && digitalRead(dataPin_) == LOW; i++) {
      pinMode(clockPin_, OUTPUT);
      digitalWrite(clockPin_, LOW);
      delayMicroseconds(10);
      pinMode(clockPin_, INPUT_PULLUP);
      delayMicroseconds(10);
    }
    const bool free = digitalRead(dataPin_) == HIGH && digitalRead(clockPin_) == HIGH;
    pinMode(dataPin_, INPUT);  // the two resistors hold them HIGH
    pinMode(clockPin_, INPUT);
    if (!free) return false;
    Wire.setPins(dataPin_, clockPin_);
    Wire.begin();
    Wire.setClock(100000);
    return true;
  }
  void close() { Wire.end(); }

  bool read(uint8_t from, uint8_t* data, uint8_t size) {
    Wire.beginTransmission(kAddress);
    Wire.write(from);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(kAddress, size) != size) return false;
    for (uint8_t i = 0; i < size; i++) data[i] = Wire.read();
    return true;
  }
  bool write(uint8_t to, uint8_t value) {
    Wire.beginTransmission(kAddress);
    Wire.write(to);
    Wire.write(value);
    return Wire.endTransmission() == 0;
  }
  bool writeOnce(uint8_t to, uint8_t value) {
    if (!open()) return false;
    const bool good = write(to, value);
    close();
    return good;
  }

  // Takes what the chip has stored since the last time: at most 32 values, or four seconds
  bool collect() {
    if (!open()) return false;
    uint8_t waiting = 0;
    bool good = read(kFifoCount, &waiting, 1);
    for (uint8_t i = 0; good && i < (waiting & 0x7F) / 3 && i < 32; i++) {
      uint8_t b[9];
      good = read(kFifo, b, 9);
      // The last bits of the first value mark it as x, and as there at all
      if (!good || (b[2] & 3) != 1) break;
      sum_.x += axis(b) / kPerG;
      sum_.y += axis(b + 3) / kPerG;
      sum_.z += axis(b + 6) / kPerG;
      count_++;
    }
    close();
    return good;
  }
  bool drop() { return collect(); }

  static int32_t axis(const uint8_t* b) {
    const int32_t v = static_cast<int32_t>(b[0]) << 12 | static_cast<int32_t>(b[1]) << 4 | b[2] >> 4;
    return v & 0x80000 ? v - 0x100000 : v;
  }

  bool readTemperature() {
    if (!open()) return false;
    uint8_t b[2];
    const bool good = read(kTemperature, b, 2);
    close();
    // Typical values. Each chip is off by a few degrees
    if (good) result_.celsius = 25 + ((static_cast<int>(b[0] & 0x0F) << 8 | b[1]) - 1885) / -9.05f;
    return good;
  }

  void finish(bool good) {
    stage_ = kResting;
    result_.good = good;
    if (!open()) return;
    write(kSelfTest, 0);
    write(kPower, 1);  // rest
    close();
  }

  const uint8_t dataPin_, clockPin_;
  Stage stage_ = kResting;
  bool test_ = false;
  uint32_t since_ = 0;
  tilt::Vec sum_ = {0, 0, 0}, average_ = {0, 0, 0};
  uint16_t count_ = 0;
  tilt::Look result_;
};
