// The hat: its shapes and its life of its own. It lags behind on quick moves, hops off the head when
// the figure lands, and can be held, thrown and caught.
#pragma once

#include "color.h"
#include "skeleton.h"

namespace stickman {

enum class Hat : uint8_t {
  None = 0,
  TopHat,
  Fedora,
  Bowler,
  Cap,
  Cowboy,
  Sombrero,
  Party,
  Santa,
  Witch,
  Crown,
  Viking,
  Propeller,
  Count
};

const char* hatName(Hat h);

/// Height of the crown in head radii.
float hatHeight(Hat h);

/// Where the hat is on the screen, in pixels.
struct HatPlace {
  Hat type = Hat::None;
  float x = 0.0f, y = 0.0f;    ///< middle of the brim
  float ax = 0.0f, ay = -1.0f;  ///< the way the crown points on the screen
  float open = 0.0f;  ///< how much the top (positive) or the inside (negative) can be seen, -1..1
  float turn = 0.0f;  ///< the way the front points: -1 left, 0 to the viewer, 1 right
  float size = 4.3f;  ///< head radius in pixels
  float swing = 0.0f;  ///< soft parts (tip of the Santa hat) hang to this side
  float spin = 0.0f;   ///< propeller
  Rgb main, band;
};

/// Paints one row of the hat over what is there.
void paintHatRow(const HatPlace& h, int y, Rgb* row, int w, float light);

/// Rows the hat can touch.
void hatRows(const HatPlace& h, float& top, float& bottom);

/// The colours a hat has when none are given.
void hatColours(Hat type, const Rgb& body, Rgb& main, Rgb& band);

/// Spring and gravity between hat and head.
class HatPhysics {
public:
  void reset();
  /// seat: where the hat should be (stage units), dt in seconds. held: 1 = a hand has it, no physics.
  void step(const V3& seat, const V3& up, float held, float dt);
  /// The hat comes down on the head after a flight.
  void land(const V3& seat);

  float hop() const { return _hop; }      ///< distance above the head
  float tilt() const { return _tilt; }    ///< extra tilt, radian
  float swing() const { return _swing; }  ///< soft parts, -1..1

private:
  V3 _last;
  V3 _speed;
  bool _known = false;
  float _hop = 0.0f, _hopSpeed = 0.0f;
  float _tilt = 0.0f, _tiltSpeed = 0.0f;
  float _swing = 0.0f, _swingSpeed = 0.0f;
};

}  // namespace stickman
