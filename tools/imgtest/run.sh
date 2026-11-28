#!/bin/sh
# Compile esp/src/images.cpp natively against the real GIF/JPG decoders with a fake 240x240 screen.
# Writes <image>.png per test file into tools/imgtest/. Needs `pio run` in esp/ once (for the libraries).
# Usage: sh tools/imgtest/run.sh
D=$(cd "$(dirname "$0")" && pwd); E="$D/../../esp"; L="$E/.pio/libdeps/smalltv_ultra"
cd "$D" || exit 1
cc -c -O1 -w -I"$L/TJpg_Decoder/src" "$L/TJpg_Decoder/src/tjpgd.c" -o tjpgd.o &&
c++ -std=c++17 -O1 -w -I"$D/stub" -I"$E/src" -I"$L/AnimatedGIF/src" -I"$L/TJpg_Decoder/src" \
  "$L/AnimatedGIF/src/AnimatedGIF.cpp" "$E/src/images.cpp" main.cpp tjpgd.o -lz -o imgtest && ./imgtest
