#!/usr/bin/env python3
"""Writes shell/rco/texture/bolt.png: the small white lightning bolt shown
left of the battery % while charging (steady, no pulse: user). 12x18, about
the clock text's height, with a soft dark shadow like the text's so it
reads over any wave. 4x4 supersampled, straight alpha, stdlib only."""
import os, struct, zlib
W, H, SS = 12, 18, 4
# bolt outline (texture px), clockwise: top right, down-left to the middle, step right, down to the tip
P = [(7.6, 1.5), (2.4, 9.6), (5.6, 9.6), (4.2, 16.5), (9.6, 7.6), (6.3, 7.6)]

def inside(x, y, poly):
    c = False
    for i in range(len(poly)):
        (x1, y1), (x2, y2) = poly[i], poly[(i + 1) % len(poly)]
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            c = not c
    return c

def cover(poly, dx=0.0, dy=0.0):
    out = []
    for y in range(H):
        row = []
        for x in range(W):
            s = 0
            for j in range(SS):
                for i in range(SS):
                    s += inside(x + (i + .5) / SS - dx, y + (j + .5) / SS - dy, poly)
            row.append(s / (SS * SS))
        out.append(row)
    return out

bolt = cover(P)
shadow = cover(P, 0.6, 0.6)
# blur the shadow a little (3x3 box)
sh = [[sum(shadow[yy][xx] for yy in range(max(0, y - 1), min(H, y + 2)) for xx in range(max(0, x - 1), min(W, x + 2))) / 9
       for x in range(W)] for y in range(H)]
raw = b""
for y in range(H):
    raw += b"\0"
    for x in range(W):
        b, s = bolt[y][x], sh[y][x] * 0.3  # faint (user: 0.75 stuck out)
        a = b + s * (1 - b)
        v = int(255 * (b / a) + 0.5) if a > 0 else 0
        raw += bytes((v, v, v, int(a * 255 + 0.5)))
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "bolt.png")
open(out, "wb").write(png)
print(out, len(png), "bytes")
