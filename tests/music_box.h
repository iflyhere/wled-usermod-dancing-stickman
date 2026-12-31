// A little studio for testing: plays invented songs with a known beat and turns them into the data
// the AudioReactive usermod would deliver (same FFT, gain control, limiter and scaling).
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace studio {

constexpr int kRate = 22050;
constexpr float kPi2 = 6.2831853f;

struct Noise {
  uint32_t s = 1;
  float operator()() {  // -1 .. 1
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return float(s >> 8) / 8388608.0f - 1.0f;
  }
  float unit() { return (*this)() * 0.5f + 0.5f; }
};

/// A song. Drum lines are strings of 16 steps for one bar ('x' loud, 'o' soft, '.' nothing); several
/// bars may follow each other. Three-four time uses 12 steps.
struct Song {
  std::string name;
  float bpm = 120.0f;
  int steps = 16;             ///< per bar
  std::string kick, snare, hat, bass;
  float swing = 0.0f;         ///< 0..0.33: delays every second 16th
  float pad = 0.3f;           ///< sustained chords
  float lead = 0.3f;          ///< melody with a rhythm of its own
  float drums = 1.0f;
  float human = 0.004f;       ///< random timing error, seconds
  float drift = 0.0f;         ///< tempo change over the song, relative
  float seconds = 45.0f;
  float breakFrom = -1.0f, breakTo = -1.0f;  ///< seconds without drums and bass
  float level = 0.25f;        ///< loudness at the microphone, 1 = full scale
  float hiss = 0.0006f;       ///< noise of room and microphone
  float highpass = 110.0f;    ///< small speaker
  float room = 0.35f;         ///< reverb
  uint32_t seed = 1;
  float start = 1.0f;         ///< silence before the music, seconds
};

struct Take {
  std::vector<float> samples;  ///< -1..1
  std::vector<float> beats;    ///< true beat times in seconds
};

inline Take play(const Song& s) {
  Take t;
  const int n = int(s.seconds * kRate);
  t.samples.assign(n, 0.0f);
  std::vector<float> dry(n, 0.0f);
  Noise rnd;
  rnd.s = s.seed * 7919u + 13u;

  const auto add = [&](float at, float len, auto&& wave) {
    const int a = int(at * kRate), m = int(len * kRate);
    for (int i = 0; i < m && a + i < n; i++) {
      if (a + i >= 0) dry[a + i] += wave(float(i) / kRate);
    }
  };
  const auto kick = [&](float at, float v) {
    float phase = 0.0f;
    add(at, 0.30f, [&](float x) {
      phase += kPi2 * (48.0f + 130.0f * expf(-x * 45.0f)) / kRate;
      return v * (sinf(phase) * expf(-x * 11.0f) + 0.25f * rnd() * expf(-x * 400.0f));
    });
  };
  const auto snare = [&](float at, float v) {
    float hp = 0.0f, last = 0.0f;
    add(at, 0.25f, [&](float x) {
      const float w = rnd();
      hp = 0.82f * (hp + w - last);
      last = w;
      return v * (0.55f * hp * expf(-x * 17.0f) + 0.45f * sinf(kPi2 * 185.0f * x) * expf(-x * 26.0f));
    });
  };
  const auto hat = [&](float at, float v, float decay) {
    float hp = 0.0f, last = 0.0f;
    add(at, 0.2f, [&](float x) {
      const float w = rnd();
      hp = 0.35f * (hp + w - last);
      last = w;
      return v * hp * expf(-x * decay);
    });
  };
  const auto saw = [&](float at, float len, float hz, float v, float cut, float attack, float decay) {
    float ph = rnd.unit(), lp = 0.0f;
    add(at, len, [&](float x) {
      ph += hz / kRate;
      if (ph > 1.0f) ph -= 1.0f;
      lp += cut * ((ph * 2.0f - 1.0f) - lp);
      const float env = fminf(1.0f, x / attack) * expf(-x * decay) * fminf(1.0f, (len - x) / 0.02f);
      return v * lp * env;
    });
  };

  // the beat grid
  float now = s.start;
  int step = 0;
  const float roots[8] = {55.0f, 55.0f, 43.65f, 49.0f, 55.0f, 65.41f, 43.65f, 41.2f};
  const float scale[7] = {220.0f, 246.9f, 261.6f, 329.6f, 392.0f, 440.0f, 523.3f};
  while (now < s.seconds) {
    const float bpm = s.bpm * (1.0f + s.drift * now / s.seconds);
    const float sixteenth = 60.0f / bpm / 4.0f;
    const int bar = step / s.steps;
    const int in = step % s.steps;
    if (in % 4 == 0) t.beats.push_back(now);
    const bool quiet = now >= s.breakFrom && now < s.breakTo;
    const float late = (step & 1) ? s.swing * sixteenth * 2.0f : 0.0f;
    const auto when = [&] { return now + late + s.human * rnd(); };
    const auto hit = [&](const std::string& line) -> float {
      if (line.empty()) return 0.0f;
      const char c = line[step % line.size()];
      return c == 'x' ? 1.0f : (c == 'o' ? 0.45f : 0.0f);
    };
    if (!quiet) {
      if (const float v = hit(s.kick)) kick(when(), 0.95f * v * s.drums);
      if (const float v = hit(s.snare)) snare(when(), 0.75f * v * s.drums);
      if (const float v = hit(s.hat)) hat(when(), 0.30f * v * s.drums, v > 0.6f ? 45.0f : 70.0f);
      if (const float v = hit(s.bass)) saw(when(), sixteenth * 1.7f, roots[bar & 7] * 2.0f, 0.55f * v, 0.10f, 0.004f, 5.0f);
    }
    if (in == 0 && s.pad > 0.0f) {
      const float r = roots[bar & 7] * 4.0f;
      const float len = sixteenth * s.steps;
      for (const float k : {1.0f, 1.26f, 1.5f, 2.0f}) saw(now, len, r * k, 0.16f * s.pad, 0.16f, 0.12f, 0.25f);
    }
    if (s.lead > 0.0f && rnd.unit() < (in % 2 ? 0.16f : 0.38f)) {  // a singer who does not care about the grid
      const float hz = scale[int(rnd.unit() * 6.99f)] * 2.0f;
      const float at = now + 0.02f * rnd();
      const float len = sixteenth * (1.0f + 4.0f * rnd.unit());
      add(at, len, [&](float x) {
        const float w = kPi2 * hz * x + 0.6f * sinf(kPi2 * 5.5f * x);
        const float env = fminf(1.0f, x / 0.03f) * fminf(1.0f, (len - x) / 0.05f);
        return 0.22f * s.lead * env * (sinf(w) + 0.5f * sinf(2 * w) + 0.3f * sinf(3 * w) + 0.15f * sinf(5 * w));
      });
    }
    now += sixteenth;
    step++;
  }

  // loudness war: soft clipping, then speaker, room and microphone
  const int delays[4] = {1117, 1553, 1949, 2683};
  std::vector<float> comb[4];
  for (int k = 0; k < 4; k++) comb[k].assign(delays[k], 0.0f);
  float hp = 0.0f, last = 0.0f;
  const float r = expf(-kPi2 * s.highpass / kRate);
  for (int i = 0; i < n; i++) {
    float x = tanhf(dry[i] * 1.1f);
    hp = r * (hp + x - last);
    last = x;
    float wet = 0.0f;
    for (int k = 0; k < 4; k++) {
      float& c = comb[k][i % delays[k]];
      wet += c;
      c = hp + c * 0.62f;
    }
    t.samples[i] = (hp + s.room * 0.25f * wet) * s.level + s.hiss * rnd();
  }
  return t;
}

/// No music at all: two people talk in a kitchen, and now and then something clatters.
inline std::vector<float> talk(float seconds, uint32_t seed) {
  const int n = int(seconds * kRate);
  std::vector<float> out(n, 0.0f);
  Noise rnd;
  rnd.s = seed * 6151u + 7u;
  float now = 0.5f, pitch = 120.0f, loud = 0.2f;
  while (now < seconds) {
    if (rnd.unit() < 0.10f) {  // the other one, or a breath
      now += 0.2f + 1.3f * rnd.unit();
      pitch = rnd.unit() < 0.5f ? 115.0f : 205.0f;
      loud = 0.10f + 0.15f * rnd.unit();
    }
    const float len = 0.09f + 0.20f * rnd.unit();  // a syllable: consonant and vowel
    const float hz = pitch * (0.85f + 0.35f * rnd.unit());
    const float first = 300.0f + 500.0f * rnd.unit(), second = 900.0f + 1400.0f * rnd.unit();
    const float hiss = rnd.unit() < 0.4f ? 0.5f : 0.05f;
    const float hard = 0.4f + 0.6f * rnd.unit();
    float ph = 0.0f, last = 0.0f;
    for (int i = 0, a = int(now * kRate); i < int(len * kRate) && a + i < n; i++) {
      const float x = float(i) / kRate;
      const float env = fminf(1.0f, x / 0.02f) * fminf(1.0f, (len - x) / 0.04f);
      ph += hz * (1.0f - 0.15f * x / len) / kRate;
      float v = 0.0f;
      for (int k = 1; k <= 20; k++) {
        const float f = hz * k;
        const float tone = 1.0f / (1.0f + powf((f - first) / 120.0f, 2.0f)) + 0.5f / (1.0f + powf((f - second) / 160.0f, 2.0f)) + 0.03f;
        v += tone * sinf(kPi2 * ph * k);
      }
      const float w = rnd();
      out[a + i] += loud * hard * env * (0.4f * v + (x < 0.05f ? hiss : 0.02f) * (w - last));
      last = w;
    }
    now += len + 0.03f * rnd.unit();
    if (rnd.unit() < 0.03f) {  // a plate
      const float f = 1500.0f + 2500.0f * rnd.unit(), v = 0.1f + 0.3f * rnd.unit();
      for (int i = 0, a = int((now + 0.3f * rnd()) * kRate); i < kRate / 4 && a + i < n; i++) {
        if (a + i >= 0) out[a + i] += v * expf(-i * 30.0f / kRate) * (sinf(kPi2 * f * i / kRate) + 0.6f * rnd());
      }
    }
  }
  for (float& v : out) v += 0.0006f * rnd();
  return out;
}

/// What AudioReactive makes of it: one spectrum per 512 samples.
struct Spectrum {
  float time;       ///< when it is ready, seconds
  float volume;
  uint8_t bands[16];
};

class Listener {
public:
  std::vector<Spectrum> hear(const std::vector<float>& in) {
    std::vector<Spectrum> out;
    float re[512], im[512], win[512];
    for (int i = 0; i < 512; i++) {  // Blackman-Harris
      const float a = kPi2 * i / 511.0f;
      win[i] = 0.35875f - 0.48829f * cosf(a) + 0.14128f * cosf(2 * a) - 0.01168f * cosf(3 * a);
    }
    float low = 0.0f;
    for (size_t at = 0; at + 512 <= in.size(); at += 512) {
      float peak = 0.0f;
      for (int i = 0; i < 512; i++) {
        float v = in[at + i] * 32767.0f / 4.0f;
        v = v > 31000.0f ? 31000.0f : (v < -31000.0f ? -31000.0f : v);
        low += 0.0225f * (v - low);
        v -= low;
        re[i] = v;
        im[i] = 0.0f;
        peak = fmaxf(peak, fabsf(v));
      }
      for (int k = 0; k < 4; k++) volume(peak);  // runs in the main loop, more often than the FFT
      const bool open = _avg > 0.25f;
      float c[16];
      if (open) {
        for (int i = 0; i < 512; i++) re[i] *= win[i];
        fft(re, im);
        float mag[256];
        for (int i = 0; i < 256; i++) mag[i] = sqrtf(re[i] * re[i] + im[i] * im[i]) / 16.0f;
        mag[0] = 0.0f;
        static const int from[16] = {1, 2, 3, 5, 7, 10, 13, 19, 26, 33, 44, 56, 70, 86, 104, 165};
        static const int to[16] = {1, 2, 4, 6, 9, 12, 18, 25, 32, 43, 55, 69, 85, 103, 164, 215};
        for (int b = 0; b < 16; b++) {
          float sum = 0.0f;
          for (int i = from[b]; i <= to[b]; i++) sum += mag[i] * mag[i];
          c[b] = _calc[b] = sqrtf(sum / float(to[b] - from[b] + 1));
        }
        c[14] *= 0.88f;
        c[15] *= 0.70f;
      } else {
        for (int b = 0; b < 16; b++) {
          _calc[b] *= 0.85f;
          if (_calc[b] < 4.0f) _calc[b] = 0.0f;
          c[b] = _calc[b];
        }
      }
      Spectrum s;
      s.time = float(at + 512) / kRate;
      s.volume = _agcSmooth;
      static const float pink[16] = {1.70f, 1.71f, 1.73f, 1.78f, 1.68f, 1.56f, 1.55f, 1.63f, 1.79f, 1.62f, 1.80f, 2.06f, 2.47f, 3.35f, 6.83f, 9.55f};
      for (int b = 0; b < 16; b++) {
        if (open) c[b] *= pink[b] * 0.40f * _gain;
        _smooth[b] += (c[b] > _smooth[b] ? 0.78f : 0.33f) * (c[b] - _smooth[b]);
        _smooth[b] = fminf(_smooth[b], 1023.0f);
        float r = _smooth[b] * 0.38f - 6.0f;
        r = r > 1.0f ? sqrtf(r) : 0.0f;
        r *= (0.85f + float(b) / 4.5f) * 255.0f / 16.0f;
        s.bands[b] = uint8_t(r > 255.0f ? 255.0f : r + 0.5f);
      }
      out.push_back(s);
    }
    return out;
  }

private:
  float _calc[16] = {}, _smooth[16] = {};
  float _exp = 0.0f, _max = 0.0f, _avg = 0.0f, _gain = 1.0f, _integral = 0.0f, _agcSmooth = 0.0f;

  void volume(float peak) {
    constexpr float squelch = 10.0f;
    _exp += (peak > _exp && _exp > squelch ? 0.073f : 0.18f) * (peak - _exp);
    const float real = _exp <= squelch ? 0.0f : _exp;
    if (_max < real) _max += 0.5f * (real - _max);
    else if (_gain * _max > 336.0f) _max += 0.5f * (real - _max);
    else _max *= 0.9994f;
    if (_max < 0.5f) _max = 0.0f;
    const float adj = fminf(255.0f, real * 60.0f / 40.0f + real / 16.0f);
    _avg = (_avg * 15.0f + adj) / 16.0f;
    // gain control
    float want = _gain;
    const float amplified = real * _gain;
    if (real < 2.0f || _max < 1.0f) {
      _integral *= 0.91f;
    } else {
      want = (amplified <= 88.0f ? 112.0f : 220.0f) / _max;
    }
    want = fminf(32.0f, fmaxf(1.0f / 64.0f, want));
    const float err = want - _gain;
    if (want > 0.085f && want < 6.5f && _gain * _max < 336.0f) _integral += err * 0.0005f;
    else _integral *= 0.9f;
    const float follow = amplified > 240.0f || amplified < squelch + 32.0f ? 1.0f / 192.0f : 1.0f / 6144.0f;
    _gain += follow * (0.6f * err + 1.7f * _integral);
    _gain = fminf(32.0f, fmaxf(1.0f / 64.0f, _gain));
    const float loud = fminf(255.0f, real * _gain);
    _agcSmooth += (loud - _agcSmooth) / 8.0f;
  }

  static void fft(float* re, float* im) {
    constexpr int n = 512;
    for (int i = 1, j = 0; i < n; i++) {
      int bit = n >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) {
        std::swap(re[i], re[j]);
        std::swap(im[i], im[j]);
      }
    }
    for (int len = 2; len <= n; len <<= 1) {
      const float a = -kPi2 / len;
      const float wr = cosf(a), wi = sinf(a);
      for (int i = 0; i < n; i += len) {
        float cr = 1.0f, ci = 0.0f;
        for (int k = 0; k < len / 2; k++) {
          const int p = i + k, q = p + len / 2;
          const float xr = re[q] * cr - im[q] * ci, xi = re[q] * ci + im[q] * cr;
          re[q] = re[p] - xr;
          im[q] = im[p] - xi;
          re[p] += xr;
          im[p] += xi;
          const float t = cr * wr - ci * wi;
          ci = cr * wi + ci * wr;
          cr = t;
        }
      }
    }
  }
};

}  // namespace studio
