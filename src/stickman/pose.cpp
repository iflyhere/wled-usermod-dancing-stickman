#include "pose.h"

namespace stickman {

Way::Way(const Pose& a, const Pose& b)
    : yaw(wrapAngle(b.yaw - a.yaw)), lean(wrapAngle(b.lean - a.lean)), roll(wrapAngle(b.roll - a.roll)), hat(wrapAngle(b.hatRot - a.hatRot)) {}

namespace {
/// From a towards b. way: how far that was in the last picture; full turns more or less do not count.
inline float turnTo(float a, float b, float k, float& way) {
  way += wrapAngle(b - a - way);
  return a + way * k;
}
}  // namespace

Pose blend(const Pose& a, const Pose& b, float k, Way& way) {
  Pose out;
  const float* pa = reinterpret_cast<const float*>(&a);
  const float* pb = reinterpret_cast<const float*>(&b);
  float* po = reinterpret_cast<float*>(&out);
  for (int i = 0; i < kPoseFloats; i++) po[i] = pa[i] + (pb[i] - pa[i]) * k;
  out.yaw = turnTo(a.yaw, b.yaw, k, way.yaw);
  out.lean = turnTo(a.lean, b.lean, k, way.lean);
  out.roll = turnTo(a.roll, b.roll, k, way.roll);
  out.hatRot = turnTo(a.hatRot, b.hatRot, k, way.hat);
  return out;
}

Pose mirrored(const Pose& p) {
  Pose m = p;
  m.x = -p.x;
  m.yaw = -p.yaw;
  m.roll = -p.roll;
  m.side = -p.side;
  m.twist = -p.twist;
  m.tilt = -p.tilt;
  m.turn = -p.turn;
  m.hatLand = -p.hatLand;
  m.hatRot = -p.hatRot;
  for (int s = 0; s < 2; s++) {
    const int o = 1 - s;
    m.hand[s] = p.hand[o];
    m.hand[s].x = -m.hand[s].x;
    m.foot[s] = p.foot[o];
    m.foot[s].x = -m.foot[s].x;
    m.elbowOut[s] = p.elbowOut[o];
    m.elbowUp[s] = p.elbowUp[o];
    m.handStage[s] = p.handStage[o];
    m.handHat[s] = p.handHat[o];
    m.kneeOut[s] = p.kneeOut[o];
    m.toeOut[s] = p.toeOut[o];
    m.toeDown[s] = p.toeDown[o];
    m.hatHand[s] = p.hatHand[o];
    m.spark[s] = p.spark[o];
  }
  return m;
}

}  // namespace stickman
