// A stand-in for WLED, so that the usermod itself can be tested on a PC. It has only what the usermod touches,
// with the rules of the real thing for memory, restarts of an effect and the clock.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <vector>

using std::max;
using std::min;

// --- Arduino ---

#define PROGMEM
#define F(text) text
#define FPSTR(text) text
#define PSTR(text) text
#define snprintf_P snprintf
#define constrain(v, low, high) ((v) < (low) ? (low) : ((v) > (high) ? (high) : (v)))
#define portMUX_TYPE int
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(mux) (void)(mux)
#define portEXIT_CRITICAL(mux) (void)(mux)

extern uint64_t fakeMicros;
inline uint32_t micros() { return uint32_t(fakeMicros); }
inline uint32_t millis() { return uint32_t(fakeMicros / 1000); }
inline uint32_t hw_random() { return uint32_t(rand()) * 2654435761u; }

// --- the clock ---

#define TOKI_TS_NONE 0
#define TOKI_TS_NTP 250
struct Toki {
  uint8_t source = TOKI_TS_NONE;
  uint8_t getTimeSource() const { return source; }
  uint32_t millisecond() const { return uint32_t(fakeMicros / 1000 % 1000); }
};
extern Toki toki;
extern time_t localTime;
inline int year(time_t t) { return gmtime(&t)->tm_year + 1900; }
inline int month(time_t t) { return gmtime(&t)->tm_mon + 1; }
inline int day(time_t t) { return gmtime(&t)->tm_mday; }
inline int hour(time_t t) { return gmtime(&t)->tm_hour; }
inline int minute(time_t t) { return gmtime(&t)->tm_min; }
inline int second(time_t t) { return gmtime(&t)->tm_sec; }

// --- as much of ArduinoJson as is needed ---

class Json {
public:
  Json() : _n(std::make_shared<Node>()) {}
  Json operator[](const std::string& key) const {
    std::shared_ptr<Node>& child = _n->child[key];
    if (!child) child = std::make_shared<Node>();
    return Json(child);
  }
  bool isNull() const {
    for (const auto& c : _n->child) {
      if (!Json(c.second).isNull()) return false;
    }
    return !_n->known;
  }
  Json createNestedObject(const char* key) const {
    Json j = (*this)[key];
    j._n->known = true;
    return j;
  }
  Json createNestedArray(const char* key) const { return createNestedObject(key); }
  void add(const char* text) const { _n->text += text; }
  Json& operator=(const char* text) {
    _n->known = _n->isText = true;
    _n->text = text;
    return *this;
  }
  template <typename T>
  Json& operator=(T number) {
    _n->known = true;
    _n->number = double(number);
    return *this;
  }
  const char* operator|(const char* other) const { return _n->isText ? _n->text.c_str() : other; }
  template <typename T>
  T operator|(T other) const { return _n->known && !_n->isText ? T(_n->number) : other; }
  const std::string& text() const { return _n->text; }

private:
  struct Node {
    bool known = false, isText = false;
    double number = 0.0;
    std::string text;
    std::map<std::string, std::shared_ptr<Node>> child;
  };
  explicit Json(std::shared_ptr<Node> n) : _n(std::move(n)) {}
  std::shared_ptr<Node> _n;
};
using JsonObject = Json;
using JsonArray = Json;

template <typename T>
bool getJsonValue(const Json& j, T& value, T other) {
  value = j | other;
  return !j.isNull();
}

// --- segments ---

struct CRGB {
  uint8_t r, g, b;
};
struct CRGBPalette16 {
  CRGB entries[16];
};

struct Segment {
  uint8_t speed = 128, intensity = 160, custom1 = 150, custom2 = 96, custom3 = 0;
  bool check1 = false, check2 = true, check3 = false;
  uint32_t colors[3] = {0xFF6000, 0, 0};
  int width = 64, height = 64;
  uint32_t call = 0;
  uint8_t* data = nullptr;
  size_t dataLength = 0;
  int refuse = 0;    ///< so many times there is no memory
  bool reset = true;
  std::vector<uint32_t> pixels;

  explicit Segment(int w = 64, int h = 64) : width(w), height(h) {}
  Segment(const Segment&) = delete;
  ~Segment() { free(data); }

  bool is2D() const { return height > 1; }
  void fill(uint32_t c) { pixels.assign(size_t(width) * height, c); }
  void setPixelColorXY(int x, int y, uint32_t c) { pixels.at(size_t(y) * width + x) = c; }
  /// Keeps the memory when it is large enough, whatever is in it. A new effect gets it filled with zeros.
  bool allocateData(size_t length) {
    if (data && dataLength >= length) {
      if (call == 0) memset(data, 0, length);
      return true;
    }
    free(data);
    data = nullptr;
    dataLength = 0;
    if (refuse > 0) {
      refuse--;
      return false;
    }
    data = static_cast<uint8_t*>(calloc(1, length));
    dataLength = length;
    return true;
  }
};

struct Strip {
  uint32_t now = 0;
  bool isMatrix = true;
  Segment* segment = nullptr;
  void (*effect)() = nullptr;
  uint8_t addEffect(uint8_t, void (*function)(), const char*) {
    effect = function;
    return 251;
  }
};
extern Strip strip;
extern CRGBPalette16 fakePalette;
extern bool gammaCorrectCol;
extern float gammaCorrectVal;

#define SEGMENT (*strip.segment)
#define SEGENV (*strip.segment)
#define SEGCOLOR(i) (strip.segment->colors[i])
#define SEGPALETTE fakePalette
#define SEG_W (strip.segment->width)
#define SEG_H (strip.segment->height)

// --- usermods ---

#define USERMOD_ID_AUDIOREACTIVE 32
struct um_data_t {
  size_t u_size;
  uint8_t* u_type;
  void** u_data;
};

struct Usermod {
  virtual ~Usermod() = default;
  virtual void setup() = 0;
  virtual void loop() = 0;
  virtual void addToJsonInfo(JsonObject&) {}
  virtual void readFromJsonState(JsonObject&) {}
  virtual void addToConfig(JsonObject&) {}
  virtual bool readFromConfig(JsonObject&) { return true; }
};
namespace UsermodManager {
bool getUMData(um_data_t** data, uint8_t id);
}
#define REGISTER_USERMOD(mod) Usermod* const theUsermod = &mod
