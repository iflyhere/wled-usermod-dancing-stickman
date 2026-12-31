// Everything around the dancers: beams of light, a mirror ball, the dance floor, confetti and sparks.
#pragma once

#include "color.h"
#include "music.h"

namespace stickman {

/// The colours of the lights, taken from the palette.
struct Lights {
  static constexpr int kCount = 16;
  Rgb c[kCount];
  const Rgb& at(int i) const { return c[i & (kCount - 1)]; }
  Rgb mix(float i) const {
    const int n = floorInt(i);
    return lerp(at(n), at(n + 1), i - float(n));
  }
};

struct StageLayout {
  int w = 64, h = 64;
  float cx = 32.0f;
  float floorY = 50.5f;   ///< row the lead dancer stands on
  float back = 45.0f;     ///< row of the far edge of the floor
  float vanish = 37.0f;   ///< row where the lines of the floor would meet
  float scale = 0.385f;   ///< pixels per percent of body height
};

class Stage {
public:
  void reset(uint32_t seed);
  void step(const Music& m, const StageLayout& l, const Lights& lights, float dt);

  /// Light behind the dancers, brightness 0..1.
  void backRow(int y, Rgb* row, const StageLayout& l, const Lights& lights, float brightness, bool floor) const;
  /// Confetti and sparks in front of them.
  void frontRow(int y, Rgb* row, const StageLayout& l, const Lights& lights) const;

  void burst(const StageLayout& l, int count);
  void flash(float strength) { _flash = most(_flash, strength); }
  void dust(float x, float y, float strength, float scale);
  void sleepLetter(float x, float y);
  /// A clap or a snap.
  void spark(float x, float y);
  /// A rocket goes up behind the dancers.
  void rocket(const StageLayout& l);
  /// A foot comes down: the tile under it lights up.
  void press(const StageLayout& l, float x, float y);

private:
  enum Kind : uint8_t { Confetti, Dust, Letter, Spark, Rocket, Star };  ///< the last two fly behind the dancers
  struct Bit {
    float x = 0, y = 0, vx = 0, vy = 0;
    float life = 0;   ///< seconds left, 0 = free
    float spin = 0;
    uint8_t colour = 0;
    Kind kind = Confetti;
  };
  /// A cone of light between the top edge and the floor.
  struct Beam {
    float top = 0, bottom = 0;     ///< its middle there
    float atTop = 1, atBottom = 1;  ///< half its width there
    float power = 0;
    float up = 0;                  ///< 0: the lamp hangs, 1: it stands on the floor
    float colour = 0;              ///< position in the palette
  };
  /// What the lamps do. They change every now and then and melt into each other.
  enum Programme : uint8_t { Sway, Cross, Fan, Chase, Uplight, Ball, kProgrammes };
  enum Pattern : uint8_t { Confused, Checkers, Rings, Columns, kPatterns };

  static constexpr int kBits = 110;
  static constexpr int kTiles = 9;   ///< columns of tiles
  static constexpr int kRows = 6;    ///< rows of tiles
  static constexpr int kBeams = 4;
  static constexpr int kDots = 10;   ///< dots around the mirror ball in one row
  static constexpr int kDotRows = 6;

  Bit _bits[kBits];
  int _alive = 0;  ///< upper end of the used part of _bits
  Rng _rng;
  float _kick = 0.0f;
  float _flash = 0.0f;
  float _energy = 0.0f;
  float _awake = 0.0f;
  float _lastBeat = 0.0f;
  float _tile[kRows][kTiles] = {};
  uint8_t _tileColour[kRows][kTiles] = {};
  Programme _now = Sway, _before = Sway;
  float _change = 1.0f;     ///< how far the lamps have got from _before to _now
  int _bars = 0;            ///< half beats since the last change
  Pattern _pattern = Confused;
  // prepared once per picture
  Beam _beam[kBeams];
  Rgb _beamColour[kBeams];
  float _ball = 0.0f;       ///< brightness of the mirror ball
  float _ballTurn = 0.0f;
  Rgb _sky;                 ///< light of a rocket that has just burst

  Bit* freeBit();
  void burstRocket(const StageLayout& l, const Lights& lights, const Bit& rocket);
  void skyRow(int y, Rgb* row, const StageLayout& l, const Lights& lights) const;
  void light(int r, int c, float power, int colour);
  void tiles();
  void aim(Programme what, const StageLayout& l, float beat, Beam* beams) const;
  static float tileRow(const StageLayout& l, float y);
};

}  // namespace stickman
