# Renderer optimization and Android world boundaries — 2026-12-06

This pass follows the [rendering-continuity repairs](RENDER_CONTINUITY_2026-12-06.md). It fixes Android's remaining world-edge origin mismatch and evaluates smaller PS1 rendering costs while retaining the existing geometry, colors, texture coordinates, subdivision limits, content and save formats.

## Android version 33: one origin for walking and rendering

The map center was constrained by its zoom-dependent radius, while the walking grid used a smaller three-block window. The nine-block native scene applied a third constraint without reporting its changed origin to Java. At an outer world boundary, a valid walking position could consequently refer to grass in the collision grid and water in the displayed mesh.

Walking now selects the same scene center as the collision grid. Native mesh construction preserves that requested origin and supplies bounded ocean beyond the finite world. Request readiness, picking, ground queries and residents use that scene origin. Returning to overview requests its map-centered scene. Saved coordinates and world generation are retained, as are version 32's fixed follow envelope, ordinary 22-tile follow distance and camera/fog continuity.

Both origin errors were reproduced before correction. Sixteen native fixtures cover four edges and four corners in generations 8 and 9. Native mesh/mask/height data then feeds the actual Java routing and ground-query code: **64 routes and 3,392 steps** retain their world coordinates, ground heights and ±26.5-tile follow coverage. All seven map-radius controls are checked. The outermost-land fixtures use the existing world-editor API only in tests; naturally generated shorelines need not reach every world edge.

The full host pass includes 12 native executables, 32 mobile Java programs, four audio/failure Java programs and 42 Python checks. Existing tree-identity and 200,000 camera/rebase configuration tests remain enabled. See the [Android source hashes and red/green evidence](rendering/2026-12-06/android33-boundary-host-results.json) and [Android release notes](../ports/android/README.md). Host fixtures do not measure phone frame pacing; APK/emulator verification is a separate workflow.

### Native verification follow-up: Android version 34 audio recovery

The version 33 APK passed API 24 compatibility and the API 30 render/life/music suite. Its API 35 run rendered and orbited the neighborhood on actual 16,384-byte pages, but failed the audio-progress gate: the system denied the resume, top-resumed and window-focus requests, exhausting the app's automatic recovery. The [original failed result](rendering/2026-12-06/android33-api35-focus-failure.json) is preserved; it was not replaced with a retry.

