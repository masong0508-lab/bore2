# December 7 native verification helpers

These are unchanged copies of the helpers used for the PS1 verification recorded in [integrated-native-results.json](../integrated-native-results.json). They preserve the acquisition and RAM inspection procedure after the original temporary workspace is removed. No new native run was made to package this directory.

The baseline is `89e1b10c125aab305e0071b5d56758dcf5d247cf`; the published candidate is `4e6ab2e29ae15e123fbd50e9b5ef8a09c73bb119`. The five console source hashes in the record match that candidate. Later Android harness/documentation commit `f31388f32dccb4426a564de6cf6aef98b851dece` did not change those console sources or their workflows.

| Preserved helper | SHA256 |
| --- | --- |
| `matched_probe.py` | `37e451c8b146a6e051419a5de67b0c712e80f11fc9adf7948c7e18ec7a1b5eda` |
| `inspect_sprite_ram.py` | `ec58b254c4c905a867ce4292f1c99f493b063b42471aa3fb2ee3e4cfdcfadea4` |
| `inspect_heap_stack.py` | `d79623961460a84130ea795261fc93dd9e6c11d586704e8cd614536b51e02497` |

## Toolchain and environment

Follow [tools/perf/README.md](../../../../tools/perf/README.md) and `tools/perf/restore.sh` for the existing PS1 toolchain and headless runner. The measured toolchain was PSn00bSDK 0.24, MIPS GCC 12.3.0, DuckStation/OpenBIOS, CMake 4.5.1 and Ninja 1.13.2. Python dependencies used for these inspections were Pillow 13.0.0 and pyelftools 0.33; pyelftools is needed only by the sprite inspector. The compiler, SDK CMake file, runner and BIOS hashes are recorded in the linked native result; verify those hashes after restoring rather than assuming a moving toolchain branch is identical.

Use a writable, initially empty external verification directory. Replace the two absolute paths below. The checkout used for `BORE_REPO` must contain this archive and the two historical commits.

```bash
set -euo pipefail
export BORE_REPO=/absolute/path/to/bore2
export PS1_REPRO_ROOT=/absolute/path/to/bore2-verification
PS1_REPRO_ARCHIVE="$BORE_REPO/docs/rendering/2026-12-07/native-reproduction"
export PS1_SDK=/opt/psn00bsdk
export PS1_REGTEST=/home/claude/tools/ds/b/bin/duckstation-regtest
export PSN00BSDK_LIBS="$PS1_SDK/lib/libpsn00b"
export PATH="$PS1_SDK/bin:$PATH"
unset DS8MB DSPROF DSPROFFROM BORE_TOUKEBOX_PS1

mkdir -p "$PS1_REPRO_ROOT/20261207-baseline"
mkdir -p "$PS1_REPRO_ROOT/20261207-integrated"
mkdir -p "$PS1_REPRO_ROOT/20261207-console-ci"
git -C "$BORE_REPO" worktree add --detach \
  "$PS1_REPRO_ROOT/20261207-baseline/source" \
  89e1b10c125aab305e0071b5d56758dcf5d247cf
git -C "$BORE_REPO" worktree add --detach \
  "$PS1_REPRO_ROOT/20261207-integrated/source" \
  4e6ab2e29ae15e123fbd50e9b5ef8a09c73bb119
cp "$PS1_REPRO_ARCHIVE/matched_probe.py" "$PS1_REPRO_ROOT/20261207-baseline/"
cp "$PS1_REPRO_ARCHIVE/matched_probe.py" "$PS1_REPRO_ROOT/20261207-integrated/"
cp "$PS1_REPRO_ARCHIVE/inspect_heap_stack.py" "$PS1_REPRO_ROOT/20261207-console-ci/"
```

Override `PS1_SDK` and `PS1_REGTEST` if the tools are installed elsewhere. Keep the runner's matching `bios/openbios.bin` beside it. Use Python with the dependencies above installed, for example in an external virtual environment. The default music generation must retain **126 tracks**; do not supply a full-content bank override. All recorded runs use **2 MiB RAM**, default emulator timing and the unchanged **16,384-byte static SDK heap/CPU stack guard**.

## Build and acquire the fixed scene

`matched_probe.py` expects its own directory to contain `source/`, and its argument directory to contain `build/bore2.elf` and `build/bore2.cue`. **Copy it beside the external source checkout as above; do not invoke the archived copy directly.** It runs the unchanged static memory guard, acquires separate 3,600- and 4,800-vblank endpoints, disables external PC sampling, and writes native RAM, symbols, counters, state hashes and screenshots.

```bash
for PS1_REPRO_VARIANT in 20261207-baseline 20261207-integrated; do
  PS1_REPRO_RUN="$PS1_REPRO_ROOT/$PS1_REPRO_VARIANT"
  cmake -S "$PS1_REPRO_RUN/source" -B "$PS1_REPRO_RUN/matched/build" \
    -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_TOOLCHAIN_FILE="$PS1_SDK/lib/libpsn00b/cmake/sdk.cmake" \
    -DPSN00BSDK_TC="$PS1_SDK" \
    -DCMAKE_C_FLAGS="-DAUTO_CITY=1 -DAUTO_LOTS=0 -DAUTO_LOTS_K=6 -DAUTO_CAMTEST=2 -DAB_LOCK4=1 -DAB_FREEZE=150 -DAB_NOSHED=1"
  cmake --build "$PS1_REPRO_RUN/matched/build" --target iso -j 4
  python3 "$PS1_REPRO_RUN/matched_probe.py" "$PS1_REPRO_RUN/matched"
done
```

