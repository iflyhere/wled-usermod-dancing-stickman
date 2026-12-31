// Colours are mixed as linear light: half the light of two LEDs side by side has to look like one LED
// at full light, otherwise anti-aliased lines get ragged and glows get muddy.
#pragma once

#include "vec.h"

namespace stickman {

struct Rgb {
  float r, g, b;
  constexpr Rgb() : r(0.0f), g(0.0f), b(0.0f) {}
  constexpr Rgb(float r_, float g_, float b_) : r(r_), g(g_), b(b_) {}
};

inline Rgb operator+(const Rgb& a, const Rgb& b) { return {a.r + b.r, a.g + b.g, a.b + b.b}; }
inline Rgb operator*(const Rgb& a, float k) { return {a.r * k, a.g * k, a.b * k}; }
inline Rgb lerp(const Rgb& a, const Rgb& b, float k) {
  return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k};
}
inline void mixIn(Rgb& dst, const Rgb& c, float k) {
  dst.r += (c.r - dst.r) * k;
  dst.g += (c.g - dst.g) * k;
  dst.b += (c.b - dst.b) * k;
}
inline float peak(const Rgb& c) { return fmaxf(c.r, fmaxf(c.g, c.b)); }
inline float luma(const Rgb& c) { return 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b; }

/// 8 bit colour as picked in the user interface -> linear light.
inline Rgb fromPicker(uint8_t r, uint8_t g, uint8_t b) {
  const auto lin = [](uint8_t v) { return powf(v * (1.0f / 255.0f), 2.2f); };
  return {lin(r), lin(g), lin(b)};
}

/// Full brightness version of a colour. Dark picks still have to give a figure that is easy to see.
inline Rgb vivid(const Rgb& c, const Rgb& fallback) {
  const float p = peak(c);
  if (p < 0.004f) return fallback;
  return c * (1.0f / p);
}

}  // namespace stickman
