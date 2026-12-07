#!/usr/bin/env python3
"""BitBrowser's launch logo: the neon door with "BitBrowser" under it, on a
transparent 1024x670 image (the size Wolvic's splash screen draws, as
`assets/logo.png`).

    python3 brand/make_logo.py OUT.png [FONT.ttf]

The font defaults to Ubuntu Sans at weight 600; any sans-serif TTF will do.
"""
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 1024, 670
K = 4  # drawn 4x larger, then reduced
CYAN = (55, 230, 255)
FRAME = (239, 254, 255)
INK = (230, 241, 255)


def main():
    out = sys.argv[1]
    font_path = sys.argv[2] if len(sys.argv) > 2 else "/usr/share/fonts/truetype/ubuntu/UbuntuSans[wdth,wght].ttf"
    S = (W * K, H * K)
    img = np.zeros((S[1], S[0], 4), float)

    # The door: 150 x 278, centred, above the word.
    dw, dh = 150 * K, 278 * K
    x0, y0 = (S[0] - dw) // 2, 70 * K
    x1, y1 = x0 + dw, y0 + dh
    ys = np.arange(S[1])[:, None]
    xs = np.arange(S[0])[None, :]
    inside = (xs >= x0) & (xs <= x1) & (ys >= y0) & (ys <= y1)
    v = np.clip((ys - y0) / dh, 0, 1)
    stops = [(0, (7, 31, 48)), (0.58, (15, 106, 134)), (1, (159, 247, 255))]
    for c in range(3):
        img[..., c] = np.where(inside, np.interp(v, [p for p, _ in stops], [s[c] for _, s in stops]), 0)
    img[..., 3] = np.where(inside, 255, 0)

    def stroke(width, blur=0):
        m = Image.new("L", S, 0)
        ImageDraw.Draw(m).rounded_rectangle([x0, y0, x1, y1], radius=4 * K, outline=255, width=width)
        if blur:
            m = m.filter(ImageFilter.GaussianBlur(blur))
        return np.asarray(m, float) / 255

    def over(rgb, a):
        a = np.clip(a, 0, 1)
        out_a = a + img[..., 3] / 255 * (1 - a)
        for c in range(3):
            img[..., c] = np.where(out_a > 0, (rgb[c] * a + img[..., c] * img[..., 3] / 255 * (1 - a)) / np.maximum(out_a, 1e-6), 0)
        img[..., 3] = out_a * 255

    over(CYAN, stroke(12 * K, 14 * K) * 1.8)  # glow
    over(CYAN, stroke(10 * K))
    over(FRAME, stroke(4 * K))

    # The word.
    font = ImageFont.truetype(font_path, 104 * K)
    try:
        font.set_variation_by_axes([100, 600])
    except Exception:
        pass
    m = Image.new("L", S, 0)
    d = ImageDraw.Draw(m)
    text = "BitBrowser"
    l, t, r, b = d.textbbox((0, 0), text, font=font)
    d.text(((S[0] - (r - l)) / 2 - l, 420 * K - t), text, font=font, fill=255)
    over(INK, np.asarray(m, float) / 255)

    Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGBA").resize((W, H), Image.LANCZOS).save(out, optimize=True)


if __name__ == "__main__":
    main()
