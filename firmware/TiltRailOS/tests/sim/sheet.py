#!/usr/bin/env python3
"""contact sheets from the simulator's frames: sheet.py <outdir> [scenario-prefix] [cols]"""
import sys, pathlib
from PIL import Image, ImageDraw
out = pathlib.Path(sys.argv[1]); pref = sys.argv[2] if len(sys.argv) > 2 else ""; cols = int(sys.argv[3]) if len(sys.argv) > 3 else 4
rows = [l.rstrip("\n").split("\t") for l in (out / "index.txt").read_text().splitlines()]
rows = [r for r in rows if pathlib.Path(r[0]).name.startswith(pref)]
if not rows: sys.exit("no frames")
W, H, PAD = 262, 158, 16
per = cols * 5
for s in range(0, len(rows), per):
    chunk = rows[s:s + per]
    n = len(chunk); r = (n + cols - 1) // cols
    sheet = Image.new("RGB", (cols * (W + 6), r * (H + PAD + 6)), (40, 40, 40))
    d = ImageDraw.Draw(sheet)
    for i, (path, label) in enumerate(chunk):
        im = Image.open(path)
        x, y = (i % cols) * (W + 6) + 3, (i // cols) * (H + PAD + 6) + 3
        sheet.paste(im, (x, y)); d.text((x + 2, y + H + 2), label[:44], fill=(255, 255, 255))
    name = out / f"sheet_{pref or 'all'}_{s // per}.png"
    sheet.save(name); print(name)
