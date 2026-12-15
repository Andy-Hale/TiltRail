#!/usr/bin/env python3
"""Build src/zen_sounds.h: the interface sounds a TiltRail with a speaker plays.

The sounds are the "Zen" set of UI SFX (https://uisfx.com, github.com/romainsimon/uisfx).
Its audio files are dedicated to the public domain (CC0 1.0), so they can be copied into
this open-source project with no conditions. Thank you, UI SFX.

  usage: python3 tools/make_sounds.py <path to a checkout of the uisfx repository>
  needs: ffmpeg

Each sound is turned into 22,050 Hz mono, trimmed (leading silence, and the tail below
1 % of its peak), faded out over 5 ms, scaled so its peak is 95 % of full scale, and
stored as 8-bit mu-law (one byte per sample; the firmware expands it to 16 bits).
"""
import math, os, struct, subprocess, sys

SR = 22050
# name in the firmware  <-  UI SFX cue
SOUNDS = [
    ("HOVER", "hover"), ("SELECT", "select"), ("BACK", "back"), ("PLACE", "press"),
    ("ERROR", "error"), ("CANCEL", "cancel"), ("SUCCESS", "success"), ("TICK", "progress-step"),
    ("GO", "start"), ("READY", "focus"), ("STEP", "check"), ("POINT", "bonus"),
    ("BEST", "achievement"), ("OVER", "complete"), ("WARN", "warning"), ("WAKE", "wake"),
    ("SLEEP", "sleep"), ("PLUG", "connect"), ("UNPLUG", "disconnect"), ("ON", "toggle-on"),
    ("OFF", "toggle-off"), ("VOLUME", "volume-change"), ("LEVEL", "level-up"), ("OPEN", "open"),
]

def ulaw(x):                       # x: -1..1  ->  one byte (G.711 mu-law, mu = 255)
    s = 0x80 if x < 0 else 0
    m = math.log1p(255.0 * min(abs(x), 1.0)) / math.log(256.0)
    return s | min(127, int(m * 127.0 + 0.5))

def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    src = os.path.join(sys.argv[1], "packages", "uisfx", "sounds", "zen")
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = ["// zen_sounds.h - made by tools/make_sounds.py. Do not edit by hand.",
           "// The interface sounds for a TiltRail with a speaker: the \"Zen\" set of UI SFX",
           "// (https://uisfx.com), whose audio is in the public domain (CC0 1.0).",
           "// 22,050 Hz mono, 8-bit mu-law, peak at 95 % of full scale.",
           "#pragma once", "#include <stdint.h>", ""]
    table, total = [], 0
    for name, cue in SOUNDS:
        raw = subprocess.run(["ffmpeg", "-v", "error", "-i", os.path.join(src, cue + ".ogg"),
                              "-ac", "1", "-ar", str(SR), "-f", "s16le", "-"],
                             capture_output=True, check=True).stdout
        a = [v / 32768.0 for v in struct.unpack("<%dh" % (len(raw) // 2), raw)]
        pk = max(abs(v) for v in a)
        first = next(i for i, v in enumerate(a) if abs(v) > 0.002 * pk)
        last = max(i for i, v in enumerate(a) if abs(v) > 0.01 * pk)
        a = a[max(0, first - 4):min(len(a), last + 110)]
        fade = min(110, len(a))
        for i in range(fade):
            a[len(a) - 1 - i] *= i / fade
        g = 0.95 / pk
        data = bytes(ulaw(v * g) for v in a)
        total += len(data)
        out.append("// %s: UI SFX Zen \"%s\", %d ms" % (name, cue, len(data) * 1000 // SR))
        out.append("const uint8_t ZEN_%s[%d] = {" % (name, len(data)))
        for i in range(0, len(data), 32):
            out.append(",".join(str(b) for b in data[i:i + 32]) + ",")
        out.append("};")
        table.append("  {ZEN_%s, %d}," % (name, len(data)))
    out += ["", "struct ZenSound { const uint8_t* data; uint32_t len; };",
            "// in the order of the firmware's CUE_ list",
            "const ZenSound ZEN_SOUNDS[%d] = {" % len(SOUNDS)] + table + ["};",
            "const int ZEN_COUNT = %d;" % len(SOUNDS), "const int ZEN_RATE = %d;" % SR, ""]
    os.makedirs(os.path.join(here, "src"), exist_ok=True)
    path = os.path.join(here, "src", "zen_sounds.h")
    open(path, "w").write("\n".join(out))
    print("%s: %d sounds, %d bytes of audio, %d bytes of text" % (path, len(SOUNDS), total, os.path.getsize(path)))

main()
