// Just enough of Arduino to run the sketch on a computer. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, INPUT_PULLUP, D0 = 0, D6 = 6, D7 = 7 };
extern uint32_t fakeMs;
extern bool fakeWireStuck;  // the data wire is held LOW
inline uint32_t millis() { return fakeMs; }
void delay(uint32_t ms);
inline void delayMicroseconds(uint32_t) {}
inline void pinMode(uint8_t, uint8_t) {}
inline void digitalWrite(uint8_t, uint8_t) {}
inline int digitalRead(uint8_t pin) { return pin == D7 && fakeWireStuck ? LOW : HIGH; }
