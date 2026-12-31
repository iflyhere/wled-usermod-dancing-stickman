// Runs the usermod inside a stand-in for WLED and checks what the show itself cannot know about: memory, size of the
// segment, AudioReactive, the calendar and the JSON API.
#include <functional>

#include "../src/dancing_stickman.cpp"  // included, so that the tests can look inside

uint64_t fakeMicros = 5000000;
Toki toki;
time_t localTime = 0;
Strip strip;
CRGBPalette16 fakePalette;
bool gammaCorrectCol = true;
float gammaCorrectVal = 2.2f;

namespace {

int failed = 0;
void check(bool ok, const char* what) {
  if (!ok) failed++;
  printf("%-88s %s\n", what, ok ? "ok" : "FAILED");
}

// --- AudioReactive ---

enum { Off, Silence, Song, Stuck } sound = Off;
constexpr float kSongBpm = 140.0f;
float volume = 0.0f;
uint8_t bands[16] = {};
uint64_t nextSpectrum = 0;

void play() {
  if (sound == Stuck || fakeMicros < nextSpectrum) return;
  nextSpectrum = fakeMicros + 23200;
  const double beat = double(fakeMicros) * 1e-6 * kSongBpm / 60.0;
  const float in = float(beat - floor(beat)), half = float(beat * 2.0 - floor(beat * 2.0));
  const bool snare = int64_t(beat) & 1;
  for (int i = 0; i < 16; i++) {
    float v = 30.0f + 10.0f * sinf(float(fakeMicros) * 1e-6f + i);
    if (i < 3) v += 190.0f * expf(-in * 6.0f);
    if (snare && i > 3 && i < 11) v += 120.0f * expf(-in * 7.0f);
    if (i > 11) v += 80.0f * expf(-half * 5.0f);
    bands[i] = sound == Song ? uint8_t(v) : 0;
  }
  volume = sound == Song ? 60.0f + 80.0f * expf(-in * 6.0f) : 0.0f;
}

}  // namespace

bool UsermodManager::getUMData(um_data_t** data, uint8_t id) {
  static void* values[8] = {&volume, nullptr, bands};
  static um_data_t all = {8, nullptr, values};
  *data = &all;
  return id == USERMOD_ID_AUDIOREACTIVE && sound != Off;
}

