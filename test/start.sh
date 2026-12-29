#!/usr/bin/env bash
# Starts the release from NextZXOS with the original beside it, and compares
# Layer 2 with the original loading screen.
# Needs PINESY_HARNESS (the folder of pinesy-harness), and the disk image in original/.
set -euo pipefail
: "${PINESY_HARNESS:?PINESY_HARNESS: the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")/.." && pwd)
out=$here/build/test
mkdir -p "$out"
# put takes no name with spaces, so the card gets a short one and BASIC changes it.
cp "$here/original/Where Time Stood Still.dsk" "$out/original.dsk"
cat > "$out/start.scn" <<S
put $here/build/release/WhereTimeStoodStill.nex /wtss/wtss.nex
put $out/original.dsk /wtss/orig.dsk
autostart .cd "/wtss"
autostart MOVE "orig.dsk" TO "Where Time Stood Still.dsk"
autostart .nexload wtss.nex
no-network
mame -nothrottle -sound none
seconds 24
layer2 22 start
S
export PINESY_HARNESS_PROBE=$here/test/start.lua
export PINESY_HARNESS_RUNS=$out/runs
"$PINESY_HARNESS/run.py" "$out/start.scn"
python3 "$here/test/start.py" "$out/runs/start/latest" "$here"
