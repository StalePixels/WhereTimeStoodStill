# The tests

| Test | What it checks | It needs |
|---|---|---|
| `start.sh` | starts the release from NextZXOS with the original beside it, and compares Layer 2 with the loading screen | `PINESY_HARNESS`, the folder of pinesy-harness |
| `play.sh TYPE SECONDS "T KEYS\|T KEYS" "T ..."` | plays a build from NextZXOS with keys, prints the state each second, and takes snapshots | the same |
| `world.py` | after `play.sh`: every pixel of the plateau in the window is the one that `tools/art/paint.py` works out | `original/`, `build/map` |

`play.sh` runs `play.lua`, or the script in `WTSS_PROBE`:

- `scene.lua` also changes the state at set times, from `WTSS_SCENE`: people near the leader, the hour, a message, levels, the place of the window, the last page. Its first lines list them.
- `sound.lua` also prints what the game writes to the sound chip.

`KEYTIMING` is how long a key is down, the time between two keys, and the time to the first, in seconds: `"0.9 0.2 0.3"` for walking.
