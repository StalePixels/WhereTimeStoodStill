"""The colours of the scenery, and a preview of them on the computer.

The program paints the original's scenery when it starts, by the same rule as paint(): the
material of a large tile, whether the pixel and its neighbours are set in the original, and a
texture. This writes src/load/looks.h with the materials, the
ramps and the texture, src/view/colours.h with the palette, and data/ground0.bin to ground3.bin, which says
what is ground and what is an object. That needs the disk image in original/.

    paint.py            writes looks.h
    paint.py MAP X Y    also draws 224 x 144 pixels of a map from cell X, Y to build/map/look.png
"""
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
sys.path.insert(0, os.path.join(HERE, '..', 'map'))

# 8 tones of each material, from dark to light: red, green, blue from 0 to 7
RAMPS = {
    'grass': [(0, 1, 0), (0, 2, 0), (1, 2, 0), (1, 3, 0), (2, 3, 0), (2, 4, 1), (3, 5, 1), (5, 6, 2)],
    'rock': [(1, 1, 1), (2, 1, 1), (2, 2, 1), (3, 2, 2), (3, 3, 2), (4, 4, 3), (5, 5, 4), (7, 6, 5)],
    'leaf': [(0, 1, 0), (0, 1, 1), (0, 2, 0), (0, 3, 1), (1, 4, 0), (2, 5, 0), (4, 6, 1), (6, 7, 2)],
    'trunk': [(1, 0, 0), (1, 1, 0), (2, 1, 0), (3, 2, 0), (4, 2, 1), (4, 3, 1), (5, 4, 2), (6, 5, 3)],
    'straw': [(1, 0, 0), (2, 1, 0), (3, 2, 0), (4, 2, 0), (5, 3, 1), (6, 4, 1), (7, 5, 2), (7, 6, 3)],
    'water': [(0, 0, 2), (0, 1, 3), (0, 1, 4), (0, 2, 5), (1, 3, 5), (2, 4, 6), (4, 6, 7), (7, 7, 7)],
    'swamp': [(0, 1, 1), (1, 1, 0), (1, 2, 1), (1, 2, 2), (2, 3, 1), (3, 4, 1), (4, 5, 2), (6, 6, 3)],
    'metal': [(0, 0, 1), (1, 1, 2), (2, 2, 3), (3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)],
    'stone': [(1, 1, 0), (2, 1, 1), (3, 2, 1), (4, 3, 2), (4, 4, 2), (5, 5, 3), (6, 6, 4), (7, 7, 5)],
}
NAMES = list(RAMPS)

# The tone of a pixel that is not set, of one that is, of the one below and right of a set one
# (its shadow), and how much the texture changes: material -> (plain, set, shadow, texture)
TONES = {
    'grass': (2, 6, 1, 2), 'rock': (3, 6, 1, 1), 'leaf': (2, 5, 1, 2), 'trunk': (1, 5, 1, 1), 'straw': (1, 5, 1, 1),
    'water': (2, 6, 1, 1), 'swamp': (2, 6, 1, 1), 'metal': (2, 6, 1, 1), 'stone': (2, 5, 1, 1),
}

# The material of the large tiles, from the first number on
LARGE = [(0, 'grass'), (2, 'straw'), (4, 'grass'), (6, 'straw'), (8, 'grass'), (10, 'straw'), (14, 'grass'), (15, 'straw'), (19, 'rock'),
         (61, 'grass'), (63, 'rock'), (86, 'stone'), (98, 'grass'), (109, 'straw'), (114, 'stone'), (115, 'leaf'), (117, 'grass'), (127, 'trunk'),
         (130, 'stone'), (134, 'grass'), (142, 'swamp'), (195, 'trunk'), (198, 'rock'), (222, 'grass'), (223, 'rock'), (268, 'metal'),
         (276, 'rock'), (293, 'swamp'), (294, 'rock'), (400, 'leaf'), (418, 'trunk'), (430, 'leaf'), (461, 'grass'), (467, 'leaf'), (472, 'water'), (473, 'stone'), (475, 'grass'),
         (478, 'water'), (484, 'grass'), (486, 'water'), (488, 'grass'), (491, 'rock')]


