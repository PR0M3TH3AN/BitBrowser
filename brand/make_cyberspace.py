#!/usr/bin/env python3
"""BitBrowser's cyberspace room as a cube map: the six 1024x1024 faces Wolvic's
environment loader reads (posx, negx, posy, negy, posz, negz, each `_srgb.png`).

A dark room: a faint blue grid of 1 m squares on the floor, fading out with
distance, and a neon door 4 m straight ahead (1.2 m wide, 2.4 m tall). Eye
height 1.6 m. The same room as the 360 mockup on the design canvas.

Wolvic's own environments run negx, negz, posx, posz left to right as one
panorama, each face upright, with their centrepiece on posx. So straight ahead
is posx here, posz is to the right, negx behind and negz to the left.

    python3 brand/make_cyberspace.py OUT_DIR [--preview PREVIEW.png]
"""
import sys

import numpy as np
from PIL import Image

SIZE = 1024
SS = 2  # supersampling
EYE = 1.6
DOOR_DIST, DOOR_HALF_W, DOOR_H = 4.0, 0.6, 2.4

SKY_TOP = np.array([3, 4, 9], float)
SKY_HORIZON = np.array([12, 22, 44], float)
FLOOR = np.array([4, 6, 11], float)
GRID = np.array([61, 125, 255], float)
CYAN = np.array([55, 230, 255], float)
WHITE = np.array([232, 253, 255], float)
DOOR_TOP = np.array([7, 31, 48], float)
DOOR_BOTTOM = np.array([143, 246, 255], float)

# Each face: (centre, right, up) in (forward, right, up) coordinates.
F, R, U = np.eye(3)
FACES = {
    "posx": (F, R, U),
    "posz": (R, -F, U),
    "negx": (-F, -R, U),
    "negz": (-R, F, U),
    "posy": (U, R, F),
    "negy": (-U, R, -F),
}


def render(centre, right, up):
    n = SIZE * SS
    s = (np.arange(n) + 0.5) / n * 2 - 1
    u, v = np.meshgrid(s, -s)  # row 0 is the top of the image
    d = centre[None, None, :] + u[..., None] * right + v[..., None] * up
    d /= np.linalg.norm(d, axis=-1, keepdims=True)
    fwd, rgt, upc = d[..., 0], d[..., 1], d[..., 2]
    pix = 2.0 / n * 1.2  # angular size of a pixel, roughly

    # Sky: dark at the top, a faint blue towards the horizon.
    elev = np.clip(upc, 0, 1)
    k = np.clip(1 - elev, 0, 1) ** 6
    img = SKY_TOP * (1 - k[..., None]) + SKY_HORIZON * k[..., None]
    img += GRID * 0.05 * np.exp(-np.abs(upc) / 0.03)[..., None]  # horizon haze

    # Floor and its grid.
    down = upc < -1e-4
    t = np.where(down, EYE / np.maximum(-upc, 1e-4), 0)
    px, pz = t * fwd, t * rgt
    dist = np.hypot(px, pz)
    width = np.maximum(0.012, t * pix)  # a line is never thinner than a pixel
    lx = np.abs(px - np.round(px))
    lz = np.abs(pz - np.round(pz))
    line = np.maximum(np.clip(1 - lx / width, 0, 1), np.clip(1 - lz / width, 0, 1))
    line *= np.clip(0.012 / width, 0.12, 1)  # far lines melt into haze, not moire
    fade = np.exp(-dist / 9.0) * np.clip(dist / 0.6, 0, 1)
    floor = FLOOR * (1 - k[..., None] * 0.6) + GRID * (0.75 * line * fade)[..., None]
    # The door's light on the floor in front of it.
    spill = np.exp(-(((px - 3.2) / 1.6) ** 2) - (pz / (0.9 + 0.25 * np.clip(4 - px, 0, 4))) ** 2)
    spill *= px < DOOR_DIST
    floor += CYAN * (0.28 * spill)[..., None]
    img = np.where(down[..., None], floor, img)

    # The door, on the plane 4 m ahead.
    ahead = fwd > 1e-4
    td = np.where(ahead, DOOR_DIST / np.maximum(fwd, 1e-4), 0)
    lat, h = td * rgt, EYE + td * upc
    inside = ahead & (np.abs(lat) < DOOR_HALF_W) & (h > 0) & (h < DOOR_H)
    g = np.clip(1 - h / DOOR_H, 0, 1)[..., None]
    door = DOOR_TOP * (1 - g ** 1.6) + DOOR_BOTTOM * g ** 1.6
    img = np.where(inside[..., None], door, img)
    # Its neon frame and glow: distance from the frame's edge, in metres.
    dx = np.abs(lat) - DOOR_HALF_W
    dy = np.maximum(-h, h - DOOR_H)
    outside = np.hypot(np.maximum(dx, 0), np.maximum(dy, 0))
    edge = np.where(inside, np.minimum(-dx, -dy), outside)
    edge = np.where(ahead & (h > -0.01), edge, 99)
    core = np.clip(1 - edge / 0.018, 0, 1)
    glow = np.exp(-edge / 0.09) * 0.9 + np.exp(-edge / 0.5) * 0.25
    img = img * (1 - core[..., None]) + WHITE * core[..., None]
    img += CYAN * glow[..., None] * (1 - core[..., None])

    img = np.clip(img, 0, 255).astype(np.uint8)
    return Image.fromarray(img, "RGB").resize((SIZE, SIZE), Image.LANCZOS)


def main():
    out = sys.argv[1]
    faces = {}
    for name, (c, r, u) in FACES.items():
        faces[name] = render(c, r, u)
        faces[name].save(f"{out}/{name}_srgb.png", optimize=True)
    if "--preview" in sys.argv:
        strip = Image.new("RGB", (SIZE * 4, SIZE))
        for i, name in enumerate(["negx", "negz", "posx", "posz"]):
            strip.paste(faces[name], (i * SIZE, 0))
        strip.resize((SIZE * 2, SIZE // 2)).save(sys.argv[sys.argv.index("--preview") + 1])


if __name__ == "__main__":
    main()
