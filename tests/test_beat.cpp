// Plays invented songs to the beat tracker and checks how well it keeps time.
//   test_beat           all songs, one line each, exit code 1 if one of them fails
//   test_beat <name> [i]  one song (or its variation i) in detail
//   test_beat --sweep n every song in n variations: other tempo, melody, loudness
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#include "../src/stickman/beat_tracker.h"
#include "music_box.h"

using namespace stickman;
using studio::Song;

namespace {

struct Case {
  Song song;
  float also = 0.0f;   ///< another tempo that is fine, relative to bpm (0.5 = half time)
  float least = 0.90f; ///< share of the time after the first seconds that must be right
};

std::vector<Case> songs() {
  std::vector<Case> c;
  const auto add = [&](const char* name, float bpm, const char* k, const char* s, const char* h, const char* b) -> Case& {
    Case x;
    x.song.name = name;
    x.song.bpm = bpm;
    x.song.kick = k;
    x.song.snare = s;
    x.song.hat = h;
    x.song.bass = b;
    x.song.seed = uint32_t(c.size() + 1);
    c.push_back(x);
    return c.back();
  };
  add("house", 126, "x...x...x...x...", "....x.......x...", "..x...x...x...x.", "..x...x...x...x.");
  add("techno", 138, "x...x...x...x...", "", "..x...x...x...x.", "..xx..xx..xx..xx");
  add("disco", 118, "x...x...x...x...", "....x.......x...", "o.x.o.x.o.x.o.x.", "x.x.x.x.x.x.x.x.").song.lead = 0.8f;
  add("pop", 104, "x.....x.x.......", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.....x.x.....x.").song.lead = 1.0f;
  add("rock", 132, "x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.x.").song.human = 0.010f;
  Case& slow = add("slow rock", 82, "x.....x.x.......", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.....x.x.......");
  slow.song.lead = 0.8f;
  slow.also = 2.0f;
  add("funk", 106, "x..x..x...x..x..", "....x..o.o..x..o", "xoxoxoxoxoxoxoxo", "x..x..x...xx....").song.swing = 0.08f;
  Case& hip = add("hip hop", 90, "x..x......x.....", "....x.......x...", "x.x.x.x.x.x.x.x.", "x..x......x.....");
  hip.song.swing = 0.16f;
  add("reggaeton", 96, "x...x...x...x...", "...x..x....x..x.", "x.x.x.x.x.x.x.x.", "x..x..x.x..x..x.");
  add("drum and bass", 174, "x.........x.....", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.....x...x.....").also = 0.5f;
  add("trap", 140, "x......x..x.....", "........x.......", "x.xxx.x.x.x.xxx.", "x......x..x.....").also = 0.5f;
  Case& ballad = add("ballad", 72, "x.........x.....", "........o.......", "o...o...o...o...", "x.......x.......");
  ballad.song.pad = 1.0f;
  ballad.song.lead = 1.0f;
  ballad.also = 2.0f;
  ballad.least = 0.6f;
  Case& waltz = add("waltz", 150, "x...........", "....o...o...", "x...x...x...", "x...........");
  waltz.song.steps = 12;
  waltz.song.lead = 0.6f;
  waltz.least = 0.7f;
  Case& brk = add("house with a break", 124, "x...x...x...x...", "....x.......x...", "..x...x...x...x.", "..x...x...x...x.");
  brk.song.breakFrom = 22.0f;
  brk.song.breakTo = 34.0f;
  brk.song.seconds = 50.0f;
  brk.song.pad = 0.8f;
  Case& faint = add("faint house", 126, "x...x...x...x...", "....x.......x...", "..x...x...x...x.", "..x...x...x...x.");
  faint.song.level = 0.012f;
  faint.song.hiss = 0.0009f;
  Case& tinny = add("tinny radio", 120, "x...x...x...x...", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.x.");
  tinny.song.highpass = 450.0f;
  tinny.song.room = 0.6f;
  Case& drift = add("live band", 112, "x.....x.x.......", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.....x.x.....x.");
  drift.song.drift = 0.05f;
  drift.song.human = 0.014f;
  drift.song.lead = 0.8f;
  Case& loud = add("loud party", 128, "x...x...x...x...", "....x.......x...", "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx");
  loud.song.level = 1.5f;
  Case& shuffle = add("shuffle", 120, "x...x...x...x...", "....x.......x...", "x..xx..xx..xx..x", "x..xx..xx..xx..x");
  shuffle.song.swing = 0.10f;
  add("synth pop", 118, "x...x...x...x...", "....x.......x...", "", "x.x.x.x.x.x.x.x.").song.pad = 1.0f;
  add("four on the floor, singer in front", 122, "x...x...x...x...", "....x.......x...", "..x...x...x...x.", "x...x...x...x...").song.lead = 2.0f;
  return c;
}

/// Seconds -> the clock of the panel. It starts late, so the test sees it wrap around, too.
inline uint32_t ms(float seconds) { return 0xFFFFFFFFu - 20000u + uint32_t(seconds * 1000.0f); }

struct Result {
  float lock = -1.0f;   ///< seconds of music until it is right
  float good = 0.0f;    ///< share of the time after 10 s of music
  float late = 0.0f;    ///< mean error, ms, > 0: the clock is behind
  float jitter = 0.0f;  ///< deviation, ms
  float bpm = 0.0f;
  float energy = 0.0f;
  float mood[4] = {};
  float one = 0.0f;     ///< share of the time in which beat one is right (or beat three)
};

Result run(const Case& c, bool talk) {
  const studio::Take take = studio::play(c.song);
  studio::Listener ear;
  const std::vector<studio::Spectrum> heard = ear.hear(take.samples);
  BeatTracker tr;
  tr.setLead(0.0f);
  Result r;
  size_t i = 0, b = 0;
  float right = 0.0f, all = 0.0f, sum = 0.0f, square = 0.0f, since = -1.0f, report = 0.0f;
  int n = 0, ones = 0;
  const float end = c.song.seconds - 1.0f;
  for (float now = 0.0f; now < end; now += 0.0157f) {
    while (i < heard.size() && heard[i].time <= now) {
      tr.feed(heard[i].bands, heard[i].volume, ms(heard[i].time));
      i++;
    }
    tr.tick(ms(now));
    while (b + 1 < take.beats.size() && take.beats[b + 1] <= now) b++;
    if (now < take.beats[0] || b + 1 >= take.beats.size()) continue;
    const float len = take.beats[b + 1] - take.beats[b];
    const float truth = float(b) + (now - take.beats[b]) / len;
    const float hz = 1.0f / len;
    const Music& m = tr.music();
    const float ratio = tr.bpm() / 60.0f / hz;
    float err = 9.0f;  // in beats of the song
    const auto check = [&](float k) {
      if (fabsf(ratio / k - 1.0f) > 0.04f) return;
      const float e = m.beat / k - truth;
      const float step = k > 1.0f ? 1.0f / k : 1.0f;
      err = e / step - floorf(e / step + 0.5f);
      err *= step;
    };
    check(1.0f);
    if (c.also > 0.0f) check(c.also);
    const bool ok = fabsf(err) < 0.13f;
    const float music = now - c.song.start;
    if (ok) {
      if (since < 0.0f) since = music;
      if (r.lock < 0.0f && music - since > 3.0f) r.lock = since;
    } else {
      since = -1.0f;
    }
    if (music > 10.0f) {
      all += 1.0f;
      if (ok) {
        right += 1.0f;
        const float ms = -err * len * 1000.0f;
        sum += ms;
        square += ms * ms;
        const int bar = int(floorf(m.beat + 0.5f)) - m.one - int(floorf(truth + 0.5f));
        if (bar % 2 == 0) ones++;
        n++;
      }
    }
    if (talk && now >= report) {
      printf("%6.1f s  %6.1f bpm  sure %.2f %s  error %+.2f  energy %.2f  level %.2f  kick %.2f %s\n", double(now), double(m.bpm),
             double(tr.confidence()), tr.locked() ? "lock" : "    ", double(err), double(m.energy), double(m.level), double(m.kick),
             m.drop ? "DROP" : "");
      report += 1.0f;
    }
    if (m.drop && talk) printf("        drop at %.1f s\n", double(now));
    r.bpm = m.bpm;
    r.energy = m.energy;
    for (int k = 0; k < 4; k++) r.mood[k] = tr.mood()[k];
  }
  r.good = all > 0.0f ? right / all : 0.0f;
  if (n) {
    r.late = sum / n;
    r.one = float(ones) / n;
    r.jitter = sqrtf(fmaxf(0.0f, square / n - r.late * r.late));
  }
  return r;
}

}  // namespace

/// The same song played differently.
Case vary(Case c, int i) {
  studio::Noise r;
  r.s = 977u * uint32_t(i + 1) + c.song.seed * 31u;
  for (int k = 0; k < 8; k++) r();
  c.song.bpm *= 1.0f + 0.13f * r();
  c.song.seed = c.song.seed * 100u + uint32_t(i);
  c.song.level *= powf(2.0f, 1.5f * r());
  c.song.lead *= 0.4f + 1.4f * r.unit();
  c.song.pad *= 0.4f + 1.4f * r.unit();
  c.song.room = 0.1f + 0.6f * r.unit();
  c.song.highpass = 60.0f + 200.0f * r.unit();
  c.song.start = 0.5f + r.unit();
  // tempos close to the ends of the range may be danced twice or half as fast
  if (c.song.bpm > 140.0f) c.also = 0.5f;
  if (c.song.bpm < 84.0f) c.also = 2.0f;
  return c;
}

int sweep(int n) {
  const std::vector<Case> all = songs();
  std::vector<std::string> lines(all.size());
  std::vector<int> good(all.size());
  std::vector<std::thread> crew;
  for (size_t s = 0; s < all.size(); s++) {
    crew.emplace_back([&, s] {
      float lock = 0.0f, jitter = 0.0f;
      std::string misses;
      for (int i = 0; i < n; i++) {
        const Case c = vary(all[s], i);
        const Result r = run(c, false);
        const bool ok = r.good >= 0.85f && r.lock >= 0.0f && r.lock < 12.0f;
        char t[96];
        if (ok) {
          good[s]++;
          lock += r.lock;
          jitter += r.jitter;
        } else {
          snprintf(t, sizeof(t), " [%d: %.0f->%.0f bpm, %.0f%%]", i, double(c.song.bpm), double(r.bpm), double(r.good * 100.0f));
          misses += t;
        }
      }
      char t[160];
      const int g = good[s] ? good[s] : 1;
      snprintf(t, sizeof(t), "%-36s %3d of %d   lock %4.1f s  jitter %3.0f ms ", all[s].song.name.c_str(), good[s], n, double(lock / g), double(jitter / g));
      lines[s] = t + misses;
    });
  }
  for (std::thread& t : crew) t.join();
  int sum = 0;
  for (size_t s = 0; s < all.size(); s++) {
    puts(lines[s].c_str());
    sum += good[s];
  }
  const float share = float(sum) / float(all.size() * size_t(n));
  printf("%.1f %% of %zu songs\n", double(share * 100.0f), all.size() * size_t(n));
  return share < 0.90f;
}

/// How much of the time does the tracker hear a beat in a conversation?
float gullible(int seed) {
  studio::Listener ear;
  const std::vector<studio::Spectrum> heard = ear.hear(studio::talk(90.0f, uint32_t(seed)));
  BeatTracker tr;
  tr.reset();
  int locked = 0;
  for (const studio::Spectrum& s : heard) {
    tr.feed(s.bands, s.volume, ms(s.time));
    tr.tick(ms(s.time));
    if (tr.locked()) locked++;
  }
  return float(locked) / float(heard.size());
}

int main(int argc, char** argv) {
  if (argc > 2 && !strcmp(argv[1], "--sweep")) return sweep(atoi(argv[2]));
  int bad = 0;
  if (argc < 2) printf("%-36s %6s  %6s  %5s  %5s  %6s  %6s  %s\n", "song", "bpm", "found", "lock", "right", "late", "jitter", "energy");
  for (const Case& c : songs()) {
    if (argc > 1 && c.song.name != argv[1]) continue;
    const Result r = run(argc > 2 ? vary(c, atoi(argv[2])) : c, argc > 1);
    const bool ok = r.good >= c.least && r.lock >= 0.0f && r.lock < 12.0f;
    if (!ok) bad++;
    printf("%-36s %6.1f  %6.1f  %4.1fs  %4.0f%%  %+4.0fms  %4.0fms   %.2f  %s   one %3.0f%%  (%.0f %.2f %.2f %.0f)\n", c.song.name.c_str(), double(c.song.bpm), double(r.bpm),
           double(r.lock), double(r.good * 100.0f), double(r.late), double(r.jitter), double(r.energy), ok ? "ok" : "FAILED",
           double(r.one * 100.0f), double(r.mood[0]), double(r.mood[1]), double(r.mood[2]), double(r.mood[3]));
  }
  if (argc < 2) {
    float sum = 0.0f;
    for (int i = 1; i <= 8; i++) sum += gullible(i) / 8.0f;
    const bool ok = sum < 0.30f;
    if (!ok) bad++;
    printf("%-36s hears a beat %3.0f%% of the time  %s\n", "people talking", double(sum * 100.0f), ok ? "ok" : "FAILED");
  }
  return bad ? 1 : 0;
}
