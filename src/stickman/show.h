// The whole performance: dancers, stage and streaks of light. This is all the outside needs to know.
#pragma once

#include <cstddef>

#include "choreographer.h"
#include "dancer.h"
#include "number.h"
#include "stage.h"

namespace stickman {

struct Options {
  float wildness = 0.6f;  ///< 0 relaxed .. 1 acrobatic
  float light = 0.5f;     ///< stage light, 0 = black background
  float trails = 0.4f;    ///< streaks behind hands and feet
  int hat = -1;           ///< a Hat, or -1: the show picks and changes them
  Hat favourite = Hat::TopHat;  ///< what the show starts with
  bool crew = false;
  bool floor = true;
  Rgb body{1.0f, 0.35f, 0.0f};
  Rgb hatColour;    ///< black: the natural colours of the hat
  Rgb shoeColour;   ///< black: white
};

/// Memory of the show that depends on the size of the picture. It is handed in with every call and not
/// remembered: WLED copies the data of an effect to other places when segments change.
struct Canvas {
  uint8_t* streaks;  ///< w * h * 2 bytes: strength and colour of the streaks of light; must be kept
  Rgb* mirror;       ///< w pixels to work with
  float* glow;       ///< w floats to work with

  static size_t bytes(int w, int h) { return size_t(w) * (sizeof(Rgb) + sizeof(float)) + size_t(w) * h * 2; }
  Canvas(void* memory, int w)
      : streaks(static_cast<uint8_t*>(memory) + size_t(w) * (sizeof(Rgb) + sizeof(float))),
        mirror(static_cast<Rgb*>(memory)),
        glow(reinterpret_cast<float*>(static_cast<Rgb*>(memory) + w)) {}
};

class Show {
public:
  /// The memory of the canvas has to be filled with zeros at this point.
  void begin(int w, int h, uint32_t seed);
  void step(const Music& music, const Options& o, const Lights& lights, float dt, const Canvas& canvas);

  /// One finished row in linear light. row needs space for w pixels.
  void row(int y, Rgb* row, const Canvas& canvas) const;

  /// Confetti!
  void celebrate();

  /// Counts the seconds down and calls party() at zero. May be called again to put the time right.
  void countdown(float seconds, float partySeconds, int number);
  /// Fireworks. number is shown, too: the new year, an age, ... (negative: nothing)
  void party(float seconds, int number);
  bool counting() const { return _left > 0.0f; }
  bool partying() const { return _left > 0.0f || _party > 0.0f; }

  Choreographer& choreographer() { return _plan; }
  const Choreographer& choreographer() const { return _plan; }
  Stage& stage() { return _stage; }
  Hat hat() const { return _hat; }

private:
  static constexpr int kDancers = 3;  ///< the lead and two behind

  StageLayout _layout;
  Choreographer _plan;
  Stage _stage;
  Dancer _dancer[kDancers];
  Camera _cam[kDancers];
  int _count = 1;
  Lights _lights;
  Options _opt;
  Hat _hat = Hat::TopHat;
  Hat _favourite = Hat::TopHat;
  bool _dressed = false;
  float _flyBefore = 0.0f;
  float _glow = 0.3f;
  float _wake = 0.0f;
  float _nextZ = 0.0f;
  float _sparked[2] = {};
  float _stood[2] = {-100.0f, -100.0f};  ///< where the feet stood in the last picture, -100: in the air
  float _hue = 0.0f;          ///< position in the palette for the streaks, 0..16
  // countdown and party
  float _left = 0.0f;         ///< seconds until zero
  float _party = 0.0f;        ///< seconds of fireworks to come
  float _partyLength = 0.0f;
  float _sinceZero = 0.0f;
  float _nextRocket = 0.0f;
  int _number = -1;
  Number _digits;
  Dot _last[4];
  bool _lastKnown = false;
  Rng _rng;

  void dress(Dancer& d, bool lead) const;
  void countAndCelebrate(float kick, float dt);
  void paintStreaks(uint8_t* streaks, float dt);
  void streak(uint8_t* streaks, const Dot& a, const Dot& b, float radius, float power, uint8_t colour) const;
};

}  // namespace stickman
