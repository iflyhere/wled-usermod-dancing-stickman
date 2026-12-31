#include "beat_tracker.h"

#include <cstdlib>
#include <cstring>

namespace stickman {

namespace {
constexpr float kMemory = 4.0f;    ///< seconds the bank looks back
constexpr float kUsualTempo = 112.0f / 60.0f;  ///< Hz

// Which band belongs to whom: a kick lives in the two lowest ones, a snare is the only thing that
// jumps between 1 and 4.5 kHz, hats are above that, notes in between.
constexpr uint8_t kGroup[16] = {0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3};
constexpr float kGroupSize[4] = {2.0f, 6.0f, 6.0f, 2.0f};
constexpr float kLowest43 = 1.5f, kLowest86 = 0.7f;  ///< weights inside the kick group: bass guitars reach into the second band

// How likely a hit is on each sixteenth of a bar.
constexpr float kRhythm[4][16] = {
    {1.0f, -0.1f, 0.05f, 0.1f, 0.55f, -0.1f, 0.15f, 0.1f, 0.75f, -0.1f, 0.25f, 0.1f, 0.55f, -0.1f, 0.1f, 0.0f},
    {0.4f, 0.0f, 0.1f, 0.05f, 0.15f, 0.0f, 0.1f, 0.05f, 0.3f, 0.0f, 0.1f, 0.05f, 0.15f, 0.0f, 0.1f, 0.05f},
    {-0.4f, -0.1f, 0.0f, 0.3f, 1.0f, -0.1f, 0.25f, 0.1f, 0.40f, 0.1f, 0.0f, 0.3f, 1.0f, -0.1f, 0.25f, 0.1f},
    {0.15f, -0.1f, 0.3f, -0.1f, 0.15f, -0.1f, 0.3f, -0.1f, 0.15f, -0.1f, 0.3f, -0.1f, 0.15f, -0.1f, 0.3f, -0.1f}};
constexpr float kSay[4] = {1.0f, 0.3f, 0.9f, 0.5f};

inline float toward(float dt, float seconds) { return 1.0f - expf(-dt / seconds); }
}  // namespace

void BeatTracker::reset() {
  const float lead = _lead, fallback = _fallback;
  renew(*this);
  _lead = lead;
  _fallback = _shownHz = fallback;
}

void BeatTracker::prepare() {
  const float fade = expf(-kTick / kMemory);
  for (int i = 0; i < kBank; i++) {
    const float hz = 0.25f * kLowest * powf(2.0f, float(i) / kOctave);
    _bank[i] = {0.0f, 0.0f, fade * cosf(kTau * hz * kTick), fade * sinf(kTau * hz * kTick)};
  }
  for (int i = 0; i < kTempos; i++) {
    const float off = float(i) / kOctave - log2f(kUsualTempo / kLowest);
    _prior[i] = expf(-0.5f * pow2(off / 0.62f));
  }
  _ready = true;
}

/// How well a tempo explains the onsets: as bars, halves, beats, eighths and sixteenths.
float BeatTracker::strength(int i) const {
  const auto size = [this](int k) { return sqrtf(pow2(_bank[k].re) + pow2(_bank[k].im)); };
  const int beat = i + 2 * kOctave;
  const float sum = 0.35f * size(beat - 2 * kOctave) + 0.55f * size(beat - kOctave) + size(beat) + 0.9f * size(beat + kOctave) +
                    0.7f * size(beat + 2 * kOctave);
  return sum * _prior[i] / fmaxf(_bankSum, 1e-3f);
}

void BeatTracker::feed(const uint8_t* bands, float volume, uint32_t now) {
  if (!_ready) prepare();
  float dt = _any ? float(now - _fed) * 0.001f : 0.023f;
  _fed = now;
  if (!_any) {
    for (int i = 0; i < 16; i++) _last[i] = bands[i];
    _any = true;
    return;
  }
  if (dt <= 0.0f) return;
  if (dt > 0.5f) dt = 0.5f;

  // --- onsets: how much did each group of bands rise, compared with what is usual for this music? ---
  float rise[kDrums] = {};
  float sum = 0.0f, bass = 0.0f, treble = 0.0f, rises = 0.0f;
  for (int i = 0; i < 16; i++) {
    const float v = bands[i];
    const float up = v - _last[i];
    // loud hits count for more: right after another note the rise alone would look too small
    if (up > 0.0f) rise[kGroup[i]] += up * (0.1f + v * (1.0f / 128.0f)) * (i == 0 ? kLowest43 : (i == 1 ? kLowest86 : 1.0f));
    _last[i] = v;
    sum += v;
    if (i < 3) bass += v;
    if (i >= 11) treble += v;
  }
  bass *= 1.0f / (3.0f * 255.0f);
  treble *= 1.0f / (5.0f * 255.0f);
  float part[kDrums], hit[kDrums];
  for (int k = 0; k < kDrums; k++) {
    rises += rise[k];
    _slow[k] += (rise[k] - _slow[k]) * toward(dt, rise[k] > _slow[k] ? 5.0f : 9.0f);
    part[k] = fminf(rise[k] / (_slow[k] + 2.0f * kGroupSize[k]), 8.0f);
    _mean[k] += (part[k] - _mean[k]) * toward(dt, 1.5f);
    hit[k] = fmaxf(0.0f, part[k] - 0.9f * _mean[k]);
  }

  // --- tempo bank ---
  const float onset = hit[Kick] + 0.5f * hit[Notes] + 0.8f * hit[Snare] + 0.45f * hit[Hats];
  _rest += dt;
  int ticks = int(_rest / kTick);
  _rest -= ticks * kTick;
  if (ticks > 40) ticks = 40;
  _bankSum = _bankSum * expf(-ticks * kTick / kMemory) + onset;
  _bankUsual += (_bankSum - _bankUsual) * toward(dt, _bankSum > _bankUsual ? 6.0f : 40.0f);
  for (Phasor& p : _bank) {
    float re = p.re, im = p.im;
    for (int t = 0; t < ticks; t++) {
      const float r = re * p.cr - im * p.ci;
      im = re * p.ci + im * p.cr;
      re = r;
    }
    p.re = re + onset;
    p.im = im;
  }

  // --- remember the hits; strong ones count for more ---
  Hit& h = _hits[_head];
  h.ms = uint16_t(now);
  for (int k = 0; k < kDrums; k++) h.power[k] = uint8_t(fminf(255.0f, hit[k] * hit[k] * 4.0f));
  _head = (_head + 1) % kHits;
  if (_count < kHits) _count++;

  // --- mood ---
  _loud += (volume - _loud) * toward(dt, 0.6f);
  _loudest = fmaxf(_loud, _loudest - _loudest * dt / 90.0f);
  if (_loudest < 30.0f) _loudest = 30.0f;
  const float slow = toward(dt, 4.0f);
  _mood[0] += (rises / dt / 16.0f - _mood[0]) * slow;
  _mood[1] += (treble - _mood[1]) * slow;
  _mood[2] += (bass - _mood[2]) * slow;
  _mood[3] += (sum / 16.0f - _mood[3]) * slow;
  _fullest = fmaxf(fmaxf(_mood[3], 30.0f), _fullest * (1.0f - dt / 80.0f));
  _kick = fmaxf(_kick * expf(-dt / 0.13f), sat((part[Kick] - 1.6f) * 0.32f));

  const bool sound = sum > 24.0f;
  _silent = sound ? fmaxf(0.0f, _silent - dt * 4.0f) : _silent + dt;
  if (_silent > 3.0f) {  // whatever comes next is another song
    _bankUsual = 0.0f;
    for (float& s : _slow) s = 0.0f;
  }

  // --- a drop: the bass was gone for a while and comes back at full strength ---
  _bass += (bass - _bass) * toward(dt, bass > _bass ? 0.06f : 0.5f);
  _bassUsual += (_bass - _bassUsual) * toward(dt, _bass > _bassUsual ? 3.0f : 25.0f);
  _sinceDrop += dt;
  if (_bass < 0.45f * _bassUsual) {
    _bassGone += dt;
  } else if (_bass > 0.85f * _bassUsual) {
    if (_bassGone > 3.0f && _sinceDrop > 12.0f && _bassUsual > 0.06f && _locked && _silent < 0.1f) {
      _dropNow = true;
      _sinceDrop = 0.0f;
    }
    _bassGone = 0.0f;
  }

  for (int i = 0; i < 16; i++) _music.bands[i] = bands[i] * (1.0f / 255.0f);

  _scored += dt;
  if (_scored > 0.1f) {
    if (_bankSum > 0.35f * _bankUsual) {  // not in a break
      score(_scored);
      collect(now);
      align(_scored);
    }
    _scored = 0.0f;
  }
}

/// Which tempo?
void BeatTracker::score(float dt) {
  if (_bankSum < 0.5f) return;
  int best = 0;
  float top = -1.0f;
  float s[kTempos];
  for (int i = 0; i < kTempos; i++) {
    s[i] = strength(i);
    if (_calm > 0.0f && kLowest * powf(2.0f, float(i) / kOctave) > 1.8f * _hz) s[i] *= 0.6f;
    if (s[i] > top) {
      top = s[i];
      best = i;
    }
  }
  // exact position of the peak between the steps
  float off = 0.0f;
  if (best > 0 && best < kTempos - 1) {
    const float a = s[best - 1], b = s[best], c = s[best + 1];
    const float n = a - 2.0f * b + c;
    if (fabsf(n) > 1e-6f) off = clampf(0.5f * (a - c) / n, -0.5f, 0.5f);
  }
  const float found = kLowest * powf(2.0f, (best + off) / kOctave);

  const float mine = kOctave * log2f(_hz / kLowest);
  const int bin = int(clampf(mine + 0.5f, 0.0f, kTempos - 1.0f));

  if (fabsf(best + off - mine) < 1.6f) {
    // same tempo: small corrections only
    _hz += (found - _hz) * sat(dt * (_locked ? 0.25f : 1.5f));
    _steady = least(_steady + dt, 30.0f);
    _rival = fmaxf(0.0f, _rival - dt);
  } else if (s[best] > (_locked ? 1.10f + 0.15f * _backbeat + 0.6f * fmaxf(0.0f, _confidence - 0.2f) : 1.0f) * s[bin]) {
    if (_rivalBin < 0 || abs(best - _rivalBin) > 1) {
      _rivalBin = best;
      _rival = 0.0f;
    }
    _rival += dt;
    // the longer a tempo has lasted, the longer it survives a break in which the singer has another one
    if (_rival > (_locked ? 2.5f + 0.2f * _steady : 0.5f)) {
      _hz = found;
      _steady = 0.0f;
      _rival = 0.0f;
      _rivalBin = -1;
      _error = 0.0f;
      _confidence *= 0.5f;
    }
  } else {
    _rival = fmaxf(0.0f, _rival - dt);
  }
}

/// Lays the hits of the last seconds over one bar, seen from the clock and with the tempo of now.
void BeatTracker::collect(uint32_t now) {
  memset(_slot, 0, sizeof(_slot));
  const uint16_t ms = uint16_t(now);
  // the clock is a little behind the newest hit
  const double beat = _beat + double(float(int32_t(now - _ticked)) * 0.001f * _hz);
  const float in = float(beat - 4.0 * floor(beat * 0.25));
  float near = 0.0f, weight = 0.0f;
  for (int i = 0; i < _count; i++) {
    const Hit& h = _hits[i];
    if (!(h.power[Kick] | h.power[Notes] | h.power[Snare] | h.power[Hats])) continue;
    const float age = uint16_t(ms - h.ms) * 0.001f;
    if (age > 10.0f) continue;
    float pos = in - age * _hz;
    pos -= 4.0f * floorf(pos * 0.25f);
    const float fresh = 1.0f / (1.0f + pow2(age * (1.0f / 5.0f)));
    const float at = pos * (kSlots / 4.0f);
    const int slot = int(at);
    const float part = at - slot;
    for (int k = 0; k < kDrums; k++) {
      const float v = h.power[k] * fresh * (1.0f / 16.0f);
      _slot[k][slot & (kSlots - 1)] += v * (1.0f - part);
      _slot[k][(slot + 1) & (kSlots - 1)] += v * part;
    }
    const float off = pos - floorf(pos + 0.5f);  // > 0: the hit came after the beat
    if (fabsf(off) < 0.14f) {
      const float w = (h.power[Kick] + h.power[Snare]) * fresh * fresh * (1.0f - pow2(off / 0.14f));
      near -= w * off;
      weight += w;
    }
  }
  _error = weight > 4.0f ? near / weight : 0.0f;
}

/// Where in the bar are we?
void BeatTracker::align(float dt) {
  // hits smeared over their neighbours, so that small errors do not matter
  float soft[kDrums][kSlots];
  float total = 0.0f;
  for (int k = 0; k < kDrums; k++) {
    float all = 0.0f;
    for (int i = 0; i < kSlots; i++) all += _slot[k][i];
    const float mean = all / kSlots;
    for (int i = 0; i < kSlots; i++) {
      const float a = _slot[k][(i - 1) & (kSlots - 1)], b = _slot[k][i], c = _slot[k][(i + 1) & (kSlots - 1)];
      soft[k][i] = (0.6f * a + b + 0.6f * c - 2.2f * mean) * kSay[k];
    }
    total += all * kSay[k];
  }
  if (total < 3.0f) {
    _confidence *= 1.0f - sat(dt * 0.5f);
    return;
  }
  float score[kSlots];
  int best = 0;
  float mean = 0.0f;
  for (int r = 0; r < kSlots; r++) {
    float v = 0.0f;
    for (int k = 0; k < kDrums; k++) {
      for (int s = 0; s < 16; s++) v += kRhythm[k][s] * soft[k][(s * 4 + r) & (kSlots - 1)];
    }
    score[r] = v;
    mean += v / kSlots;
    if (v > score[best]) best = r;
  }
  const float sure = sat((fmaxf(score[0], 0.0f) + fmaxf(score[best] - score[0], 0.0f) * 0.3f) / total * 1.6f);
  _confidence += (sure - _confidence) * sat(dt * 1.5f);
  // Music keeps its tempo. In a conversation something seems to have a beat, too, but every few seconds it is
  // another one. So a tempo that lasts needs less proof.
  const float lasting = sat((_steady - 1.0f) * 0.2f);
  _locked = _confidence > (_locked ? 0.17f - 0.10f * lasting : 0.28f - 0.16f * lasting);

  // a snare that plays once per bar instead of twice: the music is only half as fast
  float re1 = 0.0f, im1 = 0.0f, re2 = 0.0f, im2 = 0.0f, snare = 0.0f;
  for (int i = 0; i < kSlots; i++) {
    const float a = kTau * i / kSlots, v = _slot[Snare][i];
    re1 += v * cosf(a);
    im1 += v * sinf(a);
    re2 += v * cosf(2.0f * a);
    im2 += v * sinf(2.0f * a);
    snare += v;
  }
  const float once = sqrtf(pow2(re1) + pow2(im1)) / (snare + 1.0f), twice = sqrtf(pow2(re2) + pow2(im2)) / (snare + 1.0f);
  _backbeat += (sat((twice - once - 0.15f) * 4.0f) - _backbeat) * sat(dt * 0.8f);
  _calm = fmaxf(0.0f, _calm - dt);
  if (_locked && _hz > 152.0f / 60.0f && once > 0.30f && once > 0.8f * twice) {
    _halfTime += dt;
    if (_halfTime > 2.0f) {
      _hz *= 0.5f;
      _beat *= 0.5;
      _shiftFor = _halfTime = 0.0f;
      _calm = 40.0f;
      return;
    }
  } else {
    _halfTime = fmaxf(0.0f, _halfTime - dt);
  }

  const int away = best > kSlots / 2 ? best - kSlots : best;
  if (abs(away) <= 1) {
    _shiftFor = 0.0f;
    return;
  }
  const bool sameBeat = (best & 15) == 0;
  // two places half a bar apart may take turns, that does not matter
  const int moved = (best - _shiftTo) & 15;
  if (moved > 3 && moved < 13) _shiftFor = 0.0f;
  _shiftTo = best;
  // a small advantage has to last, a big one convinces at once
  const float gain = (score[best] - score[0]) / total;
  _shiftFor = fmaxf(0.0f, _shiftFor + dt * clampf(gain * 25.0f - 0.25f, -1.0f, 2.5f));
  if (_shiftFor < (_locked ? (sameBeat ? 2.4f : 1.6f) : 0.4f)) return;

  _beat -= double(away) / 16.0;  // the bar starts at slot best
  _shiftFor = 0.0f;
}

void BeatTracker::tick(uint32_t now) {
  float dt = float(now - _ticked) * 0.001f;
  _ticked = now;
  if (dt <= 0.0f || dt > 0.5f) dt = 0.0f;

  // --- phase locked loop ---
  float step = _hz * dt;
  if (_silent < 1.0f && dt > 0.0f) {
    const float trust = sat(_confidence * 3.0f);
    const float fix = clampf(_error * dt * 1.5f * trust, -0.30f * step, 0.30f * step);
    step += fix;
    _hz = clampf(_hz * (1.0f + _error * dt * 0.12f * trust), 1.0f, 3.0f);
    _error -= fix;
  }
  _beat += double(step);

  // the clock everybody sees glides to its new place instead of jumping. Without a beat it keeps its
  // tempo for a while and then goes on with the one from the settings.
  _lost = _locked && _silent < 2.0f ? 0.0f : _lost + dt;
  if (_lost == 0.0f) _shownHz += (_hz - _shownHz) * toward(dt, 0.5f);
  else if (_lost > 6.0f) _shownHz += (_fallback - _shownHz) * toward(dt, 2.0f);
  double glide = double(_shownHz * dt);
  if (_lost == 0.0f || _confidence > 0.16f) {
    double gap = _beat + double(_hz * _lead) - _shown;
    gap -= floor(gap + 0.5);
    const float most = 0.30f * _hz * dt;
    glide += double(clampf(float(gap) * fminf(1.0f, dt * 6.0f), -most, most));
  }
  _shown += glide;

  Music& m = _music;
  m.beat = float(_shown - 4096.0 * floor(_shown * (1.0 / 4096.0)));  // a float gets coarse at large numbers
  m.one = int(int64_t(floor(_shown + 0.5) - floor(_beat + double(_hz * _lead) + 0.5)) & 3);
  m.bpm = _shownHz * 60.0f;
  m.playing = _silent < 1.5f;
  m.level = sat(_loud / (_loudest * 0.85f));

  // energy: fast songs, songs with punch, and the parts of a song in which everybody plays
  const float fast = ramp(80.0f, 140.0f, m.bpm);
  const float punch = ramp(1.8f, 5.0f, _mood[0] / fmaxf(_mood[3], 8.0f));
  const float full = ramp(0.45f, 0.95f, 0.4f * m.level + 0.6f * _mood[3] / _fullest);
  float want = 0.10f + 0.28f * fast + 0.27f * punch + 0.35f * full;
  if (_lost > 0.0f) want = fminf(want, 0.40f);  // noise is no reason to go wild
  if (!m.playing) want = 0.0f;
  _energy += (want - _energy) * toward(dt, 2.5f);
  m.energy = _energy;
  m.kick = _lost == 0.0f ? _kick : 0.4f * _kick;
  m.drop = _dropNow;
  _dropNow = false;
}

}  // namespace stickman
