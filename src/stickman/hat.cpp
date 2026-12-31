#include "hat.h"

namespace stickman {

namespace {

/// Outline of a crown: half widths at rising heights, in head radii.
struct Crown {
  float brim;       ///< half width, 0 = no brim
  float brimThick;  ///< half thickness
  float curl;       ///< the ends of the brim bend up (positive) or down
  uint8_t points;
  float height[6];
  float width[6];
  float bandFrom, bandTo;
};

constexpr Crown kCrowns[] = {
    /* None      */ {0.0f, 0.0f, 0.0f, 0, {}, {}, 0.0f, 0.0f},
    /* TopHat    */ {1.55f, 0.17f, 0.10f, 3, {0.0f, 0.9f, 1.75f}, {0.86f, 0.84f, 0.98f}, 0.12f, 0.52f},
    /* Fedora    */ {1.72f, 0.16f, -0.10f, 4, {0.0f, 0.6f, 0.95f, 1.12f}, {1.02f, 0.92f, 0.72f, 0.50f}, 0.08f, 0.42f},
    /* Bowler    */ {1.45f, 0.16f, 0.16f, 5, {0.0f, 0.45f, 0.8f, 1.02f, 1.14f}, {0.98f, 0.98f, 0.84f, 0.56f, 0.26f}, 0.05f, 0.36f},
    /* Cap       */ {0.0f, 0.0f, 0.0f, 5, {-0.22f, 0.25f, 0.55f, 0.76f, 0.88f}, {1.06f, 1.02f, 0.84f, 0.55f, 0.24f}, 0.0f, 0.0f},
    /* Cowboy    */ {2.00f, 0.17f, 0.34f, 5, {0.0f, 0.5f, 0.95f, 1.2f, 1.3f}, {0.92f, 0.86f, 0.80f, 0.62f, 0.38f}, 0.05f, 0.34f},
    /* Sombrero  */ {2.60f, 0.20f, 0.30f, 4, {0.0f, 0.7f, 1.2f, 1.5f}, {0.90f, 0.72f, 0.50f, 0.22f}, 0.06f, 0.36f},
    /* Party     */ {0.0f, 0.0f, 0.0f, 2, {-0.10f, 1.95f}, {0.92f, 0.08f}, 0.0f, 0.0f},
    /* Santa     */ {0.0f, 0.0f, 0.0f, 4, {0.0f, 0.55f, 1.0f, 1.35f}, {1.00f, 0.86f, 0.62f, 0.36f}, 0.0f, 0.0f},
    /* Witch     */ {1.90f, 0.17f, -0.06f, 4, {0.0f, 0.8f, 1.5f, 2.2f}, {0.96f, 0.62f, 0.34f, 0.10f}, 0.06f, 0.42f},
    /* Crown     */ {0.0f, 0.0f, 0.0f, 2, {-0.05f, 0.95f}, {0.98f, 1.12f}, 0.0f, 0.0f},
    /* Viking    */ {0.0f, 0.0f, 0.0f, 5, {-0.18f, 0.3f, 0.6f, 0.8f, 0.92f}, {1.10f, 1.04f, 0.84f, 0.54f, 0.22f}, -0.18f, 0.14f},
    /* Propeller */ {0.0f, 0.0f, 0.0f, 5, {-0.20f, 0.25f, 0.55f, 0.76f, 0.86f}, {1.06f, 1.00f, 0.82f, 0.52f, 0.22f}, 0.0f, 0.0f},
};

constexpr const char* kNames[] = {"none", "top hat", "fedora", "bowler", "cap", "cowboy", "sombrero",
                                  "party", "santa", "witch", "crown", "viking", "propeller"};

float widthAt(const Crown& c, float a) {
  if (a <= c.height[0]) return c.width[0];
  for (int i = 1; i < c.points; i++) {
    if (a <= c.height[i]) {
      const float k = (a - c.height[i - 1]) / (c.height[i] - c.height[i - 1]);
      return lerp(c.width[i - 1], c.width[i], k);
    }
  }
  return c.width[c.points - 1];
}

/// Coverage of a filled circle, soft at the rim.
inline float disc(float dx, float dy, float radius) { return sat(radius + 0.5f - sqrtf(dx * dx + dy * dy)); }

/// Coverage of a line with round ends.
float bar(float px, float py, float x0, float y0, float x1, float y1, float radius) {
  const float vx = x1 - x0, vy = y1 - y0;
  const float n = vx * vx + vy * vy;
  const float t = n > 1e-4f ? sat(((px - x0) * vx + (py - y0) * vy) / n) : 0.0f;
  return disc(px - x0 - vx * t, py - y0 - vy * t, radius);
}

}  // namespace

const char* hatName(Hat h) { return h < Hat::Count ? kNames[int(h)] : "?"; }

float hatHeight(Hat h) {
  const Crown& c = kCrowns[int(h)];
  return c.points ? c.height[c.points - 1] : 0.0f;
}

void hatColours(Hat type, const Rgb& body, Rgb& main, Rgb& band) {
  const Rgb white{1.0f, 0.95f, 0.85f};
  const Rgb red{1.0f, 0.03f, 0.02f};
  const Rgb gold{1.0f, 0.55f, 0.05f};
  switch (type) {
    case Hat::Santa:     main = red;                    band = white; break;
    case Hat::Crown:     main = gold;                   band = red; break;
    case Hat::Witch:     main = {0.30f, 0.04f, 0.85f};  band = {1.0f, 0.35f, 0.0f}; break;
    case Hat::Cowboy:    main = {0.75f, 0.28f, 0.06f};  band = white; break;
    case Hat::Sombrero:  main = {1.0f, 0.62f, 0.12f};   band = {0.9f, 0.02f, 0.10f}; break;
    case Hat::Party:     main = {1.0f, 0.05f, 0.45f};   band = {0.1f, 0.9f, 1.0f}; break;
    case Hat::Viking:    main = {0.55f, 0.60f, 0.70f};  band = gold; break;
    case Hat::Propeller: main = {0.05f, 0.25f, 1.0f};   band = {1.0f, 0.7f, 0.0f}; break;
    case Hat::Cap:       main = red;                    band = white; break;
    case Hat::Fedora:    main = white;                  band = {0.05f, 0.03f, 0.10f}; break;
    case Hat::Bowler:    main = {0.02f, 0.50f, 0.13f};  band = {1.0f, 0.60f, 0.08f}; break;
    default:             main = white;                  band = red; break;
  }
  (void)body;
}

void hatRows(const HatPlace& h, float& top, float& bottom) {
  const Crown& c = kCrowns[int(h.type)];
  float reach = most(c.brim, 1.2f);
  if (c.points) reach = most(reach, c.height[c.points - 1] + 0.9f);
  reach *= h.size;
  top = h.y - reach - 1.0f;
  bottom = h.y + reach + 1.0f;
}

void paintHatRow(const HatPlace& h, int y, Rgb* row, int w, float light) {
  if (h.type == Hat::None) return;
  float top, bottom;
  hatRows(h, top, bottom);
  if (y < top || y > bottom) return;
  const Crown& c = kCrowns[int(h.type)];
  const float inv = 1.0f / h.size;

  // across points to the wearer's side that is right on the screen when the hat is upright
  const float bx = -h.ay, by = h.ax;
  const float dy = float(y) - h.y;
  const float squash = sqrtf(most(0.15f, 1.0f - h.open * h.open));  // a hat seen from above looks shorter
  const float tall = c.points ? c.height[c.points - 1] * h.size * squash : 0.0f;

  // The box the hat fits in, seen from the hat: up to 'wide' to both sides, from 'low' to 'high'.
  // This row crosses it between the columns from and to.
  float wide = c.brim > 0.0f ? c.brim : 1.15f, high = c.points ? c.height[c.points - 1] : 0.3f, low = -0.35f;
  switch (h.type) {
    case Hat::Cap:       wide = 2.2f; break;
    case Hat::Party:     high += 0.5f; break;
    case Hat::Santa:     wide = 1.7f; high += 0.75f; break;
    case Hat::Witch:     wide = most(wide, 1.1f); break;
    case Hat::Viking:    wide = 2.0f; high = 1.55f; break;
    case Hat::Propeller: wide = 1.4f; high += 0.6f; break;
    default: break;
  }
  if (c.curl > 0.0f) high = most(high, c.curl + 0.2f);
  if (c.brim > 0.0f) low = -most(0.35f, c.brim * fabsf(h.open) * 0.8f + 0.1f);
  wide = wide * h.size + 1.0f;
  high = high * h.size + 1.0f;
  low = low * h.size - 1.0f;
  float lo = -100.0f, hi = 100.0f;
  const auto cut = [&](float slope, float at, float a, float b) {  // a <= slope * x + at <= b
    if (fabsf(slope) < 1e-3f) {
      if (at < a || at > b) hi = -101.0f;
      return;
    }
    float p = (a - at) / slope, q = (b - at) / slope;
    if (p > q) {
      const float t = p;
      p = q;
      q = t;
    }
    lo = most(lo, p);
    hi = least(hi, q);
  };
  cut(h.ax, dy * h.ay, low, high);
  cut(bx, dy * by, -wide, wide);
  if (lo > hi) return;
  const int from = most(0, floorInt(h.x + lo)), to = least(w - 1, ceilInt(h.x + hi));

  const Rgb main = h.main * light;
  const Rgb band = h.band * light;
  const Rgb shine = lerp(main, Rgb{1.0f, 1.0f, 1.0f} * light, 0.45f);

  for (int x = from; x <= to; x++) {
    const float dx = float(x) - h.x;
    const float a = dx * h.ax + dy * h.ay;  // height above the brim
    const float b = dx * bx + dy * by;      // across
    Rgb& px = row[x];

    // brim
    float brim = 0.0f;
    if (c.brim > 0.0f) {
      const float half = c.brim * h.size;
      const float q = b / half;
      if (fabsf(b) < half + 0.5f) {
        const float round = sqrtf(most(0.0f, 1.0f - q * q));
        const float thick = most(c.brimThick * h.size, half * fabsf(h.open) * 0.8f * round);
        const float mid = c.curl * h.size * q * q;
        brim = sat(thick + 0.5f - fabsf(a - mid)) * sat(half + 0.5f - fabsf(b));
      }
    }

    // crown
    float crown = 0.0f;
    float bandK = 0.0f;
    float glint = 0.0f;
    if (c.points) {
      const float base = c.height[0] * h.size;
      const float up = a / (h.size * squash);
      const float half = widthAt(c, up) * h.size;
      float lean = 0.0f;
      if (h.type == Hat::Santa) lean = h.swing * h.size * 0.9f * pow2(sat(up / 1.35f));
      if (h.type == Hat::Witch) lean = h.swing * h.size * 0.8f * pow2(sat(up / 2.2f));
      const float bb = b - lean;
      float upper = tall;
      if (h.type == Hat::Crown) {  // points of the crown
        const float saw = fabsf(frac((bb * inv / 0.72f) + 0.5f + h.turn * 0.4f) - 0.5f) * 2.0f;
        upper = tall * (0.55f + 0.5f * saw);
      }
      if (h.type == Hat::Fedora) upper -= h.size * 0.18f * (1.0f - sat(fabsf(bb) / (0.3f * h.size)));
      if (h.type == Hat::Cowboy) upper -= h.size * 0.26f * (1.0f - sat(fabsf(bb) / (0.4f * h.size)));
      crown = sat(half + 0.5f - fabsf(bb)) * sat(a - base + 0.5f) * sat(upper - a + 0.5f);
      if (c.bandTo > c.bandFrom) {
        bandK = sat((up - c.bandFrom) * h.size + 0.5f) * sat((c.bandTo - up) * h.size + 0.5f);
      }
      if (h.type == Hat::Party) {  // slanted stripes
        bandK = sat((sinf((up * 1.6f + bb * inv * 0.55f) * 5.2f) + 0.15f) * 3.0f);
      }
      if (h.type == Hat::Propeller) bandK = sat((fabsf(frac(bb * inv * 0.75f + 0.25f + h.turn * 0.3f) - 0.5f) - 0.25f) * h.size * 2.4f + 0.5f);
      glint = 0.75f * sat(1.0f - fabsf(bb * inv + 0.38f) * 3.4f);
    }

    const auto put = [&px](const Rgb& col, float k) {
      if (k > 0.0f) mixIn(px, col, k);
    };
    const auto paintBrim = [&] { put(main, brim); };
    const auto paintCrown = [&] {
      if (crown <= 0.0f) return;
      put(lerp(lerp(main, shine, glint), band, bandK), crown);
    };

    // horns grow out behind the helmet
    if (h.type == Hat::Viking) {
      const float s = h.size;
      for (int k = -1; k <= 1; k += 2) {
        const float ak = a, bk = b * k;
        const float horn = most(bar(bk, ak, 0.95f * s, 0.15f * s, 1.55f * s, 0.45f * s, 0.24f * s),
                                 bar(bk, ak, 1.55f * s, 0.45f * s, 1.70f * s, 1.15f * s, 0.14f * s));
        put(Rgb{1.0f, 0.9f, 0.7f} * light, horn);
      }
    }

    if (h.open >= 0.0f) {
      paintBrim();
      paintCrown();
    } else {
      paintCrown();
      paintBrim();
    }

    // extras in front
    const float s = h.size;
    switch (h.type) {
      case Hat::Cap: {
        const float front = 1.0f - fabsf(h.turn);
        put(main * 0.45f, bar(b, a, (h.turn * 0.55f - 0.72f * front) * s, -0.16f * s, (h.turn * 1.95f + 0.72f * front) * s, -0.16f * s, 0.17f * s));
        if (fabsf(h.turn) < 0.8f) put(band, disc(b - h.turn * 0.8f * s, a - 0.36f * s, 0.22f * s));
        break;
      }
      case Hat::Party: put(Rgb{1.0f, 0.95f, 0.8f} * light, disc(b, a - 2.05f * s * squash, 0.30f * s)); break;
      case Hat::Santa: {
        const float tx = h.swing * 1.25f * s, ty = (1.55f - 0.75f * fabsf(h.swing)) * s;
        put(main, bar(b, a, h.swing * 0.55f * s, 1.15f * s, tx, ty, 0.26f * s));
        put(band, disc(b - tx, a - ty, 0.36f * s));
        put(band, bar(b, a, -1.0f * s, 0.0f, 1.0f * s, 0.0f, 0.24f * s));
        break;
      }
      case Hat::Crown:
        put(band, disc(b - h.turn * 0.7f * s, a - 0.28f * s, 0.20f * s));
        break;
      case Hat::Propeller: {
        const float r = cosf(h.spin) * 1.15f * s;
        put(Rgb{0.8f, 0.8f, 0.8f} * light, bar(b, a, 0.0f, 0.8f * s, 0.0f, 1.15f * s, 0.10f * s));
        put(Rgb{1.0f, 0.1f, 0.1f} * light, bar(b, a, 0.0f, 1.2f * s, r, 1.2f * s, 0.15f * s));
        put(Rgb{1.0f, 0.8f, 0.0f} * light, bar(b, a, 0.0f, 1.2f * s, -r, 1.2f * s, 0.15f * s));
        break;
      }
      default: break;
    }
  }
}

// --- physics ----------------------------------------------------------------------------------------

void HatPhysics::reset() { renew(*this); }

void HatPhysics::land(const V3& seat) {
  _last = seat;
  _speed = {};
  _hop = 1.5f;
  _hopSpeed = -40.0f;
  _tiltSpeed = 2.5f;
}

void HatPhysics::step(const V3& seat, const V3& up, float held, float dt) {
  if (dt <= 0.0f) return;
  if (dt > 0.05f) dt = 0.05f;
  if (!_known) {
    _last = seat;
    _speed = {};
    _known = true;
  }
  const V3 speed = (seat - _last) * (1.0f / dt);
  // the head moves in jerks between two frames; a touch of smoothing keeps the hat calm
  const V3 smoothSpeed = lerp(_speed, speed, 1.0f - expf(-dt / 0.02f));
  const V3 push = (smoothSpeed - _speed) * (1.0f / dt);
  _last = seat;
  _speed = smoothSpeed;

  if (held > 0.5f) {
    _hop = _hopSpeed = _tilt = _tiltSpeed = 0.0f;
    return;
  }

  // Hop: gravity pulls the hat onto the head. When the head drops away faster than that, it is in the air.
  constexpr float kGravity = 1500.0f;  // stage units per second squared
  const float along = push.y * up.y + push.x * up.x;
  _hopSpeed += (-kGravity - along) * dt;
  _hop += _hopSpeed * dt;
  if (_hop < 0.0f) {
    _hop = 0.0f;
    _hopSpeed = _hopSpeed < -60.0f ? -_hopSpeed * 0.22f : 0.0f;
  }
  if (_hop > 12.0f) {
    _hop = 12.0f;
    if (_hopSpeed > 0.0f) _hopSpeed = 0.0f;
  }

  // Tilt: a spring that sideways acceleration deflects.
  const float loose = 1.0f + _hop * 0.05f;
  _tiltSpeed += (-190.0f / loose * _tilt - 13.0f * _tiltSpeed - push.x * 0.030f) * dt;
  _tiltSpeed = clampf(_tiltSpeed, -14.0f, 14.0f);
  _tilt = clampf(_tilt + _tiltSpeed * dt, -0.55f, 0.55f);

  // Soft tip: slower and wider.
  _swingSpeed += (-60.0f * (_swing - 0.55f) - 5.0f * _swingSpeed - push.x * 0.10f - along * 0.03f) * dt;
  _swingSpeed = clampf(_swingSpeed, -20.0f, 20.0f);
  _swing = clampf(_swing + _swingSpeed * dt, -1.0f, 1.0f);
}

}  // namespace stickman
