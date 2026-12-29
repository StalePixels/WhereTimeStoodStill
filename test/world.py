"""world.py: compares the window of the last run of play.sh with the painted map.

The run saves Layer 2 one second before its end. Every pixel of the window must be the colour
that tools/art/paint.py gives it. The four must not walk in that last second. It needs the disk image in original/ and
build/map, which tools/map/memory.py writes."""
import os
import re
import sys

here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path[:0] = [here + '/tools/map', here + '/tools/art']
import paint  # noqa: E402
import scenery  # noqa: E402

run = here + '/build/test/runs/play/latest'
state = re.findall(r'wtss: \d+ pc.*map (\d+) window (\d+),(\d+) \+(\d+),(\d+)', open(run + '/mame.log', errors='replace').read())
map_, col, row, half, rows = map(int, state[-1])
if state[-1] != state[-2]:
    sys.exit('the window moves at the end of the run')
ram = open(run + '/dump-end-ram.bin', 'rb').read()
larges, done, wrong = scenery.large_tiles(map_), {}, []
for y in range(144):
    for x in range(224):
        mx, my = col * 8 + (4 if half else 0) + x, row * 8 + rows + y
        n = larges[(my >> 5) * 64 + (mx >> 5)]
        if n not in done:
            done[n] = paint.paint(paint.large_bits(scenery, n), n)
        wx, wy = (map_ % 4 * 228 * 8 + mx) & 255, (map_ // 4 * 108 * 8 + my) % 192
        if ram[wy * 256 + wx] != done[n][(my & 31) * 32 + (mx & 31)]:
            wrong.append((x >> 3, y >> 3))
print('map', map_, 'window', col, row, 'wrong pixels', len(wrong), 'in cells', sorted(set(wrong))[:12])
sys.exit(len(wrong) != 0)
