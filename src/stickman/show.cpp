#include "show.h"

namespace stickman {

void Show::begin(int w, int h, uint32_t seed) {
  renew(*this);
  _rng.s = seed ? seed : 11;
  _plan.reset(seed * 31 + 5);
  _stage.reset(seed * 17 + 3);

  StageLayout& l = _layout;
  l.w = w;
  l.h = h;
  l.cx = (w - 1) * 0.5f;
  l.floorY = h * 0.79f;
  l.scale = least(l.floorY / 131.0f, w / 80.0f);  // room for a jump with a top hat, and for both arms
  l.back = l.floorY - h * 0.085f;
  l.vanish = l.floorY - h * 0.21f;
}

void Show::dress(Dancer& d, bool lead) const {
  Look& k = d.look;
  const Rgb white{1.0f, 1.0f, 1.0f};
  k.body = vivid(_opt.body, Rgb{1.0f, 0.35f, 0.0f});
  k.shoe = k.glove = peak(_opt.shoeColour) > 0.004f ? lerp(vivid(_opt.shoeColour, white), white, 0.25f) : white;
  k.hat = _hat;
  hatColours(_hat, k.body, k.hatMain, k.hatBand);
  if (peak(_opt.hatColour) > 0.004f) {
    k.hatMain = vivid(_opt.hatColour, white);
    k.hatBand = lerp(k.body, white, 0.15f);
  }
  k.guitar = lerp(vivid(_lights.at(4), Rgb{1.0f, 0.05f, 0.05f}), Rgb{1.0f, 0.05f, 0.05f}, 0.35f);
  k.light = lead ? 1.0f : 0.42f;
  k.glow = lead ? _glow : 0.0f;  // too dim to be seen on the small ones, and it takes time
}

void Show::countdown(float seconds, float partySeconds, int number) {
  _left = seconds;
  _party = 0.0f;
  _partyLength = partySeconds;
  _number = number;
}

void Show::party(float seconds, int number) {
  _left = 0.0f;
  _party = seconds;
  _number = number;
  _sinceZero = 0.0f;
  _nextRocket = 0.0f;
}

void Show::countAndCelebrate(float kick, float dt) {
  const StageLayout& l = _layout;
  _digits.hide();
  if (_left > 0.0f) {
    _left -= dt;
    if (_left <= 0.0f) {
      party(_partyLength, _number);
      celebrate();
      _plan.request(findMove("jump"), 8);
    } else {
      // every second a new number comes at us and fades
      const int n = ceilInt(_left);
      const float in = float(n) - _left;
      const float size = least(l.h * 0.60f, l.w * 0.88f / Number::width(n)) * (1.0f + 0.6f * (1.0f - smooth(in / 0.16f)));
      _digits.place(n, l.cx, l.h * 0.40f, size, ramp(0.0f, 0.08f, in) * (1.0f - ramp(0.70f, 1.0f, in)));
    }
  }
  if (_party > 0.0f) {
    _party -= dt;
    if (_sinceZero < 3.6f && _sinceZero + dt >= 3.6f) _plan.request(findMove("backflip"));
    _sinceZero += dt;
    _nextRocket -= dt;
    if (_nextRocket <= 0.0f && _party > 1.0f) {
      _stage.rocket(l);
      _nextRocket = _rng.range(0.25f, 0.95f);
    }
    if (_number >= 0) {
      // big in the middle at first, then it lies down on the floor
      const float t = _sinceZero;
      const float low = smooth((t - 2.8f) / 0.7f);
      const float room = l.w * 0.90f / Number::width(_number);
      const float big = least(l.h * 0.34f, room) * (1.0f + 1.2f * (1.0f - smooth(t / 0.22f)));
      const float small = least((l.h - l.floorY) * 0.70f, room);
      _digits.place(_number, l.cx, lerp(l.h * 0.36f, (l.h + l.floorY) * 0.5f + 0.5f, low), lerp(big, small, low),
                    ramp(0.0f, 0.1f, t) * lerp(1.0f, 0.65f + 0.35f * kick, low) * sat(_party));
    }
  }
}

void Show::step(const Music& music, const Options& o, const Lights& lights, float dt, const Canvas& canvas) {
  _opt = o;
  _lights = lights;
  Music m = music;
  countAndCelebrate(m.kick, dt);
  if (partying()) {  // no sleep tonight
    m.playing = true;
    m.energy = most(m.energy, 0.75f);
  }
  _plan.step(m, o.wildness, dt);

  _wake += ((m.playing ? 1.0f : 0.0f) - _wake) * sat(dt * 1.2f);
  _glow = 0.20f + 0.10f * _wake + 0.26f * m.kick * _wake;

  // --- the lead ---
  const Pose p = _plan.pose();
  if (o.hat >= 0) {
    _hat = Hat(o.hat);
  } else if (partying()) {
    _hat = Hat::Party;
  } else {
    // the favourite may change on the way: with the calendar, or because the date was not known at first
    if (!_dressed || (_hat == _favourite && _opt.favourite != _favourite)) _hat = _opt.favourite;
    // a hat that is thrown high enough may come down as another one
    if (p.hatFly >= 0.5f && _flyBefore < 0.5f && _flyBefore > 0.0f) {
      Hat next = _opt.favourite;
      if (_hat == next || _rng.next() & 1) {
        while (next == _hat || next == _opt.favourite) next = Hat(1 + _rng.below(int(Hat::Count) - 1));
      }
      _hat = next;
    }
  }
  _flyBefore = p.hatFly;
  _favourite = _opt.favourite;
  _dressed = true;

  const StageLayout& l = _layout;
  _cam[0].cx = l.cx;
  _cam[0].floorY = l.floorY;
  _cam[0].scale = l.scale;
  dress(_dancer[0], true);
  _dancer[0].step(p, _cam[0], dt, m.energy);

  // --- the crew: smaller, further back, a blink behind ---
  _count = o.crew ? kDancers : 1;
  for (int i = 1; i < _count; i++) {
    const float side = i == 1 ? -1.0f : 1.0f;
    _cam[i].scale = l.scale * 0.66f;
    _cam[i].cx = l.cx + side * least(l.w * 0.33f, l.scale * 90.0f);
    _cam[i].floorY = l.floorY - l.h * 0.045f;
    dress(_dancer[i], false);
    const Pose q = _plan.pose(-0.04f * i, true);
    _dancer[i].step(q, _cam[i], dt, m.energy);
  }

  _stage.step(m, l, lights, dt);
  if (m.drop) celebrate();
  const Figure& f = _dancer[0].figure();
  const float hit = _dancer[0].landing();
  for (int i = 0; i < 2; i++) {
    if (hit > 0.35f) _stage.dust(f.foot(i).x, l.floorY, hit, l.scale);
    // the tile lights up where a foot comes down, or where it slides to
    const Dot foot = f.foot(i);
    const bool stands = foot.y > l.floorY - 3.2f * l.scale / 0.385f;
    if (stands && fabsf(foot.x - _stood[i]) > l.w * 0.06f) {
      if (m.playing) _stage.press(l, foot.x, l.floorY);
      _stood[i] = foot.x;
    } else if (!stands) {
      _stood[i] = -100.0f;
    }
    if (p.spark[i] > 0.7f && _sparked[i] < 0.35f) _stage.spark(f.hand(i).x, f.hand(i).y);
    _sparked[i] = p.spark[i];
  }
  if (p.sleep > 0.9f) {
    _nextZ -= dt;
    if (_nextZ <= 0.0f) {
      const Dot h = _dancer[0].figure().head();
      _stage.sleepLetter(h.x + 6.0f, h.y - 6.0f);
      _nextZ = 1.7f;
    }
  }
  _hue += dt * 0.7f;
  if (_hue >= 16.0f) _hue -= 16.0f;
  paintStreaks(canvas.streaks, dt);
}

void Show::celebrate() {
  _stage.flash(0.7f);
  _stage.burst(_layout, 46);
}

void Show::streak(uint8_t* streaks, const Dot& a, const Dot& b, float radius, float power, uint8_t colour) const {
  const int w = _layout.w, h = _layout.h;
  const float reach = radius + 0.5f;
  const int x0 = most(0, floorInt(least(a.x, b.x) - reach)), x1 = least(w - 1, ceilInt(most(a.x, b.x) + reach));
  const int y0 = most(0, floorInt(least(a.y, b.y) - reach)), y1 = least(h - 1, ceilInt(most(a.y, b.y) + reach));
  const float vx = b.x - a.x, vy = b.y - a.y;
  const float n = vx * vx + vy * vy;
  for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) {
      const float wx = x - a.x, wy = y - a.y;
      const float t = n > 1e-4f ? sat((wx * vx + wy * vy) / n) : 0.0f;
      const float d = sqrtf(pow2(wx - vx * t) + pow2(wy - vy * t));
      const float k = sat(reach - d) * power;
      const uint8_t v = uint8_t(k * 255.0f);
      uint8_t* q = streaks + (y * w + x) * 2;
      if (v > q[0]) {
        q[0] = v;
        q[1] = colour;
      }
    }
  }
}

