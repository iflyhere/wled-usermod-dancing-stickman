// Decides what is danced: picks moves that fit the energy of the music, changes them on the beat,
// keeps acrobatics for strong moments and lets the figure rest when it is quiet.
#pragma once

#include "moves.h"
#include "music.h"

namespace stickman {

class Choreographer {
public:
  void reset(uint32_t seed);

  /// wildness 0..1 shifts the choice towards big moves.
  void step(const Music& m, float wildness, float dt);

  /// Pose at this moment. ahead shifts the time in beats, for dancers that lag or lead a little.
  /// The crew dances along, but leaves acrobatics to the lead and cheers instead.
  Pose pose(float ahead = 0.0f, bool crew = false);

  /// Dance this move next, from the next beat on. count: how many beats, 0 = its normal length. Acrobatics
  /// are repeated until the time is over.
  void request(int move, int count = 0);

  const Move& current() const { return kMoves[_now.move]; }
  bool idle() const { return (kMoves[_now.move].flags & kIdle) != 0; }
  float amp() const { return _amp; }

private:
  struct Turn {
    int move = 0;
    bool mirror = false;
    float start = 0.0f;   ///< beat its steps are counted from
    float from = 0.0f;    ///< beat it takes over
    float end = 8.0f;     ///< beat it hands over
    float sec = 0.0f;     ///< seconds since it began
    bool wished = false;  ///< somebody asked for it: nothing cuts it short
  };

  Turn _now, _before;
  float _blendFrom = 0.0f;
  bool _blending = false;
  Way _way[2];           ///< from the old move to the new one, for the lead and for the crew
  float _beat = 0.0f;
  float _amp = 1.0f;
  float _quiet = 0.0f;   ///< seconds of silence
  float _drop = -100.0f; ///< beat of the last drop nobody has answered yet
  int _sinceSpecial = 0;
  int _wish = -1, _wishBeats = 0;
  int _again = 0;        ///< how many more times to do the trick somebody asked for
  uint8_t _recent[6] = {255, 255, 255, 255, 255, 255};
  Rng _rng;

  /// at: beat the new move takes over, start: beat its steps are counted from.
  void change(int move, float at, float start, float beats);
  void special(float at, float energy);
  Pose at(const Turn& t, float beat, bool crew) const;
  int pick(float energy, bool special);
  void remember(int move);
};

}  // namespace stickman
