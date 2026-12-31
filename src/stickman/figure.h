// Draws one dancer: glowing lines with a bright core, sorted by depth, with a thin dark gap where one
// limb crosses another. Works row by row, so no frame buffer is needed.
#pragma once

#include "color.h"
#include "hat.h"
#include "line.h"
#include "skeleton.h"

namespace stickman {

/// Where a dancer stands on the screen, in pixels.
struct Camera {
  float cx = 32.0f;      ///< column of the dancer's spot
  float floorY = 50.5f;  ///< row of the floor under the dancer
  float scale = 0.39f;   ///< pixels per percent of body height
};

struct Look {
  Rgb body{1.0f, 0.35f, 0.0f};
  Rgb shoe{1.0f, 1.0f, 1.0f};
  Rgb glove{1.0f, 1.0f, 1.0f};
  Rgb guitar{1.0f, 0.05f, 0.05f};
  Rgb hatMain, hatBand;
  Hat hat = Hat::TopHat;
  float light = 1.0f;  ///< brightness of the whole figure
  float glow = 0.30f;  ///< halo around the lines
};

/// Where the hat is, in stage units.
struct HatWhere {
  V3 at;
  V3 up{0.0f, 1.0f, 0.0f};
  float rot = 0.0f;
  float held = 0.0f;
  float hop = 0.0f, tilt = 0.0f, swing = 0.0f;
  float propeller = 0.0f;
};

struct Dot {
  float x, y;
  constexpr Dot() : x(0.0f), y(0.0f) {}
  constexpr Dot(float x_, float y_) : x(x_), y(y_) {}
};

class Figure {
public:
  void place(const Skeleton& s, const Pose& p, const Look& look, const HatWhere& hat, const Camera& cam);

  /// Adds the halo of this figure. glow: w floats to work with, all zero before and after.
  void glowRow(int y, Rgb* row, float* glow, int w) const;
  void paintRow(int y, Rgb* row, int w) const;

  Dot hand(int side) const { return _hand[side]; }
  Dot foot(int side) const { return _foot[side]; }
  Dot head() const { return {_hx, _hy}; }
  Dot hatTop() const { return {_hat.x + _hat.ax * _hat.size * 1.5f, _hat.y + _hat.ay * _hat.size * 1.5f}; }
  float headRadius() const { return _hr; }

private:
  struct Stroke {
    int n = 0;      ///< number of pieces, 0 = a dot at pieces[0]
    Piece pieces[4];
    float radius = 1.1f;
    float z = 0.0f;
    Rgb edge, core;
    float gap = 0.0f;           ///< strength of the dark gap
    float jx = 0.0f, jy = 0.0f;  ///< the gap fades out where the limb is attached
    float top = 0.0f, bottom = 0.0f;
    bool head = false;

    /// Columns of a row that may lie within reach.
    bool span(float py, float reach, int w, int& from, int& to) const;
    /// Squared distance to the line for the columns from..to.
    void distances(float py, int from, int to, float* d2) const;
  };
  static constexpr int kStrokes = 16;

  static constexpr float kHalo = 5.0f;    ///< pixels the halo reaches
  static constexpr int kHaloSteps = 160;
  static constexpr int kWidest = 48;      ///< pixels a stroke is worked on at once
  float _halo[2][kHaloSteps];             ///< halo by squared distance: around lines and around the head
  float _haloStep[2] = {};
  float _haloRadius[2] = {};

  Stroke _strokes[kStrokes];
  uint8_t _order[kStrokes];
  int _count = 0;
  HatPlace _hat;
  float _hatLight = 1.0f;
  bool _hatBehind = false;
  Rgb _glow;
  float _light = 1.0f;
  float _hx = 0.0f, _hy = 0.0f, _hr = 4.0f;
  Dot _hand[2], _foot[2];
  struct Eye {
    float x, y, k;
  } _eye[2];
  float _eyeOpen = 1.0f;
  Eye _nose;               ///< only to be seen from the side
  Rgb _skin;
  struct {
    float x0, y0, x1, y1, x2, y2, r, k;
  } _mouth;

  void prepareHalo(int which, float radius);
  void paintStroke(const Stroke& s, int y, Rgb* row, int w) const;
  void paintFace(int y, Rgb* row, int w) const;
};

}  // namespace stickman
