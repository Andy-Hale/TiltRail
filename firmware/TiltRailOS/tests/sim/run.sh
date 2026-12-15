#!/bin/bash
# Play the simulator's scenarios and report what failed. Run build.sh first.
#   ./run.sh e2            every scenario, with the E2's firmware
#   ./run.sh e2 recall     only this one
#   ./run.sh e2 all 7      every scenario, with another random seed
# The screens, sounds and serial text of each scenario are left in build/out_e2.
cd "$(dirname "$0")" || exit 1
export SIM=build/sim_${1:-e2} SIM_OUT=build/out_${1:-e2} SEED=$3
WHAT=${2:-all}
mkdir -p "$SIM_OUT"

play() { "$SIM" "$1" $SEED > "$SIM_OUT/$1.txt" 2>&1; echo "exit $?" >> "$SIM_OUT/$1.txt"; }
export -f play
if [ "$WHAT" != all ]; then
  [ -f "$SIM_OUT/nvs_calibrated.txt" ] || play first_boot
  play "$WHAT"; cat "$SIM_OUT/$WHAT.txt"; grep -q "^exit 0$" "$SIM_OUT/$WHAT.txt"; exit
fi

rm -rf "$SIM_OUT"; mkdir -p "$SIM_OUT"
play first_boot; play new_rails          # the others start from the calibrations these two save
"$SIM" | grep -v "^first_boot$\|^new_rails$" | xargs -P "$(getconf _NPROCESSORS_ONLN)" -I{} bash -c 'play {}'

BAD=""
for s in $("$SIM"); do
  grep -h "checks," "$SIM_OUT/$s.txt"
  grep -q "^exit 0$" "$SIM_OUT/$s.txt" || BAD="$BAD $s"
done
[ -z "$BAD" ] && { echo "All scenarios passed."; exit 0; }
echo "--- failed ---"
for s in $BAD; do echo "$s:"; grep -h "FAIL:\|FINDING\|ERROR\|runtime error\|^exit" "$SIM_OUT/$s.txt" | sort | uniq -c | head -20; done
exit 1
