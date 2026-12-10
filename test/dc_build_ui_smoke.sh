#!/usr/bin/env bash
# Enter the real Dreamcast Build Mode (test-only hook), then exercise the
# physical controller's trigger chords through Flycast/libretro inputs.
# Verify actual native game state, not just the pad translator's bitfields.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=${1:-"$ROOT/out-dc-build-ux"}
RUN=${DCRUN:-/tmp/dc/pack/bin/dcrun}
CORE=${FLYCAST_CORE:-/tmp/dc/pack/bin/flycast_libretro.so}
test -x "$RUN" && test -s "$CORE" || { echo "DC BUILD FAIL: no Flycast emulator" >&2; exit 2; }
command -v sh-elf-nm >/dev/null || { echo "DC BUILD FAIL: no Dreamcast nm" >&2; exit 2; }
if [ -n "${BORE_TOUKEBOX_PS1:-}" ]; then
    BORE_TOUKEBOX_PS1=$(cd "$BORE_TOUKEBOX_PS1" && pwd)
    export BORE_TOUKEBOX_PS1
fi
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
ROM="$OUT/rom"
rm -f "$OUT/build_ux_results.json"
python3 "$ROOT/test/dc_build_ui_verify.py" prepare "$OUT"
# Keep AUTO_CITY's scripted eastward stroll off: after leaving Build, only
# controller input should move the player or stream the world being compared.
if ! make -C "$ROOT/ports/dreamcast" O="$ROM" AUTO="AUTO_CITY=1 -DCIT_STAND=1 -DDC_BUILD_UX_SMOKE=1" disc >"$OUT/build.log" 2>&1; then
    tail -80 "$OUT/build.log" >&2; exit 2
fi
test -s "$ROM/bore2_dc.gdi" && test -s "$ROM/bore2_dc.elf" || {
    echo "DC BUILD FAIL: no emulator test GDI or ELF" >&2; exit 2;
}
sh-elf-nm --defined-only --print-size "$ROM/bore2_dc.elf" > "$OUT/symbols.txt"
# AUTO_CITY begins a life at title frame 30. DC_BUILD_UX_SMOKE
# enters the real Build Mode when gameplay frame reaches 200.
cat >"$OUT/baseline.route" <<'ROUTE'
400 shot
700 shot
ROUTE
cat >"$OUT/actions.route" <<'ROUTE'
400 shot
500 l2
500 r2
500 down
530 l2
530 r2
530 left
560 l2
560 r2
560 start
590 l2
590 r2
590 right
700 shot
ROUTE
cat >"$OUT/exit.route" <<'ROUTE'
400 shot
500 l2
500 r2
500 down
530 l2
530 r2
530 left
560 l2
560 r2
560 start
590 l2
590 r2
590 right
# RetroPad A is the EAST face button: Dreamcast B / PS1 CIRCLE.
# RetroPad B is SOUTH: Dreamcast A / PS1 CROSS.
720 a
850 shot
ROUTE

# A (RetroPad B) stays down before and during the exit press. The before
# replay ends while A is held; the other two share its entire input prefix.
cat >"$OUT/cancel_before.route" <<'ROUTE'
400 shot
500 b
504 b
508 b
512 b
516 b
520 b
524 b
528 b
532 b
536 b
539 b
ROUTE
cp "$OUT/cancel_before.route" "$OUT/cancel_circle.route"
cp "$OUT/cancel_before.route" "$OUT/cancel_start.route"
printf '542 a\n' >>"$OUT/cancel_circle.route"
printf '542 start\n' >>"$OUT/cancel_start.route"

for mode in baseline actions exit cancel_before cancel_circle cancel_start; do
    mkdir -p "$OUT/system-$mode"
    rm -f "$OUT/build_$mode"_*.ppm "$OUT/build_$mode"_ram.bin
    n=800
    [ "$mode" = exit ] && n=900
    [ "$mode" = cancel_before ] && n=540
    [[ "$mode" != cancel_circle && "$mode" != cancel_start ]] || n=572
    if ! DCRUN_SYS="$OUT/system-$mode" DCRUN_RAM=1 timeout 420 "$RUN" "$CORE" \
         "$ROM/bore2_dc.gdi" "$n" "$OUT/build_$mode" "$OUT/$mode.route" > "$OUT/$mode.log" 2>&1; then
        echo "DC BUILD FAIL: $mode emulator replay stopped" >&2
        tail -80 "$OUT/$mode.log" >&2; exit 2
    fi
done

python3 "$ROOT/test/dc_build_ui_verify.py" verify "$OUT"
