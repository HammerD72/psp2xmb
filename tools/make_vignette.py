#!/usr/bin/env python3
"""Writes shell/rco/texture/vignette.png: the PS3's soft darkening toward the
screen edges, as a small black texture whose alpha grows from the centre
out (an ellipse the screen's shape). The rco stretches it to 960x544 behind
the XMB (bilinear, so 48x27 is enough for a smooth gradient: 5 KB of pool).
Straight alpha, standard library only."""
import os, struct, zlib

W, H = 48, 27
EDGE = 0.30      # alpha at the middle of each edge
CORNER = 0.45    # alpha cap (corners)
INNER = 0.55     # no darkening inside this ellipse radius

def smooth(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)

raw = b""
for y in range(H):
    raw += b"\x00"
    for x in range(W):
        u = (x + 0.5) / W * 2 - 1
        v = (y + 0.5) / H * 2 - 1
        r = (u * u + v * v) ** 0.5          # 1.0 at the middle of an edge, 1.41 at a corner
        a = min(CORNER, EDGE * smooth(INNER, 1.0, r) + (CORNER - EDGE) * smooth(1.0, 1.41, r))
        raw += bytes((0, 0, 0, int(a * 255 + 0.5)))

def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "vignette.png")
open(out, "wb").write(png)
print(out, len(png), "bytes,", W, "x", H)
