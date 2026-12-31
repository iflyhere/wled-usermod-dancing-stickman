// The dance moves. Each one is a small function that says where hands, feet, hips and head are at a
// given beat. Beat 0 is the first beat of the move; hits land exactly on whole beats.
#pragma once

#include "pose.h"

namespace stickman {

struct Beat {
  float b = 0.0f;    ///< beats since the move began
  float amp = 1.0f;  ///< how big to dance: 0.5 relaxed, 1 normal, 1.25 wild
  float sec = 0.0f;  ///< seconds since the move began
};

enum MoveFlags : uint8_t {
  kMirror  = 1,   ///< may be danced the other way round
  kSpecial = 2,   ///< acrobatics: once, on a strong moment, not in a loop
  kIdle    = 4,   ///< no music
  kFree    = 8,   ///< needs both hands and the head free: no hat tricks on top
  kNoCrew  = 16,  ///< looks odd when several do it next to each other
};

struct Move {
  const char* name;
  void (*fn)(Pose& p, const Beat& t);
  uint8_t beats;   ///< length of one round
  uint8_t low;     ///< energy it starts to fit, percent
  uint8_t high;    ///< energy it stops to fit, percent
  uint8_t weight;  ///< how often it is picked
  uint8_t flags;
};

extern const Move kMoves[];
extern const int kMoveCount;

/// Index of a move by name, -1 if there is none.
int findMove(const char* name);

}  // namespace stickman
