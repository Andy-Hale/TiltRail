#!/bin/bash
# make_release.command - get one TiltRail OS version ready to publish as a GitHub release.
#
# It signs each device's firmware file with the private update key and writes
# manifest.json. A TiltRail (v9.0.0 or later) installs an update only if the file's
# signature was made with this key.
#
#   Double-click this file (macOS), or run:  tools/make_release.command v9.0.0
#
# It reads   builds/<version>/tiltrail-g2.bin, tiltrail-e2.bin, tiltrail-s3.bin
# and writes builds/<version>/release/  (the three .bin files and manifest.json).
# It uploads nothing. To publish: on github.com/Andy-Hale/TiltRail make a release with the
# tag <version> and attach the four files from the release folder.
#
# Needs only what a Mac already has: bash, openssl, shasum.
cd "$(dirname "$0")/.." || exit 1
KEY=keys/tiltrail_update_private_key.pem
PUB=keys/tiltrail_update_public_key.pem
if [ ! -f "$KEY" ]; then echo "The private key is missing: $KEY"; echo "Without it no update can be signed. Restore it from your backup."; exit 1; fi

V="$1"
if [ -z "$V" ]; then
  echo "Versions in builds/:"; ls builds | grep '^v' | sed 's/^/   /'
  printf "Which version? (for example v9.0.0): "; read -r V
fi
D="builds/$V"
if [ ! -d "$D" ]; then echo "No folder $D"; exit 1; fi
printf "One line about this release (shown nowhere yet; plain letters): "; read -r NOTES
NOTES=$(printf '%s' "$NOTES" | tr -d '"\\{}' | cut -c1-80)
MIN="v9.0.0"      # the oldest firmware that can take this update over WiFi (older ones update by USB)

OUT="$D/release"; mkdir -p "$OUT"
{
  printf '{ "version": "%s", "min": "%s", "notes": "%s"' "$V" "$MIN" "$NOTES"
  for dev in g2 e2 s3; do
    F="$D/tiltrail-$dev.bin"
    if [ ! -f "$F" ]; then echo "missing $F" >&2; continue; fi
    cp "$F" "$OUT/tiltrail-$dev.bin"
    SIZE=$(wc -c < "$F" | tr -d ' ')
    SHA=$(shasum -a 256 "$F" | cut -d' ' -f1)
    SIG=$(openssl dgst -sha256 -sign "$KEY" "$F" | openssl base64 -A)
    [ -n "$SIG" ] || { echo "signing failed for $F" >&2; exit 1; }
    printf '%s' "$SIG" | openssl base64 -d -A | openssl dgst -sha256 -verify "$PUB" -signature /dev/stdin "$F" >/dev/null || { echo "the signature of $F does not verify" >&2; exit 1; }
    printf ',\n  "%s": { "file": "tiltrail-%s.bin", "size": %s, "sha256": "%s", "sig": "%s" }' "$dev" "$dev" "$SIZE" "$SHA" "$SIG"
    echo "signed tiltrail-$dev.bin ($SIZE bytes)" >&2
  done
  printf '\n}\n'
} > "$OUT/manifest.json" || exit 1
echo
echo "Ready in $OUT:"; ls "$OUT" | sed 's/^/   /'
echo
echo "To publish: make a GitHub release with the tag $V and attach these files."
echo "Do this only after a board of each kind has run $V."
