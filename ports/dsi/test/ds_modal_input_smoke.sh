#!/usr/bin/env bash
# Replay modal ownership against an existing release ROM; no rebuild or game hook.
# Usage: DSRUN=/tmp/dsrun bash ds_modal_input_smoke.sh OUT [SELECTED_BANK_DIRECTORY]
# SELECTED_BANK_DIRECTORY defaults to BORE_TOUKEBOX_DS or the normal generated bank.
set -euo pipefail
R=$(cd "$(dirname "$0")/../../.." && pwd)
D=${1:-$R/out}
BANK=${2:-${BORE_TOUKEBOX_DS:-$R/.bore2-generated/handheld}}
RUN=${DSRUN:-/tmp/dsrun}
test -f "$D/bore.nds" && test -f "$D/bore.elf" || { echo "Missing existing DS build in $D" >&2; exit 2; }
test -x "$RUN" || { echo "Missing melonDS runner: $RUN" >&2; exit 2; }
D=$(cd "$D" && pwd)
E=$D/modal-input
mkdir -p "$E"
rm -f "$E/results.json"
# Archived runners can predate RAMDUMP / exact-shot telemetry. Use the current
# repository runner with the restored SDK core when either capability is absent.
if ! python3 - "$RUN" <<'PY'
from pathlib import Path
import sys
runner = Path(sys.argv[1]).read_bytes()
raise SystemExit(not all(marker in runner for marker in (b'RAMDUMP', b'DBGMEMSHOTS')))
PY
then
    if ! "${CXX:-g++}" -std=c++17 -O2 -DARCHITECTURE_x86_64=1 -DGDBSTUB_ENABLED \
        -I/tmp/melonDS/src -I/tmp/melonDS/src/teakra/include \
        "$R/tools/dsemu/run.cpp" /tmp/mb/src/libcore.a /tmp/mb/src/teakra/src/libteakra.a \
        -lpthread -o "$E/dsrun" >"$E/build-runner.log" 2>&1; then
        tail -80 "$E/build-runner.log" >&2; exit 2
    fi
    RUN=$E/dsrun
fi
"${LLVM_NM:-llvm-nm}" --defined-only "$D/bore.elf" >"$E/symbols.txt"
python3 "$R/ports/dsi/test/ds_modal_input_check.py" prepare "$D" "$BANK" "$RUN"
ROUTE=$(cat "$E/route.txt")
SHOTS=$(cat "$E/shots.txt")
RAM_FRAMES=$(cat "$E/ram-frames.txt")
MEMORY=$(cat "$E/dbgmem.txt")
rm -f "$E/replay.sav"
if ! env -u POKE -u DBGPC DBGMEM="$MEMORY" DBGMEMSHOTS=1 \
    BORE_SAV="$E/replay.sav" RAMDUMP="$RAM_FRAMES" RAMPFX="$E/ram" \
    "$RUN" "$D/bore.nds" 1620 "$E/modal.ppm" "$ROUTE" "$SHOTS" >"$E/emulate.log" 2>&1; then
    tail -80 "$E/emulate.log" >&2; exit 2
fi
python3 "$R/ports/dsi/test/ds_modal_input_check.py" verify "$D"
