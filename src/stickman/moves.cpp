#include "moves.h"

#include <cstring>

#include "timing.h"

namespace stickman {

namespace {

inline float sign(int side) { return side ? 1.0f : -1.0f; }

/// Relaxed bounce that sits under most moves: down on the beat, head nods along.
void bounce(Pose& p, const Beat& t, float depth = 4.5f) {
  const float d = onBeat(t.b);
  p.y = 45.5f - depth * (0.5f + 0.5f * t.amp) * d;
  p.nod += 0.16f * d * t.amp;
}

/// Hands on the hips.
void akimbo(Pose& p, int side) {
  p.hand[side] = {sign(side) * 8.5f, -25.0f, 4.0f};
  p.elbowOut[side] = 1.5f;
  p.elbowUp[side] = 0.0f;
}

// ---------------------------------------------------------------------------------------- easy going

void groove(Pose& p, const Beat& t) {
  const float d = onBeat(t.b), s = sway(t.b);
  bounce(p, t, 6.0f);
  p.x = 4.0f * t.amp * s;
  p.roll = 0.07f * s;
  p.side = -0.10f * s;
  p.twist = 0.25f * s;
  p.tilt = 0.10f * s;
  for (int i = 0; i < 2; i++) {
    const float w = i ? s : -s;
    p.hand[i] = {sign(i) * (13.0f + 2.0f * d), -13.0f + 7.0f * w * t.amp - 2.0f * d, 10.0f + 6.0f * w};
    p.elbowOut[i] = 1.2f;
    p.foot[i] = {sign(i) * 9.0f, 3.0f * sat(-w), 0.0f};
    p.toeDown[i] = 0.55f * sat(-w);
  }
}

void twoStep(Pose& p, const Beat& t) {
  const float d = onBeat(t.b), a = t.amp;
  bounce(p, t, 5.0f);
  p.x = steps(t.b, 1.0f, 0.7f, {6.0f, 11.0f, -6.0f, -11.0f}, 0.0f) * a;
  p.foot[R] = tread(t.b, 1.0f, 0.55f, {{16.0f * a, 0, 0}, {16.0f * a, 0, 0}, {5.0f * a, 0, 0}, {-6.0f * a, 0, 0}});
  p.foot[L] = tread(t.b, 1.0f, 0.55f, {{-5.0f * a, 0, 0}, {6.0f * a, 0, 0}, {-16.0f * a, 0, 0}, {-16.0f * a, 0, 0}});
  p.toeDown[L] = steps(t.b, 1.0f, 0.4f, {0.0f, 0.6f, 0.0f, 0.0f});
  p.toeDown[R] = steps(t.b, 1.0f, 0.4f, {0.0f, 0.0f, 0.0f, 0.6f});
  // open on the step, clap on the touch
  p.hand[R] = steps(t.b, 1.0f, 0.5f, {{27, -6, 8}, {2.5f, 2, 20}, {27, -6, 8}, {2.5f, 2, 20}});
  p.hand[L] = steps(t.b, 1.0f, 0.5f, {{-27, -6, 8}, {-2.5f, 2, 20}, {-27, -6, 8}, {-2.5f, 2, 20}});
  p.elbowOut[L] = p.elbowOut[R] = 1.4f;
  p.spark[R] = steps(t.b, 1.0f, 0.05f, {0.0f, 1.0f, 0.0f, 1.0f}, 0.0f) * expf(-7.0f * frac(t.b));
  p.roll = steps(t.b, 1.0f, 0.6f, {0.08f, 0.02f, -0.08f, -0.02f});
  p.tilt = steps(t.b, 1.0f, 0.5f, {0.0f, 0.18f, 0.0f, -0.18f});
  p.nod += 0.1f * d;
}

void hipSway(Pose& p, const Beat& t) {
  const float s = sway(t.b), c = sinf(kPi * t.b);
  p.x = 8.0f * t.amp * s;
  p.z = 4.0f * c;
  p.y = 43.5f - 2.5f * onBeat(t.b);
  p.roll = -0.24f * t.amp * s;
  p.side = 0.10f * s;
  p.tilt = 0.20f * s;
  p.yaw = 0.18f * c;
  akimbo(p, L);
  akimbo(p, R);
  for (int i = 0; i < 2; i++) {
    const float w = i ? -s : s;
    p.foot[i] = {sign(i) * 9.0f, 0.0f, 0.0f};
    p.toeDown[i] = 0.55f * sat(w);
    p.kneeOut[i] = 0.5f + 0.5f * sat(w);
  }
}

void snaps(Pose& p, const Beat& t) {
  // right hand snaps on two, left hand on four
  bounce(p, t, 5.0f);
  const float s = sway((t.b - 1.0f) * 0.5f);  // +1 on beat 1, -1 on beat 3
  p.x = 5.0f * s * t.amp;
  p.roll = 0.10f * s;
  p.side = 0.12f * s;
  p.tilt = 0.18f * s;
  p.turn = 0.35f * s;
  p.twist = 0.18f * s;
  for (int i = 0; i < 2; i++) {
    const float up = smooth(0.5f + 0.5f * (i ? s : -s));
    p.hand[i] = {sign(i) * lerp(15.0f, 25.0f, up), lerp(-20.0f, 13.0f, up), lerp(8.0f, 10.0f, up)};
    p.elbowOut[i] = 1.0f;
    p.elbowUp[i] = -0.8f;
    p.foot[i] = {sign(i) * 9.0f, 2.5f * sat(i ? -s : s), 0.0f};
    p.toeDown[i] = 0.5f * sat(i ? -s : s);
    const float since = t.b - (i ? 1.0f : 3.0f);
    p.spark[i] = expf(-6.0f * frac(since * 0.25f) * 4.0f);
  }
}

void armWave(Pose& p, const Beat& t) {
  // a wave runs from one hand through the shoulders to the other one and back
  const float run = frac(t.b * 0.25f) * 2.0f;
  const float u = run < 1.0f ? lerp(-1.45f, 1.45f, run) : lerp(1.45f, -1.45f, run - 1.0f);
  const auto hump = [u](float at) { return expf(-pow2((at - u) / 0.40f)); };
  p.y = 44.0f - 3.0f * onBeat(t.b) + 3.0f * hump(0.0f);
  p.x = 2.5f * u;
  p.side = 0.12f * u;
  p.turn = 0.40f * clampf(u, -1.0f, 1.0f);
  p.tilt = 0.10f * u;
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    const float hand = hump(s * 1.15f), elbow = hump(s * 0.62f), shoulder = hump(s * 0.22f);
    p.hand[i] = {s * (35.0f - 4.0f * elbow - 3.0f * hand), -5.0f + 20.0f * hand + 2.0f * shoulder - 9.0f * elbow, 6.0f};
    p.elbowOut[i] = 0.3f;
    p.elbowUp[i] = -1.0f + 3.2f * elbow;
    p.foot[i].x = s * 10.0f;
  }
}

// ------------------------------------------------------------------------------------------ classics

void discoPoint(Pose& p, const Beat& t) {
  p.hand[R] = steps(t.b, 1.0f, 0.45f, {{23, 26, 5}, {-15, -23, 13}});
  akimbo(p, L);
  p.x = steps(t.b, 1.0f, 0.5f, {-5.0f, 3.0f});
  p.y = steps(t.b, 1.0f, 0.5f, {46.0f, 40.0f});
  p.roll = steps(t.b, 1.0f, 0.5f, {0.06f, -0.04f});
  p.side = steps(t.b, 1.0f, 0.5f, {0.20f, -0.12f});
  p.twist = steps(t.b, 1.0f, 0.5f, {0.20f, -0.35f});
  p.turn = steps(t.b, 1.0f, 0.45f, {0.45f, -0.35f});
  p.nod = steps(t.b, 1.0f, 0.45f, {-0.22f, 0.25f});
  p.foot[L] = {-11.0f, 0.0f, 0.0f};
  p.foot[R] = {13.0f, 0.0f, 0.0f};
  p.toeDown[R] = steps(t.b, 1.0f, 0.5f, {0.6f, 0.0f});
  p.kneeOut[R] = steps(t.b, 1.0f, 0.5f, {0.2f, 1.0f});
}

void floss(Pose& p, const Beat& t) {
  bounce(p, t, 3.0f);
  const float q = steps(t.b, 0.5f, 0.40f, {1.0f, -1.0f}, 0.0f);
  p.x = -7.5f * q;
  p.roll = 0.16f * q;
  p.side = 0.10f * q;
  p.tilt = -0.14f * q;
  // both arms swing to one side, one in front of the body and one behind it, and take turns
  const float front = steps(t.b, 1.0f, 0.45f, {1.0f, -1.0f}, 0.0f);
  const float lift = 7.0f * fabsf(q);
  p.hand[R] = {q > 0 ? lerp(6.0f, 28.0f, q) : lerp(6.0f, -18.0f, -q), -27.0f + lift, 9.0f * front};
  p.hand[L] = {q > 0 ? lerp(-6.0f, 18.0f, q) : lerp(-6.0f, -28.0f, -q), -27.0f + lift, -9.0f * front};
  p.elbowOut[L] = p.elbowOut[R] = 0.3f;
  p.foot[L].x = -9.0f;
  p.foot[R].x = 9.0f;
}

void robot(Pose& p, const Beat& t) {
  constexpr float kRush = 0.16f;
  const float b = t.b;
  // upper arms stay level, forearms swing like on hinges
  p.hand[R] = steps(b, 1.0f, kRush, {{21, 15, 3}, {21, -15, 3}, {21, 15, 3}, {21, 15, 3}, {9, -13, 17}, {9, -13, 17}, {21, -15, 3}, {21, -15, 3}}, 0.03f);
  p.hand[L] = steps(b, 1.0f, kRush, {{-21, -15, 3}, {-21, 15, 3}, {-21, 15, 3}, {-21, -15, 3}, {-9, -13, 17}, {-9, -13, 17}, {-21, 15, 3}, {-21, -15, 3}}, 0.03f);
  p.elbowUp[R] = steps(b, 1.0f, kRush, {-1.0f, 1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, 1.0f}, 0.0f);
  p.elbowUp[L] = steps(b, 1.0f, kRush, {1.0f, -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, -1.0f, 1.0f}, 0.0f);
  p.elbowOut[L] = p.elbowOut[R] = 1.0f;
  p.yaw = steps(b, 1.0f, kRush, {0.0f, 0.0f, 0.0f, 0.0f, 0.75f, -0.75f, 0.0f, 0.0f}, 0.02f);
  p.turn = steps(b, 0.5f, 0.10f, {0.6f, 0.6f, -0.6f, -0.6f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f, 0.4f, 0.0f, -0.4f, 0.0f, 0.0f, 0.0f, 0.0f}, 0.02f);
  p.tilt = steps(b, 1.0f, kRush, {0.0f, 0.0f, 0.22f, -0.22f, 0.0f, 0.0f, 0.0f, 0.0f}, 0.02f);
  p.lean = steps(b, 1.0f, kRush, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f, 0.0f}, 0.02f);
  p.y = steps(b, 0.5f, 0.14f, {45.5f, 43.0f}, 0.03f);
  p.x = steps(b, 1.0f, kRush, {3.0f, -3.0f, 0.0f, 0.0f, 4.0f, -4.0f, 0.0f, 0.0f}, 0.02f);
  p.foot[L] = {-8.0f, 0.0f, 0.0f};
  p.foot[R] = {8.0f, 0.0f, 0.0f};
  p.mouth = 0.0f;
}

