// Plays a recording to the beat tracker and prints what it makes of it.
//   listen <file.csv> [seconds between two lines]
// The file comes from record.py: time in ms, volume, 16 bands.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../src/stickman/beat_tracker.h"

using namespace stickman;

struct Spectrum {
  float seconds;
  float volume;
  uint8_t bands[16];
};

static std::vector<Spectrum> load(const char* path) {
  std::vector<Spectrum> list;
  FILE* f = fopen(path, "r");
  if (!f) return list;
  char line[512];
  while (fgets(line, sizeof(line), f)) {
    Spectrum s;
    const char* part = strtok(line, ",");
    s.seconds = part ? float(atof(part)) * 0.001f : 0.0f;
    part = strtok(nullptr, ",");
    s.volume = part ? float(atof(part)) : 0.0f;
    int n = 0;
    while (n < 16 && (part = strtok(nullptr, ","))) s.bands[n++] = uint8_t(atoi(part));
    if (n == 16) list.push_back(s);
  }
  fclose(f);
  return list;
}

int main(int argc, char** argv) {
  const std::vector<Spectrum> heard = argc > 1 ? load(argv[1]) : std::vector<Spectrum>();
  if (heard.empty()) {
    fprintf(stderr, "listen <file.csv> [seconds between two lines]\n");
    return 1;
  }
  const float every = argc > 2 ? float(atof(argv[2])) : 2.0f;
  BeatTracker tracker;
  tracker.setLead(0.0f);
  float report = 0.0f;
  size_t i = 0;
  for (float now = 0.0f; i < heard.size(); now += 0.016f) {  // one step per picture
    while (i < heard.size() && heard[i].seconds <= now) {
      tracker.feed(heard[i].bands, heard[i].volume, uint32_t(heard[i].seconds * 1000.0f));
      i++;
    }
    tracker.tick(uint32_t(now * 1000.0f));
    const Music& m = tracker.music();
    if (m.drop) printf("%7.1f s  drop\n", double(now));
    if (now < report) continue;
    report += every;
    printf("%7.1f s  %6.1f bpm  %s  sure %.2f  energy %.2f  level %.2f  %s\n", double(now), double(tracker.bpm()),
           tracker.locked() ? "locked" : "      ", double(tracker.confidence()), double(m.energy), double(m.level), m.playing ? "playing" : "quiet");
  }
  return 0;
}
