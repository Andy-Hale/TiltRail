#!/bin/bash
# build_all.sh - compile TiltRail OS for every device and fill builds/<version>/.
#   usage: tools/build_all.sh <version, e.g. v9.0.0> [path to arduino-cli]
# Needs arduino-cli with "esp32 by Espressif" 3.3.x and the U8g2 library.
# Makes, in builds/<version>/:
#   TiltRailOS_G2/, TiltRailOS_E2/   the sketch with DEVICE already set (open in the Arduino IDE and upload)
#   tiltrail-g2.bin, -e2.bin, -s3.bin            app images (what Check Update installs)
#   tiltrail-*_blank-board_16MB.bin               whole-flash images for a blank board (they erase saved data)
#   compile_log_*.txt                             compiler output, all warnings on
set -e
V=${1:?version, e.g. v9.0.0}
CLI=${2:-arduino-cli}
cd "$(dirname "$0")/.."
grep -q "^#define FW_NUMBER \"$V\"" TiltRailOS.ino || { echo "TiltRailOS.ino is not $V (see FW_NUMBER)"; exit 1; }
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi"
OUT="builds/$V"; mkdir -p "$OUT"
TMP=$(mktemp -d)
for K in g2:DEV_G2:G2 e2:DEV_E2:E2 s3:DEV_BENCH:; do
  k=${K%%:*}; R=${K#*:}; D=${R%%:*}; N=${R##*:}
  if [ -n "$N" ]; then S="$OUT/TiltRailOS_$N"; INO="$S/TiltRailOS_$N.ino"; else S="$TMP/TiltRailOS"; INO="$S/TiltRailOS.ino"; fi
  rm -rf "$S"; mkdir -p "$S"
  sed "s/^#define DEVICE DEV_[A-Z0-9]*$/#define DEVICE $D/" TiltRailOS.ino > "$INO"
  grep -q "^#define DEVICE $D$" "$INO" || { echo "the DEVICE line was not found"; exit 1; }
  if [ -d src ]; then cp -r src "$S/src"; fi
  B="$TMP/build_$k"
  if "$CLI" compile --fqbn "$FQBN" --warnings all --build-path "$B" "$S" > "$OUT/compile_log_$k.txt" 2>&1; then
    cp "$B/$(basename "$INO").bin" "$OUT/tiltrail-$k.bin"
    cp "$B/$(basename "$INO").merged.bin" "$OUT/tiltrail-${k}_blank-board_16MB.bin"
    echo "$k: $(wc -c < "$OUT/tiltrail-$k.bin") bytes, $(grep -ci 'warning' "$OUT/compile_log_$k.txt") warning lines"
  else
    echo "$k: COMPILE FAILED - see $OUT/compile_log_$k.txt"; tail -30 "$OUT/compile_log_$k.txt"; exit 1
  fi
done
rm -rf "$TMP"