void twist(Pose& p, const Beat& t) {
  const float s = sway(t.b);
  const float low = pow2(sinf(kPi * t.b * 0.125f));  // all the way down and up again in eight beats
  p.y = 43.0f - 15.0f * low;
  p.yaw = 0.65f * s;
  p.twist = -1.10f * s;
  p.turn = 0.45f * s;
  p.x = 3.0f * s;
  p.roll = -0.10f * s;
  for (int i = 0; i < 2; i++) {
    const float side = sign(i);
    p.hand[i] = {side * 16.0f, -9.0f + 3.0f * s * side, 12.0f};
    p.elbowOut[i] = 1.3f;
    p.foot[i] = {side * 7.0f, 0.0f, 0.0f};
    p.toeDown[i] = 0.45f;
    p.kneeOut[i] = 0.2f + 1.1f * s * side;
    p.toeOut[i] = 0.2f + 0.8f * s * side;
  }
}

/// Legs of a moonwalk. dir = 1 looks right and glides left.
void glide(Pose& p, float b, float dir) {
  p.yaw = dir * 1.45f;
  p.y = 44.5f;
  p.lean = 0.10f;
  p.nod = 0.18f;
  for (int i = 0; i < 2; i++) {
    const float c = frac(b * 0.5f + (i ? 0.5f : 0.0f)) * 2.0f;
    float rel, heel;
    if (c < 1.0f) {  // flat foot slides back
      rel = lerp(11.0f, -11.0f, smooth(c));
      heel = 0.0f;
    } else {  // the toes stay on the spot while the body passes by
      rel = lerp(-11.0f, 11.0f, smooth(c - 1.0f));
      heel = 1.05f * sat(sinf(kPi * (c - 1.0f)) * 1.6f);
    }
    const float depth = (i ? -4.0f : 4.0f) * dir;
    p.foot[i] = {p.x + dir * rel, 0.0f, depth};
    p.toeDown[i] = heel;
    p.kneeOut[i] = 0.0f;
    p.toeOut[i] = 0.0f;
  }
}

/// One part of the moonwalk: a glide across the stage or a whirl on the spot. in: beats since it began.
struct Stretch {
  float from;     ///< beat it begins on
  float x0, x1;   ///< glide from here to there; a whirl stays at x0
  float dir;      ///< looks to this side at the beginning
  bool whirl;
  bool greet;     ///< the whirl ends facing the audience, with the hand at the hat
};
constexpr float kEdge = 40.0f;
constexpr Stretch kMoonwalk[] = {
    {0.0f, 0.0f, -kEdge, 1.0f, false, false},  {2.0f, -kEdge, -kEdge, 1.0f, true, false},
    {4.0f, -kEdge, kEdge, -1.0f, false, false}, {8.0f, kEdge, kEdge, -1.0f, true, false},
    {10.0f, kEdge, 0.0f, 1.0f, false, false},  {12.0f, 0.0f, 0.0f, 1.0f, true, true},
};
constexpr int kStretches = sizeof(kMoonwalk) / sizeof(kMoonwalk[0]);

void stretch(Pose& p, const Stretch& w, float in, float length) {
  const float dir = w.dir;
  // one hand holds the hat: the one on the far side
  const int far = dir > 0 ? R : L;
  const int near = 1 - far;
  const float swing = 10.0f * sway(w.from + in);
  if (!w.whirl) {
    p.x = lerp(w.x0, w.x1, clampf(in / length, 0.0f, 1.0f));
    glide(p, w.from + in, dir);
    p.handHat[far] = 1.0f;
    p.elbowOut[far] = 0.6f;
    p.hand[near] = {sign(near) * 9.0f, -24.0f, swing};
    return;
  }
  // around for a beat and a bit, then up on the toes
  p.x = w.x0;
  const float k = sat(in / 1.35f);
  p.yaw = lerp(dir * 1.45f, dir * (w.greet ? kTau * 2.0f : kTau * 2.0f - 1.45f), smooth(k));
  const float turning = sat(sinf(kPi * k) * 1.5f);
  const float toes = ramp(1.1f, 1.4f, in);
  p.y = lerp(45.5f + 1.5f * turning, 43.0f, toes);
  p.foot[L] = {p.x - 3.0f, 0.0f, 2.0f};
  p.foot[R] = {p.x + 3.0f, 14.0f * turning, 0.0f};
  for (int i = 0; i < 2; i++) {
    p.toeDown[i] = (i ? 0.6f : 0.8f) * turning + 1.1f * toes;
    p.kneeOut[i] = lerp(0.2f, 1.2f, turning);
    p.toeOut[i] = 0.3f;
    p.hand[i] = lerp(V3{sign(i) * 9.0f, -24.0f, 6.0f}, V3{sign(i) * 7.0f, -6.0f, 12.0f}, turning);
  }
  const float late = ramp(1.35f, 1.9f, in);
  if (w.greet) {
    const float open = late - ramp(3.2f, 3.8f, in);
    p.handHat[R] = late;
    p.hand[L] = lerp(p.hand[L], V3{-29.0f, 4.0f, 6.0f}, open);
    p.tilt = 0.18f * open;
  } else {
    p.handHat[near] = late;  // the next glide goes the other way, so the other hand takes the hat
    p.elbowOut[near] = 0.6f;
  }
}

