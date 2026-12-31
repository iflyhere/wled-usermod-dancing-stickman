#include "figure.h"

#include <initializer_list>

namespace stickman {

using namespace body;

namespace {

/// Squared distance from a point to a line piece.
inline float pieceDist2(float px, float py, float x0, float y0, float x1, float y1) {
  const float vx = x1 - x0, vy = y1 - y0;
  const float wx = px - x0, wy = py - y0;
  const float n = vx * vx + vy * vy;
  const float t = n > 1e-5f ? sat((wx * vx + wy * vy) / n) : 0.0f;
  const float dx = wx - vx * t, dy = wy - vy * t;
  return dx * dx + dy * dy;
}

}  // namespace

bool Figure::Stroke::span(float py, float reach, int w, int& from, int& to) const {
  if (py < top - reach || py > bottom + reach) return false;
  if (n) return stickman::span(pieces, n, py, reach, w, from, to);
  const float dy = py - pieces[0].y;
  const float half = reach * reach - dy * dy;
  if (half <= 0.0f) return false;
  const float r = sqrtf(half);
  from = most(0, ceilInt(pieces[0].x - r));
  to = least(w - 1, floorInt(pieces[0].x + r));
  return from <= to;
}

void Figure::Stroke::distances(float py, int from, int to, float* d2) const {
  if (n) {
    stickman::distances(pieces, n, py, from, to, d2);
    return;
  }
  float wx = float(from) - pieces[0].x;
  const float yy = pow2(py - pieces[0].y);
  for (int x = from; x <= to; x++, wx += 1.0f) *d2++ = wx * wx + yy;
}

void Figure::prepareHalo(int which, float radius) {
  if (radius == _haloRadius[which]) return;
  _haloRadius[which] = radius;
  const float far = pow2(radius + kHalo);
  _haloStep[which] = (kHaloSteps - 1) / far;
  for (int i = 0; i < kHaloSteps; i++) {
    const float d = sqrtf((i + 0.5f) / _haloStep[which]) - radius;
    _halo[which][i] = d <= 0.0f ? 1.0f : (d >= kHalo ? 0.0f : pow2(1.0f - d / kHalo) / (1.0f + d * 0.9f));
  }
}

void Figure::place(const Skeleton& s, const Pose& p, const Look& look, const HatWhere& hat, const Camera& cam) {
  const auto toX = [&](const V3& v) { return cam.cx + v.x * cam.scale * (1.0f + v.z * 0.0018f); };
  const auto toY = [&](const V3& v) { return cam.floorY - (v.y - v.z * 0.16f) * cam.scale; };

  const float limb = most(kLimb * cam.scale, 0.55f);
  _light = look.light;
  _glow = look.body * (look.glow * look.light);
  _count = 0;

  const Rgb white{1.0f, 1.0f, 1.0f};
  const auto shade = [&](float z) {  // the far side of the body is dimmer
    return look.light * clampf(1.0f + (z + 1.0f) * 0.034f, 0.42f, 1.0f);
  };
  const auto add = [&](std::initializer_list<const V3*> points, const Rgb& colour, float radius, float z, float light,
                       float gap, const V3& joint, float whiteness = 0.30f) -> Stroke& {
    Stroke& k = _strokes[_count++];
    k.n = 0;
    k.top = 1e6f;
    k.bottom = -1e6f;
    float lastX = 0.0f, lastY = 0.0f;
    int seen = 0;
    for (const V3* v : points) {
      const float x = toX(*v), y = toY(*v);
      k.top = least(k.top, y);
      k.bottom = most(k.bottom, y);
      if (seen++) {
        k.pieces[k.n++].set(lastX, lastY, x, y);
      } else {
        k.pieces[0] = {x, y, 0.0f, 0.0f, 0.0f, 0.0f};
      }
      lastX = x;
      lastY = y;
    }
    k.radius = radius;
    k.z = z;
    k.edge = colour * light;
    k.core = lerp(colour, white, whiteness) * light;
    k.gap = gap;
    k.jx = toX(joint);
    k.jy = toY(joint);
    k.head = false;
    return k;
  };

  const V3 mid = lerp(s.spine[0], s.spine[3], 0.5f);
  for (int i = 0; i < 2; i++) {
    const float zLeg = (s.knee[i].z + s.ankle[i].z) * 0.5f - mid.z;
    const float legLight = shade(zLeg * 0.8f);
    add({&s.hip[i], &s.knee[i], &s.ankle[i]}, look.body, limb, zLeg - 0.6f, legLight, 0.85f, s.hip[i]);
    add({&s.ankle[i], &s.toe[i]}, look.shoe, limb * 1.06f, zLeg - 0.5f, legLight, 0.5f, s.ankle[i]);
    const float zArm = (s.elbow[i].z + s.hand[i].z) * 0.5f - lerp(s.spine[2], s.spine[3], 0.5f).z;
    const float armLight = shade(zArm);
    add({&s.shoulder[i], &s.elbow[i], &s.hand[i]}, look.body, limb * 0.94f, zArm, armLight, 0.9f, s.shoulder[i]);
    add({&s.hand[i]}, look.glove, limb * 1.24f, zArm + 0.2f, armLight, 0.75f, s.hand[i]);
    _hand[i] = {toX(s.hand[i]), toY(s.hand[i])};
    _foot[i] = {toX(s.toe[i]), toY(s.toe[i])};
  }
  if (p.guitar > 0.02f) {
    // body at the strumming hand, neck through the other hand
    const V3 between = lerp(s.shoulder[0], s.shoulder[1], 0.5f);
    const V3 low = between + s.chestAxes.at(7.0f, -21.0f, 12.0f);
    const V3 grip = s.hand[0];
    const V3 along = (grip - low) * (1.0f / most(length(grip - low), 1.0f));
    const V3 waist = low + along * 8.5f;
    const V3 end = low + along * 41.0f;
    const V3 tip = low + along * 46.0f;
    const float g = p.guitar * look.light;
    const float z = between.z - mid.z + 9.0f;
    const Rgb wood{1.0f, 0.62f, 0.25f};
    add({&waist, &end}, wood, limb * 0.62f, z, g, 0.8f * p.guitar, waist, 0.1f);
    add({&end, &tip}, look.guitar, limb * 0.95f, z + 0.1f, g, 0.4f * p.guitar, end, 0.1f);
    add({&low}, look.guitar, 6.4f * cam.scale, z + 0.2f, g, 0.8f * p.guitar, low, 0.15f);
    add({&waist}, look.guitar, 4.9f * cam.scale, z + 0.3f, g, 0.0f, low, 0.15f);
  }
  // shoulders hang on the end of the spine, so a turned chest shows its width
  const V3 chin = s.head - s.headAxes.u * (kHead * 0.9f);
  add({&s.spine[0], &s.spine[1], &s.spine[2], &s.spine[3], &chin}, look.body, limb * 1.06f, 0.0f, look.light, 0.45f, mid);
  add({&s.shoulder[0], &s.shoulder[1]}, look.body, limb * 0.94f, -0.05f, look.light, 0.0f, mid);

  // --- head ---
  _hr = kHead * cam.scale;
  _hx = toX(s.head);
  _hy = toY(s.head);
  Stroke& h = add({&s.head}, look.body, _hr, most(s.head.z - mid.z, -1.0f) + 1.5f, look.light, 0.85f, s.spine[3], 0.42f);
  h.head = true;

  // On a head of nine pixels a true profile has no face. So eyes and mouth stay further inside than they
  // should when the head turns away, and there is a nose.
  const Basis& hb = s.headAxes;
  const auto inside = [](float x) {
    const float a = fabsf(x);
    const float in = a < 0.5f ? a : 0.5f + (a - 0.5f) * 0.45f;
    return x < 0.0f ? -in : in;
  };
  for (int i = 0; i < 2; i++) {
    const V3 e = hb.at((i ? 1.0f : -1.0f) * 0.42f, 0.10f, 0.90f);
    _eye[i] = {_hx + inside(e.x) * _hr, _hy - (e.y - e.z * 0.16f) * _hr, sat((e.z - 0.12f) * 4.0f) * sat((0.98f - fabsf(e.x)) * 6.0f)};
  }
  _eyeOpen = p.eyes;
  _skin = h.core;
  {
    const V3 n = hb.at(0.0f, -0.10f, 1.0f);
    _nose = {_hx + n.x * _hr * 1.04f, _hy - (n.y - n.z * 0.16f) * _hr, sat((sqrtf(n.x * n.x + n.y * n.y) - 0.70f) * 5.0f)};
  }
  {
    const float open = p.mouth;
    const V3 a = hb.at(-0.27f, -0.42f, 0.84f), b = hb.at(0.0f, -0.55f - 0.04f * open, 0.82f), c = hb.at(0.27f, -0.42f, 0.84f);
    const auto mx = [&](const V3& v) { return _hx + inside(v.x) * _hr; };
    const auto my = [&](const V3& v) { return _hy - (v.y - v.z * 0.16f) * _hr; };
    _mouth = {mx(a), my(a), mx(b), my(b), mx(c), my(c), (0.12f + 0.11f * open) * _hr, sat((b.z - 0.10f) * 4.0f)};
  }

  // --- hat ---
  _hat.type = look.hat;
  _hat.main = look.hatMain;
  _hat.band = look.hatBand;
  _hat.size = _hr;
  _hat.spin = hat.propeller;
  _hat.swing = hat.swing;
  _hatLight = look.light;
  if (_hat.type != Hat::None) {
    const V3 at = hat.at + hat.up * hat.hop;
    const float rot = hat.rot + hat.tilt;
    const float cr = cosf(rot), sr = sinf(rot);
    float ax = hat.up.x * cr + hat.up.y * sr;
    float ay = hat.up.y * cr - hat.up.x * sr;
    const float n = sqrtf(ax * ax + ay * ay);
    if (n > 0.05f) {
      ax /= n;
      ay /= n;
    } else {
      ax = 0.0f;
      ay = 1.0f;
    }
    _hat.x = toX(at);
    _hat.y = toY(at);
    _hat.ax = ax;
    _hat.ay = -ay;
    _hat.open = clampf(hat.up.z + 0.10f, -0.9f, 0.9f);
    _hat.turn = clampf(hb.f.x * 1.15f, -1.0f, 1.0f);
  }

  if (peak(_glow) >= 0.004f) {
    prepareHalo(0, limb);
    prepareHalo(1, _hr);
  }

  // --- far things first ---
  for (int i = 0; i < _count; i++) {
    int j = i;
    while (j > 0 && _strokes[_order[j - 1]].z > _strokes[i].z) {
      _order[j] = _order[j - 1];
      j--;
    }
    _order[j] = uint8_t(i);
  }
}

void Figure::glowRow(int y, Rgb* row, float* glow, int w) const {
  if (peak(_glow) < 0.004f) return;
  const float py = float(y);
  int left = w, right = -1;
  float d2[kWidest];
  for (int i = 0; i < _count; i++) {
    const Stroke& s = _strokes[i];
    const int which = s.head ? 1 : 0;
    // lines of other thickness than usual get the usual halo, that is close enough
    const float radius = _haloRadius[which];
    int from, to;
    if (!s.span(py, radius + kHalo, w, from, to)) continue;
    left = least(left, from);
    right = most(right, to);
    const float* table = _halo[which];
    const float step = _haloStep[which];
    for (int a = from; a <= to; a += kWidest) {
      const int b = least(to, a + kWidest - 1);
      s.distances(py, a, b, d2);
      for (int x = a; x <= b; x++) {
        const int k = int(d2[x - a] * step);
        if (k < kHaloSteps && table[k] > glow[x]) glow[x] = table[k];
      }
    }
  }
  for (int x = left; x <= right; x++) {
    row[x] = row[x] + _glow * glow[x];
    glow[x] = 0.0f;
  }
}

void Figure::paintStroke(const Stroke& s, int y, Rgb* row, int w) const {
  constexpr float kGap = 0.9f;
  const float py = float(y);
  const float reach = s.radius + 0.5f + kGap;
  int from, to;
  if (!s.span(py, reach, w, from, to)) return;
  const float inv = 1.0f / s.radius;
  const float reach2 = reach * reach;
  const float jy2 = pow2(py - s.jy);
  float d2[kWidest];
  for (int a = from; a <= to; a += kWidest) {
    const int b = least(to, a + kWidest - 1);
    s.distances(py, a, b, d2);
    for (int x = a; x <= b; x++) {
      if (d2[x - a] >= reach2) continue;
      const float d = sqrtf(d2[x - a]);
      Rgb& px = row[x];
      const float cover = sat(s.radius + 0.5f - d);
      if (s.gap > 0.0f && cover < 1.0f) {
        const float dark = sat(reach - d);
        const float away = sat((pow2(float(x) - s.jx) + jy2 - 2.0f) * 0.12f);
        px = px * (1.0f - dark * s.gap * away);
      }
      if (cover > 0.0f) {
        const float inner = s.head ? sat((s.radius - 0.2f - d) * 0.7f) : sat(1.15f - d * inv);
        mixIn(px, lerp(s.edge, s.core, inner), cover);
      }
    }
  }
}

void Figure::paintFace(int y, Rgb* row, int w) const {
  const float py = float(y);
  if (py < _hy - _hr - 2.0f || py > _hy + _hr + 2.0f) return;
  if (_nose.k > 0.0f) {
    const float r = 0.17f * _hr + 0.5f;
    if (fabsf(py - _nose.y) < r) {
      for (int x = int(most(0.0f, floorf(_nose.x - r))); x <= int(least(float(w - 1), ceilf(_nose.x + r))); x++) {
        const float d = sqrtf(pow2(float(x) - _nose.x) + pow2(py - _nose.y));
        mixIn(row[x], _skin, sat(r - d) * _nose.k);
      }
    }
  }
  const float eyeR = 0.155f * _hr;
  const int a = int(most(0.0f, floorf(_hx - _hr)));
  const int b = int(least(float(w - 1), ceilf(_hx + _hr)));
  const float eyeH = most(eyeR * 1.45f * _eyeOpen, 0.12f * _hr);
  for (int x = a; x <= b; x++) {
    const float px = float(x);
    float dark = 0.0f;
    for (const Eye& e : _eye) {
      const float cx = sat(eyeR + 0.5f - fabsf(px - e.x));
      const float cy = sat(eyeH + 0.5f - fabsf(py - e.y));
      dark = most(dark, cx * cy * e.k);
    }
    const float m = least(pieceDist2(px, py, _mouth.x0, _mouth.y0, _mouth.x1, _mouth.y1),
                          pieceDist2(px, py, _mouth.x1, _mouth.y1, _mouth.x2, _mouth.y2));
    dark = most(dark, sat(_mouth.r + 0.5f - sqrtf(m)) * _mouth.k);
    if (dark > 0.0f) row[x] = row[x] * (1.0f - 0.95f * sat(dark * 1.35f));
  }
}

void Figure::paintRow(int y, Rgb* row, int w) const {
  for (int i = 0; i < _count; i++) {
    const Stroke& s = _strokes[_order[i]];
    paintStroke(s, y, row, w);
    if (s.head) {
      paintFace(y, row, w);
      paintHatRow(_hat, y, row, w, _hatLight);
    }
  }
}

}  // namespace stickman
