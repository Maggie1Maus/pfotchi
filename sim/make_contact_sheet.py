#!/usr/bin/env python3
"""Fasst die Vorschaubilder aus sim/out/*.ppm zu einer Übersicht zusammen (sim/out/vorschau.png)."""
import glob
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
files = sorted(glob.glob(os.path.join(HERE, "out", "*.ppm")))
if not files:
    raise SystemExit("keine Bilder gefunden – erst ./preview_bin ausführen")
cols = 4
rows = (len(files) + cols - 1) // cols
pad = 16
W, H = 320, 240
sheet = Image.new("RGB", (cols * (W + pad) + pad, rows * (H + pad) + pad), (52, 46, 60))
for i, f in enumerate(files):
    im = Image.open(f).convert("RGB")
    im.save(f[:-4] + ".png")
    x = pad + (i % cols) * (W + pad)
    y = pad + (i // cols) * (H + pad)
    sheet.paste(im, (x, y))
out = os.path.join(HERE, "out", "vorschau.png")
sheet.save(out)
print("  ", os.path.relpath(out))