void Show::paintStreaks(uint8_t* streaks, float dt) {
  const int n = _layout.w * _layout.h;
  const float keep = _opt.trails > 0.01f ? expf(-dt / (0.05f + 0.35f * _opt.trails * _opt.trails)) : 0.0f;
  const int k = int(keep * 256.0f);
  for (int i = 0; i < n; i++) {
    uint8_t& v = streaks[i * 2];
    if (v) v = uint8_t((v * k) >> 8);
  }
  const Figure& f = _dancer[0].figure();
  const Dot now[4] = {f.hand(0), f.hand(1), f.foot(0), f.foot(1)};
  if (_opt.trails > 0.01f && _lastKnown && dt > 0.0f) {
    for (int i = 0; i < 4; i++) {
      const float dx = now[i].x - _last[i].x, dy = now[i].y - _last[i].y;
      const float speed = sqrtf(dx * dx + dy * dy) / (dt * _layout.h);  // screen heights per second
      const float power = ramp(0.35f, 1.6f, speed) * (i < 2 ? 1.0f : 0.7f);
      if (power > 0.02f && speed < 12.0f) {
        streak(streaks, _last[i], now[i], _layout.scale * 2.6f, power, uint8_t(int(_hue * 16.0f + i * 64) & 255));
      }
    }
  }
  for (int i = 0; i < 4; i++) _last[i] = now[i];
  _lastKnown = true;
}

