#include "skeleton.h"

#include <initializer_list>

namespace stickman {

using namespace body;

namespace {

/// Two bones of length a and b from root towards target. The joint in the middle bends towards pole.
/// Near full stretch the target is approached softly, otherwise knees and elbows snap straight.
void twoBones(const V3& root, V3& target, float a, float b, const V3& pole, V3& joint, V3* way, float follow) {
  V3 d = target - root;
  float dist = length(d);
  if (dist < 1e-3f) {
    d = {0.0f, -1.0f, 0.0f};
    dist = 1e-3f;
  } else {
    d = d * (1.0f / dist);
  }
  const float reach = (a + b) * 0.9995f;
  const float soft = (a + b) * 0.04f;
  const float knee = reach - soft;
  if (dist > knee) dist = knee + soft * (1.0f - expf((knee - dist) / soft));
  const float least = fabsf(a - b) + 0.5f;
  if (dist < least) dist = least;
  target = root + d * dist;

  const float along = (a * a + dist * dist - b * b) / (2.0f * dist);
  const float off = sqrtf(fmaxf(a * a - along * along, 0.0f));
  V3 side = pole - d * dot(pole, d);
  const float n = length(side);
  side = n > 1e-3f ? side * (1.0f / n) : V3{d.y, -d.x, 0.0f};
  if (way) {
    const V3 last = *way - d * dot(*way, d);
    const float m = length(last);
    if (follow < 1.0f && m > 0.1f) {  // turn around the line between the two ends
      const V3 w = last * (1.0f / m);
      const float angle = atan2f(dot(cross(w, side), d), dot(w, side)) * follow;
      side = w * cosf(angle) + cross(d, w) * sinf(angle);
    }
    *way = side;
  }
  joint = root + d * along + side * off;
}

}  // namespace

void solve(const Pose& p, Skeleton& s, float hat, Bends* bends) {
  V3 pelvis{p.x, p.y, p.z};
  const Basis heading = makeBasis(p.yaw, 0.0f, 0.0f);
  const Basis hips = makeBasis(p.yaw, p.lean, p.roll);
  const Basis low = makeBasis(p.yaw + p.twist * 0.3f, p.lean - p.bend * 0.5f, p.roll - p.side * 0.5f);
  const Basis mid = makeBasis(p.yaw + p.twist * 0.6f, p.lean, p.roll);
  const Basis chest = makeBasis(p.yaw + p.twist, p.lean + p.bend * 0.5f, p.roll + p.side * 0.5f);

  // --- legs first: a planted foot limits how high the pelvis can be ---
  V3 foot[2];
  for (int i = 0; i < 2; i++) {
    // a lifted heel raises the ankle: the toes stay where they are
    const float heel = kFoot * sinf(fmaxf(p.toeDown[i], 0.0f));
    const V3 onStage{p.foot[i].x, p.foot[i].y + kLimb + heel, p.foot[i].z};
    s.hip[i] = pelvis + hips.r * (i ? kHip : -kHip);
    foot[i] = lerp(onStage, pelvis + hips.at(p.foot[i]), p.feetBody);
    // (a foot that leaves the floor gives the pelvis free bit by bit)
    const float planted = (1.0f - ramp(0.0f, 4.0f, p.foot[i].y)) * (1.0f - p.feetBody) * (1.0f - p.ground);
    if (planted > 0.0f) {
      const V3 d = s.hip[i] - foot[i];
      const float flat = d.x * d.x + d.z * d.z;
      const float most = pow2((kThigh + kShin) * 0.99f);
      const float height = flat < most ? sqrtf(most - flat) : 0.0f;
      if (d.y > height) {
        const float drop = (d.y - height) * planted;
        pelvis.y -= drop;
        s.hip[0].y -= drop;
        s.hip[1].y -= drop;
      }
    }
  }
  s.hip[0] = pelvis - hips.r * kHip;
  s.hip[1] = pelvis + hips.r * kHip;
  for (int i = 0; i < 2; i++) {
    const float side = i ? 1.0f : -1.0f;
    const V3 poleStage = heading.f + heading.r * (side * p.kneeOut[i]) + heading.u * p.kneeUp;
    const V3 poleBody = hips.f + hips.r * (side * p.kneeOut[i]);
    twoBones(s.hip[i], foot[i], kThigh, kShin, lerp(poleStage, poleBody, p.feetBody), s.knee[i], bends ? &bends->way[i] : nullptr,
             bends ? bends->k : 1.0f);
    s.ankle[i] = foot[i];
    const float so = sinf(p.toeOut[i]) * side, co = cosf(p.toeOut[i]);
    const float sd = sinf(p.toeDown[i]), cd = cosf(p.toeDown[i]);
    const V3 toeStage = (heading.f * co + heading.r * so) * cd - heading.u * sd;
    const V3 toeBody = (hips.f * co + hips.r * so) * cd - hips.u * sd;
    s.toe[i] = s.ankle[i] + lerp(toeStage, toeBody, p.feetBody) * kFoot;
  }

  // --- trunk and head ---
  s.spine[0] = pelvis;
  s.spine[1] = s.spine[0] + low.u * (kSpine / 3.0f);
  s.spine[2] = s.spine[1] + mid.u * (kSpine / 3.0f);
  s.spine[3] = s.spine[2] + chest.u * (kSpine / 3.0f);
  s.chestAxes = chest;
  const V3 neck = s.spine[3];
  s.headAxes = makeBasis(p.yaw + p.twist + p.turn, p.lean + p.bend * 0.5f + p.nod, p.roll + p.side * 0.5f + p.tilt);
  s.head = neck + s.headAxes.u * kNeck;
  s.hatSeat = s.head + s.headAxes.u * (kHead * 0.62f + p.hatLift);

  // --- arms ---
  const V3 between = neck - chest.u * kShoulderDrop;
  for (int i = 0; i < 2; i++) {
    const float side = i ? 1.0f : -1.0f;
    s.shoulder[i] = between + chest.r * (side * kShoulder);
    V3 target = lerp(between + chest.at(p.hand[i]), p.hand[i], p.handStage[i]);
    if (p.handHat[i] > 0.0f) {
      // at its side, or at its front when the head is seen from the side
      const float away = fabsf(s.headAxes.f.x);
      const V3 brim = s.hatSeat + s.headAxes.r * (side * kHead * lerp(1.15f, 0.30f, away)) + s.headAxes.f * (kHead * lerp(0.5f, 1.35f, away));
      target = lerp(target, brim, p.handHat[i]);
    }
    // a hand passes in front of its shoulder, never through it: the elbow would have nowhere to go
    constexpr float kNear = 7.0f;
    const V3 off = target - s.shoulder[i];
    const float close = 1.0f - dot(off, off) / pow2(kNear);
    if (close > 0.0f) target = target + chest.f * (kNear * close);
    const V3 pole = chest.r * (side * p.elbowOut[i]) + chest.u * p.elbowUp[i] - chest.f * 0.6f;
    twoBones(s.shoulder[i], target, kUpperArm, kForeArm, pole, s.elbow[i], bends ? &bends->way[2 + i] : nullptr, bends ? bends->k : 1.0f);
    s.hand[i] = target;
  }

  // --- stand on whatever is lowest: feet, hands or head ---
  if (p.ground > 0.0f) {
    float lowest = fminf(s.head.y - kHead, s.hatSeat.y + s.headAxes.u.y * hat);
    for (int i = 0; i < 2; i++) {
      lowest = fminf(lowest, fminf(s.ankle[i].y, s.toe[i].y) - kLimb);
      lowest = fminf(lowest, s.hand[i].y - kLimb);
      lowest = fminf(lowest, s.knee[i].y - kLimb);
    }
    lowest = fminf(lowest, s.spine[0].y - kLimb);
    const float up = (p.air - lowest) * p.ground;
    for (V3& v : s.spine) v.y += up;
    for (int i = 0; i < 2; i++) {
      for (V3* v : {&s.hip[i], &s.knee[i], &s.ankle[i], &s.toe[i], &s.shoulder[i], &s.elbow[i], &s.hand[i]}) v->y += up;
    }
    s.head.y += up;
    s.hatSeat.y += up;
  }
}

}  // namespace stickman
