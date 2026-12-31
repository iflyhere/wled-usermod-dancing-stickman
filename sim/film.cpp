// Runs the show without hardware and writes raw RGB frames, exactly as the panel would get them.
//   film <out.rgb> [--seconds s] [--skip s] [--fps n] [--size WxH] [--seed n]
//        [--bpm n] [--energy e] [--quiet from,to] [--drop beat]
//        [--move name] [--at beat:name[:beats]] ...
//        [--wild v] [--light v] [--trails v] [--hat n] [--crew] [--nofloor]
//        [--palette n] [--body RRGGBB] [--hatcolour RRGGBB] [--shoes RRGGBB] [--colours RRGGBB,RRGGBB,RRGGBB]
//        [--countdown s] [--fireworks s] [--number n]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../src/stickman/show.h"

using namespace stickman;

static Rgb hex(unsigned v) { return fromPicker(uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)); }

static const unsigned kPalettes[][4] = {
    {0xFF0070, 0x7A00FF, 0x00B4FF, 0xFFB000},  // disco
    {0xE0402A, 0xF2C14E, 0x2A6F97, 0x5BC0BE},  // record cover
    {0x00FF6A, 0x00C2FF, 0x3A2BFF, 0x00FFD0},  // cold
    {0xFF2000, 0xFF8000, 0xFFD000, 0xFF0040},  // hot
};

int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr, "film <out.rgb> [options], see the top of film.cpp\n");
    return 1;
  }
  const char* out = argv[1];
  float seconds = 8.0f, bpm = 120.0f, energy = 0.6f, dropAt = -1.0f, quietFrom = 1e9f, quietTo = 1e9f, skip = 0.0f;
  float countdown = 0.0f, fireworks = 0.0f;
  int fps = 30, w = 64, h = 64, palette = 0, number = -1;
  unsigned seed = 1;
  struct Cue { float beat; int move, beats; };
  std::vector<Cue> cues;
  std::string move;
  std::vector<unsigned> picked;
  Options o;
  for (int i = 2; i < argc; i++) {
    const std::string a = argv[i];
    const auto next = [&] { return argv[++i]; };
    if (a == "--seconds") seconds = atof(next());
    else if (a == "--skip") skip = atof(next());
    else if (a == "--fps") fps = atoi(next());
    else if (a == "--size") sscanf(next(), "%dx%d", &w, &h);
    else if (a == "--bpm") bpm = atof(next());
    else if (a == "--energy") energy = atof(next());
    else if (a == "--move") move = next();
    else if (a == "--at") {
      const std::string cue = next();
      const size_t p = cue.find(':'), q = cue.find(':', p + 1);
      const std::string name = cue.substr(p + 1, q == std::string::npos ? q : q - p - 1);
      const int m = findMove(name.c_str());
      if (m < 0) { fprintf(stderr, "no move '%s'\n", name.c_str()); return 1; }
      cues.push_back({float(atof(cue.c_str())), m, q == std::string::npos ? 0 : atoi(cue.c_str() + q + 1)});
    }
    else if (a == "--hat") o.hat = atoi(next());
    else if (a == "--light") o.light = atof(next());
    else if (a == "--trails") o.trails = atof(next());
    else if (a == "--wild") o.wildness = atof(next());
    else if (a == "--crew") o.crew = true;
    else if (a == "--nofloor") o.floor = false;
    else if (a == "--seed") seed = atoi(next());
    else if (a == "--palette") palette = atoi(next());
    else if (a == "--body") o.body = hex(strtoul(next(), nullptr, 16));
    else if (a == "--shoes") o.shoeColour = hex(strtoul(next(), nullptr, 16));
    else if (a == "--colours") {  // body, hat, shoes and lights in the same three colours, like "* Colors Only"
      unsigned c[3] = {};
      sscanf(next(), "%x,%x,%x", &c[0], &c[1], &c[2]);
      o.body = hex(c[0]);
      o.hatColour = hex(c[1]);
      o.shoeColour = hex(c[2]);
      for (unsigned v : c) picked.push_back(v);
    }
    else if (a == "--hatcolour") o.hatColour = hex(strtoul(next(), nullptr, 16));
    else if (a == "--quiet") sscanf(next(), "%f,%f", &quietFrom, &quietTo);
    else if (a == "--drop") dropAt = atof(next());
    else if (a == "--countdown") countdown = atof(next());
    else if (a == "--fireworks") fireworks = atof(next());
    else if (a == "--number") number = atoi(next());
    else { fprintf(stderr, "unknown option %s\n", a.c_str()); return 1; }
  }

  Lights lights;
  for (int i = 0; i < Lights::kCount; i++) {
    const float at = i * 4.0f / Lights::kCount;
    const int k = int(at);
    lights.c[i] = lerp(hex(kPalettes[palette][k]), hex(kPalettes[palette][(k + 1) & 3]), at - k);
    if (!picked.empty()) lights.c[i] = hex(picked[i * 3 / Lights::kCount]);
  }

  std::vector<uint32_t> memory(Canvas::bytes(w, h) / 4 + 1);
  Show show;
  show.begin(w, h, seed);
  const Canvas canvas(memory.data(), w);
  FILE* f = fopen(out, "wb");
  std::vector<Rgb> row(w);
  std::vector<uint8_t> px(w * 3);
  constexpr int kSteps = 2;  // physics runs at twice the picture rate
  const float dt = 1.0f / (fps * kSteps);
  float beat = -skip * bpm / 60.0f;
  if (!move.empty()) {
    const int m = findMove(move.c_str());
    if (m < 0) { fprintf(stderr, "no move %s\n", move.c_str()); return 1; }
    show.choreographer().request(m, kMoves[m].flags & kSpecial ? 0 : 64);
  }
  if (countdown > 0.0f) show.countdown(countdown, fireworks, number);
  else if (fireworks > 0.0f) show.party(fireworks, number);
  std::string dancing;
  const int pictures = int(seconds * fps + 0.5f), before = int(skip * fps + 0.5f);
  for (int n = -before; n < pictures; n++) {
    float t = float(n) / fps;
    for (int s = 0; s < kSteps; s++) {
      const float last = beat;
      t += dt;
      beat += dt * bpm / 60.0f;
      for (const Cue& c : cues) {
        if (last <= c.beat && beat > c.beat) show.choreographer().request(c.move, c.beats);
      }
      Music m;
      m.beat = beat;
      m.bpm = bpm;
      m.energy = energy;
      m.playing = !(t >= quietFrom && t < quietTo);
      m.kick = m.playing ? expf(-7.0f * frac(beat)) : 0.0f;
      m.level = 0.5f;
      m.drop = dropAt >= 0.0f && last < dropAt && beat >= dropAt;
      show.step(m, o, lights, dt, canvas);
    }
    if (dancing != show.choreographer().current().name) {
      dancing = show.choreographer().current().name;
      fprintf(stderr, "%6.2f s  beat %6.2f  %s\n", double(t), double(beat), dancing.c_str());
    }
    if (n < 0) continue;
    for (int y = 0; y < h; y++) {
      show.row(y, row.data(), canvas);
      for (int x = 0; x < w; x++) {
        px[x * 3] = uint8_t(255.0f * powf(sat(row[x].r), 1 / 2.2f) + 0.5f);
        px[x * 3 + 1] = uint8_t(255.0f * powf(sat(row[x].g), 1 / 2.2f) + 0.5f);
        px[x * 3 + 2] = uint8_t(255.0f * powf(sat(row[x].b), 1 / 2.2f) + 0.5f);
      }
      fwrite(px.data(), 1, px.size(), f);
    }
  }
  fclose(f);
  return 0;
}
