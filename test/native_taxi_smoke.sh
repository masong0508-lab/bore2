#!/usr/bin/env bash
# Buy taxis through real pad input in the shared PS1 and Dreamcast map.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PORT=${1:?choose ps1 or dreamcast}
OUT=${2:-"$ROOT/out-$PORT-taxi"}
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
rm -f "$OUT/taxi_results.json" "$OUT/ram.bin" "$OUT/taxi_ram.bin"
ROM="$OUT/rom"
ROUTE="$OUT/route.txt"
python3 - "$PORT" "$ROUTE" <<'PY'
from pathlib import Path
import sys

# DuckStation's OpenBIOS and CD load can still be on the title after frame
# 1300. An early confirm leaves the title before AUTO_CITY can start a life.
# DuckStation and Flycast both use RetroPad B for the console confirm button.
port, route = sys.argv[1:]
first = 3000 if port == "ps1" else 1000
frames = range(first, first + 6 * 300, 300)
Path(route).write_text("".join(f"{frame - 60} down\n{frame - 30} shot\n{frame} b\n" for frame in frames))
PY
case "$PORT" in
    ps1)
        RUN=${PS1_REGTEST:-/home/claude/tools/ds/b/bin/duckstation-regtest}
        SDK=${PS1_SDK:-/opt/psn00bsdk}
        test -x "$RUN" && test -f "$SDK/lib/libpsn00b/cmake/sdk.cmake" ||
            { echo "PS1 TAXI FAIL: missing DuckStation regtest or PS1 SDK" >&2; exit 2; }
        export PATH="$SDK/bin:$PATH"
        BANK_ARGS=()
        if [ -n "${BORE_TOUKEBOX_PS1:-}" ]; then
            BANK_ARGS+=("-DBORE_TOUKEBOX_PS1=$BORE_TOUKEBOX_PS1")
        fi
        if ! cmake -S "$ROOT" -B "$ROM" -G Ninja -DCMAKE_BUILD_TYPE=Release "${BANK_ARGS[@]}" \
             -DCMAKE_TOOLCHAIN_FILE="$SDK/lib/libpsn00b/cmake/sdk.cmake" -DPSN00BSDK_TC="$SDK" \
             -DCMAKE_C_FLAGS="-DAUTO_CITY=1 -DNATIVE_TAXI_SMOKE=1" >"$OUT/config.log" 2>&1; then
            tail -80 "$OUT/config.log" >&2
            exit 2
        fi
        if ! cmake --build "$ROM" --target iso -j 4 >"$OUT/build.log" 2>&1; then
            tail -80 "$OUT/build.log" >&2
            exit 2
        fi
        mipsel-none-elf-nm --defined-only --print-size "$ROM/bore2.elf" >"$OUT/symbols.txt"
        python3 "$ROOT/test/ps1_stack_headroom.py" "$OUT/symbols.txt" | tee "$OUT/memory.txt"
        mkdir -p "$OUT/shots"
        if ! (cd "$ROM" && env -u DS8MB DSCROP=None DSRAW=1 DSSCRIPT="$ROUTE" DSRAM="$OUT/ram.bin" \
              timeout 500 "$RUN" -log info -frames 4800 -dumpdir "$OUT/shots" -dumpinterval 100000 \
              "$ROM/bore2.cue") >"$OUT/emulate.log" 2>&1; then
            tail -80 "$OUT/emulate.log" >&2
            exit 2
        fi
        RAM="$OUT/ram.bin"
        ;;
    dreamcast)
        RUN=${DCRUN:-/tmp/dc/pack/bin/dcrun}
        CORE=${FLYCAST_CORE:-/tmp/dc/pack/bin/flycast_libretro.so}
        test -x "$RUN" && test -s "$CORE" ||
            { echo "DC TAXI FAIL: missing Flycast runner or core" >&2; exit 2; }
        if ! make -C "$ROOT/ports/dreamcast" O="$ROM" AUTO="AUTO_CITY=1 -DNATIVE_TAXI_SMOKE=1" disc >"$OUT/build.log" 2>&1; then
            tail -80 "$OUT/build.log" >&2
            exit 2
        fi
        sh-elf-nm --defined-only --print-size "$ROM/bore2_dc.elf" >"$OUT/symbols.txt"
        mkdir -p "$OUT/system"
        if ! DCRUN_SYS="$OUT/system" DCRUN_RAM=1 timeout 500 "$RUN" "$CORE" \
              "$ROM/bore2_dc.gdi" 2800 "$OUT/taxi" "$ROUTE" >"$OUT/emulate.log" 2>&1; then
            tail -80 "$OUT/emulate.log" >&2
            exit 2
        fi
        RAM="$OUT/taxi_ram.bin"
        ;;
    *) echo "Unknown console: $PORT" >&2; exit 2 ;;
esac
python3 - "$PORT" "$OUT" "$RAM" <<'PY'
from pathlib import Path
import json
import struct
import sys

port, out, ram_path = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
ram = ram_path.read_bytes()
assert len(ram) == (2 if port == "ps1" else 16) * 1024 * 1024, "Taxi replay RAM size mismatch"
symbols = {}
for line in (out / "symbols.txt").read_text().splitlines():
    parts = line.split()
    if len(parts) == 4 and parts[2] in "bBdD":
        name = parts[3].lstrip("_")
        symbols.setdefault(name, []).append((int(parts[0], 16) & 0xffffff, int(parts[1], 16)))

def read(symbol, count):
    entries = symbols.get(symbol, [])
    assert len(entries) == 1, f"Taxi replay symbol missing or ambiguous: {symbol}"
    offset, size = entries[0]
    assert count * 4 == size and offset + size <= len(ram), f"Taxi replay symbol range mismatch: {symbol}"
    return struct.unpack_from(f"<{count}i", ram, offset)

done, = read("native_taxi_done", 1)
values = read("native_taxi_results", 24)
keys = ("travelled", "balance", "moved", "arrived_near_selected_town")
cases = ("base_exact", "base_short", "quiet_bus_hero", "warm_bus_hero_short",
         "warm_bus_hero_exact", "god_ticket")
results = {name: dict(zip(keys, values[index*4:index*4+4])) for index, name in enumerate(cases)}
expected = ((1, 0, 1, 1), (0, 19, 0, 0), (1, 0, 1, 1),
            (0, 20, 0, 0), (1, 0, 1, 1), (1, 0, 1, 1))
if done != len(cases) or tuple(tuple(row.values()) for row in results.values()) != expected:
    raise SystemExit(f"{port} TAXI FAIL: controller confirmed {done} cases, {results}")
(out / "taxi_results.json").write_text(json.dumps({"result": "PASS", "port": port, "cases": results}, indent=2) + "\n")
print(f"{port} TAXI PASS: six real controller purchases match their fare and destination")
PY