void moonwalk(Pose& p, const Beat& t) {
  // left, whirl, right across the stage, whirl, back to the middle, greet
  constexpr float kRound = 16.0f, kMelt = 0.3f;
  const float b = t.b - kRound * floorf(t.b / kRound);
  int i = kStretches - 1;
  while (i > 0 && b < kMoonwalk[i].from) i--;
  const auto length = [&](int k) { return (k + 1 < kStretches ? kMoonwalk[k + 1].from : kRound) - kMoonwalk[k].from; };
  const float in = b - kMoonwalk[i].from;
  stretch(p, kMoonwalk[i], in, length(i));
  if (in < kMelt) {
    const int k = (i + kStretches - 1) % kStretches;
    Pose before;
    stretch(before, kMoonwalk[k], length(k) + in, length(k));
    Way way(before, p);
    p = blend(before, p, smooth(in / kMelt), way);
  }
}

void egyptian(Pose& p, const Beat& t) {
  // arms like on a wall painting, the head slides back and forth
  const float dir = steps(t.b, 4.0f, 0.6f, {1.0f, -1.0f}, 0.0f);
  p.yaw = 1.15f * dir;
  p.twist = -0.95f * dir;
  p.turn = 1.15f * dir;
  const float up = steps(t.b, 2.0f, 0.35f, {1.0f, -1.0f, 1.0f, -1.0f}, 0.05f);
  p.hand[R] = {22.5f, 14.0f * up, 3.0f};
  p.hand[L] = {-22.5f, -14.0f * up, 3.0f};
  p.elbowUp[R] = -1.0f * up;
  p.elbowUp[L] = 1.0f * up;
  p.elbowOut[L] = p.elbowOut[R] = 1.0f;
  p.y = 43.5f - 2.5f * onBeat(t.b);
  p.x = 2.0f * sway(t.b);
  p.side = 0.10f * sway(t.b);
  p.tilt = -0.10f * sway(t.b);
  for (int i = 0; i < 2; i++) {
    const float w = i ? sway(t.b) : -sway(t.b);
    p.foot[i] = {(i ? 9.0f : -9.0f) * dir, 4.0f * sat(-w), 0.0f};
    p.toeDown[i] = 0.5f * sat(-w);
    p.kneeOut[i] = 0.0f;
    p.toeOut[i] = 0.0f;
  }
}

void sprinkler(Pose& p, const Beat& t) {
  bounce(p, t, 3.0f);
  const float yaw = steps(t.b, 0.5f, 0.22f, {-1.15f, -0.80f, -0.45f, -0.10f, 0.25f, 0.60f, 0.95f, 0.10f}, 0.06f);
  p.yaw = yaw * 0.85f;
  p.turn = yaw * 0.15f;
  p.hand[R] = {8.0f, 5.0f, 34.0f};
  p.elbowOut[R] = 0.3f;
  p.hand[L] = {-8.0f, 14.0f, -7.0f};
  p.elbowOut[L] = 1.4f;
  p.elbowUp[L] = 0.7f;
  p.foot[L] = {-9.0f, 0.0f, 0.0f};
  p.foot[R] = {9.0f, 0.0f, 0.0f};
}

void chicken(Pose& p, const Beat& t) {
  const float b = t.b - 8.0f * floorf(t.b * 0.125f);
  const float beat = onBeat(t.b), half = onBeat(t.b * 2.0f);
  const float beak = 1.0f - ramp(1.6f, 2.0f, b) + ramp(7.6f, 8.0f, b);
  const float wings = ramp(1.6f, 2.0f, b) - ramp(3.6f, 4.0f, b);
  const float tail = ramp(3.6f, 4.0f, b) - ramp(5.6f, 6.0f, b);
  const float clap = ramp(5.6f, 6.0f, b) - ramp(7.6f, 8.0f, b);
  p.y = 44.0f - 3.5f * beat;
  p.y -= 12.0f * tail * pow2(sinf(kPi * sat((b - 3.6f) / 2.4f)));
  const float wiggle = sinf(kTau * t.b);
  p.x = 6.0f * wiggle * tail;
  p.roll = -0.18f * wiggle * tail;
  p.lean = 0.12f * wings;
  p.nod = 0.25f * half * beak;
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    const V3 atBeak{s * 17.0f, 7.0f - 4.0f * half, 9.0f};
    const V3 atWing{s * 9.0f, -7.0f, 6.0f};
    const V3 atTail{s * 12.0f, -17.0f, 9.0f};
    const V3 atClap{s * lerp(12.0f, 2.0f, half), 4.0f, 18.0f};
    p.hand[i] = atBeak * beak + atWing * wings + atTail * tail + atClap * clap;
    p.elbowOut[i] = 1.4f;
    p.elbowUp[i] = -0.5f + wings * (1.7f * half);
    p.foot[i] = {s * 8.0f, 0.0f, 0.0f};
    p.kneeOut[i] = 1.0f;
    p.spark[i] = 0.0f;
  }
  p.spark[R] = clap * expf(-9.0f * frac(t.b * 2.0f) * 0.5f) * 0.8f;
}

void letters(Pose& p, const Beat& t) {
  // four letters, two beats each
  constexpr float kRush = 0.5f;
  const float b = t.b;
  p.hand[R] = steps(b, 2.0f, kRush, {{27, 22, 3}, {2.2f, -4, 9}, {22, 24, 3}, {13, 27, 4}});
  p.hand[L] = steps(b, 2.0f, kRush, {{-27, 22, 3}, {-2.2f, -4, 9}, {20, -9, 13}, {-13, 27, 4}});
  // the last letter needs a roof: both hands lift the hat
  const float roof = steps(b, 2.0f, kRush, {0.0f, 0.0f, 0.0f, 1.0f}, 0.0f);
  p.handHat[L] = p.handHat[R] = roof;
  p.hatLift = 8.0f * roof;
  p.elbowUp[R] = steps(b, 2.0f, kRush, {0.2f, 2.0f, 0.5f, 0.3f}, 0.0f);
  p.elbowUp[L] = steps(b, 2.0f, kRush, {0.2f, 2.0f, -1.0f, 0.3f}, 0.0f);
  p.elbowOut[R] = steps(b, 2.0f, kRush, {1.0f, 2.4f, 0.8f, 1.4f}, 0.0f);
  p.elbowOut[L] = steps(b, 2.0f, kRush, {1.0f, 2.4f, 1.0f, 1.4f}, 0.0f);
  // the third one is made with the whole body
  p.side = steps(b, 2.0f, kRush, {0.0f, 0.0f, 0.50f, 0.0f});
  p.roll = steps(b, 2.0f, kRush, {0.0f, 0.0f, 0.12f, 0.0f});
  p.x = steps(b, 2.0f, kRush, {0.0f, 0.0f, -11.0f, 0.0f});
  p.tilt = steps(b, 2.0f, kRush, {0.0f, 0.0f, 0.15f, 0.0f});
  p.y = steps(b, 1.0f, 0.35f, {46.0f, 43.0f}) - 1.0f;
  const float wide = steps(b, 2.0f, kRush, {5.0f, 9.0f, 6.0f, 15.0f}, 0.0f);
  const float along = steps(b, 2.0f, kRush, {0.0f, 0.0f, 6.0f, 0.0f}, 0.0f);
  p.foot[L] = {along - wide, 0.0f, 0.0f};
  p.foot[R] = {along + wide, 0.0f, 0.0f};
  p.mouth = 0.7f;
}