def material(n):
    return [m for first, m in LARGE if first <= n][-1]


def texture():
    """32 x 32 numbers from 0 to 3 that fit together at the edges."""
    r = random.Random(1988)
    a = [[r.random() for _ in range(32)] for _ in range(32)]
    for _ in range(1):
        a = [[(2 * a[y][x] + a[y][x - 1] + a[y - 1][x] + a[(y + 1) % 32][x] + a[y][(x + 1) % 32]) / 6 for x in range(32)] for y in range(32)]
    order = sorted(v for row in a for v in row)
    limits = [order[int(1024 * q)] for q in (0.22, 0.6, 0.88)]
    return [[sum(v >= q for q in limits) for v in row] for row in a]


TEXTURE = texture()


def tone(name, here, before, t):
    plain, lit, shadow, much = TONES[name]
    if here:
        v = lit + (1 if t == 3 else 0) - (1 if t == 0 else 0)
    elif before:
        v = shadow
    else:
        v = plain + ((t - 1) * much + 1) // 2 if much == 1 else plain + t - 1
    return max(0, min(7, v))


def looks():
    """For each material 16 tones: 8 * set + 4 * the one above and left is set + texture."""
    return [[tone(m, i >> 3, i >> 2 & 1, i & 3) for i in range(16)] for m in NAMES]


# How far from a line of the object the ground begins, in pixels
REACH = {'grass': 0, 'rock': 99, 'leaf': 5, 'trunk': 3, 'straw': 3, 'water': 99, 'swamp': 99, 'metal': 2, 'stone': 3}


def ground(bits, name):
    """1 for each pixel that is ground: a dot that stands alone, and what is nearer to one than
    to a line, or too far from every line."""
    far = 99
    alone, line = [[far] * 32 for _ in range(32)], [[far] * 32 for _ in range(32)]
    for y in range(32):
        for x in range(32):
            if bits[y][x]:
                near = sum(bits[b][a] for b in range(max(0, y - 1), min(32, y + 2)) for a in range(max(0, x - 1), min(32, x + 2)))
                (line if near > (1 if name in ('straw',) else 2) else alone)[y][x] = 0
    for d in (alone, line):
        for order in (range(32), range(31, -1, -1)):
            step = 1 if order[0] else -1
            for y in order:
                for x in order:
                    for a, b, c in ((x + step, y, 1), (x, y + step, 1), (x + step, y + step, 1.4), (x - step, y + step, 1.4)):
                        if 0 <= a < 32 and 0 <= b < 32 and d[b][a] + c < d[y][x]:
                            d[y][x] = d[b][a] + c
    if name == 'grass':
        return [[1] * 32 for _ in range(32)]
    return [[int(alone[y][x] + 0.5 < line[y][x] or line[y][x] > REACH[name]) for x in range(32)] for y in range(32)]


def paint(bits, n):
    """The palette indexes of a large tile, from its 32 rows of 32 bits."""
    name = material(n)
    m = NAMES.index(name)
    look = LOOKS[m]
    floor = ground(bits, name)
    out = []
    for y in range(32):
        for x in range(32):
            here = bits[y][x]
            before = bits[y - 1][x - 1] if x and y else 0
            i = here << 3 | before << 2 | TEXTURE[y][x]
            out.append(LOOKS[0][i] if floor[y][x] else m * 8 + look[i])
    return out


LOOKS = looks()


def large_bits(S, n):
    small = S.small(n)
    return [[S.B4[small[(y >> 3) * 4 + (x >> 3)] + (y & 7)] >> (7 - (x & 7)) & 1 for x in range(32)] for y in range(32)]


def grounds():
    """data/ground0.bin to ground3.bin: for each of 512 large tiles 32 rows of 32 bits, 1 where the ground is."""
    import scenery as S
    out = bytearray()
    for n in range(512):
        try:
            floor = ground(large_bits(S, n), material(n))
        except IndexError:
            floor = [[0] * 32] * 32
        for row in floor:
            out += int(''.join(map(str, row)), 2).to_bytes(4, 'big')
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    for i in range(4):                  # one for each bank of 16K
        with open(os.path.join(ROOT, 'data', f'ground{i}.bin'), 'wb') as f:
            f.write(out[i << 14:i + 1 << 14])


