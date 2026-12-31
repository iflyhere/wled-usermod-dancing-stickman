// Small maths toolbox. Everything is single precision: that is what the ESP32 has hardware for.
#pragma once

#include <cmath>
#include <cstdint>
#include <new>

namespace stickman {

constexpr float kPi  = 3.14159265f;
constexpr float kTau = 6.28318531f;

// The library versions of these care about NaN and are real function calls on the ESP32.
inline float least(float a, float b) { return a < b ? a : b; }
inline float most(float a, float b) { return a > b ? a : b; }
inline int least(int a, int b) { return a < b ? a : b; }
inline int most(int a, int b) { return a > b ? a : b; }
inline int floorInt(float v) {
  const int i = int(v);
  return i - (v < float(i));
}
inline int ceilInt(float v) {
  const int i = int(v);
  return i + (v > float(i));
}

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float sat(float v) { return clampf(v, 0.0f, 1.0f); }
inline float lerp(float a, float b, float k) { return a + (b - a) * k; }
inline float frac(float v) { return v - float(floorInt(v)); }
inline float pow2(float v) { return v * v; }

/// Smooth 0..1 ramp with zero slope at both ends.
inline float smooth(float k) {
  k = sat(k);
  return k * k * (3.0f - 2.0f * k);
}

/// Where v lies between a and b, as a smooth 0..1 ramp.
inline float ramp(float a, float b, float v) { return smooth((v - a) / (b - a)); }

/// Brings an angle into -pi..pi.
inline float wrapAngle(float a) { return a - kTau * floorf(a / kTau + 0.5f); }

/// Back to the start, in place: a temporary copy would be too much for the small stack of a microcontroller.
template <typename T>
inline void renew(T& t) {
  t.~T();
  new (&t) T();
}

struct V3 {
  float x, y, z;
  constexpr V3() : x(0.0f), y(0.0f), z(0.0f) {}
  constexpr V3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
};

inline V3 operator+(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(const V3& a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(const V3& a) { return sqrtf(dot(a, a)); }
inline V3 lerp(const V3& a, const V3& b, float k) { return a + (b - a) * k; }

/// Three unit vectors that say where "right", "up" and "forward" point for one body part.
/// World axes: x to the viewer's right, y up, z towards the viewer.
struct Basis {
  V3 r{1.0f, 0.0f, 0.0f};
  V3 u{0.0f, 1.0f, 0.0f};
  V3 f{0.0f, 0.0f, 1.0f};

  V3 at(float x, float y, float z) const { return r * x + u * y + f * z; }
  V3 at(const V3& v) const { return at(v.x, v.y, v.z); }
};

/// yaw > 0 turns the face towards +x, lean > 0 tips forwards, roll > 0 tips towards the own +r side.
inline Basis makeBasis(float yaw, float lean, float roll) {
  const float sy = sinf(yaw), cy = cosf(yaw);
  const float sl = sinf(lean), cl = cosf(lean);
  const float sr = sinf(roll), cr = cosf(roll);
  const auto turn = [&](float x, float y, float z) {
    const float y2 = y * cl - z * sl;
    const float z2 = y * sl + z * cl;
    return V3{x * cy + z2 * sy, y2, -x * sy + z2 * cy};
  };
  Basis b;
  b.r = turn(cr, -sr, 0.0f);
  b.u = turn(sr, cr, 0.0f);
  b.f = turn(0.0f, 0.0f, 1.0f);
  return b;
}

/// Tiny random generator; good enough to pick dance moves and throw confetti.
struct Rng {
  uint32_t s = 0x9E3779B9u;

  uint32_t next() {
    if (!s) s = 0x9E3779B9u;  // zero would stay zero
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
  }
  float unit() { return (next() >> 8) * (1.0f / 16777216.0f); }
  float range(float lo, float hi) { return lo + (hi - lo) * unit(); }
  uint32_t below(uint32_t n) { return n ? next() % n : 0; }
};

}  // namespace stickman