void swim(Pose& p, const Beat& t) {
  bounce(p, t, 4.0f);
  const float dir = steps(t.b, 4.0f, 0.6f, {1.0f, -1.0f}, 0.0f);
  p.yaw = 1.05f * dir;
  p.lean = 0.35f;
  p.nod = -0.2f;
  for (int i = 0; i < 2; i++) {
    const float a = -kPi * (t.b + (i ? 1.0f : 0.0f));
    p.hand[i] = {sign(i) * 7.0f, 2.0f + 27.0f * sinf(a), 5.0f + 26.0f * cosf(a)};
    p.elbowOut[i] = 0.9f;
    p.elbowUp[i] = 0.5f;
    p.foot[i] = {sign(i) * 7.0f * cosf(p.yaw) + (i ? 6.0f : -6.0f) * dir, 0.0f, 0.0f};
    p.toeOut[i] = 0.2f;
    p.kneeOut[i] = 0.2f;
  }
  p.x = -4.0f * dir;
}

void raiseRoof(Pose& p, const Beat& t) {
  const float push = punch(t.b, 1.5f);
  p.y = 40.5f + 5.5f * push;
  p.x = 3.0f * sway(t.b * 0.5f);
  for (int i = 0; i < 2; i++) {
    p.hand[i] = {sign(i) * (20.0f - 1.0f * push), 9.0f + 17.0f * push, 6.0f};
    p.elbowOut[i] = 1.5f;
    p.elbowUp[i] = -0.4f;
    p.foot[i] = {sign(i) * 11.0f, 0.0f, 0.0f};
    p.toeDown[i] = 0.5f * push;
  }
  p.nod = -0.15f * push;
  p.mouth = 0.6f * push;
}

void claws(Pose& p, const Beat& t) {
  // sneaks sideways with raised claws, four beats each way
  const float dir = steps(t.b, 4.0f, 0.5f, {1.0f, -1.0f}, 0.0f);
  const float b = t.b - 8.0f * floorf(t.b * 0.125f);
  const float way = b < 4.0f ? b / 4.0f : 2.0f - b / 4.0f;
  p.x = lerp(-13.0f, 13.0f, way);
  const float scratch = onBeat(t.b);
  p.y = 42.0f - 3.0f * scratch;
  p.roll = 0.10f * dir + 0.08f * sway(t.b);
  p.tilt = 0.25f * sway(t.b);
  p.turn = 0.5f * dir;
  p.lean = 0.12f;
  const float up = 11.0f - 8.0f * scratch;
  const float r = dir * 0.5f + 0.5f;
  p.hand[R] = {lerp(-9.0f, 28.0f, r), up + lerp(-8.0f, 6.0f, r), 14.0f};
  p.hand[L] = {lerp(-28.0f, 9.0f, r), up + lerp(6.0f, -8.0f, r), 14.0f};
  p.elbowOut[L] = p.elbowOut[R] = 1.3f;
  p.elbowUp[L] = p.elbowUp[R] = -0.4f;
  for (int i = 0; i < 2; i++) {
    const float w = i ? sway(t.b) : -sway(t.b);
    p.foot[i] = {p.x + sign(i) * 9.0f, 6.0f * sat(-w), 0.0f};
    p.toeDown[i] = 0.4f * sat(-w);
  }
  p.mouth = 0.5f;
}

void poses(Pose& p, const Beat& t) {
  // a crisp new pose on every beat
  constexpr float kRush = 0.24f;
  const float b = t.b;
  p.hand[R] = steps(b, 1.0f, kRush, {{12, 29, 4}, {28, 17, 4}, {8.5f, -25, 4}, {31, 12, 4}, {8, 13, -5}, {24, 20, 6}, {-10, -8, 12}, {13, 12, 22}}, 0.12f);
  p.hand[L] = steps(b, 1.0f, kRush, {{-8.5f, -25, 4}, {9, 27, 4}, {-27, 18, 4}, {-28, -14, 4}, {-8, 13, -5}, {-22, -18, -4}, {10, -7, 14}, {-8.5f, -25, 4}}, 0.12f);
  const float round = 15.0f * onTheWay(b, 1.0f, kRush);  // hands pass in front of the body, not through it
  p.hand[R].z += round;
  p.hand[L].z += round;
  p.elbowOut[R] = steps(b, 1.0f, kRush, {0.8f, 1.0f, 1.5f, 1.0f, 1.5f, 1.0f, 1.5f, 1.0f}, 0.0f);
  p.elbowOut[L] = steps(b, 1.0f, kRush, {1.5f, 1.0f, 1.0f, 1.0f, 1.5f, 1.0f, 1.5f, 1.5f}, 0.0f);
  p.elbowUp[R] = steps(b, 1.0f, kRush, {0.0f, -0.3f, 0.0f, -0.3f, 0.7f, -0.3f, 0.1f, -0.5f}, 0.0f);
  p.elbowUp[L] = steps(b, 1.0f, kRush, {0.0f, 0.5f, -0.3f, -0.3f, 0.7f, -0.3f, 0.1f, 0.0f}, 0.0f);
  p.x = steps(b, 1.0f, kRush, {-6.0f, -4.0f, 6.0f, 7.0f, 0.0f, -2.0f, 0.0f, -3.0f});
  p.y = steps(b, 1.0f, kRush, {45.0f, 44.0f, 45.0f, 34.0f, 39.0f, 43.0f, 42.0f, 41.0f});
  p.roll = steps(b, 1.0f, kRush, {0.14f, 0.18f, -0.14f, 0.05f, 0.0f, 0.0f, 0.0f, 0.10f});
  p.side = steps(b, 1.0f, kRush, {0.10f, 0.20f, -0.10f, 0.0f, 0.0f, 0.0f, 0.0f, 0.10f});
  p.yaw = steps(b, 1.0f, kRush, {0.0f, 0.2f, 0.0f, 0.3f, 0.0f, 1.2f, 0.0f, 0.2f});
  p.turn = steps(b, 1.0f, kRush, {-0.5f, 0.6f, 0.5f, 0.6f, 0.0f, 0.1f, 0.0f, 0.0f});
  p.tilt = steps(b, 1.0f, kRush, {-0.18f, 0.0f, 0.18f, 0.0f, 0.0f, 0.0f, 0.20f, 0.15f});
  p.foot[R] = tread(b, 1.0f, kRush, {{9, 0, 0}, {12, 0, 0}, {13, 0, 0}, {20, 0, 0}, {10, 0, 0}, {8, 0, 0}, {13, 0, 0}, {11, 0, 0}}, 3.0f);
  p.foot[L] = tread(b, 1.0f, kRush, {{-12, 0, 0}, {-12, 0, 0}, {-8, 0, 0}, {-17, 0, 0}, {-10, 0, 0}, {-10, 0, 0}, {-13, 0, 0}, {-11, 0, 0}}, 3.0f);
  p.toeDown[R] = steps(b, 1.0f, kRush, {0.7f, 0.0f, 0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.5f});
  p.toeDown[L] = steps(b, 1.0f, kRush, {0.0f, 0.7f, 0.7f, 0.6f, 0.3f, 0.8f, 0.0f, 0.0f});
  p.kneeOut[L] = p.kneeOut[R] = steps(b, 1.0f, kRush, {0.6f, 0.6f, 0.6f, 1.0f, 1.3f, 0.1f, 0.8f, 0.7f}, 0.0f);
}