def header():
    out = ['/* The colours of the scenery. Written by tools/art/paint.py. */\n#ifndef LOOKS_H\n#define LOOKS_H\n']
    out.append(f'#define LOOKS_N {len(LARGE)}\n#define RAMPS_N {len(NAMES)}\n')
    out.append('static const uint16_t look_first[LOOKS_N] = { ' + ', '.join(str(f) for f, _ in LARGE) + ' };\n')
    out.append('static const uint8_t look_of_all[LOOKS_N] = { ' + ', '.join(str(NAMES.index(m)) for _, m in LARGE) + ' };\n/* WORKAROUND(z88dk #3217): the array alone, which warns in a bank */\nstatic const uint8_t *look_of = look_of_all;\n')
    out.append('/* palette index: 8 * set + 4 * the one above and left is set + texture */\nstatic const uint8_t looks[RAMPS_N][16] = {\n')
    out += ['    { ' + ', '.join(str(8 * i + v) for v in l) + ' },\n' for i, l in enumerate(LOOKS)]
    out.append('};\n/* 4 numbers in a byte, the first in the high bits */\nstatic const uint8_t texture[256] = {\n')
    flat = [v for row in TEXTURE for v in row]
    packed = [flat[i] << 6 | flat[i + 1] << 4 | flat[i + 2] << 2 | flat[i + 3] for i in range(0, 1024, 4)]
    for i in range(0, 256, 16):
        out.append('    ' + ', '.join(f'0x{v:02X}' for v in packed[i:i + 16]) + ',\n')
    out.append('};\n#endif\n')
    with open(os.path.join(ROOT, 'src', 'load', 'looks.h'), 'w') as f:
        f.write(''.join(out))
    colours = [c for n in NAMES for c in RAMPS[n]]
    with open(os.path.join(ROOT, 'src', 'view', 'colours.h'), 'w') as f:
        f.write('/* The palette of the scenery: RRRGGGBB, then the low bit of blue. Written by tools/art/paint.py. */\n')
        f.write(f'#define COLOURS_N {len(colours)}\nstatic const uint8_t colours_all[COLOURS_N][2] = {{\n')
        for i in range(0, len(colours), 8):
            f.write('    ' + ', '.join(f'{{ 0x{r << 5 | g << 2 | b >> 1:02X}, {b & 1} }}' for r, g, b in colours[i:i + 8]) + ',\n')
        f.write('};\n/* WORKAROUND(z88dk #3217): the array alone, which warns in a bank */\nstatic const uint8_t (*colours)[2] = colours_all;\n')


def preview(m, cx, cy):
    from PIL import Image
    import scenery as S
    larges = S.large_tiles(m)
    done = {}
    colours = [tuple(v * 255 // 7 for v in c) for n in NAMES for c in RAMPS[n]]
    image = Image.new('RGB', (256, 176))
    for ty in range(cy // 4, cy // 4 + 6):
        for tx in range(cx // 4, cx // 4 + 8):
            if tx > 63 or ty > 31:
                continue
            n = larges[ty * 64 + tx]
            if n not in done:
                bits = large_bits(S, n)
                t = Image.new('RGB', (32, 32))
                t.putdata([colours[i] for i in paint(bits, n)])
                done[n] = t
            image.paste(done[n], ((tx - cx // 4) * 32, (ty - cy // 4) * 32))
    return image


if __name__ == '__main__':
    header()
    grounds()
    if len(sys.argv) > 3:
        from PIL import Image
        a = list(map(int, sys.argv[1:]))
        n = len(a) // 3
        sheet = Image.new('RGB', (2 * 260, (n + 1) // 2 * 180))
        for i in range(n):
            sheet.paste(preview(*a[3 * i:3 * i + 3]), (i % 2 * 260, i // 2 * 180))
        sheet.resize((sheet.width * 2, sheet.height * 2), 0).save(os.path.join(ROOT, 'build', 'map', 'look.png'))
