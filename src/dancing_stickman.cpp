// Dancing Stickman, a usermod for WLED.
//
// This file connects the show in stickman/ to WLED: it listens to AudioReactive, reads the sliders,
// and turns the finished rows of light into pixels. Everything about dancing is in stickman/ and
// knows nothing about WLED, so it can be tested and filmed on a PC (see sim/ and tests/).
#include "wled.h"

#include "stickman/conductor.h"
#include "stickman/show.h"

#ifdef WLED_DISABLE_2D
  #error "Dancing Stickman needs a 2D matrix: remove WLED_DISABLE_2D"
#endif

namespace {

using stickman::Rgb;

// --- light -> pixel ---------------------------------------------------------------------------------

/// Linear light -> the 8 bit number that the gamma correction of WLED turns back into this light.
/// The table is read with the bits of the float itself: 128 steps per doubling of the light.
class Encoder {
public:
  void prepare(float gamma) {
    if (gamma == _gamma) return;
    _gamma = gamma;
    for (int i = 0; i < kSize; i++) {
      Both b;
      b.bits = ((i + kFirst) << 16) | 0x8000;
      _code[i] = uint8_t(255.0f * powf(b.value, 1.0f / gamma) + 0.5f);
    }
  }

  inline uint32_t operator()(const Rgb& c) const { return (one(c.r) << 16) | (one(c.g) << 8) | one(c.b); }

private:
  static constexpr int kFirst = (127 - 13) << 7;  ///< darker than 2^-13 is black
  static constexpr int kSize = 13 << 7;

  float _gamma = 0.0f;
  uint8_t _code[kSize];

  union Both {  // a memcpy would be a real function call here: ESP-IDF builds with -fno-builtin-memcpy
    float value;
    int32_t bits;
  };

  inline uint32_t one(float v) const {
    Both b;
    b.value = v;
    const int i = (b.bits >> 16) - kFirst;
    return i < 0 ? 0u : (i < kSize ? _code[i] : 255u);
  }
};

// --- what all segments share ------------------------------------------------------------------------

struct Brain {
  stickman::BeatTracker tracker;
  stickman::Conductor conductor;
  uint8_t heard[16] = {};
  uint32_t fed = 0;      ///< when the last spectrum came, ms
  uint32_t ticked = 0;   ///< when the clock was read last, ms
  bool ear = false;      ///< AudioReactive is there and switched on
};

Brain* brain = nullptr;       ///< created when it is needed for the first time
uint32_t lastPicture = 0;     ///< when the effect was drawn last, ms
bool seasons = true;          ///< hats for the time of the year, and New Year's Eve
const char* nowDancing = "";
uint32_t drawMicros = 0;      ///< time for one picture, smoothed

/// What the JSON API asked for. The next picture makes it happen.
struct Wish {
  int move = -1, beats = 0;
  bool confetti = false;
  bool party = false;                       ///< countdown and fireworks were set
  float countdown = 0.0f, fireworks = 0.0f;  ///< seconds
  int number = -1;
};
Wish wish;

bool wakeBrain() {
  if (!brain) {
    brain = new (std::nothrow) Brain();
    if (brain) brain->tracker.reset();
  }
  return brain != nullptr;
}

/// Hands every new spectrum to the beat tracker. The bands are compared because AudioReactive does not
/// say when there is a new one.
void listen() {
  um_data_t* um = nullptr;
  brain->ear = UsermodManager::getUMData(&um, USERMOD_ID_AUDIOREACTIVE) && um && um->u_size > 2 && um->u_data && um->u_data[0] && um->u_data[2];
  if (!brain->ear) return;
  const uint8_t* bands = static_cast<const uint8_t*>(um->u_data[2]);
  const uint32_t now = millis();
  if (now - brain->fed < 30 && !memcmp(bands, brain->heard, sizeof(brain->heard))) return;
  memcpy(brain->heard, bands, sizeof(brain->heard));
  brain->fed = now;
  const float volume = *static_cast<const float*>(um->u_data[0]);
  brain->tracker.feed(brain->heard, volume > 0.0f ? volume : 0.0f, now);
}

// --- the effect -------------------------------------------------------------------------------------

struct Scene {
  stickman::Show show;
  stickman::Lights lights;
  Encoder encode;         ///< here and not in Brain: this memory is internal, a lookup in PSRAM takes ages
  uint32_t last = 0;      ///< strip.now of the last picture
  uint8_t palette[48] = {};
};

/// The 16 colours of the palette as light. Dark ones are brightened: a lamp in dark brown is no fun.
void readPalette(Scene& s) {
  uint8_t raw[48];
  const auto& palette = SEGPALETTE;
  for (int i = 0; i < 16; i++) {
    raw[i * 3 + 0] = palette.entries[i].r;
    raw[i * 3 + 1] = palette.entries[i].g;
    raw[i * 3 + 2] = palette.entries[i].b;
  }
  if (SEGENV.call > 0 && !memcmp(raw, s.palette, sizeof(raw))) return;
  memcpy(s.palette, raw, sizeof(raw));
  for (int i = 0; i < 16; i++) {
    const Rgb c = stickman::fromPicker(raw[i * 3], raw[i * 3 + 1], raw[i * 3 + 2]);
    s.lights.c[i] = c * (1.0f / fmaxf(stickman::peak(c), 0.25f));
  }
}

inline Rgb picked(uint32_t c) {
  const uint8_t white = c >> 24;
  const Rgb rgb = stickman::fromPicker(uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c));
  if (!white) return rgb;
  const Rgb w = stickman::fromPicker(white, white, white);
  return {fminf(rgb.r + w.r, 1.0f), fminf(rgb.g + w.g, 1.0f), fminf(rgb.b + w.b, 1.0f)};
}

