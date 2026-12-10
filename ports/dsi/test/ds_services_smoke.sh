#!/usr/bin/env bash
# Physical services, visible pad/stylus controls, normal release ROM.
set -euo pipefail
R=$(cd "$(dirname "$0")/../../.." && pwd)
D=${1:-$R/out}
if (($#)); then shift; fi
RUN=${DSRUN:-/tmp/dsrun}
test -f "$D/bore.nds" && test -f "$D/bore.elf"
test -x "$RUN"
D=$(cd "$D" && pwd)
mkdir -p "$D/services"
if ! python3 - "$RUN" <<'PY'
from pathlib import Path
import sys
data = Path(sys.argv[1]).read_bytes()
raise SystemExit(not all(token in data for token in (b'RAMDUMP', b'DBGMEMSHOTS')))
PY
then
    "${CXX:-g++}" -std=c++17 -O2 -DARCHITECTURE_x86_64=1 -DGDBSTUB_ENABLED \
        -I/tmp/melonDS/src -I/tmp/melonDS/src/teakra/include \
        "$R/tools/dsemu/run.cpp" /tmp/mb/src/libcore.a /tmp/mb/src/teakra/src/libteakra.a \
        -lpthread -o "$D/services/dsrun" >"$D/services/build-runner.log" 2>&1
    RUN=$D/services/dsrun
fi
export DSRUN="$RUN"
exec python3 "$R/ports/dsi/test/ds_services_check.py" "$D" "$@"