namespace {

// --- WLED ---

uint32_t pictureMs = 23;

/// Runs WLED for a while: usermods every few milliseconds, all segments with every picture.
void run(std::initializer_list<Segment*> segments, float seconds, const std::function<void()>& afterPicture = nullptr) {
  static uint64_t nextPicture = 0;
  static uint64_t subSecond = 0;
  const uint64_t end = fakeMicros + uint64_t(double(seconds) * 1e6);
  while (fakeMicros < end) {
    fakeMicros += 4000;
    if ((fakeMicros - 50000) / 1000000 != subSecond) {  // a little later than the milliseconds, like the real one
      if (subSecond) localTime++;
      subSecond = (fakeMicros - 50000) / 1000000;
    }
    play();
    theUsermod->loop();
    if (fakeMicros < nextPicture) continue;
    nextPicture = fakeMicros + pictureMs * 1000;
    strip.now = millis();
    for (Segment* s : segments) {
      if (s->reset) {
        free(s->data);
        s->data = nullptr;
        s->dataLength = s->call = 0;
        s->reset = false;
        s->fill(0);
      }
      strip.segment = s;
      strip.effect();
      s->call++;
    }
    if (afterPicture) afterPicture();
  }
}
void run(Segment& s, float seconds, const std::function<void()>& afterPicture = nullptr) { run({&s}, seconds, afterPicture); }

void clock(int y, int mo, int d, int h, int mi, int s) {
  tm t = {};
  t.tm_year = y - 1900;
  t.tm_mon = mo - 1;
  t.tm_mday = d;
  t.tm_hour = h;
  t.tm_min = mi;
  t.tm_sec = s;
  localTime = timegm(&t);
  toki.source = TOKI_TS_NTP;
}

Scene& scene(Segment& s) { return *reinterpret_cast<Scene*>(s.data); }
const char* moveOf(Segment& s) { return scene(s).show.choreographer().current().name; }
int lit(const Segment& s) { return int(std::count_if(s.pixels.begin(), s.pixels.end(), [](uint32_t c) { return c != 0; })); }

Json ask() {
  Json root;
  root.createNestedObject("stickman");
  return root;
}
void send(Json root) { theUsermod->readFromJsonState(root); }

// --- the tests ---

void memory() {
  Segment s;
  s.refuse = 3;
  run(s, 0.05f);
  check(lit(s) == s.width * s.height, "without memory the segment shows its first colour");
  run(s, 10.0f);
  check(lit(s) > 60 && !strcmp(nowDancing, moveOf(s)), "he dances as soon as there is memory");

  bool good = true;
  for (const auto& size : {std::pair<int, int>{32, 64}, {64, 64}, {64, 32}, {32, 64}, {16, 16}, {128, 64}}) {
    s.width = size.first;  // without starting the effect again
    s.height = size.second;
    s.fill(0);
    run(s, 2.0f);
    float light = 0.0f, middle = 0.0f;
    int below = 0;
    for (int y = 0; y < s.height; y++) {
      for (int x = 0; x < s.width; x++) {
        if (!s.pixels[size_t(y) * s.width + x]) continue;
        light += 1.0f;
        middle += (x + 0.5f) / s.width;
        below = max(below, y);
      }
    }
    good = good && fabsf(middle / light - 0.5f) < 0.12f && below > s.height * 0.7f;
  }
  check(good, "the picture fits a segment that gets another size");
}

void hearing() {
  Segment s(16, 16);
  sound = Song;
  run(s, 20.0f);
  check(fabsf(brain->conductor.music().bpm - kSongBpm) < 2.0f && brain->conductor.following(), "he follows the music");
  Json info;
  theUsermod->addToJsonInfo(info);
  check(info["u"]["Dancing Stickman"].text().find("140 BPM") != std::string::npos, "the info page shows its tempo");

  sound = Off;
  s.speed = 64;  // 90 BPM
  run(s, 25.0f);
  check(fabsf(brain->conductor.music().bpm - 90.0f) < 2.0f, "without AudioReactive he goes on at the tempo of the slider");

  sound = Song;
  s.check3 = true;
  run(s, 20.0f);
  sound = Stuck;
  run(s, 20.0f);
  check(scene(s).show.choreographer().idle(), "he takes a rest when the sound from the network stops, whatever its last spectrum was");
  sound = Silence;
  run(s, 60.0f);
  check(!strcmp(moveOf(s), "sleep"), "and falls asleep after a while");
  sound = Off;
}

void calendar() {
  using stickman::Hat;
  {
    Segment s(16, 16);
    toki.source = TOKI_TS_NONE;
    localTime = 100;
    run(s, 5.0f);
    const bool before = scene(s).show.hat() == Hat::TopHat && !scene(s).show.partying();
    clock(2026, 12, 6, 18, 0, 0);
    run(s, 0.1f);
    check(before && scene(s).show.hat() == Hat::Santa, "he puts on the hat of the season when WLED gets to know the date");
  }
  bool good = true;
  struct {
    int month, day;
    Hat hat;
  } const days[] = {{11, 30, Hat::TopHat}, {12, 1, Hat::Santa}, {12, 26, Hat::Santa}, {12, 27, Hat::TopHat}, {12, 31, Hat::Party}, {1, 1, Hat::Party},
                    {1, 2, Hat::TopHat},   {3, 17, Hat::Bowler}, {10, 23, Hat::TopHat}, {10, 24, Hat::Witch}, {10, 31, Hat::Witch}, {11, 1, Hat::TopHat}};
  for (const auto& d : days) {
    Segment s(16, 16);
    clock(2027, d.month, d.day, 18, 0, 0);
    run(s, 0.2f);
    good = good && scene(s).show.hat() == d.hat && !scene(s).show.partying();
  }
  check(good, "every season has its hat");

  {
    Segment s(16, 16);
    clock(2026, 12, 31, 23, 59, 40);
    pictureMs = 100;  // a very long strip
    float counted = 0.0f, celebrated = 0.0f;
    int starts = 0;
    bool party = false, hat = true;
    run(s, 700.0f, [&] {
      const stickman::Show& show = scene(s).show;
      if (show.counting()) counted += 0.1f;
      else if (show.partying()) celebrated += 0.1f;
      if (show.partying() && !party) starts++;
      party = show.partying();
      hat = hat && (!party || show.hat() == Hat::Party);
    });
    check(fabsf(counted - 10.0f) < 0.4f && fabsf(celebrated - 600.0f) < 3.0f && starts == 1 && hat,
          "New Year: ten seconds, ten minutes of fireworks, once, and always a party hat");
  }
  pictureMs = 23;
  {
    Segment s(16, 16);
    clock(2027, 1, 1, 0, 2, 0);
    run(s, 2.0f);
    Json j = ask();  // a birthday, too
    j["stickman"]["countdown"] = 1;
    j["stickman"]["fireworks"] = 2;
    send(j);
    run(s, 4.0f);
    bool again = false;
    run(s, 5.0f, [&] { again = again || scene(s).show.partying(); });
    check(!again, "the show of New Year starts only once");
  }
  {
    Segment s(16, 16);
    clock(2026, 12, 31, 23, 59, 58);
    run(s, 30.0f);
    const bool on = scene(s).show.partying();
    Json j = ask();
    j["stickman"]["fireworks"] = 0;
    send(j);
    bool off = true;
    run(s, 2.0f);
    run(s, 30.0f, [&] { off = off && !scene(s).show.partying(); });
    Segment other(16, 16);  // the effect starts again
    run(other, 5.0f);
    check(on && off && !scene(other).show.partying(), "the fireworks can be called off");
    clock(2027, 12, 31, 23, 59, 55);
    run(other, 10.0f);
    check(scene(other).show.partying(), "and come back a year later");
  }
  {
    Segment s(16, 16);
    clock(2027, 1, 1, 0, 5, 0);
    calledOff = 0;
    run(s, 1.0f);
    check(scene(s).show.partying(), "somebody who switches him on at five past twelve gets fireworks, too");
  }
  {
    Segment s(16, 16);
    bool party = false;
    localTime = 590;  // 1970: WLED is counting down
    run(s, 10.0f, [&] { party = party || scene(s).show.partying(); });
    check(!party, "the countdown of WLED is not mistaken for the calendar");
  }
  clock(2026, 6, 1, 12, 0, 0);
}

void asking() {
  Segment a(16, 16), b(16, 16);
  run({&a, &b}, 3.0f);
  Json j = ask();
  j["stickman"]["move"] = "air guitar";
  j["stickman"]["beats"] = 16;
  send(j);
  Json k = ask();
  k["stickman"]["countdown"] = 5;
  k["stickman"]["fireworks"] = 20;
  k["stickman"]["number"] = 40;
  send(k);  // right behind it
  run({&a, &b}, 2.0f);
  check(!strcmp(moveOf(a), "air guitar") && !strcmp(moveOf(b), "air guitar"), "a wish comes true in every segment");
  check(scene(a).show.counting() && scene(b).show.counting(), "two wishes at once do not get into each other's way");
  run({&a, &b}, 5.0f);
  const bool party = scene(a).show.partying() && !scene(a).show.counting();
  run({&a, &b}, 25.0f);
  check(party && !scene(a).show.partying(), "a countdown ends with fireworks, and these end as well");

  send(k);  // nobody is dancing
  run(std::initializer_list<Segment*>{}, 10.0f);
  Segment c(16, 16);
  run(c, 1.0f);
  check(!scene(c).show.partying(), "a wish is forgotten when nobody is there to hear it");
  Segment d;
  send(k);
  run(d, 1.0f);
  check(scene(d).show.counting(), "a wish that comes together with the effect is heard");

  for (const char* move : {"no such move", "", "sleep"}) {
    Json m = ask();
    m["stickman"]["move"] = move;
    m["stickman"]["beats"] = 1e9;
    send(m);
    run(d, 0.5f);
  }
  Json n = ask();
  n["stickman"]["countdown"] = -1e30;
  n["stickman"]["fireworks"] = 1e30;
  n["stickman"]["number"] = 2e9;
  send(n);
  run(d, 5.0f);
  check(lit(d) > 60, "strange wishes do no harm");
}

}  // namespace

int main() {
  for (int i = 0; i < 16; i++) fakePalette.entries[i] = {uint8_t(20 + i * 14), uint8_t(255 - i * 15), uint8_t(i * 16)};
  theUsermod->setup();
  Json none;
  theUsermod->readFromConfig(none);
  memory();
  hearing();
  calendar();
  asking();
  if (failed) printf("%d failed\n", failed);
  return failed ? 1 : 0;
}