void swing(Pose& p, const Beat& t) {
  // both arms swing across, snap at the end
  const float s = sway(t.b * 0.5f);
  const float hit = steps(t.b, 2.0f, 0.8f, {1.0f, -1.0f}, 0.08f);
  bounce(p, t, 4.5f);
  p.x = -6.0f * hit;
  p.roll = 0.12f * hit;
  p.side = 0.10f * hit;
  p.turn = 0.45f * hit;
  p.tilt = 0.12f * hit;
  p.twist = 0.35f * hit;
  const float mid = 1.0f - hit * hit;
  p.hand[R] = {lerp(3.0f, 26.0f, hit * 0.5f + 0.5f) - 4.0f, 8.0f * hit - 14.0f * mid, 13.0f};
  p.hand[L] = {lerp(-26.0f, -3.0f, hit * 0.5f + 0.5f) + 4.0f, -8.0f * hit - 14.0f * mid, 13.0f};
  p.elbowOut[L] = p.elbowOut[R] = 0.9f;
  p.elbowUp[L] = p.elbowUp[R] = -0.8f;
  for (int i = 0; i < 2; i++) {
    const float w = i ? s : -s;
    p.foot[i] = {sign(i) * 9.0f, 0.0f, 0.0f};
    p.toeDown[i] = 0.6f * sat(w);
    p.kneeOut[i] = 0.5f + 0.5f * sat(w);
  }
  p.spark[R] = hit > 0.9f ? expf(-6.0f * frac(t.b * 0.5f) * 2.0f) : 0.0f;
  p.spark[L] = hit < -0.9f ? expf(-6.0f * frac(t.b * 0.5f) * 2.0f) : 0.0f;
}

// --------------------------------------------------------------------------------------- high energy

void jump(Pose& p, const Beat& t) {
  const float f = frac(t.b);
  // on the floor around the beat, in the air in between
  const float k = sat((f - 0.16f) / 0.68f);
  const float air = 4.0f * k * (1.0f - k);
  const float crouch = f < 0.5f ? 1.0f - ramp(0.0f, 0.24f, f) : ramp(0.80f, 1.0f, f);
  const float up = 16.0f * t.amp * air;
  p.y = 46.0f - 9.0f * crouch + up;
  const float turn = odd(t.b) ? -1.0f : 1.0f;
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    const float tuck = s * turn > 0 ? 1.0f : 0.2f;
    p.foot[i] = {s * (8.0f + 5.0f * air), up + 9.0f * air * tuck, 0.0f};
    p.toeDown[i] = 0.9f * air;
    p.hand[i] = {s * (19.0f + 7.0f * air), 11.0f + 11.0f * air - 6.0f * crouch, 6.0f};
    p.elbowOut[i] = 1.4f;
    p.elbowUp[i] = -0.2f;
  }
  p.nod = 0.25f * crouch - 0.15f * air;
  p.mouth = 0.8f;
}

void runningMan(Pose& p, const Beat& t) {
  p.yaw = 1.05f;
  p.y = 45.0f - 5.0f * onBeat(t.b);
  p.lean = 0.10f;
  p.nod = 0.10f * onBeat(t.b);
  for (int i = 0; i < 2; i++) {
    const float c = frac(t.b * 0.5f + (i ? 0.5f : 0.0f)) * 2.0f;
    float x, y, heel;
    if (c < 1.0f) {  // lands in front and slides back
      x = lerp(14.0f, -15.0f, smooth(c));
      y = 0.0f;
      heel = 0.8f * sat((c - 0.6f) * 2.5f);
    } else {  // knee up
      const float k = c - 1.0f;
      const float up = sinf(kPi * k);
      x = lerp(-15.0f, 14.0f, smooth(k * 1.15f));
      y = 21.0f * powf(up, 0.8f) * (0.6f + 0.4f * t.amp);
      heel = lerp(0.8f, 0.0f, k);
    }
    p.foot[i] = {x, y, i ? -4.0f : 4.0f};
    p.toeDown[i] = heel;
    p.toeOut[i] = 0.1f;
    p.kneeOut[i] = 0.1f;
    const float a = sinf(kPi * (t.b + (i ? 0.5f : -0.5f)));
    p.hand[i] = {sign(i) * 9.0f, -10.0f + 9.0f * a, 10.0f + 9.0f * a};
    p.elbowOut[i] = 0.7f;
  }
}

void charleston(Pose& p, const Beat& t) {
  // forward, kick, back, touch behind
  p.yaw = 0.95f;
  p.y = 44.5f - 3.0f * onBeat(t.b * 1.0f);
  p.x = steps(t.b, 1.0f, 0.6f, {4.0f, 2.0f, -4.0f, -3.0f}, 0.0f);
  p.lean = steps(t.b, 1.0f, 0.5f, {0.05f, -0.16f, 0.10f, 0.32f});
  p.foot[L] = tread(t.b, 1.0f, 0.55f, {{7, 0, 4}, {5, 0, 4}, {1, 0, 4}, {-22, 0, 4}}, 5.0f);
  p.foot[R] = tread(t.b, 1.0f, 0.55f, {{-9, 0, -4}, {30, 19, -4}, {-5, 0, -4}, {-3, 0, -4}}, 4.0f);
  p.toeDown[L] = steps(t.b, 1.0f, 0.4f, {0.0f, 0.0f, 0.0f, 1.0f});
  p.toeDown[R] = steps(t.b, 1.0f, 0.4f, {0.6f, -0.5f, 0.0f, 0.0f});
  const float a = steps(t.b, 1.0f, 0.6f, {0.2f, -1.0f, 0.1f, 1.0f});
  p.hand[R] = {9.0f, -20.0f + 11.0f * fabsf(a), 24.0f * a};
  p.hand[L] = {-9.0f, -20.0f + 11.0f * fabsf(a), -24.0f * a};
  for (int i = 0; i < 2; i++) {
    p.kneeOut[i] = 0.15f;
    p.toeOut[i] = 0.15f;
    p.elbowOut[i] = 0.7f;
  }
}

void highKicks(Pose& p, const Beat& t) {
  // knee, kick, knee, kick
  const float b = t.b - 4.0f * floorf(t.b * 0.25f);
  const float f = frac(t.b);
  const float hop = 3.5f * pow2(sinf(kPi * f));
  p.y = 44.5f + hop - 1.5f * onBeat(t.b);
  const int leg = b < 1.5f || b >= 3.5f ? R : L;
  const float s = sign(leg);
  const float c = leg == R ? (b >= 3.5f ? b - 4.0f : b) : b - 2.0f;  // 0: knee up, 1: kick
  const float knee = bump(c, 0.5f);
  const float kick = bump(c - 1.0f, 0.5f);
  const float raise = fmaxf(knee, kick);
  p.foot[leg] = V3{s * 8.0f, 0.0f, 0.0f} * (1.0f - raise) + V3{s * 9.0f, 24.0f, 10.0f} * (knee > kick ? raise : 0.0f) +
                V3{s * 38.0f, 58.0f, 8.0f} * (kick >= knee ? raise : 0.0f);
  p.foot[leg].y += hop;
  // the other leg hops and moves under the body
  p.foot[1 - leg] = {-s * lerp(8.0f, 3.0f, raise), hop, 0.0f};
  p.toeDown[1 - leg] = 0.6f * sat(hop * 0.4f);
  p.toeDown[leg] = lerp(p.toeDown[1 - leg], 0.9f, raise);
  p.kneeOut[leg] = lerp(0.7f, 1.4f, raise);
  p.kneeOut[1 - leg] = lerp(0.7f, 0.5f, raise);
  p.x = -s * 3.0f * raise;
  p.roll = -s * 0.16f * kick;
  p.tilt = s * 0.15f * kick;
  akimbo(p, L);
  akimbo(p, R);
  p.mouth = 0.6f;
}

void squatKicks(Pose& p, const Beat& t) {
  const int leg = odd(t.b + 0.5f) ? L : R;
  const float s = sign(leg);
  const float out = ramp(0.0f, 1.0f, onBeat(t.b) * 1.25f);
  const float hop = fabsf(sinf(kPi * t.b));
  p.y = 20.0f + 6.0f * hop;
  p.lean = 0.10f;
  p.x = -s * 3.0f * out;
  // both legs meet under the body between two kicks, then they change roles
  const V3 under{5.0f, 3.5f, 4.0f};
  p.foot[leg] = lerp(V3{s * under.x, under.y, under.z}, V3{s * 37.0f, 6.0f, 8.0f}, out);
  p.toeDown[leg] = lerp(0.5f, -0.8f, out);
  p.toeOut[leg] = 1.2f;
  p.kneeOut[leg] = lerp(1.3f, 0.9f, out);
  p.foot[1 - leg] = lerp(V3{-s * under.x, under.y, under.z}, V3{-s * 4.0f, 0.0f, 0.0f}, out);
  p.toeDown[1 - leg] = lerp(0.5f, 0.7f, out);
  p.toeOut[1 - leg] = 1.2f;
  p.kneeOut[1 - leg] = lerp(1.3f, 1.6f, out);
  // arms folded in front of the chest
  p.hand[R] = {-9.0f, -6.0f, 11.0f};
  p.hand[L] = {9.0f, -4.0f, 13.0f};
  for (int i = 0; i < 2; i++) {
    p.elbowOut[i] = 1.5f;
    p.elbowUp[i] = 0.1f;
  }
  p.tilt = -0.12f * s * out;
  p.mouth = 0.5f;
}

