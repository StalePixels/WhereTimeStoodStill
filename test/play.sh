#!/usr/bin/env bash
# play.sh TYPE SECONDS "T KEYS|T KEYS" "T T ...": plays the NEX of a build (debug or release) from
# NextZXOS: types KEYS at T seconds and takes snapshots. The game is at its menu after about 20.
# Needs PINESY_HARNESS (the folder of pinesy-harness) and the disk image in original/.
set -euo pipefail
: "${PINESY_HARNESS:?PINESY_HARNESS: the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")/.." && pwd)
type=$1 seconds=$2 keys=$3 snaps=$4
out=$here/build/test
mkdir -p "$out"
cp "$here/original/Where Time Stood Still.dsk" "$out/original.dsk"
{
    echo "put $here/build/$type/WhereTimeStoodStill.nex /wtss/wtss.nex"
    echo "put $out/original.dsk /wtss/orig.dsk"
    echo 'autostart .cd "/wtss"'
    echo 'autostart MOVE "orig.dsk" TO "Where Time Stood Still.dsk"'
    echo 'autostart .nexload wtss.nex'
    echo 'no-network'
    echo "mame -nothrottle -sound none"
    [ -z "${KEYTIMING:-}" ] || echo "keytiming $KEYTIMING"
    echo "seconds $seconds"
    echo "$keys" | tr '|' '\n' | while read -r t k; do [ -z "$t" ] || echo "key $t $k"; done
    [ -z "$snaps" ] || echo "snap $snaps"
    echo "layer2 $((seconds - 1)) end"
} > "$out/play.scn"
export PINESY_HARNESS_PROBE=${WTSS_PROBE:-$here/test/play.lua}
export WTSS_MAP=$here/build/$type/tmp/WhereTimeStoodStill.map
export PINESY_HARNESS_RUNS=$out/runs
"$PINESY_HARNESS/run.py" "$out/play.scn" | tail -5
grep -h 'wtss:' "$out/runs/play/latest/mame.log" || true