/// The hat of the season, and what happens at midnight on New Year's Eve.
stickman::Hat season(stickman::Show& show) {
  using stickman::Hat;
  if (!seasons || toki.getTimeSource() == TOKI_TS_NONE) return Hat::TopHat;
  const int now = month(localTime) * 100 + day(localTime);
  const uint32_t second = hour(localTime) * 3600 + minute(localTime) * 60 + ::second(localTime);
  constexpr float kParty = 600.0f;
  if (now == 1231 && second >= 86400 - 10) {
    // The second and its milliseconds do not change at quite the same moment. Around that moment, and once
    // the fireworks have started, the show goes by its own count.
    const int ms = toki.millisecond();
    const float left = float(86400 - second) - ms * 0.001f;
    if (ms > 100 && ms < 900 && (left > 1.0f || show.counting())) show.countdown(left, kParty, year(localTime) + 1);
  } else if (now == 101 && second < kParty && !show.partying()) {
    show.party(kParty - second, year(localTime));
  }
  if (now == 1231 || now == 101) return Hat::Party;
  if (now >= 1201 && now <= 1226) return Hat::Santa;
  if (now >= 1024 && now <= 1031) return Hat::Witch;
  if (now == 317) return Hat::Bowler;  // the green one
  return Hat::TopHat;
}

void dance() {
  const int w = SEG_W, h = SEG_H;
  const size_t canvasBytes = stickman::Canvas::bytes(w, h);
  if (!strip.isMatrix || !SEGMENT.is2D() || w < 8 || h < 8 || !wakeBrain() ||
      !SEGENV.allocateData(sizeof(Scene) + size_t(w) * sizeof(Rgb) + canvasBytes)) {
    SEGMENT.fill(SEGCOLOR(0));
    return;
  }
  const uint32_t begin = micros();
  Scene& s = *reinterpret_cast<Scene*>(SEGENV.data);
  Rgb* row = reinterpret_cast<Rgb*>(SEGENV.data + sizeof(Scene));
  const stickman::Canvas canvas(row + w, w);

  if (SEGENV.call == 0) {
    new (&s) Scene();
    s.show.begin(w, h, hw_random());
    s.last = strip.now - 16;
  }
  readPalette(s);

  // --- the beat ---
  Brain& b = *brain;
  lastPicture = millis();
  b.tracker.setFallback(60.0f + SEGMENT.speed * (120.0f / 255.0f));
  if (lastPicture != b.ticked) {
    const float dt = fminf(float(lastPicture - b.ticked) * 0.001f, 0.2f);
    b.ticked = lastPicture;
    b.tracker.tick(lastPicture);
    b.conductor.step(b.tracker, b.ear, SEGMENT.check3, dt);
  }

  // --- the wishes ---
  stickman::Options o;
  o.wildness = SEGMENT.intensity * (1.0f / 255.0f);
  o.light = SEGMENT.custom1 * (1.0f / 255.0f);
  o.trails = SEGMENT.custom2 * (1.0f / 255.0f);
  o.hat = SEGMENT.custom3 ? min(int(SEGMENT.custom3) - 1, int(stickman::Hat::Count) - 1) : -1;
  o.favourite = season(s.show);
  o.crew = SEGMENT.check1;
  o.floor = SEGMENT.check2;
  o.body = picked(SEGCOLOR(0));
  o.hatColour = picked(SEGCOLOR(1));
  o.shoeColour = picked(SEGCOLOR(2));
  if (wish.move >= 0) s.show.choreographer().request(wish.move, wish.beats);

  // --- move, in small steps when pictures come slowly ---
  float dt = fminf(float(strip.now - s.last) * 0.001f, 0.12f);
  s.last = strip.now;
  const int parts = dt > 0.026f ? int(ceilf(dt * (1.0f / 0.020f))) : 1;
  stickman::Music m = b.conductor.music();
  const float beat = m.beat;
  const float perPart = dt * m.bpm * (1.0f / 60.0f) / parts;
  for (int i = parts - 1; i >= 0; i--) {
    m.beat = beat - perPart * i;
    s.show.step(m, o, s.lights, dt / parts, canvas);
    m.drop = false;
  }
  if (wish.confetti) s.show.celebrate();
  if (wish.party) {
    if (wish.countdown > 0.0f) {
      s.show.countdown(wish.countdown, wish.fireworks, wish.number);
    } else {
      s.show.party(wish.fireworks, wish.number);
    }
  }
  wish = Wish();
  nowDancing = s.show.choreographer().current().name;

  // --- draw ---
  // WLED corrects the gamma on the way to the LEDs; without that correction the numbers are the light
  s.encode.prepare(gammaCorrectCol ? gammaCorrectVal : 1.0f);
  for (int y = 0; y < h; y++) {
    s.show.row(y, row, canvas);
    for (int x = 0; x < w; x++) SEGMENT.setPixelColorXY(x, y, s.encode(row[x]));
  }
  drawMicros += (int32_t(micros() - begin) - int32_t(drawMicros)) / 16;
}

