#!/usr/bin/env python3
"""Writes shell/rco/texture/focus_glow.png: 128x128 soft white glow (straight alpha) drawn behind the selected item's
icon, about 1:1 (user: the 64 px DXT5 one stretched to ~125 px was blocky). A plain PNG in the rco. Standard library only."""
import os, struct, zlib

N = 128
def alpha(x, y):
    dx, dy = (x + 0.5 - N / 2) / (N / 2), (y + 0.5 - N / 2) / (N / 2)
    d = (dx * dx + dy * dy) ** 0.5
    return 0 if d >= 1 else int(round(230 * (1 - d) ** 2.2))

raw = b"".join(b"\0" + b"".join(bytes((255, 255, 255, alpha(x, y))) for x in range(N)) for y in range(N))
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "focus_glow.png")
open(out, "wb").write(png)
print(out, len(png), "bytes")
