# Rendering continuity repairs — 2026-12-06

This repair pass starts from `7a593ac8532e79135169650ea396f7c06bc9ff95` and fixes seven reproduced rendering and stability defects. The first six repairs landed in `8b053f9`; its native CI then exposed an existing PS1 startup memory collision, repaired in the follow-up described below. World generation, save formats, activities and soundtrack content are preserved. Android is version 31, `0.31-render-continuity`.

## What changed

| Port | Reproduced defect | Correction and regression |
|---|---|---|
| PS1 / shared Dreamcast renderer | Far geometry is scaled by 16 before GTE projection, but the GTE reciprocal limit does not scale with it. A world corner could project at `(110,70)` in the detailed pass and `(152,112)` in the proxy pass. Ground could jump between these paths. | Reproject corners below the scaled GTE divide limit with the current camera lens, and prevent the ground fast path from accepting saturated projections. The actual renderer regression checks 4,860 near/far corners across four lenses and emitted ground-packet coordinates. |
| PS1 / shared Dreamcast renderer | A large triangle crossing the eye could round a near-plane intersection back to depth zero. Reversing a shared edge could also change its rounded intersection. | Interpolate the near-plane crossing with an exact ratio from a canonical endpoint and pin its depth to the positive near plane. The regression includes the formerly failing span from −32,000 to +32,000 and exercises the actual clipped packet emitter. |
| PS1 | The first title render's recursive near-surface subdivision could overwrite the SDK's cached CD directory in stock 2 MiB RAM. The next file lookup then hung or jumped to invalid code. The old 8 KiB static memory gate accepted the crashing executable. | Losslessly pack roof heights into two bits, preserving all six 81×81 corner grids and recovering 9,720 bytes of data storage. Require 16 KiB of combined SDK heap/CPU stack space. The unchanged native taxi replay now boots and completes all six purchases; cached directory bytes remain intact. |
| DS / DSi | Entering one building removed upper floors and walls from every building on the lot, leaving a detached building's roof floating. Wall shortening could also affect the unrelated building. | Assign the cutaway to the controlled Sim's actual enclosed building. Floors, walls, furniture, Sims, thought bubbles and static-cache identity follow the same ownership. Regression checks cover 18 building/roof/storey combinations and a native replay moving outside → building 1 → building 2. |
| DS / DSi | A distant pool deck began at the lot center instead of the northwest corner used by its preview. Much of the deck disappeared when its representation changed. | Use the same lot-space origin in both render paths. Actual preview and proxy clauses agree in 72 orientation, size and neighborhood-offset cases. |
| Android | Recentring the scene removed some park and forest trees while their collision cells remained blocked. | Retain every physical tree throughout the existing bounded 9×9-block scene. The native regression identifies individual trees by world coordinates and trunk-cap height, and checks their collision cells before and after recentering in generations 8 and 9. |
| Android | Supported wide camera views exposed the square edge of the loaded terrain. | Constrain effective camera distance using aspect, orbit, pitch and follow position. Fade the outer half block into the current sky. Drawing and picking use the same resulting projection. Independent ray tests cover 100,000 camera combinations, including the full ±26.5-tile walking-window offsets. |

## Visual evidence

### Android finite scene coverage

These captures use the actual native scene mesh and production GLES2 shader on Mesa llvmpipe. They are offscreen render evidence, not Android device screenshots or performance measurements. Both steep views request distance 105 at a 1280×512 viewport and pitch 76°. The corrected camera uses effective distance 73.63088 to retain foreground terrain. Ordinary portrait distance 48 is unchanged.

Before:

![Steep Android view exposing the finite square scene](rendering/2026-12-06/android-steep-before.png)

After:

![Steep Android view retaining foreground terrain](rendering/2026-12-06/android-steep-after.png)

At pitch 24°, the effective distance is 91.299225 and the distant scene blends into the sky:

![Shallow Android view with continuous foreground and a faded horizon](rendering/2026-12-06/android-shallow-after.png)

### DS detached buildings

Native melonDS captures at a fixed camera. Left: controlled Sim outside, both exteriors intact. Middle: controlled Sim inside the first building. Right: controlled Sim inside the second. Only the occupied building loses its upper geometry.

![Three DS frames with the cutaway following the occupied building](rendering/2026-12-06/ds-detached-cutaway.png)

### PS1 stock-city traversal

Representative native 320×240 DuckStation/OpenBIOS frame from the default-timing 2 MiB replay:

