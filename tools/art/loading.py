"""Paints the loading screen: art/loading/screen.png, from the original's pixels.

The title is stone in the sun, the two people have skin, leather and khaki, and behind them is
an evening sky. A pixel's colour comes from the part of the picture, how high it is there, and
its neighbours. Then:

    tools/masks.py palette loading art/loading/screen.png
    tools/masks.py make loading
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'map'))
import memory as M  # noqa: E402

S = M.read(0x4000, 6144)
OUT = os.path.join(HERE, '..', '..', 'art', 'loading', 'screen.png')


def bit(x, y):
    if not (0 <= x < 256 and 0 <= y < 192):
        return 0
    return S[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1


# dark, middle, light for each part
PARTS = {
    'line': ((3, 3, 4), (5, 5, 6), (7, 7, 7)), 'title': ((4, 1, 0), (7, 4, 0), (7, 7, 3)), 'skin': ((4, 2, 1), (6, 4, 2), (7, 6, 4)),
    'cloth': ((2, 1, 0), (4, 3, 1), (6, 5, 3)), 'dress': ((3, 1, 2), (6, 2, 3), (7, 5, 5)), 'hair': ((4, 2, 0), (6, 5, 1), (7, 7, 3)),
    'maker': ((0, 1, 3), (0, 3, 6), (3, 6, 7)), 'earth': ((1, 2, 0), (2, 4, 1), (4, 6, 2)),
}
# left, top, right, bottom, part. The first that fits
BOXES = [(0, 0, 256, 9, 'line'), (48, 9, 206, 68, 'title'), (158, 168, 206, 192, 'maker'), (150, 160, 206, 170, 'line'), (118, 62, 160, 88, 'hair'),
         (60, 60, 118, 80, 'skin'), (126, 96, 158, 134, 'dress'), (118, 88, 190, 112, 'skin'), (118, 112, 176, 132, 'dress'), (118, 132, 190, 168, 'skin'), (60, 80, 118, 168, 'cloth'),
         (0, 168, 256, 192, 'earth')]


def part(x, y):
    for a, b, c, d, name in BOXES:
        if a <= x < c and b <= y < d:
            return name
    return 'line'


def main():
    colours, pixels = {}, []

    def index(c):
        if c not in colours:
            colours[c] = len(colours) + (len(colours) >= 227)      # 227 is transparent
        return colours[c]
    for y in range(192):
        for x in range(256):
            if bit(x, y):
                dark, middle, light = PARTS[part(x, y)]
                around = sum(bit(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1))
                c = light if not bit(x - 1, y - 1) or around < 5 else dark if not bit(x + 1, y + 1) and around > 5 else middle
            elif sum(bit(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1)) > 1 or part(x, y) == 'line' and y < 12:
                c = (0, 0, 0)                                      # the lines stay black
            else:
                n = y + (x * 7 + y * 13) % 11 - 5                  # the sky: dusk above, fire at the ground
                c = (0, 0, 1) if n < 50 else (1, 0, 2) if n < 85 else (2, 0, 2) if n < 115 else (3, 0, 1) if n < 140 else (4, 1, 0) if n < 165 else (1, 1, 0)
            pixels.append(index(c))
    image = Image.new('P', (256, 192))
    palette = [0] * 768
    for (r, g, b), i in colours.items():
        palette[3 * i:3 * i + 3] = [v * 255 // 7 for v in (r, g, b)]
    image.putpalette(palette)
    image.putdata(pixels)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    image.save(OUT)
    print(len(colours), 'colours')


main()
