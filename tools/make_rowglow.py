#!/usr/bin/env python3
"""Writes shell/rco/texture/row_glow.png: the PS3 soft white glow behind the
selected row of the Triangle / settings lists, stretched to 360x44.
96x24 uncompressed PNG (9 KB of pool): the old 64x16 DXT5 gxt looked
blocky stretched (user). A thin bar with a wide gaussian falloff that
reaches ~0 at the texture's edges, white, straight alpha. Stdlib only."""
import math, os, struct, zlib
W, H = 96, 24
X0, X1, YC = 22, 74, 12.0      # inner bar (texture px)
SX, SY = 7.0, 4.2              # falloff sigma (texture px): about 26 x 8 px on screen
rows = []
for y in range(H):
    r = b"\0"
    for x in range(W):
        dx = max(X0 - (x + .5), 0, (x + .5) - X1)
        dy = (y + .5) - YC
        a = math.exp(-(dx * dx) / (2 * SX * SX) - (dy * dy) / (2 * SY * SY))
        r += bytes((255, 255, 255, int(round(a * 255))))
    rows.append(r)
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b"")
out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "row_glow.png")
open(out, "wb").write(png)
print(out, len(png), "bytes")
