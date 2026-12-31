// Helpers to put movement on the beat.
#pragma once

#include <initializer_list>

#include "vec.h"

namespace stickman {

/// 1 exactly on each beat, 0 half way in between.
inline float onBeat(float b) { return 0.5f + 0.5f * cosf(kTau * b); }

/// Swings between +1 on even beats and -1 on odd beats.
inline float sway(float b) { return cosf(kPi * b); }

/// Like onBeat, but short and sharp.
inline float punch(float b, float sharp = 3.0f) { return powf(onBeat(b), sharp); }

/// A soft hill of the given half width around zero.
inline float bump(float x, float width) { return smooth(1.0f - fabsf(x) / width); }

/// True on odd beats, also before the first one.
inline bool odd(float b) { return floorInt(b) & 1; }

/// Which step a sequence is in and how far it has got towards the next one.
struct StepClock {
  int from, to;   ///< indices into the sequence
  float k;        ///< 0..1 on the way from -> to
  float after;    ///< time since the last arrival, in beats
  StepClock(float b, float every, float rush, int n) {
    const float s = b / every;
    const int i = floorInt(s);
    const float in = (s - float(i)) * every;
    int c = i % n;
    if (c < 0) c += n;
    from = c;
    to = (c + 1) % n;
    k = in > every - rush ? (in - (every - rush)) / rush : 0.0f;
    after = in;
  }
};

/// Goes through a list of values. Value i is reached exactly at beat i * every and held until the
/// figure has to rush to the next one. A little overshoot after each arrival keeps it lively.
inline float steps(float b, float every, float rush, std::initializer_list<float> v, float spring = 0.10f) {
  const int n = int(v.size());
  const StepClock c(b, every, rush, n);
  const float* p = v.begin();
  const float before = p[(c.from + n - 1) % n];
  float val = lerp(p[c.from], p[c.to], smooth(c.k));
  val += (p[c.from] - before) * spring * expf(-6.0f * c.after) * sinf(c.after * 9.0f);
  return val;
}

inline V3 steps(float b, float every, float rush, std::initializer_list<V3> v, float spring = 0.10f) {
  const int n = int(v.size());
  const StepClock c(b, every, rush, n);
  const V3* p = v.begin();
  const V3& before = p[(c.from + n - 1) % n];
  V3 val = lerp(p[c.from], p[c.to], smooth(c.k));
  return val + (p[c.from] - before) * (spring * expf(-6.0f * c.after) * sinf(c.after * 9.0f));
}

/// 0 while the figure holds a step, 1 half way to the next one.
inline float onTheWay(float b, float every, float rush) {
  const StepClock c(b, every, rush, 1);
  return 4.0f * c.k * (1.0f - c.k);
}

/// Feet: the same, but the foot is lifted while it travels.
inline V3 tread(float b, float every, float rush, std::initializer_list<V3> v, float lift = 5.0f) {
  const int n = int(v.size());
  const StepClock c(b, every, rush, n);
  const V3* p = v.begin();
  V3 val = lerp(p[c.from], p[c.to], smooth(c.k));
  const V3 d = p[c.to] - p[c.from];
  const float far = sat((fabsf(d.x) + fabsf(d.z)) * 0.2f);
  val.y += lift * far * 4.0f * c.k * (1.0f - c.k);
  return val;
}

}  // namespace stickman
