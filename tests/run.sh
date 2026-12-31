#!/bin/sh
# Builds and runs all tests. Needs nothing but g++.
set -e
cd "$(dirname "$0")/.."
out=sim/out
mkdir -p $out
# WLED 16 compiles usermods as C++11
g++ -std=gnu++11 -Wall -Wextra -fsyntax-only src/stickman/*.cpp

g++ -std=c++17 -O2 -Wall -Wextra -pthread -o $out/test_beat tests/test_beat.cpp src/stickman/beat_tracker.cpp &
g++ -std=c++17 -O2 -Wall -Wextra -o $out/test_motion tests/test_motion.cpp src/stickman/*.cpp &
g++ -std=c++17 -O2 -Wall -Wextra -fsanitize=address,undefined -Itests/fake -o $out/test_usermod tests/test_usermod.cpp src/stickman/*.cpp &
wait

failed=0
finish() {  # process, title, file with its output
  wait "$1" || failed=1
  echo "--- $2"
  cat "$3"
}
$out/test_motion > $out/motion.txt 2>&1 & motion=$!
$out/test_usermod > $out/usermod.txt 2>&1 & usermod=$!
{ $out/test_beat && $out/test_beat --sweep 8; } > $out/beat.txt 2>&1 & beat=$!
finish $beat "does the clock find the beat? Also with other tempos, melodies and rooms?" $out/beat.txt
finish $motion "does the dancer move smoothly?" $out/motion.txt
finish $usermod "does he get along with WLED?" $out/usermod.txt
exit $failed
