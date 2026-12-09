#!/usr/bin/env bash
# Build and replay the real PS1/Dreamcast People directory. Only its initial
# entry is a fixture; all subsequent navigation uses the native controller.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PORT=${1:?choose ps1 or dreamcast}
OUT=${2:-"$ROOT/out-$PORT-people"}
case "$PORT" in ps1|dreamcast) ;; *) echo "Unknown console: $PORT" >&2; exit 2 ;; esac
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
ROM="$OUT/rom"
if [ -n "${BORE_TOUKEBOX_PS1:-}" ]; then
    BORE_TOUKEBOX_PS1=$(cd "$BORE_TOUKEBOX_PS1" && pwd)
    export BORE_TOUKEBOX_PS1
fi
rm -f "$OUT/people_results.json" "$OUT/ram.bin" "$OUT/people_ram.bin" "$OUT/source-bank.json"
python3 "$ROOT/test/native_people_verify.py" prepare "$PORT" "$OUT"
FRAMES=$(python3 - "$OUT/route.json" <<'PY'
import json
import sys
print(json.load(open(sys.argv[1]))["frames"])
PY
)
case "$PORT" in
    ps1)
        RUN=${PS1_REGTEST:-/home/claude/tools/ds/b/bin/duckstation-regtest}
        SDK=${PS1_SDK:-/opt/psn00bsdk}
        test -x "$RUN" && test -f "$SDK/lib/libpsn00b/cmake/sdk.cmake" ||
            { echo "PS1 PEOPLE FAIL: missing DuckStation regtest or PS1 SDK; native replay not run" >&2; exit 2; }
        export PATH="$SDK/bin:$PATH"
        # Pass the empty selection too, so a reused build cannot retain a
        # prior candidate in CMakeCache when the caller returns to baseline.
        if ! cmake -S "$ROOT" -B "$ROM" -G Ninja -DCMAKE_BUILD_TYPE=Release \
             "-DBORE_TOUKEBOX_PS1=${BORE_TOUKEBOX_PS1:-}" \
             -DCMAKE_TOOLCHAIN_FILE="$SDK/lib/libpsn00b/cmake/sdk.cmake" -DPSN00BSDK_TC="$SDK" \
             -DCMAKE_C_FLAGS="-DAUTO_CITY=1 -DNATIVE_PEOPLE_SMOKE=1" >"$OUT/config.log" 2>&1; then
            tail -80 "$OUT/config.log" >&2; exit 2
        fi
        if ! cmake --build "$ROM" --target iso -j 4 >"$OUT/build.log" 2>&1; then
            tail -80 "$OUT/build.log" >&2; exit 2
        fi
        mipsel-none-elf-nm --defined-only --print-size "$ROM/bore2.elf" >"$OUT/symbols.txt"
        python3 "$ROOT/test/ps1_stack_headroom.py" "$OUT/symbols.txt" | tee "$OUT/memory.txt"
        python3 "$ROOT/test/native_people_verify.py" identity "$PORT" "$OUT"
        mkdir -p "$OUT/shots"
        python3 - "$OUT/shots" <<'PY'
from pathlib import Path
import sys
for path in Path(sys.argv[1]).rglob("frame_*.png"):
    path.unlink()
PY
        if ! (cd "$ROM" && env -u DS8MB DSCROP=None DSRAW=1 DSSCRIPT="$OUT/route.txt" DSRAM="$OUT/ram.bin" \
              timeout 500 "$RUN" -log info -frames "$FRAMES" -dumpdir "$OUT/shots" -dumpinterval 100000 \
              "$ROM/bore2.cue") >"$OUT/emulate.log" 2>&1; then
            tail -80 "$OUT/emulate.log" >&2; exit 2
        fi
        ;;
    dreamcast)
        RUN=${DCRUN:-/tmp/dc/pack/bin/dcrun}
        CORE=${FLYCAST_CORE:-/tmp/dc/pack/bin/flycast_libretro.so}
        test -x "$RUN" && test -s "$CORE" ||
            { echo "DC PEOPLE FAIL: missing Flycast runner or core; native replay not run" >&2; exit 2; }
        command -v sh-elf-nm >/dev/null || { echo "DC PEOPLE FAIL: missing Dreamcast nm; native replay not run" >&2; exit 2; }
        if ! make -C "$ROOT/ports/dreamcast" O="$ROM" AUTO="AUTO_CITY=1 -DNATIVE_PEOPLE_SMOKE=1" disc >"$OUT/build.log" 2>&1; then
            tail -80 "$OUT/build.log" >&2; exit 2
        fi
        sh-elf-nm --defined-only --print-size "$ROM/bore2_dc.elf" >"$OUT/symbols.txt"
        python3 "$ROOT/test/native_people_verify.py" identity "$PORT" "$OUT"
        mkdir -p "$OUT/system"
        rm -f "$OUT"/people_*.ppm
        if ! DCRUN_SYS="$OUT/system" DCRUN_RAM=1 timeout 500 "$RUN" "$CORE" \
              "$ROM/bore2_dc.gdi" "$FRAMES" "$OUT/people" "$OUT/route.txt" >"$OUT/emulate.log" 2>&1; then
            tail -80 "$OUT/emulate.log" >&2; exit 2
        fi
        ;;
esac
python3 "$ROOT/test/native_people_verify.py" verify "$PORT" "$OUT"
