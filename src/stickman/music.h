// What the show knows about the music at one moment.
#pragma once

#include <cstdint>

namespace stickman {

struct Music {
  float beat = 0.0f;    ///< position in beats, runs on smoothly; whole numbers are the beats
  int one = 0;          ///< beats for which (beat - one) can be divided by four start a bar (best guess)
  float bpm = 120.0f;
  float energy = 0.5f;  ///< how lively the music is, over some seconds, 0..1
  float kick = 0.0f;    ///< bass hit of the moment, 0..1
  float level = 0.0f;   ///< loudness of the moment, 0..1
  bool playing = true;  ///< false: silence
  bool drop = false;    ///< true for one frame: the music comes back with a bang
  float bands[16] = {};  ///< spectrum, 0..1
};

}  // namespace stickman
