#!/usr/bin/env python3
"""Writes shell/rco/texture/btn_triangle.png, btn_circle.png, btn_cross.png:
the PlayStation button symbols for the hint line (the system fonts don't
have them in normal text). 24x24, the classic colours on a soft dark disc
so they read over any wave; 4x4 supersampled. Straight alpha, stdlib only."""
import math, os, struct, zlib

N, SS = 24, 4
COL = {"triangle": (64, 226, 160), "circle": (255, 102, 102), "cross": (124, 178, 232)}

def seg_dist(px, py, ax, ay, bx, by):
    vx, vy, wx, wy = bx - ax, by - ay, px - ax, py - ay
    t = max(0.0, min(1.0, (wx * vx + wy * vy) / (vx * vx + vy * vy)))
    return math.hypot(px - (ax + t * vx), py - (ay + t * vy))

def shape(name, x, y):  # coverage of the stroke at (x, y), centre 12,12
    cx = cy = N / 2
    w = 1.25  # half stroke width
    if name == "circle":
        return abs(math.hypot(x - cx, y - cy) - 6.0) <= w
    if name == "cross":
        r = 5.2
        return min(seg_dist(x, y, cx - r, cy - r, cx + r, cy + r), seg_dist(x, y, cx - r, cy + r, cx + r, cy - r)) <= w
    if name == "triangle":
        p = [(cx, cy - 6.0), (cx + 6.4, cy + 4.6), (cx - 6.4, cy + 4.6)]
        return min(seg_dist(x, y, *p[i], *p[(i + 1) % 3]) for i in range(3)) <= w

def disc(x, y):
    return math.hypot(x - N / 2, y - N / 2) <= N / 2 - 0.5

for name, (r, g, b) in COL.items():
    raw = b""
    for y in range(N):
        raw += b"\x00"
        for x in range(N):
            s = d = 0
            for j in range(SS):
                for i in range(SS):
                    px, py = x + (i + 0.5) / SS, y + (j + 0.5) / SS
                    s += shape(name, px, py)
                    d += disc(px, py)
            s /= SS * SS
            d /= SS * SS
            # stroke over a 45% black disc
            a = s + 0.45 * d * (1 - s)
            if a <= 0:
                raw += b"\x00\x00\x00\x00"
                continue
            k = s / a
            raw += bytes((int(r * k + 0.5), int(g * k + 0.5), int(b * k + 0.5), int(a * 255 + 0.5)))
    def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0)) + \
          chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    out = os.path.join(os.path.dirname(__file__), "..", "shell", "rco", "texture", "btn_%s.png" % name)
    open(out, "wb").write(png)
    print(out, len(png), "bytes")
