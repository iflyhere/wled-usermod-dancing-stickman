#!/bin/sh
# Builds and runs all tests. Needs nothing but g++.
set -e
cd "$(dirname "$0")/.."
mkdir -p sim/out
# WLED 16 compiles usermods as C++11
g++ -std=gnu++11 -Wall -Wextra -fsyntax-only src/stickman/*.cpp
g++ -std=c++17 -O2 -Wall -Wextra -pthread -o sim/out/test_beat tests/test_beat.cpp src/stickman/beat_tracker.cpp
g++ -std=c++17 -O2 -Wall -Wextra -o sim/out/test_motion tests/test_motion.cpp src/stickman/*.cpp
echo "--- does the clock find the beat?"
sim/out/test_beat
echo "--- the same songs with other tempos, melodies and rooms"
sim/out/test_beat --sweep 8
echo "--- does the dancer move smoothly?"
sim/out/test_motion
