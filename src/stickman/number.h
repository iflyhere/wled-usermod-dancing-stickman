// Big round numbers for the countdown and for what comes after it.
#pragma once

#include "color.h"
#include "line.h"

namespace stickman {

class Number {
public:
  /// value: up to four digits. x, y: middle in pixels, height: of the digits, w: width of the picture.
  void place(int value, float x, float y, float height, float light);
  void hide() { _light = 0.0f; }
  /// colours: one for each digit.
  void paintRow(int y, Rgb* row, int w, const Rgb* colours) const;

  /// Width of a number in units of its height.
  static float width(int value);

private:
  static constexpr int kDigits = 4;
  static constexpr int kPieces = 13;
  struct Digit {
    int n = 0;
    Piece pieces[kPieces];
  };
  Digit _digit[kDigits];
  int _count = 0;
  float _light = 0.0f;
  float _radius = 1.0f;
  float _top = 0.0f, _bottom = 0.0f;
};

}  // namespace stickman
