#include "dancer.h"

namespace stickman {

using namespace body;

void Dancer::reset() {
  const Look keep = look;
  renew(*this);
  look = keep;
}

void Dancer::step(const Pose& pose, const Camera& cam, float dt, float energy) {
  _pose = pose;
  _blink -= dt;
  if (_blink < 0.0f) {
    _pose.eyes = 0.0f;
    if (_blink < -0.13f) _blink = 2.2f + 2.0f * frac(pose.x * 3.7f + pose.y);
  }
  _bends.k = _moved ? 1.0f - expf(-dt / 0.030f) : 1.0f;
  _moved = true;
  solve(pose, _bones, look.hat == Hat::None ? 0.0f : hatHeight(look.hat) * kHead, &_bends);

  // --- where is the hat? ---
  const V3 seat = _bones.hatSeat;
  V3 at = seat;
  V3 up = _bones.headAxes.u;
  float held = 0.0f;
  for (int i = 0; i < 2; i++) {
    if (pose.hatHand[i] <= 0.0f) continue;
    const V3 grip = _bones.hand[i] + V3{(i ? -1.0f : 1.0f) * kHead * 0.8f, kHead * 0.2f, 1.0f};
    at = lerp(at, grip, pose.hatHand[i]);
    held = fmaxf(held, pose.hatHand[i]);
  }
  up = lerp(up, V3{0.0f, 1.0f, 0.0f}, held);

  const bool flying = pose.hatFly > 0.0f && pose.hatFly < 1.0f;
  if (flying) {
    if (!_flying) _release = _hatAt;
    const float k = pose.hatFly;
    V3 path = lerp(_release, V3{pose.hatLand, 87.0f + kHead * 0.62f, 0.0f}, k);
    path.y += pose.hatArc * 4.0f * k * (1.0f - k);
    at = lerp(path, seat, ramp(0.82f, 1.0f, k));
    up = lerp(V3{0.0f, 1.0f, 0.0f}, up, ramp(0.88f, 1.0f, k));
  } else if (_flying) {
    _hat.land(_bones.hatSeat);
  }
  _flying = flying;
  _hatAt = at;

  _hat.step(seat, _bones.headAxes.u, flying ? 1.0f : held, dt);
  _propeller += dt * (3.0f + 22.0f * energy);
  if (_propeller > kTau * 64.0f) _propeller -= kTau * 64.0f;

  // --- landing after a jump ---
  const float height = fminf(_bones.ankle[0].y, _bones.ankle[1].y) - kLimb;
  _landing = 0.0f;
  if (dt > 0.0f) {
    if (height > 0.5f) {
      _fall = fmaxf(_fall, height);
    } else {
      if (_fall > 4.0f) _landing = sat(_fall / 24.0f);
      _fall = 0.0f;
    }
  }
  _height = height;

  HatWhere where;
  where.at = at;
  where.up = up;
  where.rot = pose.hatRot;
  where.held = held;
  where.hop = flying ? 0.0f : _hat.hop();
  where.tilt = _hat.tilt();
  where.swing = _hat.swing();
  where.propeller = _propeller;
  _figure.place(_bones, _pose, look, where, cam);
}

}  // namespace stickman
