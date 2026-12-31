#!/bin/sh
# Builds the simulator tools into sim/out/.
set -e
cd "$(dirname "$0")"
mkdir -p out
for tool in "$@"; do
  g++ -std=c++17 -O2 -Wall -Wextra -Wdouble-promotion -o "out/$tool" "$tool.cpp" ../src/stickman/*.cpp
done
