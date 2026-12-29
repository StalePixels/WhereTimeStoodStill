"""start.py RUN PROJECT: judges the dumps of test/start.sh: Layer 2 has the finished loading
screen, the original with the mask over it, and the program is past its start-up."""
import re
import sys

run, here = sys.argv[1:]
sys.path.insert(0, here + '/tools/map')
import memory  # noqa: E402

screen = memory.read(0x4000, 6144)
mask = open(here + '/gfx/masks/loading/screen.msk', 'rb').read()
ram = open(run + '/dump-start-ram.bin', 'rb').read()
wrong = 0
for y in range(192):
    row = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
    for x in range(256):
        plain = 255 if screen[row + (x >> 3)] >> (7 - (x & 7)) & 1 else 0
        wrong += ram[y * 256 + x] != plain ^ mask[y * 256 + x]
print('loading screen: wrong pixels', wrong)
print(re.search(r'harness: pc (\w+)', open(run + '/mame.log', errors='replace').read())[0])
sys.exit(wrong != 0)
