"""Draws the pictures of people, animals and things to build/map/figures.png."""
import os

from PIL import Image

import memory as M

OUT = os.path.join(M.HERE, '..', '..', 'build', 'map')
VIEW = {b: M.view(b) for b in (0, 1, 3, 4, 6, 7)}


def word(m, a):
    return m[a] | m[a + 1] << 8


def kinds():
    """3:0xEAC8: bank and table of pictures, table of movements, for 12 kinds."""
    t = VIEW[3]
    return [(t[a], word(t, a + 1), word(t, a + 3)) for a in range(0xEAC8, 0xEAC8 + 60, 5)]


def pictures(bank, table):
    """Width in bytes, height, pixels, mask. The table ends at its first picture."""
    m, out, a, end = VIEW[bank], [], table, 0x10000
    while a + 6 <= end:
        w, h, pixels, mask = m[a] - 1, m[a + 1], word(m, a + 2), word(m, a + 4)
        if not (1 <= w <= 4 and 0 < h < 60 and pixels >= 0x6000 and mask >= 0x6000):
            break
        for p in (pixels, mask):
            if p > a:
                end = min(end, p)
        out.append((w, h, pixels, mask))
        a += 6
    return out


def made_mask(left, right):
    """A picture of 2 bytes across has no mask: the game makes one with the tables at 0x8100 and
    0x8200, from the first pixel of a row to the last."""
    low = VIEW[0]
    a, b = low[0x8100 + left], low[0x8200 + right]
    if not left and right:
        a -= 1
    if not right and left:
        b &= 0x7F
    return a, b


def draw(bank, w, h, pixels, mask):
    if w == 2:
        data = VIEW[bank]
        image = Image.new('RGB', (16, h), (0, 90, 0))
        for y in range(h):
            row = data[pixels + 2 * y:pixels + 2 * y + 2]
            for i, (p, k) in enumerate(zip(row, made_mask(*row))):
                for x in range(8):
                    if p << x & 128:
                        image.putpixel((8 * i + x, y), (255, 255, 255))
                    elif not k << x & 128:
                        image.putpixel((8 * i + x, y), (0, 0, 0))
        return image
    m, image = VIEW[bank], Image.new('RGB', (w * 8, h), (0, 90, 0))
    for y in range(h):
        for x in range(w * 8):
            i, bit = y * w + x // 8, 0x80 >> x % 8
            if pixels + i < 0x10000 and m[pixels + i] & bit:
                image.putpixel((x, y), (255, 255, 255))
            elif mask + i < 0x10000 and not m[mask + i] & bit:
                image.putpixel((x, y), (0, 0, 0))
    return image


if __name__ == '__main__':
    sheet, y = Image.new('RGB', (1000, 1100), (60, 60, 60)), 2
    for k, (bank, table, moves) in enumerate(kinds()):
        found = pictures(bank, table)
        print(k, 'bank', bank, hex(table), 'moves', hex(moves), len(found), 'pictures', sorted({p[:2] for p in found}),
              hex(min(p[2] for p in found)) if found else '', hex(max(p[2] + p[0] * p[1] for p in found)) if found else '')
        x = 2
        for p in found:
            if x + 34 > 1000:
                x, y = 2, y + 44
            sheet.paste(draw(bank, *p), (x, y))
            x += p[0] * 8 + 3
        y += 46
    sheet.crop((0, 0, 1000, min(y, 1100))).save(os.path.join(OUT, 'figures.png'))