![PS1 stock-city traversal at frame 4600](rendering/2026-12-06/ps1-city-4600.png)

### PS1 startup heap/stack collision

The native taxi replay failed on both the pre-fix baseline and the first rendering repair. At the first title frame, the modified far projection routines had not executed. The SDK retained a 2 KiB path table and a 4 KiB root directory above the resident executable. In the failing repair build, that left only 2,640 bytes below the stack top. Recursive near-surface subdivision used 424-byte frames and wrote into the cached directory. A later `WALLS.BIN` lookup copied a corrupted filename length over its saved return address, producing the observed invalid jump to `0x060c7e00`.

Before, the controller replay remained at the loading screen:

![PS1 replay stalled at Title 100 percent before the memory repair](rendering/2026-12-06/ps1-startup-before.png)

After, the same capture point reaches the real town map and the replay completes all six taxi cases:

![PS1 replay reaches the town map after recovering render memory](rendering/2026-12-06/ps1-startup-after.png)

Every roof-cache writer stores a height from zero to three. Packing four corners per byte instead of two reduces the six grids from 19,926 to 10,206 bytes without reducing their dimensions. The shift helper carries the half-byte displacement of an 18-tile world-window move and keeps padding out of valid corners. Its test checks every height on every layer and 6,561 shift combinations.

The repaired taxi executable has **17,932 bytes** free for heap plus stack, compared with **8,836 bytes** in the failing one. The SDK heap actually occupies 6,176 bytes including allocator headers. The completed taxi replay retains a **6,152-byte untouched gap** between that heap and the deepest observed stack write; the stock-city replay retains **6,960 bytes**. Both cached directories match the disc exactly. These are measurements of the sampled replays, not a bound for every game path.

The updated static guard requires 16 KiB of combined free space and rejects the formerly accepted layout. The default build and the separate full-content candidate enable `pipefail` around the guard's output pipeline, so a rejection cannot be hidden by `tee`.

## Verification on the repaired source

| Check | Observed result |
|---|---|
| Real near/far/crowd renderer host regression | Pass: 4,860 existing near-corner checks, 4,860 new cross-scale checks, ground packets, near-plane clipping, lens changes and billboard state restoration. Uses the real Dreamcast C GTE implementation. |
| PS1 native moving-house replay | The projection repair passed build/disc packaging and 4,100 vblanks on 2 MiB, with 53 native captures and no large-flash candidates in two 25-vblank bursts. This local replay preceded the roof-cache memory follow-up. |
| PS1 native stock-city replay | Build and disc packaging passed; 7,200 vblanks; four world-window crossings; zero packet-overflow frames or denied allocations. Nine 25-vblank bursts produced no large isolated flash or local-switch candidates. |
| PS1 measured frame delivery | Final source: **12.64 mean emulated FPS**, 1,152 live frames over 5,465 live vblanks. The pre-fix route measured 12.89 FPS and the projection-only repair measured 12.79 FPS. This remains slow and is not a performance improvement. The final bursts contain 170 identical adjacent refresh pairs; runtime cadence means the scene samples are not frame-identical between builds. |
| PS1 memory/packet checks | Final stock-city peak packet use 50,160 bytes; 18,724 bytes free for SDK heap plus stack, above the new 16,384-byte gate. No packet overflow or denied allocation. Worst measured world-window shift: 321 hblanks, compared with 230 before the memory follow-up. |
| PS1 native startup/taxi regression | Repaired source boots on 2 MiB and passes all six controller-driven fare/destination cases. Native RAM confirms intact CD directories and the heap/stack gaps reported above; no invalid-code exception appears. |
| Roof-cache and memory-gate regressions | Strict C11 plus sanitizer checks passed for exact height packing and 6,561 shifts. Four actual CLI tests cover the previously unsafe ELF layout, the new budget boundary, stricter budgets and invalid symbols. The actual CI pipeline was also run against the old 9,612-byte ELF and correctly exited with failure. |
| DS portable regressions | Detached floor/wall ownership and pool-deck coordinates passed. Both new production-code harnesses also passed AddressSanitizer/UndefinedBehaviorSanitizer checks, with leak detection disabled for the test environment. |
| DS native detached-building replay | ROM build/package and three phases passed; sampled frame triangle counts 3,348, 3,086 and 3,206, below the test's 4,096 gate. |
| DS existing stairwell replay | Passed on final DS source; three matched camera comparisons, peak 3,380 counted triangles. The sampled replay reported 30 FPS; this is not a general DS performance claim. |
| Android native mesh | Passed deterministic generated-scene, finite/bounded geometry, cached terrain, roof-shape and individual tree/collision checks. |
| Android portable mobile suite | All 31 Java tests passed, including 100,000 camera cases. Local compilation used the available JDK 21 compiler with source/target 17 and one environment warning about its missing system module path. CI uses JDK 17. |
| Android offscreen GLES | Production shader compiled, linked and rendered without GL errors; the reproduced steep and shallow views were visually reviewed. |
| Workflow integration | All changed YAML files and their embedded shell steps parsed; `git diff --check` passed. New portable checks are included in affected workflows, and DS CI uploads the native cutaway evidence. |

