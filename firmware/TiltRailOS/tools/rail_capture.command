#!/bin/bash
# TiltRail raw capture (macOS). Double-click this file with the TiltRail plugged in by USB.
# It sends the console command L, saves the 6 s of samples the device prints, and puts the
# file in TiltRailOS/captures/. Close the Arduino Serial Monitor first: only one program
# can read the USB port at a time.
# Needs TiltRail OS v8.1.0 or newer. Uses nothing that is not already on a Mac.
cd "$(dirname "$0")/.." || exit 1
PORT=$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)
if [ -z "$PORT" ]; then
  echo "No TiltRail found on USB. Plug it in, close the Arduino Serial Monitor, and run this again."
  read -n 1 -s -r -p "Press any key to close."; exit 1
fi
echo "TiltRail on $PORT"
echo "What is this capture? A few words, for the file name (example: dirty-left-roll)."
read -r -p "Label: " LABEL
LABEL=$(echo "$LABEL" | tr -cs 'A-Za-z0-9_-' '-' | sed 's/^-*//; s/-*$//')
[ -z "$LABEL" ] && LABEL="capture"
mkdir -p captures
OUT="captures/$(date +%Y%m%d_%H%M%S)_$LABEL.csv"
exec 3<>"$PORT" || { echo "Could not open $PORT. Is the Serial Monitor still open?"; read -n 1 -s -r -p "Press any key to close."; exit 1; }
stty -f "$PORT" 115200 raw -echo
cat <&3 > "$OUT" &
CAT=$!
sleep 0.5
echo "Recording starts in 2 seconds. Roll the ball for 6 seconds."
sleep 2
printf 'L' >&3
for s in 6 5 4 3 2 1; do echo "  $s"; sleep 1; done
echo "Saving..."
for t in 1 2 3 4 5 6 7 8 9 10 11 12; do
  sleep 1
  grep -q '^#END' "$OUT" 2>/dev/null && break
done
kill $CAT 2>/dev/null
exec 3>&-
if grep -q '^#END' "$OUT" 2>/dev/null; then
  N=$(grep -c '^[0-9]' "$OUT")
  echo "Saved $N samples to TiltRailOS/$OUT"
else
  echo "The capture did not finish. The file may be incomplete: TiltRailOS/$OUT"
  echo "Check that the device runs v8.1.0 or newer, and that no other program has the port open."
fi
read -n 1 -s -r -p "Press any key to close."