const char kEffect[] PROGMEM =
    "Dancing Stickman@Tempo,Energy,Stage light,Light trails,Hat,Crew,Dance floor,Rest when quiet;Body,Hat,Shoes;!;2f;"
    "sx=128,ix=160,c1=150,c2=96,c3=0,o1=0,o2=1,o3=0";

// --- the usermod ------------------------------------------------------------------------------------

class DancingStickman : public Usermod {
public:
  void setup() override {
    strip.addEffect(255, &dance, kEffect);  // 255: the next free number
    if (_background) wakeBrain();
  }

  void loop() override {
    // Listening costs about one percent of the time. Knowing the beat before the show starts is worth it.
    if (!brain || (!_background && millis() - lastPicture > 10000)) return;
    brain->tracker.setLead(_latency * 0.001f);
    listen();
    if (millis() - lastPicture > 100 && millis() != brain->ticked) {  // nobody watches: keep the clock going
      const uint32_t now = millis();
      if (now - brain->ticked >= 15) {
        brain->ticked = now;
        brain->tracker.tick(now);
      }
    }
  }

  void addToJsonInfo(JsonObject& root) override {
    if (!brain || millis() - lastPicture > 2000) return;
    JsonObject user = root["u"];
    if (user.isNull()) user = root.createNestedObject("u");
    JsonArray line = user.createNestedArray(F("Dancing Stickman"));
    char text[64];
    if (brain->conductor.following()) {
      snprintf_P(text, sizeof(text), PSTR("%s, %d BPM"), nowDancing, int(brain->tracker.bpm() + 0.5f));
    } else {
      snprintf_P(text, sizeof(text), brain->conductor.music().playing ? PSTR("%s, own tune") : PSTR("%s"), nowDancing);
    }
    line.add(text);
    JsonObject more = root.createNestedObject(F("stickman"));
    more[F("move")] = nowDancing;
    more[F("bpm")] = brain->conductor.music().bpm;
    more[F("sure")] = brain->tracker.confidence();
    more[F("energy")] = brain->conductor.music().energy;
    more[F("us")] = drawMicros;  // for one picture
  }

  /// {"stickman":{"move":"backflip","beats":8}}, {"stickman":{"confetti":true}},
  /// {"stickman":{"countdown":10,"fireworks":60,"number":40}}
  void readFromJsonState(JsonObject& root) override {
    JsonObject ask = root[F("stickman")];
    if (ask.isNull()) return;
    const char* move = ask[F("move")] | static_cast<const char*>(nullptr);
    if (move) {
      wish.move = stickman::findMove(move);
      wish.beats = constrain(ask[F("beats")] | 0, 0, 64);
    }
    if (ask[F("confetti")] | false) wish.confetti = true;
    if (!ask[F("countdown")].isNull() || !ask[F("fireworks")].isNull()) {
      wish.party = true;
      wish.countdown = constrain(ask[F("countdown")] | 0.0f, 0.0f, 9999.0f);
      wish.fireworks = constrain(ask[F("fireworks")] | (wish.countdown > 0.0f ? 30.0f : 0.0f), 0.0f, 3600.0f);
      wish.number = min(ask[F("number")] | -1, 9999);
    }
  }

  void addToConfig(JsonObject& root) override {
    JsonObject top = root.createNestedObject(FPSTR(kName));
    top[F("listen-in-background")] = _background;
    top[F("latency-ms")] = _latency;
    top[F("seasons")] = seasons;
  }

  bool readFromConfig(JsonObject& root) override {
    JsonObject top = root[FPSTR(kName)];
    bool complete = !top.isNull();
    complete &= getJsonValue(top[F("listen-in-background")], _background, true);
    complete &= getJsonValue(top[F("latency-ms")], _latency, 50);
    complete &= getJsonValue(top[F("seasons")], seasons, true);
    return complete;
  }

private:
  static const char kName[];
  bool _background = true;
  int _latency = 50;
};

const char DancingStickman::kName[] PROGMEM = "DancingStickman";

}  // namespace

static DancingStickman dancing_stickman;
REGISTER_USERMOD(dancing_stickman);