The final PS1 taxi and traversal replays used `src/world.c` SHA-256 `1b75c6f198abbb578e202757a6fb5f29b3325615eb2ea89f7857dc8f01ad2657` and `src/roof_height_cache.h` SHA-256 `69dc9db5ab06a78cc3ed33ffae90713bd91c89f58b91d08e0e52006009d80b80`. The unchanged projection fix in `src/far.c` is `65b8023eb533bd53d7bf97f675d41e206f77ac25141580f3230c3c02ad261012`. Compact reports are retained beside the captures: [PS1 traversal](rendering/2026-12-06/ps1-stream-results.json), [PS1 taxi](rendering/2026-12-06/ps1-taxi-results.json), [PS1 memory diagnosis and verification](rendering/2026-12-06/ps1-memory-results.json), [DS cutaway](rendering/2026-12-06/ds-cutaway-results.json), [DS stairwell](rendering/2026-12-06/ds-stairwell-results.json).

## Repeating the focused checks

From the repository root:

```sh
bash test/projection_regression.sh
python3 test/test_ps1_stack_headroom.py
cc -O2 -std=c11 -Wall -Wextra -Werror -Isrc \
  test/roof_height_cache_test.c -o /tmp/bore-roof-height-cache
/tmp/bore-roof-height-cache
python3 ports/dsi/test/ds_cutaway_test.py
python3 ports/dsi/test/ds_pool_deck_test.py

cc -std=gnu11 -O2 -DBORE_MESH_VERIFY_HILL_CACHE \
  -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp \
  ports/android/test/scene_mesh_test.c \
  ports/android/app/src/main/cpp/scene_mesh.c \
  ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c \
  -lm -o /tmp/bore-scene-mesh
/tmp/bore-scene-mesh

javac -Xlint:all -d /tmp/bore-coverage \
  ports/android/app/src/main/java/com/bore2/game/SceneCoverage.java \
  ports/android/test/SceneCoverageTest.java
java -cp /tmp/bore-coverage com.bore2.game.SceneCoverageTest
```

With the repository's native test toolchains and runners installed:

```sh
PS1_SDK=/path/to/PSn00bSDK PS1_REGTEST=/path/to/duckstation-regtest \
  bash test/ps1_house_motion_visual.sh /tmp/bore-house-motion
PS1_SDK=/path/to/PSn00bSDK PS1_REGTEST=/path/to/duckstation-regtest \
  bash test/ps1_stream_motion.sh /tmp/bore-stream-motion
PS1_SDK=/path/to/PSn00bSDK PS1_REGTEST=/path/to/duckstation-regtest \
  bash test/native_taxi_smoke.sh ps1 /tmp/bore-taxi
DSRUN=/path/to/dsrun bash ports/dsi/test/ds_cutaway_smoke.sh /tmp/bore-cutaway
DSRUN=/path/to/dsrun bash ports/dsi/test/ds_roof_stair_smoke.sh /tmp/bore-roof-stairs
```

## Remaining work and limits

This is a repair of reproduced failures, not closure of the entire rendering audit. PS1 city frame delivery remains below target; the new stock-timing trace provides a current profile for that work. Historic near-geometry GTE saturation paths, affine texture distortion and untested camera/rotation combinations still need their own reproductions. Temporal sampling cannot establish that every frame is free of flicker.

The Android coverage regression traces rays to the target-height plane. It does not prove coverage for every edited terrain profile. Normal sampled terrain and the reproduced views were checked, but Android emulator/phone behavior and GPU cost still require the normal runtime workflows and physical-device verification. Native Dreamcast build/runtime verification is a separate workflow gate; the local projection test alone does not establish Dreamcast hardware behavior.

Normal builds continue to use the default 126-track bank. The separate full-content candidate workflow remains responsible for its 127-track artifacts; this pass does not alter either bank.
