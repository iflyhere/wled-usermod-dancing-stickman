// Decides what the dancers hear: the music in the room, or a tune in their heads when there is none.
#pragma once

#include "beat_tracker.h"

namespace stickman {

class Conductor {
public:
  /// ear: there is a microphone. rest: stand still in silence instead of dancing on.
  /// Call once per picture, right after BeatTracker::tick().
  const Music& step(const BeatTracker& heard, bool ear, bool rest, float dt);

  const Music& music() const { return _music; }
  /// True while the dancers follow music instead of their own tune.
  bool following() const { return _own < 0.5f && _music.playing; }

private:
  Music _music;
  float _heard = 0.0f;  ///< seconds of music lately
  float _pause = 0.0f;  ///< seconds of silence
  float _own = 1.0f;    ///< 0 the music leads, 1 the own tune does
  float _before = 0.0f;
};

}  // namespace stickman
