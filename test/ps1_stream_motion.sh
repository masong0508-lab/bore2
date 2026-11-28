#!/usr/bin/env bash
# Real PS1 engine at default timing, seeded AUTO_CITY walking replay.
# Unlike the house A/B orbit, no AB_LOCK4 or AB_NOSHED is used.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=${1:-"$ROOT/out-ps1-stream-motion"}
RUNNER=${PS1_REGTEST:-/home/claude/tools/ds/b/bin/duckstation-regtest}
SDK=${PS1_SDK:-/opt/psn00bsdk}
mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd)
test -x "$RUNNER"
test -f "$SDK/lib/libpsn00b/cmake/sdk.cmake"
export PATH="$SDK/bin:$PATH"
rm -f "$OUT/stream_motion_results.json" "$OUT/ram.bin" "$OUT/symbols.txt"
mkdir -p "$OUT/shots"
find "$OUT/shots" -name 'frame_*.png' -type f -delete
BD="$OUT/build"
# Default remains the historical baseline. Candidate CI must use its exact bank.
BANK_ARGS=()
if [ -n "${BORE_TOUKEBOX_PS1:-}" ]; then
  test -s "$BORE_TOUKEBOX_PS1/SONGS.BIN" && test -s "$BORE_TOUKEBOX_PS1/songs.inc"
  BANK_ARGS+=("-DBORE_TOUKEBOX_PS1=$BORE_TOUKEBOX_PS1")
fi
cmake -S "$ROOT" -B "$BD" -G Ninja -DCMAKE_BUILD_TYPE=Release "${BANK_ARGS[@]}" \
 -DCMAKE_TOOLCHAIN_FILE="$SDK/lib/libpsn00b/cmake/sdk.cmake" \
 -DPSN00BSDK_TC="$SDK" -DCMAKE_C_FLAGS="-DAUTO_CITY=1" >"$OUT/config.log" 2>&1 || { tail -75 "$OUT/config.log";exit 2; }
cmake --build "$BD" --target iso -j 4 >"$OUT/build.log" 2>&1 || { tail -90 "$OUT/build.log";exit 2; }
test -s "$BD/bore2.cue" && test -s "$BD/bore2.bin" && test -s "$BD/bore2.elf"
if [ -n "${BORE_TOUKEBOX_PS1:-}" ]; then
  cmp "$BORE_TOUKEBOX_PS1/SONGS.BIN" "$BD/content/SONGS.BIN"
  cmp "$BORE_TOUKEBOX_PS1/songs.inc" "$BD/content/songs.inc"
  PYTHONPATH="$ROOT/tools" python3 - "$BORE_TOUKEBOX_PS1/SONGS.BIN" "$BD/bore2.bin" <<'PY'
import hashlib, sys
from pathlib import Path
from packs import iso_files
bank = Path(sys.argv[1]).read_bytes()
raw = Path(sys.argv[2]).read_bytes()
lba, n = iso_files(raw)['SONGS.BIN']
if n != len(bank):
    raise SystemExit("Runtime disc soundtrack size mismatch")
actual = b''.join(raw[i*2352+24:i*2352+2072] for i in range(lba,lba+(n+2047)//2048))[:n]
if actual != bank:
    raise SystemExit("Runtime disc soundtrack differs from candidate")
print("Runtime replay candidate bank:", hashlib.sha256(bank).hexdigest())
PY
fi
mipsel-none-elf-nm --defined-only --print-size "$BD/bore2.elf" >"$OUT/symbols.txt"
python3 "$ROOT/test/ps1_stack_headroom.py" "$OUT/symbols.txt" | tee "$OUT/memory.txt"
PYTHONPATH="$ROOT/test" python3 "$ROOT/test/ps1_stream_motion.py" route "$OUT"
(
 cd "$BD"
 ulimit -c 0; ulimit -f 65536
 env -u DS8MB DSCROP=None DSRAW=1 DSSCRIPT="$OUT/route.txt" DSRAM="$OUT/ram.bin" \
   timeout 780 "$RUNNER" -log info -frames 7200 -dumpdir "$OUT/shots" -dumpinterval 100000 "$BD/bore2.cue" >"$OUT/emulate.log" 2>&1
) || {
    status=$?
    echo "Stock-timing streaming replay failed (runner exit $status)"
    if [ "$status" -eq 124 ]; then
        echo "Runner exceeded the unchanged 780-second timeout"
    fi
    head -60 "$OUT/emulate.log"
    grep -aE "Exception|Unhandled instruction|GAMESTART" "$OUT/emulate.log" | tail -20 || true
    echo "Last sampled program counters and return addresses (exact replay ELF):"
    grep -aE 'PCLOG [0-9]+ pc=[0-9a-fA-F]+ ra=[0-9a-fA-F]+' "$OUT/emulate.log" | tail -16 |
        while read -r sample; do
            printf '%s\n' "$sample"
            pc=${sample#*pc=}; pc=${pc%% *}
            ra=${sample#*ra=}; ra=${ra%% *}
            printf '  PC: '
            mipsel-none-elf-addr2line -f -C -e "$BD/bore2.elf" "0x$pc" || true
            printf '  RA: '
            mipsel-none-elf-addr2line -f -C -e "$BD/bore2.elf" "0x$ra" || true
        done || true
    tail -25 "$OUT/emulate.log"
    exit 2
}
PYTHONPATH="$ROOT/test" python3 "$ROOT/test/ps1_stream_motion.py" audit "$OUT"
