// One dancer: turns the pose of the moment into a body on the screen and looks after the hat.
#pragma once

#include "figure.h"

namespace stickman {

class Dancer {
public:
  Look look;

  void reset();
  void step(const Pose& pose, const Camera& cam, float dt, float energy);

  const Pose& pose() const { return _pose; }
  const Skeleton& skeleton() const { return _bones; }
  const Figure& figure() const { return _figure; }
  /// 1 for one frame when both feet hit the floor after a jump, together with how hard.
  float landing() const { return _landing; }

private:
  Pose _pose;
  Skeleton _bones;
  Bends _bends;
  bool _moved = false;
  HatPhysics _hat;
  Figure _figure;
  bool _flying = false;
  V3 _release;
  V3 _hatAt;
  float _propeller = 0.0f;
  float _blink = 2.0f;     ///< seconds until the eyes close for a moment
  float _height = 0.0f;
  float _fall = 0.0f;
  float _landing = 0.0f;
};

}  // namespace stickman