void Show::row(int y, Rgb* row, const Canvas& canvas) const {
  const StageLayout& l = _layout;
  const int w = l.w;
  for (int x = 0; x < w; x++) row[x] = Rgb{};
  _stage.backRow(y, row, l, _lights, _opt.light, _opt.floor);

  // --- shadow and reflection on the floor ---
  const float py = float(y);
  if (_opt.floor && py > l.back) {
    for (int i = 0; i < _count; i++) {
      const Figure& f = _dancer[i].figure();
      const Camera& c = _cam[i];
      // the higher the feet, the fainter the shadow
      const float lift = most(0.0f, c.floorY - most(f.foot(0).y, f.foot(1).y) - 1.2f);
      const float dark = 0.75f / (1.0f + lift * 0.25f);
      const float mid = (f.foot(0).x + f.foot(1).x) * 0.5f;
      const float rx = fabsf(f.foot(0).x - f.foot(1).x) * 0.5f + 4.0f * c.scale / 0.385f + 1.5f;
      const float ry = 2.4f * c.scale / 0.385f;
      const float ey = (py - c.floorY - 0.6f) / ry;
      if (fabsf(ey) < 1.0f) {
        for (int x = int(most(0.0f, mid - rx)); x <= int(least(w - 1.0f, mid + rx)); x++) {
          const float q = 1.0f - pow2((x - mid) / rx) - ey * ey;
          if (q > 0.0f) row[x] = row[x] * (1.0f - dark * sat(q * 1.6f));
        }
      }
    }
    const float below = py - l.floorY;
    const float deep = l.h * 0.21f;
    if (below > 0.5f && below < deep) {
      Rgb* mirror = canvas.mirror;
      for (int x = 0; x < w; x++) mirror[x] = Rgb{};
      const int from = int(2.0f * l.floorY - py + 0.5f);
      if (from >= 0) {
        for (int i = _count - 1; i >= 0; i--) _dancer[i].figure().paintRow(from, mirror, w);
        const float k = 0.20f * pow2(1.0f - below / deep);
        for (int x = 0; x < w; x++) row[x] = row[x] + mirror[x] * k;
      }
    }
  }

  Rgb colours[4];
  for (int i = 0; i < 4; i++) colours[i] = _lights.at((_left > 0.0f ? ceilInt(_left) * 5 : 0) + i * 4);
  if (_left > 0.0f) _digits.paintRow(y, row, w, colours);  // a countdown is behind the dancers

  // --- streaks of light ---
  if (_opt.trails > 0.01f) {
    const uint8_t* q = canvas.streaks + size_t(y) * w * 2;
    for (int x = 0; x < w; x++, q += 2) {
      if (q[0] < 6) continue;
      const float k = q[0] * (1.0f / 255.0f);
      row[x] = row[x] + _lights.at(q[1] >> 4) * (k * k * 0.75f);
    }
  }

  // --- dancers, those in the back first ---
  for (int i = _count - 1; i >= 0; i--) {
    const Figure& f = _dancer[i].figure();
    f.glowRow(y, row, canvas.glow, w);
    f.paintRow(y, row, w);
  }

  if (_left <= 0.0f) _digits.paintRow(y, row, w, colours);
  _stage.frontRow(y, row, l, _lights);
}

}  // namespace stickman
