// Finds the beat in the 16 frequency bands of the AudioReactive usermod and keeps a clock on it.
//
// Three stages:
//  1. A bank of phasors, one per tempo, collects every onset (a sudden rise in the bands). The tempo
//     whose phasors add up instead of cancelling out wins.
//  2. The onsets of the last seconds are laid over one bar and compared with how rhythms usually look
//     (kick on one, snare on two and four, hats in between). That tells the beat from the off-beat.
//  3. A phase locked loop keeps the clock on kick and snare. It runs on through breaks without drums.
//
// It is only worth following (locked) when the winner is clear, or when it has stayed the same for a while:
// people who talk have a tempo, too, but never the same one for long.
#pragma once

#include "music.h"
#include "vec.h"

namespace stickman {

class BeatTracker {
public:
  void reset();

  /// One new spectrum. bands 0..255, volume as given by AudioReactive, now in milliseconds (may wrap around).
  void feed(const uint8_t* bands, float volume, uint32_t now);

  /// Moves the clock on; call for every picture.
  void tick(uint32_t now);

  /// Seconds between a sound and the moment it shows in the bands and on the panel.
  void setLead(float seconds) { _lead = seconds; }

  /// Tempo to go on with as long as no beat can be found.
  void setFallback(float bpm) { _fallback = bpm / 60.0f; }

  const Music& music() const { return _music; }
  float bpm() const { return _hz * 60.0f; }
  float confidence() const { return _confidence; }
  bool locked() const { return _locked; }

  /// Raw material of the energy, for tuning.
  const float* mood() const { return _mood; }

private:
  static constexpr int kOctave = 48;            ///< steps per doubling of the tempo
  static constexpr int kTempos = 61;            ///< 70 .. 166 BPM; anything faster is danced at half speed
  static constexpr int kBank = kTempos + 4 * kOctave;  ///< from a quarter to four times the tempo
  static constexpr float kLowest = 70.0f / 60.0f;  ///< Hz
  static constexpr float kTick = 0.005f;        ///< time step of the bank, seconds
  static constexpr int kSlots = 64;             ///< the bar, 16 slots per beat

  enum Drum { Kick, Notes, Snare, Hats, kDrums };

  struct Phasor {
    float re, im;    ///< sum of all onsets, turning with its tempo
    float cr, ci;    ///< turn and fade per tick
  };
  Phasor _bank[kBank];
  float _bankSum = 0.0f;   ///< sum of all onsets, fading alike
  float _bankUsual = 0.0f; ///< its usual size; far below that there is nothing to learn (a break)
  float _prior[kTempos];
  bool _ready = false;

  float _last[16] = {};
  float _slow[kDrums] = {};   ///< usual size of the rises
  float _mean[kDrums] = {};   ///< mean of the last second, in units of _slow
  uint32_t _fed = 0;          ///< time of the last spectrum
  float _rest = 0.0f;
  bool _any = false;

  // the hits of the last seconds
  struct Hit {
    uint16_t ms;              ///< when, wraps around
    uint8_t power[kDrums];
  };
  static constexpr int kHits = 340;  ///< 8 seconds at 43 per second
  Hit _hits[kHits] = {};
  int _head = 0, _count = 0;

  // the clock
  double _beat = 0.0;         ///< may jump when the tracker changes its mind
  double _shown = 0.0;        ///< follows smoothly
  float _shownHz = 2.0f;
  float _fallback = 2.0f;     ///< Hz
  float _lost = 100.0f;       ///< seconds without a beat
  float _hz = 2.0f;
  uint32_t _ticked = 0;
  float _error = 0.0f;        ///< beats the clock is late
  float _confidence = 0.0f;
  bool _locked = false;
  float _steady = 0.0f;       ///< seconds the tempo has stayed the same
  float _rival = 0.0f;        ///< seconds another tempo has been better
  int _rivalBin = -1;
  float _scored = 0.0f;
  float _lead = 0.05f;

  // the bar
  float _slot[kDrums][kSlots] = {};
  float _shiftFor = 0.0f;     ///< evidence for another position
  int _shiftTo = 0;
  float _backbeat = 0.0f;     ///< 0..1: the snare plays on every second beat, as it should
  float _halfTime = 0.0f;     ///< seconds the snare has played only once per bar: counted twice too fast
  float _calm = 0.0f;         ///< seconds left in which the double tempo is no option

  // the mood
  float _loud = 0.0f, _loudest = 40.0f;
  float _bass = 0.0f, _bassUsual = 0.0f, _bassGone = 0.0f;
  float _mood[4] = {};        ///< rises per second, treble, bass, mean of all bands
  float _fullest = 30.0f;     ///< highest mean of all bands in the last minute or so
  float _energy = 0.3f;
  float _silent = 10.0f;
  float _sinceDrop = 100.0f;
  float _kick = 0.0f;
  bool _dropNow = false;

  Music _music;

  void prepare();
  void score(float dt);
  void collect(uint32_t now);
  void align(float dt);
  float strength(int tempo) const;
};

}  // namespace stickman