The archived probe is the exact unprofiled candidate helper. The original baseline investigation first sampled the 4,800 endpoint, then replayed that endpoint without sampling and paired it with the already unprofiled 3,600 endpoint. Running this helper on both clean checkouts acquires both unprofiled pairs directly; it does not reproduce the separate PC-sampling investigation.

Compare camera/map/options hashes and scalar state at **all four endpoints**, then subtract cumulative counters and divide by interval draws. The recorded world geometry was `258 / 99 / 0 / 232` floor/wall/prop/roof primitives per draw, far counters `40 / 24 / 538 / 53 / 67 / 0`, detail radius 10 and shed level 0. Recorded world cost was 1387.226190 to 1336.651163 hblanks per draw. Crowd/household work changes, so the controlled claim concerns the world stage. A frozen probe's FPS is not production FPS.

## Stock, taxi and production configurations

The existing repository harnesses supply the stock/taxi flags and memory gates:

```bash
for PS1_REPRO_VARIANT in 20261207-baseline 20261207-integrated; do
  PS1_REPRO_RUN="$PS1_REPRO_ROOT/$PS1_REPRO_VARIANT"
  bash "$PS1_REPRO_RUN/source/test/ps1_stream_motion.sh" "$PS1_REPRO_RUN/stock"
done
PS1_REPRO_CAND="$PS1_REPRO_ROOT/20261207-integrated"
bash "$PS1_REPRO_CAND/source/test/native_taxi_smoke.sh" ps1 "$PS1_REPRO_CAND/taxi"
```

All four modes use Release. Production has empty `CMAKE_C_FLAGS`; stock uses `-DAUTO_CITY=1`; taxi uses `-DAUTO_CITY=1 -DNATIVE_TAXI_SMOKE=1`; the fixed flags are given above. For a production build, use the same CMake/toolchain invocation with an empty flags value and a separate `production/build` directory. Generate symbols with `mipsel-none-elf-nm --defined-only --print-size` and run `source/test/ps1_stack_headroom.py` before any additional native replay.

The recorded candidate static space was 22,324 bytes production, 19,652 stock, 18,876 taxi and 21,788 fixed. The stock route observed 13.00 FPS; its three window crossings differ from the earlier baseline's four, so its whole-frame mean is not a matched-work speedup claim.

## Inspect existing native RAM

The sprite inspector accepts explicit paths and reads the actual native ELF DWARF types/addresses:

```bash
python3 "$PS1_REPRO_ARCHIVE/inspect_sprite_ram.py" \
  "$PS1_REPRO_CAND/stock/build/bore2.elf" "$PS1_REPRO_CAND/stock/ram.bin" \
  "$PS1_REPRO_CAND/stock/sprite-ram.json"
```

Use `taxi/rom/bore2.elf` for taxi, or `matched/build/bore2.elf` with `matched/3600/ram.bin` and `matched/4800/ram.bin`. All 136 owner slots are inspected, but only allocated rectangles are exercised. The helper intentionally asserts this historical 44-byte `Spr` layout. Endpoint disjointness does not prove continuous full-cache pressure behavior.

The heap inspector is deliberately preserved as a historical analysis script. It expects the exact sibling directory names above, baseline `stock/ram.bin` plus `symbols.txt`, candidate stock/taxi equivalents, and candidate `snapshot.json`. Restore that metadata from the committed native record:

```bash
python3 - <<'PY'
import json, os
from pathlib import Path
p = Path(os.environ['PS1_REPRO_ROOT']) / '20261207-integrated'
record = json.loads((p / 'source/docs/rendering/2026-12-07/integrated-native-results.json').read_text())
(p / 'snapshot.json').write_text(json.dumps(record['source_snapshot'], indent=2) + '\n')
PY
python3 "$PS1_REPRO_ROOT/20261207-console-ci/inspect_heap_stack.py"
```

It hard-codes the historical candidate commit and checks that the baseline reproduces its 8,160-byte painted gap. Do not repurpose its report for later source without a separately reviewed adaptation. Recorded candidate preserved heap-to-stack gaps were 9,232 bytes stock and 8,440 bytes taxi, with 6,176-byte SDK heap spans. These are route-specific observations from the `0x5ac0ffee` paint applied at `main` entry, not bounds for every stack path.

ELF debug paths and raw disc timestamps can vary across workspaces. Compare executable/payload bytes and the explicitly recorded state or images before claiming identity. The CI stock/taxi evidence matched the local reports, symbols, routes, memory reports and all 230/6 PNG bytes; compact CI artifacts did not include those executables or full RAM. All performance and memory evidence is emulator evidence, not physical-console validation.
