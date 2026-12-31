#include "choreographer.h"

#include <initializer_list>

namespace stickman {

namespace {
constexpr float kBlend = 0.65f;  ///< beats to get from one move into the next one
}

void Choreographer::reset(uint32_t seed) {
  renew(*this);
  _rng.s = seed ? seed : 1;
  _now.move = findMove("groove");
}

void Choreographer::remember(int move) {
  for (int i = 5; i > 0; i--) _recent[i] = _recent[i - 1];
  _recent[0] = uint8_t(move);
}

int Choreographer::pick(float energy, bool special) {
  // a move fits best when the energy lies in the middle of its range; what was danced lately has to wait
  float best = -1.0f;
  int choice = _now.move;
  const float e = energy * 100.0f;
  for (int i = 0; i < kMoveCount; i++) {
    const Move& m = kMoves[i];
    if (m.flags & kIdle) continue;
    if (bool(m.flags & kSpecial) != special) continue;
    if (i == _now.move) continue;
    float fit = 1.0f;
    if (e < m.low) fit = 1.0f - (m.low - e) / 12.0f;
    if (e > m.high) fit = 1.0f - (e - m.high) / 12.0f;
    if (fit <= 0.0f) continue;
    for (int k = 0; k < 6; k++) {
      if (_recent[k] == i) fit *= 0.06f + 0.10f * float(k);
    }
    // weighted lottery: the highest ticket wins
    const float ticket = powf(_rng.unit() + 1e-4f, 1.0f / (fit * m.weight));
    if (ticket > best) {
      best = ticket;
      choice = i;
    }
  }
  return choice;
}

void Choreographer::change(int move, float at, float start, float beats) {
  _before = _now;
  _now.move = move;
  _now.mirror = (kMoves[move].flags & kMirror) && (_rng.next() & 1);
  _now.from = at;
  _now.start = start;
  _now.end = at + beats;
  _now.sec = 0.0f;
  _now.wished = false;
  _again = 0;
  _blendFrom = _beat;
  _blending = true;
  for (int crew = 0; crew < 2; crew++) _way[crew] = Way(this->at(_before, _beat, crew), this->at(_now, _beat, crew));
  remember(move);
}

void Choreographer::special(float at, float energy) {
  const int s = pick(energy, true);
  change(s, at, at, float(kMoves[s].beats));
  _sinceSpecial = 0;
  _drop = -100.0f;
}

void Choreographer::request(int move, int count) {
  _wish = move;
  _wishBeats = count;
}

void Choreographer::step(const Music& m, float wildness, float dt) {
  // the beat clock may be put right by the tracker; never let that throw the dancer far off
  if (fabsf(m.beat - _beat) > 4.0f) {
    const float jump = 4.0f * floorf((m.beat - _beat) * 0.25f + 0.5f);
    for (Turn* t : {&_now, &_before}) {
      t->start += jump;
      t->from += jump;
      t->end += jump;
    }
    _blendFrom += jump;
    _drop += jump;
  }
  _beat = m.beat;
  _now.sec += dt;
  _before.sec += dt;
  if (_blending && _beat >= _now.from) _blending = false;

  const float energy = sat(m.energy * 0.75f + (wildness - 0.5f) * 0.9f + 0.12f);
  _amp += (lerp(0.65f, 1.15f, energy) - _amp) * sat(dt * 2.0f);
  _quiet = m.playing ? 0.0f : _quiet + dt;
  if (m.drop) _drop = _beat;
  if (_blending) return;

  const uint8_t flags = kMoves[_now.move].flags;
  const bool resting = flags & kIdle;
  const bool busy = ((flags & kSpecial) || _now.wished) && _beat < _now.end;  // must not be interrupted
  const float next = ceilf(_beat + kBlend * 0.7f);  // first beat that leaves enough time for the way there
  // steps are counted from the start of a bar, so that claps meet the snare
  const float bar = 4.0f * floorf((next - m.one) * 0.25f) + m.one;

  if (_wish >= 0) {
    const Move& w = kMoves[_wish];
    const bool once = w.flags & kSpecial;
    const float beats = _wishBeats ? float(_wishBeats) : (once ? float(w.beats) : most(8.0f, float(w.beats)));
    change(_wish, next, once ? next : bar, once ? float(w.beats) : beats);
    _now.wished = true;
    if (once) _again = int(beats / w.beats - 0.5f);
    _wish = -1;
    return;
  }
  if (_again > 0) {
    if (_beat < _now.end - kBlend) return;
    const int left = _again - 1;
    const float at = most(_now.end, next);
    change(_now.move, at, at, float(kMoves[_now.move].beats));
    _now.wished = true;
    _again = left;
    return;
  }

  if (!m.playing) {
    if (!resting) {
      if (_quiet > 1.2f && !busy) change(findMove("wait"), next, next, 0.0f);
      return;
    }
    // wait, fidget, wait, ... fall asleep
    if (_now.move == findMove("sleep")) return;
    if (_quiet > 50.0f) {
      change(findMove("sleep"), next + 2.0f, next, 0.0f);  // sits down slowly
    } else if (_now.sec > 7.0f) {
      const int wait = findMove("wait");
      const int other = findMove(_rng.next() & 1 ? "tap foot" : "fix hat");
      change(_now.move == wait ? other : wait, next, next, 0.0f);
    }
    return;
  }

  if (resting && !busy) {  // the music is back
    change(pick(least(energy, 0.45f), false), next, bar, 8.0f);
    return;
  }
  if (_drop > _beat - 2.0f && !busy) {
    special(next, most(energy, 0.75f));
    return;
  }
  const float end = 4.0f * ceilf((_now.end - m.one) * 0.25f - 0.002f) + m.one;  // change with the bar
  if (_beat < end - kBlend) return;
  const float at = most(end, next);
  if (++_sinceSpecial > 3 && _rng.unit() < 0.35f + 0.25f * energy) {
    special(at, energy);
    return;
  }
  const int move = pick(energy, false);
  const int length = kMoves[move].beats;
  int beats = length < 8 ? 8 : length;
  if (energy < 0.5f && length <= 8 && (_rng.next() & 1)) beats *= 2;  // calm music: stay with a move for longer
  change(move, at, at, float(beats));
}

Pose Choreographer::at(const Turn& t, float beat, bool crew) const {
  static const int cheer = findMove("raise roof");
  static const int groove = findMove("groove");
  int move = t.move;
  if (crew && (kMoves[move].flags & kNoCrew)) move = kMoves[move].flags & kSpecial ? cheer : groove;
  Beat b;
  b.b = beat - t.start;
  b.amp = _amp;
  b.sec = t.sec;
  Pose p;
  kMoves[move].fn(p, b);
  return t.mirror ? mirrored(p) : p;
}

Pose Choreographer::pose(float ahead, bool crew) {
  const float beat = _beat + ahead;
  const Pose now = at(_now, beat, crew);
  const float k = _blending || ahead < 0.0f ? smooth((beat - _blendFrom) / (_now.from - _blendFrom)) : 1.0f;
  if (k >= 1.0f) return now;
  const Pose old = at(_before, beat, crew);
  Pose mix = blend(old, now, k, _way[crew]);
  // feet do not slide into their new place, they step
  for (int i = 0; i < 2; i++) {
    const float far = sat((fabsf(now.foot[i].x - old.foot[i].x) + fabsf(now.foot[i].z - old.foot[i].z)) * 0.10f);
    mix.foot[i].y += 6.0f * far * 4.0f * k * (1.0f - k);
  }
  return mix;
}

}  // namespace stickman
