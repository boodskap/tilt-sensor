// Angles from the pull of gravity. Knows nothing of the board, so it can be tested on a computer.
#pragma once
#include <math.h>
#include <stdint.h>

namespace tilt {

constexpr float kDegrees = 57.29578f;

// A direction, or an acceleration in g
struct Vec {
  float x, y, z;
  float length() const { return sqrtf(x * x + y * y + z * z); }
};

constexpr Vec kUpright = {0, 0, 1};

inline Vec unit(const Vec& v) {
  const float l = v.length();
  return l > 0 ? Vec{v.x / l, v.y / l, v.z / l} : kUpright;
}

// The angle between two directions in degrees. Unlike acosf(), this stays exact for tiny angles.
inline float between(const Vec& a, const Vec& b) {
  const Vec c = {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
  return atan2f(c.length(), a.x * b.x + a.y * b.y + a.z * b.z) * kDegrees;
}

// How far one axis of the chip points above the horizontal, in degrees. a is that axis of a unit vector.
inline float rise(float a) { return asinf(a > 1 ? 1 : a < -1 ? -1 : a) * kDegrees; }

// What one look at the chip gave
struct Look {
  bool good = false;
  Vec gravity = kUpright;
  float celsius = 0;
};

// Decides about the warning. A knock, a gust or a passing lorry is over by the next look. Only a
// tilt that lasts counts, and the warning also ends only when the tilt has been smaller for as long.
class Watch {
 public:
  static constexpr uint32_t kCalmMs = 120000;  // from one look to the next
  static constexpr uint32_t kBusyMs = 30000;   // the same while something may be changing
  static constexpr uint8_t kLeastLooks = 3;    // so many looks have to agree, however short the delay is
  static constexpr uint8_t kFailures = 3;      // so many failed looks in a row are a fault

  void took(const Look& look, const Vec& zero, float limitDegrees, uint32_t delayMs, uint32_t now) {
    if (!look.good) {
      if (failures_ < kFailures) failures_++;
      return;  // says nothing about the tilt, so the warning stays as it is
    }
    failures_ = 0;
    last_ = look;
    seen_ = true;
    judge(zero, limitDegrees, delayMs, now);
  }

  bool fault() const { return failures_ >= kFailures || !seen_; }
  bool alarm() const { return alarm_; }
  const Look& last() const { return last_; }
  uint32_t waitMs() const { return agreeing_ || (failures_ && failures_ < kFailures) ? kBusyMs : kCalmMs; }

  // A new zero makes a fresh start
  void newZero() {
    alarm_ = false;
    agreeing_ = 0;
  }

 private:
  void judge(const Vec& zero, float limit, uint32_t delayMs, uint32_t now) {
    const float change = between(last_.gravity, zero);
    // Four fifths of the limit to end a warning, so that it doesn't come and go at the edge
    const bool other = alarm_ ? change < limit * 0.8f : change > limit;
    if (!other) {
      agreeing_ = 0;
      return;
    }
    if (agreeing_ == 0) since_ = now;
    if (agreeing_ < kLeastLooks) agreeing_++;
    if (agreeing_ < kLeastLooks || now - since_ < delayMs) return;
    alarm_ = !alarm_;
    agreeing_ = 0;
  }

  Look last_;
  bool seen_ = false, alarm_ = false;
  uint8_t failures_ = 0, agreeing_ = 0;
  uint32_t since_ = 0;
};

}  // namespace tilt
