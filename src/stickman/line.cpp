#include "line.h"

namespace stickman {

bool span(const Piece* pieces, int n, float py, float reach, int w, int& from, int& to) {
  float lo = 1e6f, hi = -1e6f;
  for (int i = 0; i < n; i++) {
    const Piece& p = pieces[i];
    // the part of the piece that is within reach of this row
    float a = 0.0f, b = 1.0f;
    if (fabsf(p.vy) > 1e-3f) {
      const float inv = 1.0f / p.vy;
      a = (py - reach - p.y) * inv;
      b = (py + reach - p.y) * inv;
      if (a > b) {
        const float t = a;
        a = b;
        b = t;
      }
      if (b < 0.0f || a > 1.0f) continue;
      a = sat(a);
      b = sat(b);
    } else if (fabsf(py - p.y) > reach) {
      continue;
    }
    const float xa = p.x + p.vx * a, xb = p.x + p.vx * b;
    lo = least(lo, least(xa, xb) - reach);
    hi = most(hi, most(xa, xb) + reach);
  }
  from = most(0, ceilInt(lo));
  to = least(w - 1, floorInt(hi));
  return from <= to;
}

void distances(const Piece* pieces, int n, float py, int from, int to, float* d2) {
  for (int i = 0; i < n; i++) {
    const Piece& p = pieces[i];
    const float vx = p.vx, vy = p.vy, ux = p.ux;
    const float wy = py - p.y;
    float wx = float(from) - p.x;
    float t = wx * ux + wy * p.uy;
    float* out = d2;
    for (int x = from; x <= to; x++, wx += 1.0f, t += ux, out++) {
      const float k = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
      const float dx = wx - vx * k, dy = wy - vy * k;
      const float d = dx * dx + dy * dy;
      if (i == 0 || d < *out) *out = d;
    }
  }
}

}  // namespace stickman
