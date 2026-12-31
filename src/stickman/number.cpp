#include "number.h"

namespace stickman {

namespace {

/// Points of each digit in percent of its height, y counts downwards. A digit is 60 wide and 100 high.
struct Shape {
  uint8_t n;
  int8_t p[14][2];
};
constexpr Shape kShapes[10] = {
    {13, {{30, 0}, {46, 5}, {56, 20}, {60, 50}, {56, 80}, {46, 95}, {30, 100}, {14, 95}, {4, 80}, {0, 50}, {4, 20}, {14, 5}, {30, 0}}},
    {3, {{12, 22}, {36, 0}, {36, 100}}},
    {9, {{2, 24}, {8, 8}, {22, 0}, {40, 0}, {54, 9}, {58, 26}, {52, 44}, {2, 100}, {60, 100}}},
    {13, {{2, 13}, {16, 1}, {36, 0}, {52, 9}, {54, 28}, {44, 42}, {24, 46}, {46, 50}, {59, 65}, {57, 86}, {42, 99}, {18, 99}, {0, 86}}},
    {5, {{44, 100}, {44, 0}, {0, 68}, {60, 68}, {44, 68}}},
    {10, {{55, 0}, {10, 0}, {5, 45}, {22, 37}, {42, 39}, {57, 53}, {58, 80}, {44, 97}, {20, 100}, {0, 88}}},
    {13, {{52, 8}, {38, 0}, {20, 4}, {6, 26}, {0, 62}, {6, 88}, {22, 100}, {40, 99}, {55, 88}, {59, 68}, {50, 50}, {28, 44}, {6, 56}}},
    {3, {{0, 0}, {60, 0}, {22, 100}}},
    {14, {{30, 46}, {10, 36}, {5, 16}, {18, 1}, {42, 1}, {55, 16}, {50, 36}, {30, 46}, {4, 60}, {1, 84}, {18, 100}, {42, 100}, {59, 84}, {30, 46}}},
    {13, {{8, 92}, {22, 100}, {40, 96}, {54, 74}, {60, 38}, {54, 12}, {38, 0}, {20, 1}, {5, 12}, {1, 32}, {10, 50}, {32, 56}, {54, 44}}},
};
constexpr float kWide = 0.60f, kSpace = 0.24f;

int split(int value, int* digits) {
  int n = 0;
  int part[4];
  do {
    part[n++] = value % 10;
    value /= 10;
  } while (value > 0 && n < 4);
  for (int i = 0; i < n; i++) digits[i] = part[n - 1 - i];
  return n;
}

constexpr float kEdge = 1.5f;  ///< a dark edge keeps the number apart from what is behind

/// Paints n pixels of a digit. d2: how far they are from its line, squared.
/// Kept out of paintRow() because the compiler of WLED 16 crashes on the two together.
__attribute__((noinline)) void ink(Rgb* px, const float* d2, int n, float radius, float light, const Rgb& colour) {
  const float reach = radius + 0.5f + kEdge;
  const Rgb core = lerp(colour, Rgb{1.0f, 1.0f, 1.0f}, 0.45f);
  for (int x = 0; x < n; x++) {
    if (d2[x] >= reach * reach) continue;
    const float d = sqrtf(d2[x]);
    const float cover = sat(radius + 0.5f - d) * light;
    px[x] = px[x] * (1.0f - 0.8f * light * sat((reach - d) / kEdge));
    px[x] = px[x] + lerp(colour, core, sat(1.0f - d / radius)) * cover;
  }
}

}  // namespace

float Number::width(int value) {
  int digits[4];
  const int n = split(value, digits);
  return n * kWide + (n - 1) * kSpace;
}

void Number::place(int value, float x, float y, float height, float light) {
  int digits[4];
  _count = split(value < 0 ? 0 : value, digits);
  _light = light;
  _radius = most(height * 0.075f, 0.6f);
  _top = y - height * 0.5f - _radius - 2.0f;
  _bottom = y + height * 0.5f + _radius + 2.0f;
  const float k = height * 0.01f;
  float left = x - width(value) * height * 0.5f;
  for (int i = 0; i < _count; i++) {
    const Shape& s = kShapes[digits[i]];
    Digit& d = _digit[i];
    d.n = s.n - 1;
    for (int j = 0; j < d.n; j++) {
      d.pieces[j].set(left + s.p[j][0] * k, y + (s.p[j][1] - 50) * k, left + s.p[j + 1][0] * k, y + (s.p[j + 1][1] - 50) * k);
    }
    left += (kWide + kSpace) * height;
  }
}

void Number::paintRow(int y, Rgb* row, int w, const Rgb* colours) const {
  const float py = float(y);
  if (_light <= 0.01f || py < _top || py > _bottom) return;
  constexpr int kWidest = 48;
  float d2[kWidest];
  for (int i = 0; i < _count; i++) {
    const Digit& digit = _digit[i];
    int from, to;
    if (!span(digit.pieces, digit.n, py, _radius + 0.5f + kEdge, w, from, to)) continue;
    for (int a = from; a <= to; a += kWidest) {
      const int b = least(to, a + kWidest - 1);
      distances(digit.pieces, digit.n, py, a, b, d2);
      ink(row + a, d2, b - a + 1, _radius, _light, colours[i]);
    }
  }
}

}  // namespace stickman
