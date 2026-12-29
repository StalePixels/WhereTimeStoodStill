"""The memory of the original as the running game has it, from the disk image.

Track 1 on has 5 sectors of 1024 bytes in each track, plain. T is a place in
that data with the track headers left out, and place() turns it into a place in
the file. LAYOUT has each part: bank, address, T, length. Bank None is what is
always there, 0x4000 to 0xBFFF.
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
FILE = os.path.join(HERE, '..', '..', 'original', 'Where Time Stood Still.dsk')
FIRST, STEP, HEAD, DATA = 0x1400, 0x1500, 256, 5120

LAYOUT = [
    (None, 0x4000, 0, 0x1C00),          # the loading screen, and 256 bytes
    (0, 0xC000, 7168, 0x4000),
    (1, 0xC000, 23552, 0x4000),
    (None, 0x6805, 39936, 0x57FB),
    (3, 0xC000, 62464, 0x4000),
    (4, 0xC000, 78848, 0x4000),
    (6, 0xC000, 95232, 0x4000),
    (7, 0xDB00, 111616, 0x2500),
]

DISK = open(FILE, 'rb').read()


def place(t):
    """The place in the file of byte t of the track data."""
    return FIRST + t // DATA * STEP + HEAD + t % DATA


def where(address, bank=0):
    """The place in the track data of an address, or None."""
    for b, start, t, length in LAYOUT:
        if start <= address < start + length and (address < 0xC000 or b == bank):
            return t + address - start
    return None


def pieces(address, length, bank=0):
    """The pieces of the file that hold these bytes: [(offset, length)]."""
    out = []
    while length:
        t = where(address, bank)
        if t is None:
            raise ValueError(f'0x{address:04X} in bank {bank} is not on the disk')
        n = min(length, DATA - t % DATA)
        offset = place(t)
        if out and sum(out[-1]) == offset:
            out[-1] = (out[-1][0], out[-1][1] + n)
        else:
            out.append((offset, n))
        address, length = address + n, length - n
    return out


def read(address, length, bank=0):
    return b''.join(DISK[o:o + n] for o, n in pieces(address, length, bank))


def view(bank=0):
    """64K as the CPU sees it with a bank at 0xC000. Unloaded bytes are 0."""
    m = bytearray(0x10000)
    for b, start, t, length in LAYOUT:
        if b is None or b == bank:
            m[start:start + length] = read(start, length, bank)
    return m


if __name__ == '__main__':
    print('place =', *(f'{o}:{n}' for o, n in pieces(0x4000, 6912)))
    out = os.path.join(HERE, '..', '..', 'build', 'map')
    os.makedirs(out, exist_ok=True)
    for bank in (0, 1, 3, 4, 6, 7):
        with open(os.path.join(out, f'mem{bank}.bin'), 'wb') as f:
            f.write(view(bank))
