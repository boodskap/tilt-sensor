// A pretend ADXL355 on the I2C wires, at the level of its registers.
#pragma once
#include <functional>

#include "Arduino.h"

struct PretendChip {
  bool there = true, stuck = false;  // stuck: its x no longer moves
  uint8_t reg[0x30] = {};
  double x = 0, y = 0, z = 1;                                    // g
  std::function<void(double&, double&)> sway;                    // adds to x and y
  uint8_t fifo[32][9];
  int stored = 0, next = 0;
  double due = 0;
  uint32_t measuredMs = 0;

  PretendChip() { reg[0] = 0xAD; reg[1] = 0x1D; reg[2] = 0xED; reg[6] = 0x07; reg[7] = 0x5D; reg[0x2C] = 0x81; reg[0x2D] = 1; }
  void pass(uint32_t ms) {
    if (!there || reg[0x2D] & 1) return;
    measuredMs += ms;
    const double every = 1000 / 4000.0 * (1 << (reg[0x28] & 15));
    for (due += ms; due >= every; due -= every) take();
  }
  static void put(uint8_t* b, double g) {
    if (g > 2.048) g = 2.048;
    const int32_t v = static_cast<int32_t>(g * 256000);
    b[0] = v >> 12; b[1] = v >> 4; b[2] = v << 4;
  }
  void take() {
    double ax = x, ay = y, az = z;
    if (sway) sway(ax, ay);
    if (reg[0x2E] == 3) { ax += 0.3; ay += 0.3; az += 1.5; }
    if (stuck) ax = 0;
    if (stored == 32) { memmove(fifo[0], fifo[1], 31 * 9); stored--; }
    uint8_t* b = fifo[stored++];
    put(b, ax); put(b + 3, ay); put(b + 6, az);
    b[2] |= 1;
  }
};
extern PretendChip pretend;

struct TwoWire {
  bool on = false;
  uint8_t out[8], outSize = 0, in[64], inSize = 0, inAt = 0, at = 0;
  void setPins(uint8_t, uint8_t) {}
  void begin() { on = true; }
  void end() { on = false; }
  void setClock(uint32_t) {}
  void beginTransmission(uint8_t) { outSize = 0; }
  void write(uint8_t b) { out[outSize++] = b; }
  uint8_t endTransmission(bool = true) {
    if (!on || !pretend.there) return 2;
    at = out[0];
    if (outSize == 2) pretend.reg[at] = out[1];
    return 0;
  }
  uint8_t requestFrom(uint8_t, uint8_t size) {
    if (!pretend.there) return 0;
    inAt = 0;
    for (uint8_t i = 0; i < size; i++) in[i] = at + i < 0x30 ? pretend.reg[at + i] : 0;
    if (at == 5) in[0] = pretend.stored * 3;
    if (at == 0x11) {
      if (pretend.stored) {
        memcpy(in, pretend.fifo[0], 9);
        pretend.stored--;
        memmove(pretend.fifo[0], pretend.fifo[1], pretend.stored * 9);
      } else {
        in[2] = 2;  // empty
      }
    }
    return size;
  }
  int read() { return in[inAt++]; }
};
extern TwoWire Wire;
