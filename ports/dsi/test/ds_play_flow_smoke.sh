#!/usr/bin/env bash
# Actual release-ROM play, settings, save and cold-reload acceptance.
# The additional six-member/upstairs save is disclosed in fixture.json; inputs
# after initialization are ordinary controller/stylus input, never RAM writes.
set -euo pipefail
R=$(cd "$(dirname "$0")/../../.." && pwd)
D=${1:-$R/out}
BANK=${2:-${BORE_TOUKEBOX_DS:-$R/.bore2-generated/handheld}}
RUN=${DSRUN:-/tmp/dsrun}
test -f "$D/bore.nds" && test -f "$D/bore.elf"
test -x "$RUN"
D=$(cd "$D" && pwd)
E=$D/play-flow
mkdir -p "$E"
if ! python3 - "$RUN" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1]).read_bytes()
raise SystemExit(not all(k in p for k in (b'RAMDUMP', b'DBGMEMSHOTS', b'BORE_EEPROM_64K')))
PY
then
    "${CXX:-g++}" -std=c++17 -O2 -DARCHITECTURE_x86_64=1 -DGDBSTUB_ENABLED \
        -I/tmp/melonDS/src -I/tmp/melonDS/src/teakra/include \
        "$R/tools/dsemu/run.cpp" /tmp/mb/src/libcore.a /tmp/mb/src/teakra/src/libteakra.a \
        -lpthread -o "$E/dsrun" >"$E/build-runner.log" 2>&1
    RUN=$E/dsrun
fi
"${LLVM_NM:-llvm-nm}" --defined-only --print-size "$D/bore.elf" >"$E/symbols.txt"
python3 "$R/ports/dsi/test/ds_play_flow_check.py" prepare "$D" "$BANK" "$RUN"
MEMORY=$(cat "$E/dbgmem.txt")
replay() {
    local name=$1 frames route shots ram
    frames=$(cat "$E/$name-frames.txt")
    route=$(cat "$E/$name-route.txt")
    shots=$(cat "$E/$name-shots.txt")
    ram=$(cat "$E/$name-ram.txt")
    if ! env -u POKE -u DBGPC -u RTCNOW DBGMEM="$MEMORY" DBGMEMSHOTS=1 \
        BORE_SAV="$E/$name.sav" RAMDUMP="$ram" RAMPFX="$E/$name-ram" \
        "$RUN" "$D/bore.nds" "$frames" "$E/$name.ppm" "$route" "$shots" \
        >"$E/$name.log" 2>&1; then
        tail -80 "$E/$name.log" >&2; return 2
    fi
}
rm -f "$E/play.sav"
replay play
cp "$E/play.sav" "$E/resume.sav"
replay resume
python3 "$R/ports/dsi/test/ds_play_flow_check.py" fixture "$D"
cp "$E/fixture-input.sav" "$E/family.sav"
replay family
cp "$E/family.sav" "$E/travel.sav"
replay travel
python3 "$R/ports/dsi/test/ds_play_flow_check.py" verify "$D"
python3 "$R/ports/dsi/test/ds_worlds_smoke.py" "$D" "$RUN"