void horseRide(Pose& p, const Beat& t) {
  // four beats at the reins, four beats lasso
  const float b = t.b - 8.0f * floorf(t.b * 0.125f);
  const float lasso = ramp(3.5f, 4.0f, b) - ramp(7.5f, 8.0f, b);
  const float gallop = onBeat(t.b * 2.0f);
  p.y = 41.0f - 4.0f * gallop;
  p.yaw = 0.30f;
  p.lean = 0.06f;
  const float a = kTau * t.b;
  const V3 reinR{1.5f, -11.0f - 4.0f * gallop, 17.0f}, reinL{-1.0f, -7.0f - 4.0f * gallop, 18.0f};
  p.hand[R] = lerp(reinR, V3{20.0f + 8.0f * cosf(a), 22.0f + 5.0f * sinf(a), 5.0f * sinf(a)}, lasso);
  p.hand[L] = lerp(reinL, V3{-9.0f, -17.0f - 3.0f * gallop, 14.0f}, lasso);
  p.elbowOut[L] = p.elbowOut[R] = 1.4f;
  for (int i = 0; i < 2; i++) {
    const float w = sat(sinf(kPi * (t.b + (i ? 0.0f : 1.0f))));
    p.foot[i] = {sign(i) * 11.0f, 11.0f * w, 0.0f};
    p.toeDown[i] = 0.5f * w;
    p.kneeOut[i] = 1.2f;
  }
  p.x = 3.0f * sinf(kPi * t.b + kPi);
  p.nod = 0.12f * gallop;
}

void airGuitar(Pose& p, const Beat& t) {
  const float d = onBeat(t.b);
  p.guitar = 1.0f;
  p.y = 41.0f - 5.0f * d;
  p.lean = lerp(-0.16f, 0.10f, d);
  p.nod = lerp(-0.18f, 0.55f, pow2(d)) * t.amp;
  p.roll = 0.05f * sway(t.b * 0.5f);
  p.yaw = -0.25f;
  p.hand[R] = {9.0f, -19.0f + 6.0f * cosf(kTau * t.b * 2.0f), 14.0f};
  p.elbowOut[R] = 1.4f;
  p.elbowUp[R] = 0.2f;
  p.hand[L] = steps(t.b, 2.0f, 0.25f, {{-25, 3, 12}, {-20, -2, 13}, {-23, 1, 12}, {-17, -5, 14}}, 0.02f);
  p.elbowOut[L] = 0.6f;
  p.elbowUp[L] = -1.0f;
  p.foot[L] = {-14.0f, 0.0f, 0.0f};
  p.foot[R] = {14.0f, 5.0f * sat(sinf(kPi * t.b)) * (odd(t.b * 0.5f) ? 1.0f : 0.0f), 0.0f};
  p.kneeOut[L] = p.kneeOut[R] = 1.0f;
  p.mouth = 0.4f + 0.5f * d;
  p.eyes = 1.0f - 0.8f * d;
}

// ------------------------------------------------------------------------------------ hat and specials

void hatTip(Pose& p, const Beat& t) {
  const float b = t.b;
  const float reach = ramp(0.2f, 0.9f, b) - ramp(3.2f, 3.8f, b);
  const float off = ramp(1.0f, 1.6f, b) - ramp(2.5f, 3.1f, b);
  p.y = 45.0f - 2.0f * onBeat(b);
  p.handHat[R] = reach * (1.0f - off);
  p.hatHand[R] = off > 0.0f ? 1.0f : 0.0f;
  p.hand[R] = lerp(V3{13.0f, -20.0f, 6.0f}, V3{23.0f, 25.0f, 8.0f}, off > 0.0f ? 1.0f : reach);
  if (off > 0.0f) {
    p.hatHand[R] = smooth(off * 4.0f);
    p.handHat[R] = 1.0f - smooth(off * 4.0f);
  }
  p.lean = 0.34f * off;
  p.nod = 0.20f * off;
  p.hatRot = 0.45f * off;
  akimbo(p, L);
  p.foot[L] = {-8.0f, 0.0f, 0.0f};
  p.foot[R] = {10.0f, 0.0f, 0.0f};
  p.toeDown[R] = 0.0f - 0.4f * off;
}

void hatToss(Pose& p, const Beat& t) {
  const float b = t.b;
  const float reach = ramp(0.1f, 0.7f, b);
  const float dip = ramp(0.7f, 1.2f, b) - ramp(1.3f, 1.55f, b);
  const float fly = sat((b - 1.5f) / 1.5f);  // caught exactly on beat 3
  const float land = ramp(2.88f, 3.05f, b) * expf(-5.0f * most(0.0f, b - 3.05f));
  p.y = 45.5f - 8.0f * dip - 7.0f * land - 4.0f * (ramp(1.6f, 2.2f, b) - ramp(2.6f, 3.0f, b));
  p.foot[L] = {-9.0f, 0.0f, 0.0f};
  p.foot[R] = {9.0f, 0.0f, 0.0f};
  if (b < 1.5f) {
    const float take = ramp(0.7f, 0.85f, b);
    p.handHat[R] = reach * (1.0f - take);
    p.hatHand[R] = take;
    p.hand[R] = lerp(V3{21.0f, 6.0f - 14.0f * dip, 9.0f}, V3{17.0f, 27.0f, 5.0f}, ramp(1.25f, 1.5f, b));
    if (reach < 1.0f) p.hand[R] = lerp(V3{13.0f, -26.0f, 5.0f}, p.hand[R], reach);
  } else {
    p.hatFly = fly;
    p.hatArc = 13.0f;
    p.hatRot = fly < 1.0f ? -kTau * 2.0f * fly : 0.0f;
    const float open = ramp(2.6f, 3.0f, b);
    p.hand[R] = lerp(V3{17.0f, 27.0f, 5.0f}, V3{29.0f, 6.0f, 6.0f}, ramp(1.6f, 2.4f, b));
    p.hand[R] = lerp(p.hand[R], V3{27.0f, 18.0f, 6.0f}, open);
    p.nod = -0.38f * (ramp(1.4f, 1.8f, b) - ramp(2.5f, 3.0f, b));
  }
  p.hand[L] = lerp(V3{-13.0f, -24.0f, 6.0f}, V3{-27.0f, 18.0f, 6.0f}, ramp(2.6f, 3.0f, b));
  p.mouth = ramp(2.8f, 3.0f, b);
}

void spin(Pose& p, const Beat& t) {
  const float b = t.b;
  const float wind = ramp(0.0f, 0.6f, b) - ramp(0.7f, 1.0f, b);
  const float k = sat((b - 0.7f) / 2.2f);
  const float in = sat(sinf(kPi * k) * 1.8f);
  const float end = ramp(2.65f, 3.0f, b);
  p.y = 45.0f - 6.0f * wind + 1.5f * in - 3.0f * end;
  p.yaw = -0.5f * wind + kTau * 3.0f * smooth(k);
  p.twist = -0.6f * wind;
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    const V3 open{s * 30.0f, 0.0f, 6.0f};
    p.hand[i] = lerp(lerp(V3{s * 14.0f, -20.0f, 6.0f}, open, wind), V3{s * 5.0f, -3.0f, 11.0f}, in);
    p.elbowOut[i] = 1.2f;
  }
  p.hand[R] = lerp(p.hand[R], V3{15.0f, 28.0f, 4.0f}, end);
  p.hand[L] = lerp(p.hand[L], V3{-24.0f, -14.0f, 5.0f}, end);
  p.foot[L] = lerp(V3{-7.0f, 0.0f, 0.0f}, V3{0.0f, 0.0f, 0.0f}, in);
  p.foot[R] = lerp(V3{8.0f, 0.0f, 0.0f}, V3{3.0f, 19.0f, 2.0f}, in);
  p.foot[L] = lerp(p.foot[L], V3{-9.0f, 0.0f, 0.0f}, end);
  p.foot[R] = lerp(p.foot[R], V3{14.0f, 0.0f, 0.0f}, end);
  p.toeDown[L] = 0.8f * in;
  p.toeDown[R] = 0.6f * in + 0.6f * end;
  p.kneeOut[R] = lerp(0.7f, 1.5f, in);
  p.roll = 0.10f * end;
  p.mouth = 0.6f * end;
}

