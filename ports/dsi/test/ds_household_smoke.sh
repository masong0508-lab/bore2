#!/usr/bin/env bash
# Ordinary household care on the release ROM, followed by save/cold Continue.
set -euo pipefail
R=$(cd "$(dirname "$0")/../../.." && pwd)
D=${1:-$R/out}
BANK=${2:-${BORE_TOUKEBOX_DS:-$R/.bore2-generated/handheld}}
RUN=${DSRUN:-/tmp/dsrun}
test -f "$D/bore.nds" && test -f "$D/bore.elf" && test -x "$RUN"
D=$(cd "$D" && pwd)
mkdir -p "$D/household"
if ! python3 - "$RUN" <<'PY'
from pathlib import Path
import sys
data = Path(sys.argv[1]).read_bytes()
raise SystemExit(not all(marker in data for marker in (b'RAMDUMP', b'DBGMEMSHOTS')))
PY
then
    "${CXX:-g++}" -std=c++17 -O2 -DARCHITECTURE_x86_64=1 -DGDBSTUB_ENABLED \
        -I/tmp/melonDS/src -I/tmp/melonDS/src/teakra/include \
        "$R/tools/dsemu/run.cpp" /tmp/mb/src/libcore.a /tmp/mb/src/teakra/src/libteakra.a \
        -lpthread -o "$D/household/dsrun" >"$D/household/build-runner.log" 2>&1
    RUN=$D/household/dsrun
fi
"${LLVM_NM:-llvm-nm}" --defined-only --print-size "$D/bore.elf" > "$D/household/symbols.txt"
python3 "$R/ports/dsi/test/ds_household_check.py" run "$D" "$BANK" "$RUN"
