"""Checks map.json against the disk image, and lists what is in no item."""
import json
import os

import memory as M

items = json.load(open(os.path.join(M.HERE, 'map.json')))
known = bytearray(len(M.DISK))
known[:0x1400] = b'\1' * 0x1400                     # header, track 0
for t in range(1, 29):
    at = M.FIRST + (t - 1) * M.STEP
    known[at:at + M.HEAD] = b'\1' * M.HEAD
seen = set()
for i in items:
    if i['id'] in seen:
        raise SystemExit(f"{i['id']} is there twice")
    seen.add(i['id'])
    if sum(p['length'] for p in i['pieces']) != i['length']:
        raise SystemExit(f"{i['id']}: its pieces do not add up")
    for p in i['pieces']:
        if p['offset'] + p['length'] > len(M.DISK):
            raise SystemExit(f"{i['id']} is outside the file")
        known[p['offset']:p['offset'] + p['length']] = b'\1' * p['length']

lost = zero = 0
for bank, start, t, length in M.LAYOUT:
    data = M.read(start, length, bank or 0)
    a = 0
    while a < length:
        if known[M.place(t + a)]:
            a += 1
            continue
        b = a
        while b < length and not known[M.place(t + b)]:
            b += 1
        if len(set(data[a:b])) == 1:
            zero += b - a
        else:
            lost += b - a
            print(f'{"" if bank is None else str(bank) + ":"}0x{start + a:04X}  {b - a}')
        a = b
print(len(items), 'items.', lost, 'bytes in no item, and', zero, 'in runs of one value')
