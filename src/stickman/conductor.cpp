#include "conductor.h"

namespace stickman {

const Music& Conductor::step(const BeatTracker& heard, bool ear, bool rest, float dt) {
  Music& m = _music;
  m = heard.music();
  const bool sound = ear && m.playing;
  if (sound) {
    _heard = fminf(_heard + dt, 20.0f);
    _pause = 0.0f;
  } else {
    _pause += dt;
  }

  // a break between two songs is a chance to catch some breath
  const bool breather = _heard > 10.0f && _pause < 9.0f;
  if (!sound && ear && (rest || breather)) {
    m.playing = false;
    m.kick = m.energy = 0.0f;
    m.drop = false;
    return m;
  }
  if (!sound) _heard = 0.0f;

  // without a beat to follow the clock of the tracker runs on at the tempo from the settings
  const float target = sound && heard.locked() ? 0.0f : 1.0f;
  _own += (target - _own) * sat(dt * (target > _own ? 0.35f : 2.5f));
  const float beat = m.beat;
  if (_own > 0.02f) {
    const float in = frac(beat);
    const float kick = 0.85f * expf(-in * 4.0f) * (int(floorf(beat)) & 1 ? 0.75f : 1.0f);
    const float wave = 0.50f + 0.22f * sinf(beat * kTau / 96.0f);  // quiet and lively parts take turns
    m.kick = lerp(m.kick, kick, _own);
    m.energy = lerp(m.energy, sound ? fmaxf(0.8f * wave, m.energy) : wave, _own);
    m.level = lerp(m.level, 0.4f + 0.5f * kick, _own);
    m.playing = true;
    if (_own > 0.9f && !sound && floorf(beat / 96.0f) != floorf(_before / 96.0f)) m.drop = true;
  }
  _before = beat;
  return m;
}

}  // namespace stickman
