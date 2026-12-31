// Turns a pose into joint positions. Arms and legs are solved backwards from where the hand and the
// foot should be, so feet stay planted and hands meet, whatever the rest of the body does.
#pragma once

#include "pose.h"

namespace stickman {

/// Body proportions in percent of the body height.
namespace body {
constexpr float kLimb      = 3.0f;   ///< half the thickness of arms, legs and trunk
constexpr float kThigh     = 22.0f;
constexpr float kShin      = 22.0f;
constexpr float kFoot      = 7.5f;
constexpr float kHip       = 4.0f;   ///< half the distance between the hips
constexpr float kSpine     = 29.0f;  ///< pelvis to neck
constexpr float kShoulder  = 6.0f;   ///< half the distance between the shoulders
constexpr float kShoulderDrop = 3.0f;
constexpr float kUpperArm  = 15.5f;
constexpr float kForeArm   = 15.5f;
constexpr float kHead      = 11.6f;  ///< radius
constexpr float kNeck      = 12.8f;  ///< neck to the middle of the head
}  // namespace body

struct Skeleton {
  V3 spine[4];  ///< pelvis to neck
  V3 hip[2], knee[2], ankle[2], toe[2];
  V3 shoulder[2], elbow[2], hand[2];
  V3 head;         ///< middle of the head
  Basis headAxes;  ///< where the head looks
  Basis chestAxes;
  V3 hatSeat;      ///< where the hat sits
  float ground = 0.0f;  ///< height the figure was moved to stand on its lowest point
};

/// Which way elbows and knees pointed in the last picture. When a hand passes close to its shoulder the
/// elbow would turn over in no time; with this memory it takes a moment.
struct Bends {
  V3 way[4];      ///< left and right knee, left and right elbow
  float k = 1.0f; ///< how much of the way to the new direction, 1 = all of it
};

/// hat: height of the hat above the head; it must not sink into the floor when the figure is upside down.
void solve(const Pose& p, Skeleton& s, float hat = 0.0f, Bends* bends = nullptr);

}  // namespace stickman
