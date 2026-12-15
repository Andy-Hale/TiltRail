#!/bin/bash
# Build the simulator: the real firmware, compiled to run on this computer.
#   ./build.sh            for the E2
#   ./build.sh e2 g2 s3   for every device (s3 is the bench board)
# Needs arduino-cli with the esp32 core and the U8g2 library, a C++ compiler and python3.
set -e
cd "$(dirname "$0")"
mkdir -p build
U8G2=${U8G2:-$(arduino-cli config get directories.user)/libraries/U8g2}
export U8G2
./u8g2.sh build

build() {
  case $1 in
    e2) DEVICE=DEV_E2 ;;
    g2) DEVICE=DEV_G2 ;;
    s3) DEVICE=DEV_BENCH ;;
    *)  echo "no such device: $1"; exit 1 ;;
  esac
  SKETCH=build/$1/TiltRailOS
  rm -rf "$SKETCH"; mkdir -p "$SKETCH"
  cp -R ../../src "$SKETCH/"
  sed "s/^#define DEVICE DEV_[A-Z0-9]*$/#define DEVICE $DEVICE/" ../../TiltRailOS.ino > "$SKETCH/TiltRailOS.ino"
  grep -q "^#define DEVICE $DEVICE$" "$SKETCH/TiltRailOS.ino" || { echo "the DEVICE line was not found"; exit 1; }
  arduino-cli compile --fqbn esp32:esp32:esp32s3 --preprocess "$SKETCH" > "build/TiltRailOS_$1.cpp"
  c++ -std=gnu++17 -O1 -g -w -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DSKETCH="\"build/TiltRailOS_$1.cpp\"" -I mock -I "$U8G2/src/clib" -I . -I ../.. \
    sim_main.cpp build/libu8g2.a -o "build/sim_$1"
  echo "built build/sim_$1"
}
for d in "${@:-e2}"; do build "$d"; done
