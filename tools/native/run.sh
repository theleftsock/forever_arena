#!/bin/sh
# Compile the ESP game logic (esp/src/game.cpp, data.cpp) natively and run 1000 rounds.
# Usage: sh tools/native/run.sh [seed]
D=$(cd "$(dirname "$0")" && pwd); E="$D/../../esp/src"
c++ -std=c++17 -O2 -Wall -Wno-vla-cxx-extension -I"$D" -I"$E" "$D/sim.cpp" "$E/game.cpp" "$E/data.cpp" -o "$D/sim" && "$D/sim" "${1:-1}"
