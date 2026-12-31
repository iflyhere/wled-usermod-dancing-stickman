// Straight pieces of line, prepared for asking "how far is it from here?" very often. The dancers and the
// big numbers are made of them.
#pragma once

#include "vec.h"

namespace stickman {

struct Piece {
  float x, y;    ///< one end
  float vx, vy;  ///< from there to the other end
  float ux, uy;  ///< the same, divided by the length squared

  void set(float x0, float y0, float x1, float y1) {
    x = x0;
    y = y0;
    vx = x1 - x0;
    vy = y1 - y0;
    const float inv = 1.0f / most(vx * vx + vy * vy, 1e-4f);
    ux = vx * inv;
    uy = vy * inv;
  }
};

/// Columns of row py that may lie within reach of n pieces. False: none.
bool span(const Piece* pieces, int n, float py, float reach, int w, int& from, int& to);

/// Squared distance to the nearest of n pieces for the columns from..to.
void distances(const Piece* pieces, int n, float py, int from, int to, float* d2);

}  // namespace stickman
