#!/bin/bash
# Checks the firmware's real Score Sync signing code against the relay.
#
# The simulator can't run the signing code, because it needs the mbedtls library. So this test cuts it
# out of internet.h (the lines between ">>> SYNC CRYPTO" and "<<< SYNC CRYPTO"), builds it with mbedtls,
# signs a request that the firmware wrote in the simulator, and hands it to the relay's own code (run
# with Node, and with a pretend GitHub).
#
#   usage: tests/crypto/run.sh <mbedtls source folder, built with "make lib"> <TiltRail-scores/relay/src/index.js> <simulator output folder>
#   e.g.   tests/crypto/run.sh ~/mbedtls ~/TiltRail-scores/relay/src/index.js tests/sim/build/out_e2
# The scenario "score_sync" must have been played: it writes sync_post_body.json and sync_post_signed.txt.
# Needs g++, Node 20 or newer, and mbedtls 3.6 (git clone -b v3.6.4 --recurse-submodules https://github.com/Mbed-TLS/mbedtls; make lib).
set -e
MBED=$(realpath "$1"); RELAY=$(realpath "$2"); OUT=$(realpath "$3")
cd "$(dirname "$0")"
[ -f "$MBED/library/libmbedcrypto.a" ] || { echo "no built mbedtls in $MBED"; exit 2; }
T=$(mktemp -d)
awk '/>>> SYNC CRYPTO/{on=1} on{print} /<<< SYNC CRYPTO/{on=0}' ../../*.h > "$T/gen.inc"
[ -s "$T/gen.inc" ] || { echo "the SYNC CRYPTO marks are missing in the firmware"; exit 2; }
g++ -std=c++17 -Wall -Wextra -I"$MBED/include" -I"$T" harness.cpp "$MBED/library/libmbedcrypto.a" -o "$T/harness"
"$T/harness" "$(cat "$OUT/sync_post_signed.txt")" > "$T/key.json"
node check.mjs "$RELAY" "$T/key.json" "$OUT/sync_post_body.json" "$OUT/sync_post_signed.txt"
echo "PASS"
