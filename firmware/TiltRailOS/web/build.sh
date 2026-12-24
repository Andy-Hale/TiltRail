#!/bin/bash
# Builds the playable TiltRail for the web page, into docs/play.
# Needs Emscripten (https://emscripten.org), the U8g2 library (in the Arduino libraries folder, or set
# U8G2 to its folder) and python3. To try it, open docs/play/index.html.
set -e
cd "$(dirname "$0")"
OUT=${1:-../../../docs/play}
export U8G2=${U8G2:-$(arduino-cli config get directories.user)/libraries/U8g2}
mkdir -p build "$OUT"
CC=emcc AR=emar ../tests/sim/u8g2.sh build
em++ -std=gnu++17 -O3 -w -fno-exceptions -DDEVICE=DEV_E2 -I ../tests/sim/mock -I "$U8G2/src/clib" web.cpp build/libu8g2.a \
  -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sSTACK_SIZE=262144 -sALLOW_MEMORY_GROWTH -sFILESYSTEM=0 \
  -sMODULARIZE -sEXPORT_NAME=createTiltRail -sENVIRONMENT=web -sSINGLE_FILE -o "$OUT/tiltrail.js"
cp index.html pictures/*.webp pictures/hand-license.txt "$OUT/"
cp "$U8G2/LICENSE" "$OUT/U8g2-license.txt"
ls -l "$OUT"
