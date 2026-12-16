#!/bin/bash
# Builds the simulator: the real firmware, compiled to run on this computer.
#   ./build.sh            for the E2
#   ./build.sh e2 g2 s3   for every device (s3 is the bare board on a workbench)
# Needs the U8g2 library (in the Arduino libraries folder, or set U8G2 to its folder), a C++ compiler
# and python3.
set -e
cd "$(dirname "$0")"
mkdir -p build
export U8G2=${U8G2:-$(arduino-cli config get directories.user)/libraries/U8g2}
./u8g2.sh build

for NAME in "${@:-e2}"; do
  case $NAME in
    e2) DEVICE=DEV_E2 ;;
    g2) DEVICE=DEV_G2 ;;
    s3) DEVICE=DEV_BENCH ;;
    *)  echo "no such device: $NAME"; exit 1 ;;
  esac
  c++ -std=gnu++17 -O1 -g -w -fsanitize=address,undefined -fno-omit-frame-pointer -DDEVICE=$DEVICE \
    -I mock -I "$U8G2/src/clib" main.cpp build/libu8g2.a -o "build/sim_$NAME"
  echo "built build/sim_$NAME"
done
