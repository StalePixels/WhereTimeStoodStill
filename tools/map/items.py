"""Writes tools/map/map.json: every known item of the original, with its place
in the file. The tables give the items; build/map/sizes.json, from trace.py, the code.
"""
import json
import os

import figures as F
import memory as M
import scenery as S

V = F.VIEW
word = S.word
items = []


def add(id_, kind, bank, address, length, **more):
    if length <= 0:
        raise SystemExit(f'{id_}: no length')
    items.append(dict(id=id_, kind=kind, bank=bank if address >= 0xC000 else None, address=f'0x{address:04X}',
                      length=length, pieces=[{'file': 1, 'offset': o, 'length': n}
                                             for o, n in M.pieces(address, length, bank)], **more))


def main():
    add('loading/screen', 'screen', 0, 0x4000, 6912)
    # Scenery
    for m in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14):
        a = word(V[7], 0xDB00 + 2 * m)
        add(f'map/plan{m}', 'plan', 7, a, min(S.plan(m)[3], 0x10000) - a)
        a = word(V[6], 0xC76A + 2 * m)
        add(f'map/groups{m}', 'places', 6, a, S.groups(m)[1] - a)
        a = b = word(V[0], 0xE8A3 + 4 * m)
        b += 1
        while V[0][b + 1] != 0xFF:
            b += 2
        add(f'map/numbers{m}', 'numbers', 0, a, b + 2 - a)
    add('map/plans', 'table', 7, 0xDB00, 30)
    add('map/groups', 'table', 6, 0xC76A, 32)
    add('map/numbers', 'table', 0, 0xE8A3, 64)
    add('map/ground', 'table', 1, 0xD000, 60)
    used = {g[3] for m in range(16) if m not in (0, 12, 15) for g in S.groups(m)[0]}
    for g in sorted(used):
        add(f'group/{g}', 'group', 6, word(V[6], 0xD482 + 2 * g), S.group(g)[6] - word(V[6], 0xD482 + 2 * g))
    larges = [n for m in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14) for n in S.large_tiles(m)]
    add('tiles/large', 'tiles4x4', 0, 0xC8F0, 16 * (max(larges) + 1))
    smalls = [a for n in set(larges) for a in S.small(n)]
    add('tiles/small', 'tiles', 4, min(smalls), max(smalls) + 8 - min(smalls))
    add('tiles/base', 'table', 0, 0xE840, 0x63)
    # Figures
    for k, (bank, table, _) in enumerate(F.kinds()):
        found = F.pictures(bank, table)
        add(f'kind{k}/table', 'table', bank, table, 6 * len(found))
        for i, (w, h, pixels, mask) in enumerate(found):
            n = w * h
            add(f'kind{k}/{i}', 'bitmap', bank, pixels, min(n, 0x10000 - pixels), width_bytes=w, height=h)
            add(f'kind{k}/{i}.mask', 'mask', bank, mask, min(n, 0x10000 - mask), width_bytes=w, height=h)
    # Texts and fonts
    texts = [word(V[0], 0x7B7D + 2 * i) for i in range(37)]
    add('text/table', 'table', 0, 0x7B7D, 74)
    for i, a in enumerate(texts):
        end = V[0].index(0xFF, a)
        add(f'text/{i}', 'text', 0, a, end + 1 - a)
    add('font/message', 'font4x6', 3, 0xDA8A, 3 * 39)
    add('font/menu', 'font8x8', 0, 0xB131, 8 * 37)
    add('panel/cells', 'cells', 0, 0xC000, 768)
    add('panel/tiles', 'tiles9', 0, 0xED25, 9 * 256)
    # Tables of the rules
    for name, bank, a, n in (
            ('people', 3, 0xEB05, 46 * 8), ('things', 3, 0xECD8, 20 * 7), ('paths', 3, 0xED68, 72),
            ('kinds', 3, 0xEAC8, 60), ('places', 3, 0xFB1E, 45), ('levels', 3, 0xD5C3, 64),
            ('start', 0, 0xFE05, 0xD6)):
        add(f'rules/{name}', 'table', bank, a, n)
    for m in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14):
        a = b = word(V[1], 0xD000 + 4 * m)
        n = 0
        while n < 4096:
            if V[1][b] & 0x80:
                n += V[1][b] & 0x7F
                b += 2
            else:
                n += 1
                b += 1
        add(f'ground/{m}', 'plan', 1, a, b - a)
    # Tables and data by their first and last address
    for name, bank, a, end in (
            ('player/movements', 1, 0xE2F2, 0xE960), ('masks/large', 4, 0xC2C0, 0xCD40), ('masks/shapes', 4, 0xF678, 0xFE28),
            ('masks/table', 4, 0xFE28, 0x10000), ('group/masks', 6, 0xDDD4, 0xDF24), ('group/walls', 6, 0xDF24, 0xDF88), ('group/table', 6, 0xD482, 0xD59E),
            ('map/back', 0, 0xEAD0, 0xED25), ('panel/digits', 0, 0xEF77, 0xF02B), ('panel/months', 0, 0xF57E, 0xF5DD),
            ('panel/sign', 0, 0xF706, 0xF786), ('things/pictures', 6, 0xF1B1, 0xF5FB), ('things/bomb', 6, 0xF25B, 0xF2AB), ('things/pointer', 6, 0xF197, 0xF1B1),
            ('kind6/parts', 1, 0xF26A, 0xF27A), ('kind7/parts', 6, 0xE2EF, 0xE34F),
            ('title/logo', 0, 0xB259, 0xB57F), ('title/menu', 0, 0xB0E0, 0xB131), ('title/questions', 0, 0xAEEB, 0xAF0F), ('title/keys', 0, 0xAF61, 0xAFEC),
            ('title/readers', 0, 0xB57F, 0xB72F), ('text/names', 0, 0x7FA0, 0x8000), ('sound/voices', 0, 0x7002, 0x704F), ('sound/parts', 0, 0x70BF, 0x7117),
            ('sound/patterns', 0, 0x71B2, 0x7591), ('sound/effects', 0, 0x777D, 0x7915), ('sound/envelopes', 0, 0x7995, 0x7AA5), ('sound/periods', 0, 0x7AA5, 0x7B05),
            ('state/low', 0, 0x8D04, 0x8D5D), ('state/rows', 0, 0x8D5D, 0x8E9D), ('state/panel', 0, 0x8E9D, 0x8ECD),
            ('shots/slots', 3, 0xC100, 0xC1C0), ('shots/muzzles', 3, 0xC1C0, 0xC21B), ('shots/moves', 3, 0xC544, 0xC58A),
            ('menu/state', 3, 0xC890, 0xC8C5), ('menu/actions', 3, 0xCA6F, 0xCA93), ('menu/pressed', 3, 0xCD0F, 0xCD33), ('menu/entries', 3, 0xD088, 0xD218),
            ('menu/tiles', 3, 0xD218, 0xD5C0), ('menu/box', 3, 0xDA0D, 0xDA8A), ('rules/thinks', 3, 0xDF46, 0xDF5A), ('rules/last page', 3, 0xEA58, 0xEAC8),
            ('rules/homes', 3, 0xEC75, 0xECD8), ('rules/steps', 3, 0xEDB0, 0xEFED), ('rules/hates', 3, 0xEFED, 0xF02C), ('rules/bomb', 3, 0xED5E, 0xED68),
            ('rules/uses', 3, 0xF866, 0xF888), ('rules/bottles', 3, 0xF616, 0xF633), ('rules/keeper', 3, 0xFFCE, 0x10000), ('rules/states', 3, 0xFB4B, 0xFB60),
            ('kinds/ground', 0, 0x9267, 0x9283), ('kinds/ways', 0, 0x9963, 0x9987), ('kinds/events', 0, 0x9071, 0x9085)):
        add(name, 'data', bank, a, end - a)
    # Code: runs without a gap
    lengths = {}
    sizes = json.load(open(os.path.join(M.HERE, '..', '..', 'build', 'map', 'sizes.json')))
    for key, n in sizes.items():
        b, a = key.split(':')
        lengths[(None if b == 'None' else int(b), int(a))] = n
    start = None
    for b, a in sorted(lengths, key=lambda k: (-1 if k[0] is None else k[0], k[1])):
        if b not in (None, 0, 3) or a < 0x6900:
            continue
        if start and start[0] == b and start[2] == a:
            start[2] = a + lengths[(b, a)]
            continue
        if start:
            add(f'code/{start[1]:04x}', 'code', start[0] or 0, start[1], start[2] - start[1])
        start = [b, a, a + lengths[(b, a)]]
    add(f'code/{start[1]:04x}', 'code', start[0] or 0, start[1], start[2] - start[1])
    with open(os.path.join(M.HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


main()
