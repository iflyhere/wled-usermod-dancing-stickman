// A pose is the complete description of what the figure does at one moment.
//
// Lengths are in percent of the body height (floor to the top of the head = 100), angles in radian.
// Side 0 is the arm or leg on the viewer's left while the figure faces the viewer, side 1 the one on
// the right. The struct holds nothing but floats, so two poses can be blended number by number.
#pragma once

#include "vec.h"

namespace stickman {

enum Side : int { L = 0, R = 1 };

struct Pose {
  // --- body ---
  float x = 0.0f;      ///< pelvis, sideways from the dancer's spot
  float y = 45.0f;     ///< pelvis height; 47 is a straight leg
  float z = 0.0f;      ///< pelvis, towards the viewer
  float yaw = 0.0f;    ///< 0 faces the viewer, +pi/2 faces right
  float lean = 0.0f;   ///< whole trunk forwards
  float roll = 0.0f;   ///< whole trunk sideways
  float bend = 0.0f;   ///< curve of the spine, forwards
  float side = 0.0f;   ///< curve of the spine, sideways
  float twist = 0.0f;  ///< shoulders against hips

  // --- head ---
  float nod = 0.0f, tilt = 0.0f, turn = 0.0f;
  float mouth = 0.0f;  ///< 0 smile, 1 wide open
  float eyes = 1.0f;   ///< 1 open, 0 closed

  // --- arms: hand position seen from the middle between the shoulders, in the direction of the chest ---
  V3 hand[2] = {{-13.0f, -26.0f, 5.0f}, {13.0f, -26.0f, 5.0f}};
  float elbowOut[2] = {0.9f, 0.9f};  ///< elbow points outwards ...
  float elbowUp[2] = {-0.3f, -0.3f};  ///< ... and up (negative: down)
  float handStage[2] = {0.0f, 0.0f};  ///< 1: the hand position is meant on the stage, not at the chest
  float handHat[2] = {0.0f, 0.0f};    ///< 1: the hand holds the brim of the hat

  // --- legs: foot position on the stage, y is the height of the sole ---
  V3 foot[2] = {{-6.5f, 0.0f, 0.0f}, {6.5f, 0.0f, 0.0f}};
  float kneeOut[2] = {0.7f, 0.7f};  ///< knees point forwards, and this much outwards
  float kneeUp = 0.55f;   ///< ... and upwards when the leg does not hang down: sitting, kicking
  float toeOut[2] = {0.95f, 0.95f};  ///< toes point outwards
  float toeDown[2] = {0.0f, 0.0f};   ///< heel lifted (positive) or toes lifted (negative)
  float feetBody = 0.0f;  ///< 1: foot positions are meant from the pelvis, in the direction of the body
  float ground = 0.0f;    ///< 1: move the figure up or down until its lowest point touches the floor
  float air = 0.0f;       ///< height above the floor, together with ground

  // --- hat ---
  float hatLift = 0.0f;  ///< raised above the head
  float hatRot = 0.0f;   ///< extra turn on the screen
  float hatHand[2] = {0.0f, 0.0f};  ///< 1: the hat is in this hand
  float hatFly = 0.0f;   ///< between 0 and 1: on its way through the air, caught at 1
  float hatArc = 0.0f;   ///< height of that flight
  float hatLand = 0.0f;  ///< where the head will be when it comes down

  // --- extras ---
  float spark[2] = {0.0f, 0.0f};  ///< flash at the hand: clap, snap, strum
  float guitar = 0.0f;            ///< 1: there is a guitar in the arms
  float sleep = 0.0f;             ///< 1: fast asleep
};

constexpr int kPoseFloats = sizeof(Pose) / sizeof(float);
static_assert(sizeof(Pose) == kPoseFloats * sizeof(float), "Pose must consist of floats only");

/// How far a dancer has to turn from one pose to another. It starts with the short way round and then follows
/// both poses, so that somebody who is still turning does not suddenly go the other way.
struct Way {
  float yaw = 0.0f, lean = 0.0f, roll = 0.0f, hat = 0.0f;
  Way() = default;
  Way(const Pose& a, const Pose& b);
};

/// a -> b for k = 0 -> 1.
Pose blend(const Pose& a, const Pose& b, float k, Way& way);

/// The same pose seen in a mirror: left and right change places.
Pose mirrored(const Pose& p);

}  // namespace stickman
