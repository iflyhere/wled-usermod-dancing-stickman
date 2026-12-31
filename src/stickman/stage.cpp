#include "stage.h"

namespace stickman {

void Stage::reset(uint32_t seed) {
  renew(*this);
  _rng.s = seed ? seed : 7;
}

// --- things that fly around ---------------------------------------------------------------------------

Stage::Bit* Stage::freeBit() {
  Bit* oldest = &_bits[0];
  for (Bit& b : _bits) {
    if (b.life <= 0.0f) return &b;
    if (b.life < oldest->life) oldest = &b;
  }
  return oldest;
}

void Stage::burst(const StageLayout& l, int count) {
  for (int i = 0; i < count; i++) {
    Bit* b = freeBit();
    const bool left = i & 1;
    b->kind = Confetti;
    b->x = left ? 0.0f : float(l.w - 1);
    b->y = l.h * _rng.range(0.55f, 0.75f);
    b->vx = (left ? 1.0f : -1.0f) * l.w * _rng.range(0.15f, 1.0f);
    b->vy = -l.h * _rng.range(0.7f, 1.35f);
    b->life = _rng.range(1.6f, 3.2f);
    b->spin = _rng.range(0.0f, kTau);
    b->colour = uint8_t(_rng.below(16));
  }
}

void Stage::dust(float x, float y, float strength, float scale) {
  const int n = 3 + int(5.0f * strength);
  const float size = scale / 0.385f;
  for (int i = 0; i < n; i++) {
    Bit* b = freeBit();
    const float side = i & 1 ? 1.0f : -1.0f;
    b->kind = Dust;
    b->x = x + side * _rng.range(0.0f, 2.0f);
    b->y = y;
    b->vx = side * _rng.range(8.0f, 26.0f) * (0.5f + strength) * size;
    b->vy = -_rng.range(2.0f, 9.0f) * size;
    b->life = _rng.range(0.25f, 0.5f);
  }
}

void Stage::sleepLetter(float x, float y) {
  Bit* b = freeBit();
  b->kind = Letter;
  b->x = x;
  b->y = y;
  b->vx = 3.4f;
  b->vy = -6.5f;
  b->life = 3.4f;
  b->spin = _rng.range(0.0f, kTau);
}

namespace {
constexpr float kSparkLife = 0.24f;
constexpr float kRays[8][2] = {{1.0f, 0.0f}, {0.707f, 0.707f}, {0.0f, 1.0f}, {-0.707f, 0.707f},
                               {-1.0f, 0.0f}, {-0.707f, -0.707f}, {0.0f, -1.0f}, {0.707f, -0.707f}};
}

void Stage::spark(float x, float y) {
  Bit* b = freeBit();
  b->kind = Spark;
  b->x = x;
  b->y = y;
  b->vx = b->vy = 0.0f;
  b->life = kSparkLife;
  b->colour = uint8_t(_rng.below(16));
}

// --- fireworks ----------------------------------------------------------------------------------------

void Stage::rocket(const StageLayout& l) {
  Bit* b = freeBit();
  const float time = _rng.range(0.55f, 0.85f);
  b->kind = Rocket;
  b->x = l.w * _rng.range(0.15f, 0.85f);
  b->y = l.back;
  b->vx = l.w * _rng.range(-0.18f, 0.18f);
  b->vy = -(l.back - l.h * _rng.range(0.10f, 0.42f)) / time;
  b->life = time;
  b->colour = uint8_t(_rng.below(16));
}

void Stage::burstRocket(const StageLayout& l, const Lights& lights, const Bit& rocket) {
  const Bit from = rocket;  // its place may be taken by one of the stars
  const bool ring = _rng.next() & 1;
  const int second = _rng.next() & 1 ? 5 : 0;  // two colours
  const float wide = l.h * _rng.range(0.55f, 0.85f);
  constexpr int kStars = 24;
  const float turn = _rng.range(0.0f, kTau);
  for (int i = 0; i < kStars; i++) {
    Bit* b = freeBit();
    const float a = turn + i * (kTau / kStars);
    const float far = ring ? (i & 1 ? 1.0f : 0.55f) : sqrtf(_rng.range(0.05f, 1.0f));
    b->kind = Star;
    b->x = from.x;
    b->y = from.y;
    b->vx = cosf(a) * wide * far;
    b->vy = sinf(a) * wide * far;
    b->life = b->spin = _rng.range(0.8f, 1.35f);
    b->colour = uint8_t(from.colour + (i & 1 ? second : 0));
  }
  _sky = lights.at(from.colour) * 0.045f;
}

void Stage::skyRow(int y, Rgb* row, const StageLayout& l, const Lights& lights) const {
  const float py = float(y);
  if (py >= l.back) return;
  if (peak(_sky) > 0.0008f) {
    const Rgb c = _sky * (1.0f - 0.6f * py / l.back);
    for (int x = 0; x < l.w; x++) row[x] = row[x] + c;
  }
  const auto dot = [&](float x, float k, const Rgb& c) {
    const int at = floorInt(x);
    const float in = x - float(at);
    if (at >= 0 && at < l.w) row[at] = row[at] + c * (k * (1.0f - in));
    if (at + 1 >= 0 && at + 1 < l.w) row[at + 1] = row[at + 1] + c * (k * in);
  };
  for (int n = 0; n < _alive; n++) {
    const Bit& b = _bits[n];
    if (b.kind < Rocket || b.life <= 0.0f) continue;
    const float dy = py - b.y;
    if (b.kind == Rocket) {  // a spark with a tail
      if (dy < -1.0f || dy > 6.0f) continue;
      const float k = dy < 0.0f ? 1.0f + dy : pow2(1.0f - dy / 6.0f) * 0.7f;
      dot(b.x - b.vx * 0.012f * most(dy, 0.0f), k, Rgb{1.0f, 0.75f, 0.35f});
      continue;
    }
    const float k = 1.0f - fabsf(dy);
    if (k <= 0.0f) continue;
    const float left = b.life / b.spin;
    float shine = sat(left * 1.6f);
    if (left < 0.45f) shine *= 0.55f + 0.45f * sinf(b.life * 55.0f + b.x * 3.0f);  // twinkles before it goes out
    dot(b.x, 1.8f * k * shine, lerp(lights.at(b.colour), Rgb{1.0f, 1.0f, 1.0f}, 0.75f * sat(left * 4.0f - 3.0f)));
  }
}

// --- the floor ----------------------------------------------------------------------------------------

/// Which row of tiles is at a line of the picture? 0 is the far edge.
float Stage::tileRow(const StageLayout& l, float y) {
  const float far = 1.0f / (l.back - l.vanish);
  const float near = 1.0f / (float(l.h) - l.vanish);
  return (far - 1.0f / (y + 0.5f - l.vanish)) / (far - near) * kRows;
}

void Stage::light(int r, int c, float power, int colour) {
  if (r < 0 || r >= kRows || c < 0 || c >= kTiles || _tile[r][c] > power) return;
  _tile[r][c] = power;
  _tileColour[r][c] = uint8_t(colour);
}

void Stage::press(const StageLayout& l, float x, float y) {
  const float s = (y + 0.5f - l.vanish) / (l.floorY - l.vanish);
  const int c = floorInt((x + 0.5f - l.cx) / (l.w * 0.155f * s) + kTiles * 0.5f);
  light(int(clampf(tileRow(l, y), 0.0f, kRows - 1.0f)), c, 1.15f, int(_rng.below(16)));
}

/// New tiles light up, twice per beat.
void Stage::tiles() {
  const int half = _bars;
  const float power = 0.55f + 0.45f * _energy;
  switch (_pattern) {
    case Checkers:
      if (half & 1) return;
      for (int r = 0; r < kRows; r++) {
        for (int c = 0; c < kTiles; c++) {
          if (((r + c + half / 2) & 1) == 0) light(r, c, power * 0.75f, (half / 2 + r) * 3);
        }
      }
      break;
    case Rings: {  // from the middle outwards
      const int ring = half & 3;
      for (int r = 0; r < kRows; r++) {
        for (int c = 0; c < kTiles; c++) {
          const int dc = c > kTiles / 2 ? c - kTiles / 2 : kTiles / 2 - c, dr = r > 2 ? r - 2 : 2 - r;
          if (most(dc, dr) == ring + 1 || (ring == 0 && most(dc, dr) == 0)) light(r, c, power, (half / 4) * 5 + ring);
        }
      }
      break;
    }
    case Columns: {
      const int at = half % (2 * kTiles - 2);
      const int c = at < kTiles ? at : 2 * kTiles - 2 - at;
      for (int r = 0; r < kRows; r++) {
        light(r, c, power, half / 3 + r);
        light(r, kTiles - 1 - c, power * 0.7f, half / 3 + r + 8);
      }
      break;
    }
    default: {
      const int n = 3 + int(9.0f * _energy);
      for (int i = 0; i < n; i++) light(int(_rng.below(kRows)), int(_rng.below(kTiles)), power, int(_rng.below(16)));
      break;
    }
  }
}

// --- the lamps ----------------------------------------------------------------------------------------

void Stage::aim(Programme what, const StageLayout& l, float beat, Beam* beams) const {
  const float w = float(l.w);
  for (int i = 0; i < kBeams; i++) {
    Beam& b = beams[i];
    b = Beam();
    const float side = i & 1 ? 1.0f : -1.0f;
    const bool inner = i < 2;
    const float place = float(i) - 1.5f;  // from left to right
    b.atTop = 0.8f;
    b.atBottom = w * 0.13f;
    b.power = 1.0f;
    b.colour = i * 4.0f + beat * 0.125f;
    switch (what) {
      case Cross: {  // the lamps of the two sides swing against each other
        const float swing = cosf(beat * kPi * (inner ? 0.25f : 0.5f));
        b.top = l.cx + side * w * (inner ? 0.30f : 0.46f);
        b.bottom = l.cx + side * w * 0.40f * swing;
        break;
      }
      case Fan:  // all lamps hang in the middle
        b.top = l.cx + place * 1.5f;
        b.bottom = l.cx + place * w * 0.30f + sinf(beat * kPi * 0.125f) * w * 0.16f;
        b.atBottom = w * 0.10f;
        break;
      case Chase: {  // one lamp per beat
        b.top = l.cx + place * w * 0.27f;
        b.bottom = l.cx + place * w * 0.20f + sinf(beat * kPi * 0.125f + i) * w * 0.10f;
        const float since = frac((beat - i) * 0.25f) * 4.0f;
        b.power = 0.30f + 1.5f * expf(-since * 1.7f);
        break;
      }
      case Uplight:  // the lamps stand behind the floor
        b.top = l.cx + place * w * 0.36f + sinf(beat * kPi * 0.25f + i * 0.8f) * w * 0.16f;
        b.bottom = l.cx + place * w * 0.25f;
        b.atTop = w * 0.12f;
        b.atBottom = 0.9f;
        b.up = 1.0f;
        break;
      case Ball:  // two calm lamps, the mirror ball does the rest
        b.top = l.cx + side * w * 0.42f;
        b.bottom = l.cx + side * w * 0.10f + sinf(beat * kPi * 0.0625f) * w * 0.08f;
        b.atBottom = w * 0.17f;
        b.power = inner ? 0.75f : 0.0f;
        break;
      default: {  // Sway
        const float base = w * (inner ? 0.16f : 0.38f);
        b.top = l.cx + side * base;
        b.bottom = l.cx - side * base * 0.35f + sinf(beat * kPi * (inner ? 0.25f : 0.125f) + i * 1.7f) * w * 0.34f;
        break;
      }
    }
  }
}

void Stage::step(const Music& m, const StageLayout& l, const Lights& lights, float dt) {
  _kick = most(m.kick, _kick * expf(-dt / 0.14f));
  _flash *= expf(-dt / 0.22f);
  _energy += (m.energy - _energy) * sat(dt * 1.5f);
  _awake += ((m.playing ? 1.0f : 0.25f) - _awake) * sat(dt * 0.8f);

  const float fade = expf(-dt / 0.42f);
  for (auto& r : _tile) {
    for (float& t : r) t *= fade;
  }
  if (floorInt(m.beat * 2.0f) != floorInt(_lastBeat * 2.0f) && m.playing) {
    _bars++;
    tiles();
    // another programme after eight bars, or after four when the mood does not fit any more
    const bool calm = _now == Ball;
    const bool misfit = calm ? _energy > 0.62f : _energy < 0.33f;
    if ((_bars >= 64 || (_bars >= 16 && misfit) || (m.drop && _bars > 4)) && (floorInt(m.beat) - m.one) % 4 == 0) {
      _before = _now;
      if (_energy < 0.42f && !calm) {
        _now = Ball;
      } else {
        while (_now == _before || _now == Ball) _now = Programme(_rng.below(kProgrammes));
      }
      _pattern = _now == Ball ? Confused : Pattern(_rng.below(kPatterns));
      _change = 0.0f;
      _bars = 0;
    }
  }
  _lastBeat = m.beat;

  // --- where do the lamps point? ---
  _change = least(1.0f, _change + dt * 0.8f);
  aim(_now, l, m.beat, _beam);
  float ball = _now == Ball ? 1.0f : 0.0f;
  if (_change < 1.0f) {
    Beam old[kBeams];
    aim(_before, l, m.beat, old);
    const float k = smooth(_change);
    for (int i = 0; i < kBeams; i++) {
      Beam& b = _beam[i];
      const Beam& a = old[i];
      b.top = lerp(a.top, b.top, k);
      b.bottom = lerp(a.bottom, b.bottom, k);
      b.atTop = lerp(a.atTop, b.atTop, k);
      b.atBottom = lerp(a.atBottom, b.atBottom, k);
      b.power = lerp(a.power, b.power, k);
      b.up = lerp(a.up, b.up, k);
    }
    ball = lerp(_before == Ball ? 1.0f : 0.0f, ball, k);
  }
  for (int i = 0; i < kBeams; i++) {
    const float power = 0.060f + 0.10f * _kick + 0.05f * _energy + 0.70f * _flash;
    _beamColour[i] = lights.mix(_beam[i].colour) * (_beam[i].power * power);
  }
  _ball = ball;
  _ballTurn += dt * (0.35f + 0.25f * _energy);
  if (_ballTurn > kTau) _ballTurn -= kTau;

  // --- things that fly around ---
  _sky = _sky * expf(-dt / 0.12f);
  for (Bit& b : _bits) {
    if (b.kind == Rocket && b.life > 0.0f && b.life <= dt) {
      b.life = 0.0f;
      burstRocket(l, lights, b);
    }
  }
  _alive = 0;
  for (Bit& b : _bits) {
    if (b.life <= 0.0f) continue;
    _alive = int(&b - _bits) + 1;
    b.life -= dt;
    b.x += b.vx * dt;
    b.y += b.vy * dt;
    if (b.kind == Confetti) {
      b.vy += l.h * 1.15f * dt;
      b.vx *= expf(-dt * 1.6f);
      b.vy = least(b.vy, l.h * 0.28f);  // paper floats down
      b.spin += dt * 9.0f;
      if (b.y > l.h + 2.0f) b.life = 0.0f;
    } else if (b.kind == Dust) {
      b.vx *= expf(-dt * 5.0f);
    } else if (b.kind == Star) {
      const float slow = expf(-dt * 2.6f);
      b.vx *= slow;
      b.vy = b.vy * slow + l.h * 0.22f * dt;
    } else if (b.kind == Letter) {
      b.spin += dt * 2.0f;
    }
  }
}

// --- drawing ------------------------------------------------------------------------------------------

void Stage::backRow(int y, Rgb* row, const StageLayout& l, const Lights& lights, float brightness, bool floor) const {
  const float py = float(y);
  const float light = brightness * _awake;
  const int w = l.w;

  if (light > 0.01f) {
    const float foot = l.floorY + 1.0f;
    // --- beams ---
    if (py <= foot + 3.0f) {
      const float k = (py + 5.0f) / (foot + 5.0f);
      const float end = 1.0f - ramp(foot - 3.0f, foot + 3.0f, py);
      for (int i = 0; i < kBeams; i++) {
        const Beam& b = _beam[i];
        const float mid = lerp(b.top, b.bottom, k);
        const float half = lerp(b.atTop, b.atBottom, k);
        // far from the lamp the light spreads and gets weaker
        const Rgb c = _beamColour[i] * (light * end * (1.25f - 0.65f * lerp(k, 1.0f - k, b.up)));
        const float inv = 1.0f / half;
        const int from = most(0, ceilInt(mid - half)), to = least(w - 1, floorInt(mid + half));
        float at = (float(from) - mid) * inv;
        for (int x = from; x <= to; x++, at += inv) {
          const float q = 1.0f - at * at;
          row[x] = row[x] + c * (q * q);
        }
      }
    }
    // --- the dots of the mirror ball wander over the wall ---
    if (_ball > 0.01f && py < l.back) {
      const float high = l.back / kDotRows;
      const int r = int(py / high);
      const float dy = (py - (r + 0.5f) * high) * 0.85f;
      if (fabsf(dy) < 1.5f) {
        for (int i = 0; i < kDots; i++) {
          const float a = _ballTurn + (i + (r & 1 ? 0.5f : 0.0f)) * (kTau / kDots) + r * 0.21f;
          const float front = cosf(a);
          if (front < 0.05f) continue;
          const float x = l.cx + sinf(a) * w * 0.56f;
          const float size = 1.5f;
          const Rgb c = lights.at(i * 3 + r * 5) * (light * _ball * front * (0.30f + 0.20f * _kick));
          for (int px = most(0, ceilInt(x - size)); px <= least(w - 1, floorInt(x + size)); px++) {
            const float q = 1.0f - (pow2(float(px) - x) + dy * dy) / (size * size);
            if (q > 0.0f) row[px] = row[px] + c * q;
          }
        }
      }
    }
  }

  skyRow(y, row, l, lights);

  // --- dance floor ---
  if (floor && py >= l.back) {
    const float deep = py + 0.5f - l.vanish;
    const float v = tileRow(l, py);
    const int r = int(clampf(v, 0.0f, kRows - 0.01f));
    const float inTile = v - r;
    // height of a tile row in pixels decides how sharp its edge may be
    const float far = 1.0f / (l.back - l.vanish), near = 1.0f / (float(l.h) - l.vanish);
    const float dv = kRows / (far - near) / pow2(deep);
    const float edgeV = sat(least(inTile, 1.0f - inTile) / dv + 0.35f);
    const float tileW = w * 0.155f * deep / (l.floorY - l.vanish);
    const float fadeIn = ramp(l.back - 1.0f, l.back + 3.0f, py);
    const float base = light * 0.030f * fadeIn * (0.8f + 0.9f * _kick);
    for (int c = 0; c < kTiles; c++) {
      const float left = l.cx - 0.5f + (c - kTiles * 0.5f) * tileW, right = left + tileW;
      const int from = most(0, ceilInt(left)), to = least(w - 1, ceilInt(right) - 1);
      if (from > to) continue;
      const bool odd = (r + c) & 1;
      const float t = _tile[r][c];
      const Rgb colour = (lights.at(odd ? 2 : 9) * (base * (odd ? 1.0f : 0.45f)) +
                          lights.at(_tileColour[r][c]) * (light * (0.30f * t * t + 0.45f * _flash) * fadeIn)) * edgeV;
      for (int x = from; x <= to; x++) {
        const float edge = sat(least(float(x) - left, right - float(x)) + 0.15f);
        row[x] = row[x] + colour * edge;
      }
    }
  }
}

void Stage::frontRow(int y, Rgb* row, const StageLayout& l, const Lights& lights) const {
  const float py = float(y);
  for (int n = 0; n < _alive; n++) {
    const Bit& b = _bits[n];
    if (b.life <= 0.0f || b.kind >= Rocket || fabsf(py - b.y) > 7.0f) continue;
    if (b.kind == Letter) {  // a small z
      const int gx = floorInt(b.x + sinf(b.spin) * 1.2f), gy = y - floorInt(b.y);
      const int size = b.life > 1.9f ? 4 : 5;
      if (gy < 0 || gy >= size) continue;
      const float k = sat(b.life) * 0.55f;
      for (int i = 0; i < size; i++) {
        const bool on = gy == 0 || gy == size - 1 || i == size - 1 - gy;
        const int x = gx + i;
        if (on && x >= 0 && x < l.w) mixIn(row[x], Rgb{0.75f, 0.85f, 1.0f}, k);
      }
      continue;
    }
    if (b.kind == Spark) {  // eight rays fly apart
      const float u = 1.0f - b.life / kSparkLife;
      const float far = l.scale * (5.0f + 11.0f * u);
      const float k = 1.0f - u * u;
      const Rgb c = lerp(lights.at(b.colour), Rgb{1.0f, 1.0f, 1.0f}, 0.55f);
      for (const auto& ray : kRays) {
        const float sx = b.x + ray[0] * far, sy = b.y + ray[1] * far;
        const float dy = 1.0f - fabsf(py - sy);
        if (dy <= 0.0f) continue;
        const int x = floorInt(sx);
        const float in = sx - float(x);
        if (x >= 0 && x < l.w) mixIn(row[x], c, dy * (1.0f - in) * k);
        if (x + 1 >= 0 && x + 1 < l.w) mixIn(row[x + 1], c, dy * in * k);
      }
      continue;
    }
    const bool paper = b.kind == Confetti;
    const float r = paper ? 0.35f + 0.55f * fabsf(cosf(b.spin)) : 0.7f;
    const float dy = sat(r + 0.5f - fabsf(py - b.y));
    if (dy <= 0.0f) continue;
    const float k = paper ? sat(b.life * 2.0f) : sat(b.life * 2.5f) * 0.35f;
    const Rgb c = paper ? lerp(lights.at(b.colour), Rgb{1.0f, 1.0f, 1.0f}, 0.25f) : Rgb{0.6f, 0.6f, 0.65f};
    for (int x = floorInt(b.x) - 1; x <= floorInt(b.x) + 2; x++) {
      if (x < 0 || x >= l.w) continue;
      const float dx = sat(1.1f - fabsf(float(x) - b.x));
      if (dx > 0.0f) mixIn(row[x], c, dx * dy * k);
    }
  }
}

}  // namespace stickman
