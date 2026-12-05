#!/usr/bin/env python3
"""BitBrowser's app icon: a glowing neon door on a blue grid floor, the same
drawing as the icon mockup on the design canvas (a 512-unit square).

Writes Android launcher icons into a Wolvic `res` folder:
  mipmap-*/ic_launcher.png             rounded square, legacy launchers
  mipmap-*/ic_launcher_round.png       circle
  mipmap-*/ic_launcher_foreground.png  adaptive icon foreground (108 dp, full bleed)
and a 1024 px master next to them if asked.

    python3 brand/make_icon.py RES_DIR [--master icon-1024.png]
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

DENSITIES = {"mdpi": 1, "hdpi": 1.5, "xhdpi": 2, "xxhdpi": 3, "xxxhdpi": 4}

BG_IN, BG_OUT = (13, 29, 56), (3, 5, 10)
GRID = (61, 125, 255)
CYAN = (55, 230, 255)
FRAME = (239, 254, 255)
DOOR = (190, 112, 322, 356)  # x0, y0, x1, y1 in the 512 square


def grid_lines(cx, H, hf, unit, z_near, z_far, k_max):
    """The mockup's bbGrid(): a floor grid in one-point perspective."""
    lines = []
    for k in range(-k_max, k_max + 1):
        lines.append(((cx + k * unit / z_far, H + hf / z_far), (cx + k * unit / z_near, H + hf / z_near)))
    u = unit / hf
    n = int(np.ceil(z_near / u))
    while n * u <= z_far:
        z = n * u
        y, xs = H + hf / z, k_max * unit / z
        lines.append(((cx - xs, y), (cx + xs, y)))
        n += 1
    return lines


def render(x0, y0, span, px):
    """The scene seen through the window [x0, x0+span] x [y0, y0+span] of the
    512 square, as a px-by-px RGB image (drawn 4x larger, then reduced)."""
    S = px * 4
    k = S / span
    P = lambda x, y: ((x - x0) * k, (y - y0) * k)
    ys, xs = np.mgrid[0:S, 0:S].astype(float)
    X, Y = xs / k + x0, ys / k + y0

    # Background: a radial gradient centred a little below the middle.
    r = np.hypot(X - 256, Y - 286.7) / (0.72 * 512 / np.sqrt(2) * np.sqrt(2))
    t = np.clip(r, 0, 1)[..., None]
    img = np.array(BG_IN) * (1 - t) + np.array(BG_OUT) * t

    # Grid, faded out radially and towards the horizon.
    layer = Image.new("L", (S, S), 0)
    d = ImageDraw.Draw(layer)
    for a, b in grid_lines(256, 300, 212, 100, 0.6, 9, 14):
        d.line([P(*a), P(*b)], fill=255, width=max(1, round(2.2 * k)))
    g = np.asarray(layer, float) / 255
    fade_r = np.clip(1 - np.hypot(X - 256, Y - 360) / 250, 0, 1)
    fade_h = np.interp(Y, [300, 353, 512], [0, 0.53, 1])
    g *= 0.85 * fade_r * fade_h
    img = img * (1 - g[..., None]) + np.array(GRID) * g[..., None]

    # The door's light on the floor.
    layer = Image.new("L", (S, S), 0)
    ImageDraw.Draw(layer).polygon([P(190, 356), P(322, 356), P(430, 512), P(82, 512)], fill=255)
    s = np.asarray(layer, float) / 255 * np.interp(Y, [356, 512], [0.5, 0])
    img = img * (1 - s[..., None]) + np.array(CYAN) * s[..., None]

    # Inside the door: dark at the top, bright cyan at the bottom.
    dx0, dy0, dx1, dy1 = DOOR
    inside = (X >= dx0) & (X <= dx1) & (Y >= dy0) & (Y <= dy1)
    v = np.clip((Y - dy0) / (dy1 - dy0), 0, 1)[..., None]
    stops = [(0, (7, 31, 48)), (0.58, (15, 106, 134)), (1, (159, 247, 255))]
    door = np.stack([np.interp(v[..., 0], [p for p, _ in stops], [c[i] for _, c in stops]) for i in range(3)], -1)
    img = np.where(inside[..., None], door, img)
    # A few bright bits drifting up through it.
    for bx, by, bs, op in [(226, 290, 12, 0.9), (270, 262, 9, 0.7), (248, 226, 7, 0.5), (282, 318, 10, 0.85)]:
        m = (X >= bx) & (X <= bx + bs) & (Y >= by) & (Y <= by + bs)
        img = np.where(m[..., None], img * (1 - op) + np.array(FRAME) * op, img)

    # Neon frame: a blurred cyan stroke under a thin bright one.
    base = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB")
    glow = Image.new("L", (S, S), 0)
    ImageDraw.Draw(glow).rounded_rectangle([P(dx0, dy0), P(dx1, dy1)], radius=4 * k, outline=255, width=round(10 * k))
    glow = glow.filter(ImageFilter.GaussianBlur(11 * k))
    ga = np.clip(np.asarray(glow, float) / 255 * 2.0, 0, 1)
    sharp = Image.new("L", (S, S), 0)
    ImageDraw.Draw(sharp).rounded_rectangle([P(dx0, dy0), P(dx1, dy1)], radius=4 * k, outline=255, width=round(10 * k))
    sa = np.asarray(sharp, float) / 255
    arr = np.asarray(base, float)
    arr = arr * (1 - ga[..., None]) + np.array(CYAN) * ga[..., None]
    arr = arr * (1 - sa[..., None]) + np.array(CYAN) * sa[..., None]
    line = Image.new("L", (S, S), 0)
    ImageDraw.Draw(line).rounded_rectangle([P(dx0, dy0), P(dx1, dy1)], radius=4 * k, outline=255, width=max(1, round(3.5 * k)))
    la = np.asarray(line, float) / 255
    arr = arr * (1 - la[..., None]) + np.array(FRAME) * la[..., None]
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGB").resize((px, px), Image.LANCZOS)


def masked(img, shape):
    S = img.size[0] * 4
    m = Image.new("L", (S, S), 0)
    d = ImageDraw.Draw(m)
    if shape == "round":
        d.ellipse([0, 0, S - 1, S - 1], fill=255)
    else:
        d.rounded_rectangle([0, 0, S - 1, S - 1], radius=S * 112 / 512, fill=255)
    out = img.convert("RGBA")
    out.putalpha(m.resize(img.size, Image.LANCZOS))
    return out


def main():
    res = sys.argv[1]
    for name, scale in DENSITIES.items():
        folder = os.path.join(res, f"mipmap-{name}")
        os.makedirs(folder, exist_ok=True)
        legacy = render(0, 0, 512, round(48 * scale))
        masked(legacy, "square").save(os.path.join(folder, "ic_launcher.png"), optimize=True)
        masked(legacy, "round").save(os.path.join(folder, "ic_launcher_round.png"), optimize=True)
        # Adaptive: 108 dp of which the middle 72 dp show, so the 512 square
        # takes the middle two thirds and the scene carries on round it.
        render(-128, -128, 768, round(108 * scale)).save(os.path.join(folder, "ic_launcher_foreground.png"), optimize=True)
    if "--master" in sys.argv:
        render(0, 0, 512, 1024).save(sys.argv[sys.argv.index("--master") + 1], optimize=True)


if __name__ == "__main__":
    main()
