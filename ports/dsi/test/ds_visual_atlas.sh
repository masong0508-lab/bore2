#!/usr/bin/env bash
# OW-003 / QA-009: reproducible native-resolution DS screenshot comparison.
# Usage: DSRUN=/tmp/dsrun bash ports/dsi/test/ds_visual_atlas.sh [outdir]
# The supplied ROMs are test-only; this does not modify playable ROM assets,
# game saves, procedural world versions, or the retail renderer.
set -euo pipefail
R=$(cd "$(dirname "$0")/../../.." && pwd)
D=${1:-$R/out-visual}
RUN=${DSRUN:-/tmp/dsrun}
mkdir -p "$D"
D=$(cd "$D" && pwd)
# Clear only this replay's evidence, including after an interrupted previous
# run. A build or emulator failure must never leave an old passing report.
for mode in cutaway always; do
    rm -f "$D/$mode.ppm" "$D/${mode}_"*.ppm
done
rm -f "$D/visual_atlas_results.json" "$D/temporal_flicker_results.json"
test -x "$RUN" || { echo "Missing melonDS runner: $RUN" >&2; exit 2; }

# A single seed and fixed controls are repeated for each roof mode. The
# DS_TOUR hook moves through six representative planned lots, including
# varied house types, orientations, rooms, yards and street views, in both builds.
# DS_TOUR_MID places the controlled Sim inside the house, so Cutaway and
# Always should produce *different actual 3D frames*, not just UI text.
LIVE='100-103:1:-1,-1;120-123:1:-1,-1;140-143:8:-1,-1;160-163:1:-1,-1;200-203:1:-1,-1'
# Six consecutive refreshes per window cover both 30-FPS presentation
# phases at 60 Hz in the first four views. The last two extend static coverage.
SHOTS='345,346,347,348,349,350,385,386,387,388,389,390,425,426,427,428,429,430,465,466,467,468,469,470,505,545'
# Diagnostic-only settled-lot windows: keep all original transition frames
# and the existing temporal gate. These extra consecutive refreshes distinguish
# delayed presentation at lot entry from stale framebuffers during rotation.
for start in 357 397 437 477; do
    for ((frame=start; frame<start+12; frame++)); do SHOTS+=",$frame"; done
done
for mode in cutaway always; do
    B="$D/rom-$mode"
    mkdir -p "$B"
    flags="-DDSTEST -DDS_TOUR -DDS_TOUR_SWEEP -DDS_TOUR_ONE=0 -DDS_TOUR_MID=0"
    if [ "$mode" = always ]; then flags="$flags -DDS_TOUR_ROOF"; fi
    if ! OUT="$B" XTRA="$flags" bash "$R/tools/dsbuild/mkp.sh" >"$D/build-$mode.log" 2>&1; then
        echo "$mode ROM build failed:" >&2
        tail -90 "$D/build-$mode.log" >&2
        exit 2
    fi
    test -s "$B/bore.nds" && test -s "$B/bore.elf" || {
        echo "$mode ROM or ELF missing" >&2; exit 2;
    }
    # run.cpp's optional sixth argument accepts comma-separated frame
    # numbers and saves "<base>_<frame>.ppm". One replay per mode suffices.
    sym() { llvm-nm "$B/bore.elf" | awk -v n="$1" '$3 == n && !found {print $1; found=1}'; }
    addresses=()
    for name in ds_proxy_shells ds_proxy_triangles ds_proxy_near_attempts ds_proxy_near_bodies ds_proxy_near_degraded polys_last tour_k live_yaw gf_serial gf_shown vbl_n; do
        address=$(sym "$name")
        test -n "$address" || { echo "Missing DS shell telemetry symbol: $name" >&2; exit 2; }
        addresses+=("$address")
    done
    M=$(IFS=,; echo "${addresses[*]}")
    if ! DBGMEM="$M" DBGMEMSHOTS=1 "$RUN" "$B/bore.nds" 650 "$D/$mode.ppm" "$LIVE" "$SHOTS" >"$D/emulate-$mode.log" 2>&1; then
        echo "$mode emulator failed:" >&2
        tail -90 "$D/emulate-$mode.log" >&2
        exit 2
    fi
done