void cartwheel(Pose& p, const Beat& t) {
  const float b = t.b;
  const float k = sat((b - 0.8f) / 2.0f);
  const float roll = smooth(k);
  const float wheel = ramp(0.7f, 1.0f, b) - ramp(2.75f, 3.1f, b);
  const float ready = ramp(0.0f, 0.6f, b) * (1.0f - ramp(2.9f, 3.6f, b));
  p.x = lerp(-34.0f, 34.0f, smooth((b - 0.3f) / 2.9f));
  // the hat goes its own way and is caught on the other side
  p.hatFly = sat((b - 0.95f) / 2.2f);
  if (p.hatFly >= 1.0f) p.hatFly = 0.0f;
  p.hatArc = 12.0f;
  p.hatLand = 34.0f;
  p.hatRot = kTau * p.hatFly;
  p.y = 45.0f - 7.0f * (ramp(0.4f, 0.8f, b) - ramp(0.9f, 1.2f, b)) - 6.0f * (ramp(2.7f, 3.0f, b) - ramp(3.1f, 3.7f, b));
  p.roll = kTau * roll;
  p.feetBody = wheel;
  p.ground = wheel;
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    p.hand[i] = lerp(V3{s * 13.0f, -22.0f, 6.0f}, V3{s * 15.0f, 27.0f, 3.0f}, ready);
    p.elbowOut[i] = 1.0f;
    const V3 onFloor{p.x + s * 9.0f, 0.0f, 0.0f};
    const V3 spoke{s * 21.0f, -40.0f, 0.0f};
    p.foot[i] = lerp(onFloor, spoke, wheel);
    p.toeDown[i] = 0.9f * wheel;
    p.kneeOut[i] = 0.7f;
  }
  p.mouth = 0.7f;
}

void backflip(Pose& p, const Beat& t) {
  const float b = t.b;
  const float crouch = ramp(0.2f, 0.9f, b) - ramp(0.95f, 1.15f, b);
  const float k = sat((b - 1.05f) / 1.75f);
  const float air = 4.0f * k * (1.0f - k);
  const float tuck = sat(air * 1.4f);
  const float land = ramp(2.72f, 2.9f, b) * expf(-4.0f * most(0.0f, b - 2.9f));
  p.yaw = 1.15f - 0.95f * ramp(2.4f, 3.0f, b);
  p.y = 45.0f - 15.0f * crouch - 14.0f * land;
  p.lean = 0.45f * crouch - kTau * smooth(k) + 0.35f * land;
  p.ground = ramp(0.95f, 1.12f, b) - ramp(2.72f, 2.86f, b);
  p.air = 34.0f * air;
  p.feetBody = p.ground;
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    const V3 stand{(i ? 3.0f : -3.0f), 0.0f, i ? -4.0f : 4.0f};
    const V3 straight{s * 4.0f, -43.0f, 0.0f};
    const V3 tucked{s * 4.0f, -13.0f, 15.0f};
    p.foot[i] = lerp(stand, lerp(straight, tucked, tuck), p.ground);
    p.toeOut[i] = 0.2f;
    p.kneeOut[i] = 0.2f;
    p.toeDown[i] = 0.5f * tuck;
    // the arms swing back, then all the way round over the front, then hold the knees
    const float a = -1.33f - 1.0f * ramp(0.2f, 0.9f, b) + 3.6f * ramp(0.92f, 1.3f, b);
    const V3 hold{s * 7.0f, -17.0f, 16.0f};
    V3 h{s * 10.0f, 27.0f * sinf(a), 27.0f * cosf(a)};
    h = lerp(h, hold, tuck);
    p.hand[i] = lerp(h, V3{s * 26.0f, 21.0f, 4.0f}, ramp(2.6f, 3.0f, b));
  }
  // the hat stays up in the air until its owner has come round
  const float fly = sat((b - 1.15f) / 1.85f);
  p.hatFly = fly < 1.0f ? fly : 0.0f;
  p.hatArc = 18.0f;
  p.hatRot = -kTau * p.hatFly;
  p.mouth = 0.8f;
}

void headSpin(Pose& p, const Beat& t) {
  // hands down, kick up, whirl on the hat, back on the feet: eight beats
  const float b = t.b;
  const float down = ramp(0.0f, 0.9f, b) - ramp(7.0f, 7.8f, b);
  const float over = ramp(0.7f, 1.6f, b) - ramp(6.4f, 7.3f, b);
  const float whirl = b < 1.4f ? 0.0f : (b > 6.6f ? 1.0f : (b - 1.4f) / 5.2f);
  p.y = lerp(45.0f, 24.0f, down);
  p.yaw = 1.0f * down * (1.0f - over) + kTau * 5.0f * smooth(whirl);
  p.lean = lerp(0.9f * down, kPi, over);
  p.nod = -0.5f * down * (1.0f - over);
  p.ground = over;
  p.feetBody = over;
  p.kneeUp = 0.0f;
  const float spread = 0.5f + 0.5f * cosf(kTau * whirl * 2.0f);
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    const V3 stand{s * 9.0f, 0.0f, i ? -3.0f : 3.0f};
    const V3 up{s * lerp(27.0f, 33.0f, spread), lerp(-34.0f, -22.0f, spread), s * 4.0f};
    p.foot[i] = lerp(stand, up, over);
    p.toeDown[i] = 0.8f * over;
    p.kneeOut[i] = 0.8f;
    const V3 prop{s * 15.0f, 16.0f, 12.0f};
    const V3 wide{s * 26.0f, 5.0f, 6.0f};
    p.hand[i] = lerp(V3{s * 12.0f, 4.0f, 22.0f}, lerp(prop, wide, smooth(sinf(kPi * sat(whirl)) * 1.4f)), over);
    p.elbowOut[i] = 1.2f;
  }
  p.mouth = 0.4f;
}

void splits(Pose& p, const Beat& t) {
  // jump, land in the splits, slide up again
  const float b = t.b;
  const float crouch = ramp(0.2f, 0.8f, b) - ramp(0.9f, 1.1f, b);
  const float k = sat((b - 1.0f) / 1.0f);
  const float air = 4.0f * k * (1.0f - k);
  const float wide = ramp(1.2f, 2.0f, b) - ramp(2.9f, 3.7f, b);
  const float flat = ramp(1.6f, 2.0f, b) - ramp(2.9f, 3.7f, b);
  p.y = lerp(45.0f - 12.0f * crouch, 6.5f, flat) + 20.0f * air * (1.0f - flat * 0.4f);
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    p.foot[i] = {s * lerp(8.0f, 43.0f, wide), 18.0f * air * (1.0f - 0.5f * wide), 0.0f};
    p.toeDown[i] = 0.8f * air - 0.5f * flat;
    p.toeOut[i] = 1.3f;
    p.kneeOut[i] = 0.6f;
    p.hand[i] = lerp(V3{s * 13.0f, -20.0f, 8.0f}, V3{s * 24.0f, 22.0f, 5.0f}, ramp(0.9f, 1.3f, b) - 0.0f);
  }
  p.mouth = 0.9f * ramp(1.0f, 1.4f, b);
}

