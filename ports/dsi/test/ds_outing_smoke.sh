#!/usr/bin/env bash
# Exercise the real DS café popup, path planner and paid completion on both sides.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
OUT=${1:-"$ROOT/out-ds-outing"}
RUN=${DSRUN:-/tmp/dsrun}
test -x "$RUN" || { echo "DS OUTING FAIL: missing melonDS runner $RUN" >&2; exit 2; }
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
rm -f "$OUT/outing_results.json" "$OUT/outing.ppm"
if ! OUT="$OUT" XTRA="-DDSTEST -DDS_OUTING_TEST" bash "$ROOT/tools/dsbuild/mkp.sh" >"$OUT/build.log" 2>&1; then
    tail -80 "$OUT/build.log" >&2
    exit 2
fi
test -s "$OUT/bore.elf" && test -s "$OUT/bore.nds"
llvm-nm "$OUT/bore.elf" >"$OUT/symbols.txt"
DBGMEM=$(python3 - "$OUT/symbols.txt" <<'PY'
from pathlib import Path
import sys

symbols = {parts[2]: int(parts[0], 16) for line in Path(sys.argv[1]).read_text().splitlines()
           if len(parts := line.split()) == 3}
addresses = [symbols["ds_outing_done"]]
addresses += [symbols["ds_outing_result"] + index * 4 for index in range(40)]
print(",".join(f"{address:x}" for address in addresses))
PY
)
ROUTE='100-103:1:-1,-1;120-123:1:-1,-1;140-143:8:-1,-1;160-163:1:-1,-1;200-203:1:-1,-1'
if ! DBGMEM="$DBGMEM" timeout 240 "$RUN" "$OUT/bore.nds" 1000 "$OUT/outing.ppm" "$ROUTE" >"$OUT/emulate.log" 2>&1; then
    tail -80 "$OUT/emulate.log" >&2
    exit 2
fi
python3 - "$OUT" <<'PY'
from pathlib import Path
import json
import re
import sys

out = Path(sys.argv[1])
rows = re.findall(r"^f[^:\r\n]*:((?:\s+-?\d+){41})\s*$", (out / "emulate.log").read_text(), re.M)
if not rows:
    raise SystemExit("DS OUTING FAIL: emulator did not report the action results")
done, *values = map(int, rows[-1].split())
keys = ("clear_sidewalk", "queued", "wallet_queued", "entered_plot", "wallet_started",
        "starting_duration", "wallet_finished", "fun_finished")
sides = {side: dict(zip(keys, values[index:index+8]))
         for side, index in (("south", 0), ("north", 8), ("wednesday", 16), ("tuesday", 24), ("thursday", 32))}
expected = dict(zip(keys, (1, 1, 100, 1, 82, 540, 82, 62)))
midweek = dict(zip(keys, (1, 1, 100, 1, 86, 480, 86, 65)))
tuesday = dict(zip(keys, (1, 1, 100, 1, 95, 420, 95, 68)))
thursday = dict(zip(keys, (1, 1, 100, 1, 88, 480, 88, 66)))
if done != 1 or sides["south"] != expected or sides["north"] != expected or sides["wednesday"] != midweek or sides["tuesday"] != tuesday or sides["thursday"] != thursday:
    raise SystemExit(f"DS OUTING FAIL: done={done}, {sides}")
(out / "outing_results.json").write_text(json.dumps({"result": "PASS", "emulator": "melonDS",
    "seed": 1234, "activity": "Baking workshop / Wednesday Pastry lab / Tuesday Recipe swap / Thursday Bread lab", "sides": sides}, indent=2) + "\n")
print("DS OUTING PASS: old north/south workshop, Wednesday pastry lab and Tuesday recipe swap and Thursday bread lab all pay once and finish")
PY
