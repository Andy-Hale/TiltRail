#!/bin/bash
# Compile the real U8g2 drawing library into <folder>/libu8g2.a, for the simulator.
# Only the fonts the sketch uses go in: all of U8g2's fonts together are 30 MB of C.
#   usage: u8g2.sh <folder>
set -e
OUT=$(cd "${1:?usage: u8g2.sh <folder>}" && pwd)
cd "$(dirname "$0")"
CC=${CC:-cc}; AR=${AR:-ar}
U8G2=${U8G2:-$(arduino-cli config get directories.user)/libraries/U8g2}
[ -f "$U8G2/src/clib/u8g2.h" ] || { echo "The U8g2 library is not in $U8G2. Install it, or set U8G2 to its folder."; exit 1; }

FONTS=$(grep -oh 'u8g2_font_[A-Za-z0-9_]*' ../../*.ino $(ls ../../*.h 2>/dev/null) | sort -u)
[ -f "$OUT/libu8g2.a" ] && [ "$FONTS" = "$(cat "$OUT/fonts.txt")" ] && exit 0      # built before, same fonts

python3 - "$U8G2/src/clib/u8g2_fonts.c" "$OUT/fonts.c" $FONTS <<'PY'
import re, sys
source = open(sys.argv[1], encoding="latin-1").read()
with open(sys.argv[2], "w", encoding="latin-1") as out:
    out.write('#include "u8g2.h"\n')
    for name in sys.argv[3:]:
        found = re.search(r"const uint8_t " + name + r"\[\d+\] U8G2_FONT_SECTION.*?;\n", source, re.S)
        if not found:
            sys.exit("font not found in u8g2_fonts.c: " + name)
        out.write(found.group(0))
PY

mkdir -p "$OUT/u8g2"
rm -f "$OUT"/u8g2/*.o "$OUT/libu8g2.a"
for f in "$U8G2"/src/clib/*.c "$OUT/fonts.c"; do
  case "$f" in */u8g2_fonts.c|*/u8x8_fonts.c) continue;; esac
  # ARDUINO must be set as in mock/Arduino.h: it changes the layout of U8g2's structs. The prefix map
  # keeps the path to your own folders out of the web page.
  $CC -O1 -w -DARDUINO=10800 -ffile-prefix-map="$U8G2"=U8g2 -I "$U8G2/src/clib" -c "$f" -o "$OUT/u8g2/$(basename "${f%.c}").o"
done
$AR rcs "$OUT/libu8g2.a" "$OUT"/u8g2/*.o
echo "$FONTS" > "$OUT/fonts.txt"
