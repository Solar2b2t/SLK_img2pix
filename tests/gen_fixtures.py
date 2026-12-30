#!/usr/bin/env python3
"""Generate small deterministic CC0 fixtures for dithering regression tests."""
from pathlib import Path
import math

OUT = Path(__file__).parent / "fixtures"
OUT.mkdir(parents=True, exist_ok=True)

def write_ppm(name, w, h, pixels):
    with (OUT / name).open("wb") as f:
        f.write(f"P6\n{w} {h}\n255\n".encode())
        f.write(bytes(pixels))

def clamp(v):
    return max(0, min(255, int(v)))

# Flat-color patches; none exactly matches the fixed test palette.
w, h = 128, 96
pix = bytearray()
colors = [(87, 123, 61), (151, 88, 74), (73, 129, 158), (180, 157, 109)]
for y in range(h):
    for x in range(w):
        c = colors[((x // 32) + ((y // 48) % 2) * 2) % 4]
        pix.extend(c)
write_ppm("flat.ppm", w, h, pix)

# Smooth luminance ramp (1 level per pixel) plus a very shallow ramp.
for name, lo, hi in (("gradient.ppm", 0, 255), ("lowgradient.ppm", 96, 112)):
    w, h = 256, 64
    pix = bytearray()
    for y in range(h):
        for x in range(w):
            v = clamp(lo + (hi - lo) * x / (w - 1))
            tint = 18 if y < h // 2 else -12
            pix.extend((clamp(v + tint), clamp(v), clamp(v - tint)))
    write_ppm(name, w, h, pix)

# Hard and one-pixel edges.
w, h = 128, 128
pix = bytearray()
for y in range(h):
    for x in range(w):
        if (x // 16 + y // 16) % 2:
            c = (238, 238, 238)
        else:
            c = (16, 16, 16)
        if x % 17 == 0 or y % 19 == 0:
            c = (210, 35, 45)
        pix.extend(c)
write_ppm("edges.ppm", w, h, pix)

# Flat illustration with hard outlines and curved regions.
w, h = 192, 128
pix = bytearray()
for y in range(h):
    for x in range(w):
        dx = x - w * 0.52
        dy = y - h * 0.48
        inside = (dx / 58) ** 2 + (dy / 39) ** 2 < 1.0
        if abs((dx / 58) ** 2 + (dy / 39) ** 2 - 1.0) < 0.045:
            c = (20, 16, 28)
        elif inside:
            c = (222, 175, 75) if y < h * 0.46 else (179, 82, 94)
        else:
            c = (72, 146, 170) if x < w // 2 else (232, 218, 186)
        if x % 41 == 0 and y % 37 == 0:
            c = (16, 16, 16)
        pix.extend(c)
write_ppm("illustration.ppm", w, h, pix)

# Synthetic photographic fixture: smooth shading, highlights, and low-level texture.
w, h = 192, 128
pix = bytearray()
for y in range(h):
    for x in range(w):
        u = x / (w - 1)
        v = y / (h - 1)
        base = 0.55 + 0.25 * math.sin(u * 5.0) * math.cos(v * 5.0)
        glow = 0.20 * math.exp(-((u - 0.68) ** 2 + (v - 0.35) ** 2) * 26.0)
        r = 255 * (base + glow + 0.08 * math.sin(v * 19.0))
        g = 255 * (base * 0.85 + glow * 0.75 + 0.06 * math.sin(u * 17.0))
        b = 255 * (base * 0.70 + glow * 0.45)
        grain = 4.0 * math.sin(x * 1.7 + y * 2.3)
        pix.extend((clamp(r + grain), clamp(g - grain * 0.5), clamp(b + grain * 0.3)))
write_ppm("photo.ppm", w, h, pix)

# High-frequency pattern for sampling/downscale tests.
w, h = 256, 256
pix = bytearray()
for y in range(h):
    for x in range(w):
        checker = (x + y) & 1
        stripe = ((x // 3) + (y // 5)) & 1
        if checker:
            c = (240, 80, 45) if stripe else (25, 45, 210)
        else:
            c = (240, 225, 70) if stripe else (20, 145, 80)
        pix.extend(c)
write_ppm("highfreq.ppm", w, h, pix)