[Android 15's focus policy](https://developer.android.com/about/versions/15/behavior-changes-15#restrictions-audio-focus) requires a qualifying foreground state. [AOSP's hardening implementation](https://android.googlesource.com/platform/frameworks/base/+/fc990b40b47dc6df666f56c1b080a8a1f991a372/services/core/java/com/android/server/audio/HardeningEnforcer.java) checks the audio-focus AppOp separately from the process state printed in the denial log. The first failure did not capture AppOps or UID capabilities, so it establishes exhausted application recovery, not that the platform denial was transient.

Version 34 retains the existing immediate lifecycle opportunities and adds at most three delayed requests, spaced 500, 1,000 and 2,000 milliseconds apart. Automatic delayed recovery requires current window focus and, on API 29 or newer, current top-resumed state. A system focus grant remains necessary for playback. Pause, mute, disable, closure, focus callbacks, real readiness loss and explicit controls cancel the pending startup recovery. Generation tokens make callbacks from an earlier resume inert. An initial "not ready yet" notification preserves the first genuine foreground opportunity, and repeated notifications cannot replenish the budget.

The production-helper regression first reproduced the exhausted-budget and initial-false ordering failures. The final host pass and independent review confirm **79 recovery checks**, alongside the existing sequencer, library, renderer-failure and package suites. [Exact source hashes and host evidence](rendering/2026-12-06/android34-audio-host-results.json). Compatibility failures now also capture read-only AppOps and ActivityManager diagnostics; assertions, timeouts, permissions, soundtrack content and saved life coordinates are retained. The exact version 34 APK/API 35 workflow must establish actual platform recovery separately from these host policy checks.

## PS1: remove redundant arithmetic without changing render decisions

Near-render vertices start with byte-valued color and texture endpoints. Midpoint subdivision and clipped-edge interpolation remain between those endpoints. The normal fractional UV rounding bias cannot move an interpolated texel outside the original integer bounds. Packing those channels directly therefore preserves the GPU words while removing repeated clamps. Nonstandard compile-time UV rounding retains the previous clamped path.

The near-surface depth test also avoids division: for positive depth and divisor, `dz > depth / divisor` is equivalent to `dz * divisor > depth`. A short circuit handles large depth differences before multiplication, keeping the evaluated product within 2,599 × 255. The loose-path division by four becomes a shift after its positive, bounded-depth check. Native GCC reports 30 to eight instructions in the RGB packer and 29 to nine in the UV packer; each textured near packet calls both packers four times. The recursive stack frame remains 128 bytes and the nonrecursive helper remains 384 bytes.

For floor, storey and roof traversal, each frustum plane is linear along a tile row. Its maximum occurs at one endpoint of the current interval. If that endpoint already passes, the entire interval passes and the solver can skip division. An empty interval stops further work. Nonempty bounds remain exact, and the flat-roof fallback retains its existing empty-interval behavior.

### Equivalence checks

`bash test/projection_regression.sh` compiles the real renderer paths with the existing Dreamcast C GTE implementation. It checks:

- 576 unchanged near-renderer packet streams, including clipping, split direction, painter order, interpolation, piece budgets and 848 full-depth limit events.
- 524,288 color/UV endpoint and interpolation cases.
- 3,279,180 production near-render decisions around quotient boundaries, covering all 255 configured divisors and the default.
- 1,248,800 row intervals and 29,530,880 individual tile/plane comparisons against an independent 64-bit oracle, using actual camera matrices, widescreen modes, camera angles, floor/storey/roof origins and signed boundary cases.
- The existing 4,860 near-corner and 4,860 cross-scale projection checks, clipped terrain packets, billboard lens changes and state restoration.

Temporary mutation controls fail when a row loses an extra edge tile, a depth comparison changes from strict to inclusive, or half-texel rounding disappears. Additional sanitizer checks cover nonstandard UV rounding and a maximal integer depth difference. These controls do not add instrumentation to production.

Counting actual row-solver divisions in the identical host fixture gives **5,725,597 before and 1,073,335 after**, a reduction of **81.254%**. This is an operation count for that fixture, not an FPS measurement. [Operation-count evidence](rendering/2026-12-06/ps1-row-span-operation-results.json).

## Default-timing native replay

All four isolated builds use the same PSn00bSDK 0.24/GCC 12.3 toolchain, DuckStation/OpenBIOS runner, route and normal 126-track bank. They run for 7,200 vblanks on **2 MiB RAM** with the existing adaptive detail settings. `AB_LOCK4`, `AB_NOSHED` and full profiling are disabled. The minimum static heap/stack headroom remains **16,384 bytes**.

| Variant | Mean emulated FPS | Mean CPU hblanks | Mean world hblanks | Free bytes for heap and stack | Observed untouched heap/stack gap |
|---|---:|---:|---:|---:|---:|
| Baseline `6f81744`, console source `f770a56` | 12.60 | 1,136.98 | 833.52 | 18,596 | 8,176 |
| Near-render changes only | 12.49 | 1,140.96 | 859.74 | 18,692 | 8,272 |
| Row-span changes only | 12.38 | 1,168.54 | 869.42 | 18,484 | 8,064 |
| Combined changes | 12.64 | 1,140.22 | 840.77 | 18,580 | 8,160 |

The baseline reproduces every field of the prior combined-source CI replay. Every variant passes the packet, memory and sampled temporal checks: 225 captures each, no flash/local-switch candidates and no packet overflow or denied allocation. The observed modified stack extent is 4,224 bytes in each run, above an SDK heap span of 6,176 bytes. These paint gaps describe the sampled route, not a bound for every game path.

**These adaptive replay aggregates do not establish a broad frame-rate improvement.** The combined result changes by only 0.04 FPS while mean CPU cost increases 0.28%. Frame cadence changes the sampled scene and simulation work; for example, the near-only replay reaches five window crossings and world block 416, while baseline reaches four crossings and block 415. This is why the isolated candidates and their unfavorable results are retained alongside the combined result. [Complete native results, hashes and limitations](rendering/2026-12-06/ps1-optimization-stock-results.json).

## Matched-work native diagnostic

The existing close-home fixture provides a separate comparison with fixed world state, clock and camera, full detail, and frozen logic. Its flags are `AUTO_CITY=1`, `AUTO_LOTS=0`, `AUTO_LOTS_K=6`, `AUTO_CAMTEST=2`, `AB_LOCK4=1`, `AB_FREEZE=150` and `AB_NOSHED=1`. All three builds retain the normal bank, 2 MiB RAM and 16 KiB memory guard. This diagnostic changes test timing deliberately and is reported separately from ordinary gameplay.

Subtracting cumulative counters at 3,600 and 4,800 vblanks and dividing by completed draws gives:

| Variant | Mean world-render hblanks | Change from baseline |
|---|---:|---:|
| Baseline | 1,422.813 | — |
| Near-render changes | 1,388.220 | −2.431% |
| Combined changes | 1,387.226 | **−2.501%** |

The actual 56-byte camera structure, world state and maps match across all six endpoint snapshots. Each completed world draw retains 258 floor, 99 wall, zero prop-bucket and 232 roof/far-bucket primitives. Far counters also match per completed draw: 40 quads, 24 clips, 538 cone tests, 53 land primitives, 67 building primitives and zero trees. The detail radius remains ten tiles and the speed-helper shed level remains zero. The combined build retains 20,716 bytes of static heap/stack space in this diagnostic.

This supports retaining the arithmetic simplifications: **world-render CPU work falls by about 2.5% in this fixed full-detail scene with the recorded geometry workload preserved**. It does not establish a whole-frame or gameplay FPS improvement. Crowd representation differs between builds, so complete-frame CPU totals and screenshots are not matched. Frame-driven animation also remains active. In-progress far counters are excluded from the matching claim; completed-frame accumulators provide the comparison. [Raw endpoints, source/toolchain hashes and comparison limits](rendering/2026-12-06/ps1-optimization-matched-results.json).

## Remaining work

The PS1 city route remains approximately 12.6 emulated FPS, so QA-001 stays open. World rendering accounts for 73.3% of baseline CPU cost; the observed GPU wait peaks at one hblank. Ground-storey rendering and roofs are substantial measured costs, while existing timing scopes also include setup, props and local trees. This pass does not claim a 30 FPS city, complete cross-port visual parity, or physical-console/phone performance.

## Reproduction

```sh
bash test/projection_regression.sh
bash test/ps1_stream_motion.sh "$PWD/out-ps1-stream-motion"
```

The native command requires the SDK and regtest runner described in `tools/perf/README.md`; use the normal bank and default RAM/timing. Android host checks and native APK/emulator checks are recorded in `.github/workflows/build-android.yml`. The comparison files bind each result to source and artifact hashes so independently compiled variants cannot be mistaken for a different revision.
