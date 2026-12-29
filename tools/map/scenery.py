"""Draws the scenery of the 16 maps from the disk image, to build/map/."""
import os

from PIL import Image

import memory as M

OUT = os.path.join(M.HERE, '..', '..', 'build', 'map')
B0, B4, B6, B7 = M.view(0), M.view(4), M.view(6), M.view(7)


def word(m, a):
    return m[a] | m[a + 1] << 8


def numbers(map_):
    """The large tile of each of the 256 numbers, and the last one below 256."""
    a = word(B0, 0xE8A3 + 4 * map_)
    limit, a, out = B0[a], a + 1, []
    while B0[a + 1] != 0xFF:
        first, count = B0[a], B0[a + 1] or 256
        out += [(first + i) & 0xFF for i in range(count)]
        a += 2
    out = (out + [0] * 256)[:256]
    out[0] = 4                           # the game puts 4 there
    return [n + (256 if i > limit else 0) for i, n in enumerate(out)]


def plan(map_):
    """64 x 32 numbers, the masks and the walls that come before them."""
    a = word(B7, 0xDB00 + 2 * map_)
    masks = [bytes(B7[a + 1 + 8 * i:a + 9 + 8 * i]) for i in range(B7[a])]
    a += 1 + 8 * len(masks)
    walls = [bytes(B7[a + 1 + 4 * i:a + 5 + 4 * i]) for i in range(B7[a])]
    a += 1 + 4 * len(walls)
    out = []
    while len(out) < 2048 and a < 0x10000:
        if a > 0xFFFD and B7[a] == 0xFF:
            print('   runs over the end of memory at', hex(a), 'with', len(out))
            break
        if B7[a] == 0xFF:
            out += [B7[a + 2]] * (B7[a + 1] or 256)
            a += 3
        else:
            out.append(B7[a])
            a += 1
    return masks, walls, (out + [0] * 2048)[:2048], a


def small(large):
    """The 16 small tiles of a large one, as addresses in bank 4."""
    table = 0xE864 if large > 255 else 0xE840
    low = min(large & 0xFF, 0xFE)
    while low >= B0[table]:
        table += 3
    base = word(B0, table + 1)
    a = 0xC8F0 + 16 * large
    return [0xCD40 + 8 * (base + B0[a + i]) for i in range(16)]


def groups(map_):
    """The groups of a map: column, row, height or None, number of the group."""
    a, out = word(B6, 0xC76A + 2 * map_), []
    n, a = B6[a], a + 1
    for _ in range(n):
        x, y, z = B6[a], B6[a + 1], None
        a += 2
        if B6[a] & 0x80:
            z, a = B6[a] & 0x7F, a + 1
        out.append((x - 256 * (x > 127), y - 256 * (y > 127), z, B6[a] & 0x7F if z is None else B6[a]))
        a += 1
    return out, a


def group(number):
    """The masks and walls of a group, its map, width, height and numbers."""
    a = word(B6, 0xD482 + 2 * number)
    masks = list(B6[a + 1:a + 1 + B6[a]])
    a += 1 + B6[a]
    walls = list(B6[a + 1:a + 1 + B6[a]])
    a += 1 + B6[a]
    of, w, h = B6[a:a + 3]
    return masks, walls, of, w, h, list(B6[a + 3:a + 3 + w * h]), a + 3 + w * h


def large_tiles(map_):
    """The large tile of each of the 64 x 32 places, with the groups put in."""
    to = numbers(map_)
    out = [to[n] for n in plan(map_)[2]]
    for x, y, _, number in groups(map_)[0]:
        _, _, of, w, h, cells, _ = group(number)
        source = numbers(of)
        for i, n in enumerate(cells):
            cx, cy = x + i % w, y + i // w
            if n and 0 <= cx < 64 and 0 <= cy < 32:
                out[cy * 64 + cx] = source[n]
    return out


def draw(map_):
    image = Image.new('1', (2048, 1024))
    made = {}
    for i, large in enumerate(large_tiles(map_)):
        if large not in made:
            tile = made[large] = Image.new('1', (32, 32))
            for k, a in enumerate(small(large)):
                tile.paste(Image.frombytes('1', (8, 8), bytes(B4[a:a + 8])), (k % 4 * 8, k // 4 * 8))
        image.paste(made[large], (i % 64 * 32, i // 64 * 32))
    return image


if __name__ == '__main__':
    sheet = Image.new('L', (2048, 1024))
    for m in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14):
        masks, walls, _, end = plan(m)
        print(m, hex(word(B7, 0xDB00 + 2 * m)), 'masks', len(masks), 'walls', len(walls), 'end', hex(end), 'groups', len(groups(m)[0]), 'end', hex(groups(m)[1]))
        try:
            image = draw(m)
        except IndexError as e:
            print('   not a map:', e)
            continue
        image.save(os.path.join(OUT, f'map{m}.png'))
        sheet.paste(image.convert('L').resize((512, 256), Image.BOX), (m % 4 * 512, m // 4 * 256))
    sheet.save(os.path.join(OUT, 'maps.png'))
