// Checks that nobody dislocates a joint: every move has to be smooth, has to repeat without a jerk, and
// changes between moves have to be smooth as well. Wishes have to come true.
//   test_motion          all checks, exit code 1 if one fails
//   test_motion <move>   prints where a move jumps
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "../src/stickman/choreographer.h"
#include "../src/stickman/dancer.h"

using namespace stickman;

namespace {

constexpr float kStep = 0.002f;    ///< beats between two looks
constexpr float kJump = 1.6f;      ///< percent of the body height a joint may move in that time (400 per second at 120 BPM)
int failed = 0;

struct Joints {
  V3 at[12];
  static const char* name(int i) {
    static const char* n[] = {"pelvis", "neck", "head", "left elbow", "right elbow", "left hand", "right hand",
                              "left knee", "right knee", "left foot", "right foot", "hat"};
    return n[i];
  }
};

Joints joints(const Skeleton& s) {
  return {{s.spine[0], s.spine[3], s.head, s.elbow[0], s.elbow[1], s.hand[0], s.hand[1], s.knee[0], s.knee[1], s.ankle[0], s.ankle[1], s.hatSeat}};
}
Joints joints(const Pose& p) {
  Skeleton s;
  solve(p, s, 20.0f);
  return joints(s);
}

/// Largest way of a joint between two pictures; what: its number.
float farthest(const Joints& a, const Joints& b, int& what) {
  float far = 0.0f;
  for (int i = 0; i < 12; i++) {
    const V3 d = b.at[i] - a.at[i];
    // depth is hardly seen
    float way = sqrtf(d.x * d.x + d.y * d.y + 0.05f * d.z * d.z);
    if (i == 3 || i == 4) way *= 0.5f;  // an elbow may swing round when the hand passes the shoulder
    if (way > far) {
      far = way;
      what = i;
    }
  }
  return far;
}

bool finite(const Pose& p) {
  const float* f = reinterpret_cast<const float*>(&p);
  for (int i = 0; i < kPoseFloats; i++) {
    if (!(fabsf(f[i]) < 1e4f)) return false;
  }
  return true;
}

Pose at(const Move& m, float b, float amp) {
  Beat t;
  t.b = b;
  t.amp = amp;
  t.sec = b * 0.5f;
  Pose p;
  m.fn(p, t);
  return p;
}

void check(const Move& m, bool talk) {
  float worst = 0.0f, where = 0.0f;
  int joint = 0;
  bool sane = true;
  for (float amp : {0.65f, 1.0f, 1.15f}) {
    const float from = -1.0f, to = (m.flags & (kSpecial | kIdle)) ? m.beats + 1.0f : m.beats * 2.0f + 1.0f;
    Joints last = joints(at(m, from, amp));
    for (float b = from + kStep; b < to; b += kStep) {
      const Pose p = at(m, b, amp);
      if (!finite(p)) sane = false;
      const Joints now = joints(p);
      int what = 0;
      const float far = farthest(last, now, what);
      if (talk && far > kJump) printf("    beat %6.3f  %-12s %.1f\n", double(b), Joints::name(what), double(far));
      if (far > worst) {
        worst = far;
        where = b;
        joint = what;
      }
      last = now;
    }
  }
  // the end of a round has to fit its beginning
  float seam = 0.0f;
  int seamJoint = 0;
  if (!(m.flags & (kSpecial | kIdle))) {
    for (float b = -1.0f; b < m.beats; b += 0.13f) {
      int what = 0;
      const float far = farthest(joints(at(m, b, 1.0f)), joints(at(m, b + m.beats, 1.0f)), what);
      if (far > seam) {
        seam = far;
        seamJoint = what;
      }
    }
  }
  const bool ok = sane && worst < kJump && seam < 0.5f;
  if (!ok) failed++;
  printf("%-14s fastest %5.2f (%s at beat %.2f)  seam %5.2f%s%s  %s%s\n", m.name, double(worst), Joints::name(joint), double(where), double(seam),
         seam >= 0.5f ? " " : "", seam >= 0.5f ? Joints::name(seamJoint) : "", ok ? "ok" : "FAILED", sane ? "" : " not a number");
}

/// Dances for minutes with changing music and looks for jerks at the changes.
void party(bool talk) {
  float worst = 0.0f;
  int joint = 0, jerks = 0;
  const char* move = "";
  float when = 0.0f;
  for (uint32_t seed = 1; seed <= 12; seed++) {
    Choreographer c;
    c.reset(seed);
    Music m;
    m.playing = true;
    Dancer d;
    d.step(c.pose(), Camera(), 0.0f, 0.5f);
    Joints last = joints(d.skeleton());
    const float dt = 0.002f;  // seconds
    const char* before = "";
    const char* now_ = "";
    float quiet = -1.0f;
    const float hz = 1.4f + 0.1f * seed;
    for (float t = 0.0f; t < 240.0f; t += dt) {
      m.beat += hz * dt;
      m.energy = 0.5f + 0.5f * sinf(t * 0.05f + seed);
      m.playing = !(t > 100.0f && t < 112.0f);
      m.drop = fabsf(t - 150.0f) < dt * 0.6f;
      if (seed == 5 && t > 60.0f && t < 60.0f + dt) m.beat -= 4096.0f;
      m.one = seed == 7 && t > 80.0f ? 3 : 0;
      c.step(m, 0.7f, dt);
      d.step(c.pose(), Camera(), dt, m.energy);
      const Joints now = joints(d.skeleton());
      int what = 0;
      const float far = farthest(last, now, what);
      if (c.current().name != now_) {
        before = now_;
        now_ = c.current().name;
      }
      if (far > 2.4f) {
        jerks++;
        if (talk && t > quiet) printf("    %-11s %5.1f  %s -> %s, seed %u, %.2f s\n", Joints::name(what), double(far), before, now_, unsigned(seed), double(t));
        quiet = t + 0.3f;
      }
      if (far > worst) {
        worst = far;
        joint = what;
        move = c.current().name;
        when = t;
      }
      last = now;
    }
  }
  const bool ok = jerks == 0;
  if (!ok) failed++;
  printf("%-14s fastest %5.2f (%s, %s, %.2f s)  jerks %d  %s\n", "48 min party", double(worst), Joints::name(joint), move, double(when), jerks, ok ? "ok" : "FAILED");
}

/// A move somebody asked for has to last as long as asked for, whatever the music does.
void wishes() {
  for (const char* name : {"air guitar", "backflip", "sleep"}) {
    for (int silent = 0; silent < 2; silent++) {
      const int move = findMove(name);
      Choreographer c;
      c.reset(3);
      Music m;
      m.playing = !silent;
      m.energy = 0.9f;
      float from = -1.0f, to = -1.0f;
      for (int i = 0; m.beat < 60.0f; i++) {
        m.beat += 1.0f / 30.0f;
        m.drop = !silent && i % 100 == 0;
        if (i == 400) c.request(move, 16);
        c.step(m, 0.7f, 1.0f / 60.0f);
        if (i < 400 || &c.current() != &kMoves[move] || (to >= 0.0f && m.beat > to + 0.1f)) continue;
        if (from < 0.0f) from = m.beat;
        to = m.beat;
      }
      const float beats = to - from;
      const bool ok = beats > 14.0f && (beats < 22.0f || (silent && kMoves[move].flags & kIdle));
      if (!ok) failed++;
      printf("%-14s asked for 16 beats %s: %.1f  %s\n", name, silent ? "in silence" : "with drops", double(beats), ok ? "ok" : "FAILED");
    }
  }
}

}  // namespace

int main(int argc, char** argv) {
  for (int i = 0; i < kMoveCount; i++) {
    if (argc > 1 && strcmp(argv[1], kMoves[i].name)) continue;
    check(kMoves[i], argc > 1);
  }
  if (argc < 2 || !strcmp(argv[1], "party")) party(argc > 1);
  if (argc < 2) wishes();
  if (failed) printf("%d failed\n", failed);
  return failed ? 1 : 0;
}