# No PIL dependency: validate raw PPM frame dimensions and compare just the
# bottom 256x192 visual gameplay screen (the top 256x192 holds the HUD).
# Nonempty and nonidentical snapshots are a minimal signal that the roof
# toggle affected rendered world geometry in a repeatable real emulator run.
python3 - "$D" <<'PY'
import json
import pathlib
import re
import sys
root = pathlib.Path(sys.argv[1])
frames = (345, 385, 425, 465, 505, 545)
header = b"P6\n256 384\n255\n"
width, height = 256, 384
screen_bytes = width * (height // 2) * 3
results = []
shell_evidence = {}
camera_trace = {}
for mode in ("cutaway", "always"):
    samples = []
    trace = []
    for line in (root / f"emulate-{mode}.log").read_text().splitlines():
        m = re.fullmatch(r"f(\d+):\s+" + r"\s+".join([r"(-?\d+)"] * 11) + r"\s*", line)
        if m and int(m[1]) >= 300:
            row = tuple(map(int, m.groups()))
            # Keep the existing geometry sampling cadence and gate unchanged.
            if row[0] % 30 == 0:
                samples.append(row[:7])
            trace.append(dict(zip(("frame", "tour_index", "requested_yaw", "queued_serial", "shown_count", "vblank"), (row[0], *row[7:]))))
    camera_trace[mode] = trace
    print("DS native camera trace", mode, trace)
    # Report both physical screen halves, without assuming the HUD or 3D
    # screen is the one that changes. Do not use these diagnostics to pass QA.
    for start in (345, 357, 385, 397, 425, 437, 465, 477):
        count = 12 if start in (357, 397, 437, 477) else 6
        previous = None
        deltas = []
        for frame in range(start, start + count):
            raw = (root / f"{mode}_{frame}.ppm").read_bytes()
            if not raw.startswith(header) or len(raw) != len(header) + 2 * screen_bytes:
                raise SystemExit(f"FAIL invalid diagnostic PPM: {mode} {frame}")
            pixels = raw[len(header):]
            if previous is not None:
                deltas.append({"frame": frame,
                    "top_changed_channels": sum(a != b for a, b in zip(previous[:screen_bytes], pixels[:screen_bytes])),
                    "bottom_changed_channels": sum(a != b for a, b in zip(previous[screen_bytes:], pixels[screen_bytes:]))})
            previous = pixels
        print("DS native screen refresh deltas", mode, start, deltas)
    if not samples:
        raise SystemExit(f"FAIL no native shell counters: {mode}")
    # Match the existing DS renderer/skating cap; check every sampled
    # frame, not only those where neighboring proxy boxes were emitted.
    over_budget = [(r[0], r[6]) for r in samples if r[6] > 3800]
    if over_budget:
        raise SystemExit(f"FAIL native house tour exceeds 3800 counted triangles in {mode}: {over_budget}")
    active = [r for r in samples if r[1] > 0]
    if not active or any(r[2] != r[1] * 10 for r in active):
        raise SystemExit(f"FAIL no completed solid far shells in {mode}: {samples}")
    near = [r for r in samples if r[3] > 0]
    if not near:
        raise SystemExit(f"FAIL house tour did not exercise nearby planned building shells: {mode}")
    if any(r[4] != r[3] for r in near):
        raise SystemExit(f"FAIL nearby planned building body missing under roof budget: {mode}: {near}")
    # These counters reset when a world display list is rebuilt; they are
    # NOT cumulative across camera turns and are not building counts.
    # A single L-home can emit up to three solid proxy boxes.
    shell_evidence[mode] = {
        "latest_solid_proxy_boxes": active[-1][1],
        "max_solid_proxy_boxes": max(r[1] for r in active),
        "latest_shell_triangles": active[-1][2],
        "frame_triangles_peak": max(r[6] for r in samples),
        "frame_triangle_limit": 3800,
        "near_planned_bodies_checked": max(r[3] for r in near),
        "near_planned_bodies_missing": max(r[3] - r[4] for r in near),
        "near_planned_wings_or_lofts_degraded": max(r[5] for r in near),
        "samples": [{"frame": f, "solid_proxy_boxes": n,
                     "shell_triangles": t, "near_planned_attempts": attempts,
                     "near_primary_bodies": bodies, "near_degraded": degraded,
                     "frame_triangles": tris}
                    for f, n, t, attempts, bodies, degraded, tris in samples],
    }
    print("DS native display-list shell evidence", mode, shell_evidence[mode])
for frame in frames:
    views = {}
    for mode in ("cutaway", "always"):
        path = root / f"{mode}_{frame}.ppm"
        raw = path.read_bytes()
        if not raw.startswith(header) or len(raw) != len(header) + width * height * 3:
            raise SystemExit(f"FAIL invalid 256x384 PPM: {path}")
        play = raw[len(header) + screen_bytes:]
        if len(set(play)) < 20:
            raise SystemExit(f"FAIL blank/low-detail gameplay image: {path}")
        views[mode] = play
    changed_channels = sum(a != b for a, b in zip(views["cutaway"], views["always"]))
    results.append({"frame": frame, "changed_channels": changed_channels})
    print(f"atlas frame {frame}: {changed_channels} gameplay RGB channels differ")
if sum(r["changed_channels"] >= 300 for r in results) < 3:
    raise SystemExit("FAIL: fewer than three planned-lot views show roof differences; check tour frame timing")
summary = {"method": "melonDS native 256x384 PPM", "roof_modes": ["cutaway", "always"],
           "world_region": "DS_TOUR first six planned lots",
           "frames": results, "solid_proxy_boxes_per_display_list": shell_evidence,
           "camera_trace_diagnostic_ram": camera_trace, "passed": True}
(root / "visual_atlas_results.json").write_text(json.dumps(summary, indent=2) + "\n")
print("DS VISUAL ATLAS PASS: screenshots saved in " + str(root))
PY
# A separate deterministic detector examines adjacent native gameplay
# frames and records localized 1-frame reversals for later inspection.
python3 "$R/ports/dsi/test/ds_temporal_flicker.py" "$D"
