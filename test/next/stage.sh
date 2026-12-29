#!/bin/sh
# stage.sh NAME "STEPS" SECONDS TIME ...: runs the NEX with the steps of stage.lua, and
# saves a picture at each TIME to build/test/NAME.png, and what it logs to build/test/NAME.txt.
# BART_TIMEOUT is the longest time that a run may take on this computer, in seconds.
# BART_HARNESS is the folder of pinesy-harness, BART_BUILD the build: release (the default) or debug.
: "${BART_HARNESS:?the folder of pinesy-harness}"
root=$(cd "$(dirname "$0")/../.." && pwd); build=${BART_BUILD:-release}; name=$1; steps=$2; seconds=$3; shift 3
g=BartVsTheSpaceMutants
one="The Simpsons - Bart Vs The Space Mutants - Side 1 (Erbe).dsk"
two="The Simpsons - Bart Vs The Space Mutants - Side 2 (Erbe).dsk"
mkdir -p "$root/build/test"
[ -f "$root/build/test/one.dsk" ] || cp "$root/original/$one" "$root/build/test/one.dsk"
[ -f "$root/build/test/two.dsk" ] || cp "$root/original/$two" "$root/build/test/two.dsk"
scn="$root/build/test/$name.scn"
cat > "$scn" <<EOF
put $root/build/$build/$g.nex /bart/bart.nex
put $root/build/test/one.dsk /bart/one.dsk
put $root/build/test/two.dsk /bart/two.dsk
autostart .cd "/bart"
autostart MOVE "one.dsk" TO "$one"
autostart MOVE "two.dsk" TO "$two"
autostart .nexload bart.nex
no-network
mame -nothrottle
snap $*
seconds $seconds
timeout ${BART_TIMEOUT:-55}
EOF
runs="${PINESY_HARNESS_RUNS:-$root/build/test/runs}"
BART_MAP="$root/build/$build/tmp/$g.map" BART_STAGE="$steps" BART_STEPS="$root/test/next/stage.lua" PINESY_HARNESS_PROBE="$root/test/next/${BART_PROBE:-stage}.lua" PINESY_HARNESS_RUNS="$runs" \
    python3 "$BART_HARNESS/run.py" "$scn" > "$root/build/test/$name.log" 2>&1
grep '^exit\|FAIL\|rror' "$root/build/test/$name.log"
grep 'harness: stage\|harness: log' "$runs/$name/latest/mame.log" | sed 's/harness: //' > "$root/build/test/$name.txt"
cp "$runs/$name/latest/montage.png" "$root/build/test/$name.png" 2>/dev/null
