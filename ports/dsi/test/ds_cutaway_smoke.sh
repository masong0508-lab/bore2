#!/usr/bin/env bash
# Native replay of per-building cutaway with upstairs residents in both houses.
set -euo pipefail
R=$(cd "$(dirname "$0")/../../.." && pwd)
D=${1:-$R/out-cutaway}
RUN=${DSRUN:-/tmp/dsrun}
mkdir -p "$D"
D=$(cd "$D" && pwd)
test -x "$RUN"
python3 "$R/ports/dsi/test/ds_cutaway_test.py"
OUT="$D" XTRA='-DDSTEST -DDS_CUTAWAY_TEST' bash "$R/tools/dsbuild/mkp.sh" >"$D/build.log" 2>&1
llvm-nm "$D/bore.elf" >"$D/symbols.txt"
M=$(python3 - "$D/symbols.txt" <<'PY'
from pathlib import Path
import sys
symbols={p[2]:p[0] for line in Path(sys.argv[1]).read_text().splitlines() if len(p:=line.split())==3}
print(','.join(symbols[n] for n in ('ds_cutaway_phase','ds_cutaway_top','ds_cutaway_owner','polys_last','live_yaw','camx','camz')))
PY
)
rm -f "$D/bore.sav"
DBGMEM="$M" "$RUN" "$D/bore.nds" 900 "$D/cutaway.ppm" \
    '100-103:1:-1,-1;120-123:1:-1,-1;140-143:8:-1,-1;160-163:1:-1,-1;200-203:1:-1,-1' '450,650,850' >"$D/emulate.log" 2>&1
python3 - "$D" <<'PY'
from pathlib import Path
import json,re,sys
out=Path(sys.argv[1]); rows={}
for line in (out/'emulate.log').read_text().splitlines():
    m=re.fullmatch(r'f(\d+):\s+((?:-?\d+\s*)+)',line)
    if m:
        values=list(map(int,m[2].split()))
        if len(values)==7: rows[int(m[1])]=values
observed=[]
for frame,phase in ((450,0),(630,1),(840,2)):
    if frame not in rows: raise SystemExit(f'Missing native render telemetry at frame {frame}')
    state=rows[frame]
    if state[:3]!=[phase,1,phase] or not 0<state[3]<4096 or state[4:]!=[0,0,0]:
        raise SystemExit(f'DS cutaway FAIL: frame {frame}: {state}')
    observed.append({'frame':frame,'phase':phase,'top_storey':state[1],'controlled_building':state[2],'frame_triangles':state[3]})
for frame in (450,650,850):
    data=(out/f'cutaway_{frame}.ppm').read_bytes()
    if not data.startswith(b'P6\n256 384\n255\n') or len(set(data[-256*192*3:]))<20:
        raise SystemExit(f'Blank or invalid native render capture at frame {frame}')
report={'passed':True,'method':'native melonDS fixed-camera replay plus production floor/wall host checks', 'frames':observed}
(out/'cutaway_results.json').write_text(json.dumps(report,indent=2)+'\n')
print('DS CUTAWAY PASS: '+json.dumps(report))
PY
