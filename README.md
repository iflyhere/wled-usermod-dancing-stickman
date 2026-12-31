# Dancing Stickman

[![Test](https://github.com/iflyhere/wled-usermod-dancing-stickman/actions/workflows/test.yml/badge.svg)](https://github.com/iflyhere/wled-usermod-dancing-stickman/actions/workflows/test.yml)

A usermod for [WLED](https://github.com/wled/WLED) that puts a stick figure with a hat on your LED matrix. It listens to
your music, finds the beat and dances to it.

![A stick figure with a top hat moonwalks, throws its hat, does the floss, a backflip and plays air guitar](docs/stickman.gif)

*Made for a 64x64 HUB75 matrix. All pictures on this page were rendered on a PC with the code that runs on the ESP32.*

- **38 moves**, from hip sway to head spin. He has real joints: feet stay where they are put, knees and elbows bend the
  right way, and every step lands on the beat.
- **He hears the beat**, not just the volume: tempo, beat and bar are taken from the
  [AudioReactive](https://kno.wled.ge/advanced/audio-reactive/) usermod. Calm songs get calm moves, and a drop gets
  confetti and acrobatics.
- **12 hats** that sit loosely on his head. He tips them, throws them and catches them, and sometimes another one comes
  down.
- **A stage** with spotlights in the colours of your palette, a dance floor that lights up under his feet, a shadow, a
  reflection and streaks of light behind fast hands.
- **No music?** He dances to a tune in his head. Or he waits, taps his foot and finally falls asleep.
- **New Year's Eve**: countdown, fireworks and a party hat, all by himself.

| The crew | Midnight |
| :---: | :---: |
| ![Three stick figures dance next to each other](docs/crew.gif) | ![A countdown, then fireworks and the number of the new year](docs/midnight.gif) |

## Installation

You need an ESP32 or ESP32-S3 with a 2D matrix and WLED 16.0 or newer, built with
[PlatformIO](https://kno.wled.ge/advanced/compiling-wled/). (ESP32-S2 and C3 calculate without a floating point unit, which
is too slow for a dancer.) Add the usermod to your `platformio_override.ini`:

```ini
[platformio]
default_envs = my_matrix

[env:my_matrix]
extends = env:esp32s3dev_8MB_opi  ; the environment for your board
custom_usermods =
  ${env:esp32s3dev_8MB_opi.custom_usermods}
  https://github.com/iflyhere/wled-usermod-dancing-stickman.git#main
```

The second to last line keeps the usermods your board comes with. `audioreactive` should be one of them: without it he
only dances to the tune in his head.

After flashing there is a new 2D effect called **Dancing Stickman** in the list.

## Controls

| Control | What it does |
| --- | --- |
| Tempo | 60 to 180 BPM, for the time without music. With music he follows the song. |
| Energy | From relaxed to acrobatic. |
| Stage light | Brightness of spotlights and dance floor. 0 is a black stage. |
| Light trails | Length of the streaks behind hands and feet. |
| Hat | 0 picks one by itself, 1 is bare-headed, 2 to 13 are the hats below. |
| Crew | Two more dancers in the back. |
| Dance floor | Tiles, shadow and reflection. |
| Rest when quiet | When it is quiet he takes a rest. Otherwise he goes on dancing at the tempo above. |
| Colours | Body, hat and shoes. A black hat has its natural colours, black shoes are white. |
| Palette | Colours of the light, the confetti and the guitar. |

### Hats

![The twelve hats](docs/hats.png)

From 2 to 13: top hat, fedora, bowler, cap, cowboy hat, sombrero (first row), party hat, Santa hat, witch hat, crown,
Viking helmet, propeller hat (second row).

At 0 he starts with a top hat and may catch another one whenever he throws it. He also knows the calendar: Santa hat
until Boxing Day, party hat on New Year's Eve, witch hat in the week before Halloween, green bowler on St Patrick's Day.

### Moves

![All moves next to each other](docs/moves.gif)

`groove` `two step` `hip sway` `snaps` `arm wave` `disco point` `floss` `robot`\
`twist` `moonwalk` `egyptian` `sprinkler` `chicken` `letters` `swim` `raise roof`\
`claws` `poses` `swing` `jump` `running man` `charleston` `high kicks` `squat kicks`\
`horse ride` `air guitar` `dab` `hat tip` `hat toss` `spin` `cartwheel` `backflip`\
`head spin` `splits` `wait` `tap foot` `fix hat` `sleep`

He picks what fits the energy of the music, changes with the bar and does not repeat himself too soon.

## Wishes

Everything he can do can be asked for with the [JSON API](https://kno.wled.ge/interfaces/json-api/), so it also works
from presets, buttons and home automation. Send it to `/json/state` while the effect is running, or together with the
effect. Nobody remembers a wish for longer than three seconds.

| Wish | What happens |
| --- | --- |
| `{"stickman":{"move":"backflip"}}` | One backflip, on the next beat. |
| `{"stickman":{"move":"moonwalk","beats":16}}` | A move for 16 beats. Acrobatics are repeated until the time is over. |
| `{"stickman":{"confetti":true}}` | Confetti! |
| `{"stickman":{"countdown":10,"fireworks":60,"number":40}}` | Counts down from 10, then a minute of fireworks and a big 40. Happy birthday! |
| `{"stickman":{"fireworks":0}}` | The party is over, on New Year's Eve as well. |

What he is doing right now is in `/json/info`, and on the info page of WLED:

```json
"stickman": {"move": "charleston", "bpm": 126, "sure": 0.82, "energy": 0.64, "us": 6700}
```

`sure` says how clear the beat is (0 to 1), `us` is the time for one picture in microseconds.

## Settings

On the page *Config > Usermods*, below *DancingStickman*:

| Setting | Default | What it does |
| --- | --- | --- |
| `listen-in-background` | on | Follows the music while other effects are running, so that he knows the beat from his first step on. |
| `latency-ms` | 50 | Time between a sound and the light on the panel. Raise it when he is late, lower it when he is early. |
| `seasons` | on | Hats for the time of the year and the show at midnight on New Year's Eve. Needs the right time in WLED. |

At midnight he counts the last ten seconds of the year and shows ten minutes of fireworks. The effect just has to be on.

## What it costs

Measured on an ESP32-S3 at 240 MHz with a 64x64 HUB75 matrix:

| What | How much |
| --- | --- |
| One picture | 6 to 8 ms alone, 10 to 13 ms with the crew or with fireworks, 15 ms with both |
| Flash | 100 KB |
| RAM | 31 KB while the effect is on (24 KB for 32x32, 41 KB for 128x64) and 8 KB for listening |

The picture scales with the matrix. He looks best with 64 rows, 32 rows are fine as well, and with 16 rows you can still
see that somebody is having fun.

WLED draws 42 pictures per second by default. Set *Config > LED Preferences > Target refresh rate* to 60 and fast moves
get even smoother: he reaches 60 alone and about 50 with the crew.

## How he hears the beat

AudioReactive delivers 16 frequency bands, about 43 times per second. From these,
[`beat_tracker.cpp`](src/stickman/beat_tracker.cpp)

1. adds up all sudden rises for 253 tempos at the same time and takes the tempo in which they fit together best,
2. lays the last eight seconds over one bar to tell the beat from the off-beat and the one from the three,
3. keeps a clock on kick and snare, which runs on through breaks without drums.

The clock runs ahead of the music by the latency, so arms arrive at their pose when the drum sounds and not after it.

He can only follow what gets through the noise gate of AudioReactive. When the music is faint, for example because it plays
in the next room, the gate opens for the loudest notes only and he often has to guess. Then lower *Squelch* on the page
*Config > Usermods*, below *AudioReactive*, as far as the room allows: with music off, the info page should still say
"quiet". The panel he was made for runs with 3 instead of the default 10.

The tests play 21 invented songs, from ballad to drum and bass, through a simulated room and microphone, each of them also
with other tempos, melodies and loudness: he keeps the beat in 96 % of 168 variations. He also has to stay calm when people
are only talking. In a 25 minute recording of a real party playlist he followed the right tempo 92 % of the time.

## Development

Everything about dancing is in [`src/stickman`](src/stickman) and knows nothing about WLED. It runs on any PC with `g++`:

```sh
tests/run.sh                        # does he keep the beat, move without jerks and get along with WLED?
sim/build.sh film sheet listen      # builds the tools into sim/out/

# film the show without hardware
sim/out/film show.rgb --seconds 10 --bpm 124 --crew --at "0:charleston:8" --at "7:backflip"
ffmpeg -f rawvideo -pix_fmt rgb24 -s 64x64 -r 30 -i show.rgb -vf scale=640:640:flags=neighbor show.mp4
```

`sim/record.py` records what your own AudioReactive hears, `sim/out/listen` shows what the beat tracker makes of it, and
`sim/gifs.sh` renders the pictures of this page.

A new move is a small function in [`moves.cpp`](src/stickman/moves.cpp) that says where hands, feet, hips and head are at a
given beat, plus one line in the table at the end of the file. The test tells you when it dislocates a joint, and
`sim/out/sheet moves.ppm "my move"` shows it picture by picture. Pull requests with new dances are welcome!

## License

[MIT](LICENSE)
