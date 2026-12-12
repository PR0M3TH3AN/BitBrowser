#!/usr/bin/env python3
"""Makes site/index.html from index.html.in: draws the room's floor grid in
(the home page's one-point perspective grid, brand/home/index.html), so the
page needs no script."""
import math, pathlib

def grid(cx, H, hf, unit, z_near, z_far, k_max, direction):
    d = ""
    for k in range(-k_max, k_max + 1):
        d += (f"M{cx + k * unit / z_far:.1f} {H + direction * hf / z_far:.1f}"
              f"L{cx + k * unit / z_near:.1f} {H + direction * hf / z_near:.1f}")
    u = unit / hf
    n = math.ceil(z_near / u)
    while n * u <= z_far:
        z = n * u
        y, xs = H + direction * hf / z, k_max * unit / z
        d += f"M{cx - xs:.1f} {y:.1f}L{cx + xs:.1f} {y:.1f}"
        n += 1
    return d

here = pathlib.Path(__file__).resolve().parent
page = (here / "index.html.in").read_text()
(here / "index.html").write_text(page.replace("@GRID@", grid(720, 470, 430, 150, 0.7, 16, 18, 1)))
