// Shows dance moves without stage and light.
//   sheet <out.ppm> [--from beat] [--beats n] [--cols n] [--hat n] [--bpm n] [--mirror] [move ...]
//       a contact sheet: one line per move, one picture per moment
//   sheet <out.rgb> --film fps [--cols n] ...
//       raw RGB frames in which all moves are danced next to each other
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../src/stickman/dancer.h"
#include "../src/stickman/moves.h"

using namespace stickman;

constexpr int kCell = 64;
constexpr float kStep = 1.0f / 60.0f;  ///< seconds

static uint8_t code(float light) { return uint8_t(255.0f * powf(sat(light), 1 / 2.2f) + 0.5f); }

static void paint(const Figure& figure, std::vector<uint8_t>& img, int width, int left, int top) {
  for (int y = 0; y < kCell; y++) {
    Rgb row[kCell];
    float glow[kCell] = {};
    figure.glowRow(y, row, glow, kCell);
    if (y == 51) {
      for (Rgb& c : row) c = c + Rgb{0.02f, 0.02f, 0.03f};
    }
    figure.paintRow(y, row, kCell);
    for (int x = 0; x < kCell; x++) {
      uint8_t* q = &img[size_t((top + y) * width + left + x) * 3];
      q[0] = code(row[x].r);
      q[1] = code(row[x].g);
      q[2] = code(row[x].b);
    }
  }
}

int main(int argc, char** argv) {
  if (argc < 2) return 1;
  float from = 0.0f, beats = 0.0f, bpm = 120.0f, fps = 0.0f;
  int cols = 16, hat = 1;
  bool mirror = false;
  std::vector<int> list;
  for (int i = 2; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--from") from = float(atof(argv[++i]));
    else if (a == "--beats") beats = float(atof(argv[++i]));
    else if (a == "--cols") cols = atoi(argv[++i]);
    else if (a == "--hat") hat = atoi(argv[++i]);
    else if (a == "--bpm") bpm = float(atof(argv[++i]));
    else if (a == "--film") fps = float(atof(argv[++i]));
    else if (a == "--mirror") mirror = true;
    else {
      const int m = findMove(a.c_str());
      if (m < 0) {
        fprintf(stderr, "no move '%s'\n", a.c_str());
        return 1;
      }
      list.push_back(m);
    }
  }
  if (list.empty()) {
    for (int i = 0; i < kMoveCount; i++) list.push_back(i);
  }

  const auto dress = [&](Dancer& d) {
    d.look.hat = Hat(hat);
    hatColours(d.look.hat, d.look.body, d.look.hatMain, d.look.hatBand);
  };
  const auto dance = [&](Dancer& d, const Move& move, float beat) {
    Beat t;
    t.b = beat;
    t.sec = beat * 60.0f / bpm;
    Pose p;
    move.fn(p, t);
    d.step(mirror ? mirrored(p) : p, Camera(), kStep, 0.7f);
  };
  const float perStep = kStep * bpm / 60.0f;
  FILE* f = fopen(argv[1], "wb");
  if (!f) return 1;

  if (fps > 0.0f) {
    const int rows = (int(list.size()) + cols - 1) / cols, width = cols * kCell;
    std::vector<uint8_t> img(size_t(width) * rows * kCell * 3, 0);
    std::vector<Dancer> crew(list.size());
    for (Dancer& d : crew) dress(d);
    if (beats <= 0.0f) beats = 8.0f;
    const int pictures = int(beats * 60.0f / bpm * fps + 0.5f);
    // everybody dances one round before the camera runs, so that the film can be repeated without a jump
    float next = from;
    int n = 0;
    for (float b = from - beats; n < pictures; b += perStep) {
      const bool shoot = b >= next - 1e-4f;
      for (size_t i = 0; i < list.size(); i++) {
        const Move& move = kMoves[list[i]];
        const float round = move.flags & kIdle ? b + beats : (b - move.beats * floorf(b / move.beats));
        dance(crew[i], move, round);
        if (shoot) paint(crew[i].figure(), img, width, int(i) % cols * kCell, int(i) / cols * kCell);
      }
      if (!shoot) continue;
      fwrite(img.data(), 1, img.size(), f);
      next = from + ++n * bpm / 60.0f / fps;
    }
    fprintf(stderr, "%d pictures of %d x %d\n", pictures, width, rows * kCell);
  } else {
    const int width = cols * (kCell + 1), height = int(list.size()) * (kCell + 1);
    std::vector<uint8_t> img(size_t(width) * height * 3, 60);
    for (size_t m = 0; m < list.size(); m++) {
      const Move& move = kMoves[list[m]];
      const float len = beats > 0 ? beats : move.beats;
      Dancer dancer;
      dress(dancer);
      int col = 0;
      for (float b = from - 2.0f; col < cols; b += perStep) {
        dance(dancer, move, b);
        if (b >= from + len * col / cols - 1e-4f) paint(dancer.figure(), img, width, col++ * (kCell + 1), int(m) * (kCell + 1));
      }
    }
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    fwrite(img.data(), 1, img.size(), f);
  }
  fclose(f);
  return 0;
}