void dab(Pose& p, const Beat& t) {
  const float hit = steps(t.b, 2.0f, 0.35f, {1.0f, -1.0f}, 0.06f);
  const float r = sat(hit), l = sat(-hit);
  const float in = fabsf(hit);
  p.y = 44.0f - 5.0f * in + 1.5f * onBeat(t.b);
  p.x = -3.0f * hit;
  p.roll = 0.14f * hit;
  p.side = 0.12f * hit;
  p.nod = 0.50f * in;
  p.tilt = 0.30f * hit;
  p.turn = 0.25f * hit;
  const V3 rest{13.0f, -18.0f, 8.0f};
  p.hand[R] = lerp(lerp(rest, V3{33.0f, 17.0f, 3.0f}, r), V3{-13.0f, 17.0f, 15.0f}, l);
  p.hand[L] = lerp(lerp(V3{-rest.x, rest.y, rest.z}, V3{13.0f, 17.0f, 15.0f}, r), V3{-33.0f, 17.0f, 3.0f}, l);
  const float round = 10.0f * onTheWay(t.b, 2.0f, 0.35f);
  p.hand[R].z += round;
  p.hand[L].z += round;
  p.elbowOut[R] = 1.0f;
  p.elbowUp[L] = lerp(-0.3f, 0.5f, r);
  p.elbowUp[R] = lerp(-0.3f, 0.5f, l);
  p.foot[L] = {-11.0f, 0.0f, 0.0f};
  p.foot[R] = {11.0f, 0.0f, 0.0f};
}

// ---------------------------------------------------------------------------------------------- idle

void wait(Pose& p, const Beat& t) {
  const float s = t.sec;
  p.y = 45.3f + 0.5f * sinf(s * 1.9f);
  p.x = 1.5f * sinf(s * 0.5f);
  p.roll = 0.03f * sinf(s * 0.5f);
  p.turn = 0.7f * (ramp(2.0f, 2.4f, fmodf(s, 9.0f)) - ramp(3.8f, 4.2f, fmodf(s, 9.0f)) - ramp(4.6f, 5.0f, fmodf(s, 9.0f)) + ramp(6.4f, 6.8f, fmodf(s, 9.0f)));
  const float blink = fmodf(s, 3.7f);
  p.eyes = blink < 0.16f ? 0.0f : 1.0f;
  p.hand[L] = {-12.0f, -26.0f + 0.4f * sinf(s * 1.9f), 4.0f};
  p.hand[R] = {12.0f, -26.0f + 0.4f * sinf(s * 1.9f), 4.0f};
  p.foot[R].x = 8.0f;
  p.foot[L].x = -7.0f;
}

void tapFoot(Pose& p, const Beat& t) {
  wait(p, t);
  p.turn = 0.25f * sinf(t.sec * 0.7f);
  akimbo(p, L);
  p.hand[R] = {-8.0f, -7.0f, 12.0f};
  p.hand[L] = {8.0f, -5.0f, 13.0f};
  p.elbowOut[L] = p.elbowOut[R] = 1.5f;
  p.elbowUp[L] = p.elbowUp[R] = 0.0f;
  p.foot[R] = {10.0f, 0.0f, 0.0f};
  p.toeDown[R] = -0.55f * sat(sinf(t.sec * 9.0f));
  p.tilt = 0.08f;
}

void fixHat(Pose& p, const Beat& t) {
  wait(p, t);
  const float s = fmodf(t.sec, 6.0f);
  const float up = ramp(0.8f, 1.6f, s) - ramp(3.6f, 4.4f, s);
  p.turn = 0.0f;
  p.handHat[R] = up;
  p.hatRot = 0.12f * sinf(s * 6.0f) * up;
  p.tilt = -0.10f * up;
  p.nod = 0.10f * up;
}

void sleepy(Pose& p, const Beat& t) {
  // sits on the floor with drawn-up knees, the hat slides over the eyes
  const float breath = sinf(t.sec * 1.3f);
  const float doze = pow2(sat(sinf(t.sec * 0.23f)));  // the head sinks slowly and comes up again
  p.x = -7.0f;
  p.y = 6.0f;
  p.yaw = 1.10f;
  p.lean = -0.10f;
  p.bend = 0.50f + 0.05f * breath;
  p.nod = 0.10f + 0.22f * doze + 0.04f * breath;
  p.eyes = 0.0f;
  p.sleep = 1.0f;
  for (int i = 0; i < 2; i++) {
    const float s = sign(i);
    p.foot[i] = {i ? 9.0f : 13.0f, 0.0f, i ? -4.0f : 4.0f};
    p.kneeOut[i] = 0.10f;
    p.toeOut[i] = 0.15f;
    p.hand[i] = {s * 4.0f, -11.0f + 0.6f * breath, 17.0f};
    p.elbowOut[i] = 0.4f;
  }
}

}  // namespace

const Move kMoves[] = {
    // name          function     beats low high weight flags
    {"groove",       groove,       4,   0,  60, 3, 0},
    {"two step",     twoStep,      4,  10,  80, 3, kMirror},
    {"hip sway",     hipSway,      4,   0,  50, 2, kMirror},
    {"snaps",        snaps,        4,   0,  55, 3, kMirror},
    {"arm wave",     armWave,      4,   5,  65, 2, kMirror},
    {"disco point",  discoPoint,   4,  25, 100, 3, kMirror},
    {"floss",        floss,        4,  30, 100, 2, kMirror},
    {"robot",        robot,        8,  15,  80, 2, kMirror},
    {"twist",        twist,        8,  25,  90, 2, kMirror},
    {"moonwalk",     moonwalk,    16,  10,  85, 2, kMirror | kFree | kNoCrew},
    {"egyptian",     egyptian,     8,  15,  80, 2, kMirror},
    {"sprinkler",    sprinkler,    4,  30,  90, 1, kMirror},
    {"chicken",      chicken,      8,  30,  90, 1, 0},
    {"letters",      letters,      8,  25,  95, 2, 0},
    {"swim",         swim,         8,  20,  85, 1, kMirror},
    {"raise roof",   raiseRoof,    4,  40, 100, 2, 0},
    {"claws",        claws,        8,  20,  85, 1, kMirror},
    {"poses",        poses,        8,  20,  90, 2, kMirror},
    {"swing",        swing,        4,  10,  75, 2, kMirror},
    {"jump",         jump,         4,  70, 100, 3, 0},
    {"running man",  runningMan,   4,  50, 100, 3, kMirror},
    {"charleston",   charleston,   4,  35, 100, 2, kMirror},
    {"high kicks",   highKicks,    4,  55, 100, 2, kMirror},
    {"squat kicks",  squatKicks,   4,  65, 100, 2, 0},
    {"horse ride",   horseRide,    8,  50, 100, 2, kMirror},
    {"air guitar",   airGuitar,    8,  60, 100, 2, kMirror},
    {"dab",          dab,          4,  40, 100, 1, kMirror},
    {"hat tip",      hatTip,       4,   0,  70, 1, kSpecial | kMirror},
    {"hat toss",     hatToss,      4,  10, 100, 2, kSpecial | kMirror},
    {"spin",         spin,         4,  20, 100, 2, kSpecial | kMirror},
    {"cartwheel",    cartwheel,    4,  50, 100, 2, kSpecial | kMirror | kNoCrew},
    {"backflip",     backflip,     4,  60, 100, 2, kSpecial | kMirror},
    {"head spin",    headSpin,     8,  60, 100, 2, kSpecial | kMirror | kNoCrew},
    {"splits",       splits,       4,  60, 100, 2, kSpecial},
    {"wait",         wait,         8,   0,   0, 1, kIdle},
    {"tap foot",     tapFoot,      8,   0,   0, 1, kIdle},
    {"fix hat",      fixHat,       8,   0,   0, 1, kIdle},
    {"sleep",        sleepy,       8,   0,   0, 1, kIdle},
};
const int kMoveCount = sizeof(kMoves) / sizeof(kMoves[0]);

int findMove(const char* name) {
  for (int i = 0; i < kMoveCount; i++) {
    if (strcmp(kMoves[i].name, name) == 0) return i;
  }
  return -1;
}

}  // namespace stickman
