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

The production-helper regression first reproduced the exhausted-budget and initial-false ordering failures. The final host pass and independent review confirm **79 recovery checks**, alongside the existing sequencer, library, renderer-failure and package suites. [Exact source hashes and host evidence](rendering/2026-12-06/android34-audio-host-results.json). Compatibility failures now also capture read-only AppOps and ActivityManager diagnostics; assertions, timeouts, permissions, soundtrack content and saved life coordinates are retained.

The exact version 34 API 35 run on source `b412d49` then **passed on its first attempt and exercised actual delayed recovery**. Resume, top-resumed and window-focus requests were denied again. The first two delayed requests were also denied; the third was granted, 3,527 ms after the logged window-focus attempt. The score loaded only after that grant, and both rendered samples and the real AudioTrack playback head advanced with nonzero peaks. Background silence and same-process foreground resumption also passed, with one score load throughout. The emulator measured **16,384-byte pages**; the packaged bank remained 126 tracks / 74 archive tracks. [Native recovery sequence, AppOps state and evidence hashes](rendering/2026-12-06/android34-api35-recovery-results.json). This verifies recovery for the observed version 34 run without rewriting the limits of the earlier version 33 evidence.

### Completed Android APK and gameplay verification

All four jobs in the [version 34 workflow](https://github.com/masong0508-lab/bore2/actions/runs/47726036663) passed on attempt one, with no retries. The actual APK manifest reports version code 34 / `0.34-foreground-audio-recovery`, minimum API 24 and target API 35. Its three native ABI libraries pass 16 KiB ELF/RELRO and ZIP alignment checks. The actual packaged bank retains all 126 tracks, including 74 archive tracks, and passes 126 audible-score checks. [Exact source, package hashes, job results and evidence](rendering/2026-12-06/android34-ci-results.json).

| Gate | Verified result |
|---|---|
| Bootstrap | Actual Java activity and all three native ABIs compile; host, package and soundtrack checks pass. |
| API 24, measured 4,096-byte pages | Native scene and orbit, real AudioTrack advancement, background pause and same-process resume pass. |
| API 30 gameplay and rendering | Portrait/orbit/landscape, walking, interiors/stairs, character and furniture persistence, activities/careers and home interactions pass. |
| API 30 saves and recovery | Real document-picker export, cancellation, corrupt-save rejection, restore and cold reload pass; all four shader/link/EGL/surface failure modes retain playable fallback and fresh-renderer retry. |
| API 35, measured 16,384-byte pages | Native scene/orbit and the observed bounded startup-audio recovery pass, followed by background pause and same-process resume. |

The reviewed walking and landscape captures retain the player, populated neighborhood and controls, with no high-confidence visible defect in those frames. Ordinary-world stills do not establish frame pacing on phones, every outer-world boundary or every animation across a mesh rebase. The boundary claim rests on the separate production mesh/routing fixtures above.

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

## Published console validation

All normal console workflows passed on the optimized source in `9457f02`: PS1 disc/host coherence, stock-city streaming, six controller-driven taxi cases, title/film/lens/moving-house captures, historical version 40/41/53 saves, and Dreamcast disc/title/film/skip/Build Mode/taxi checks. The stock CI result and symbol listing match the tested local composite byte-for-byte, as do all **230 PNG files**: 225 burst captures and five anchors. [Complete console CI record](rendering/2026-12-06/console-ci-results.json).

The subsequent `b412d49` default build also passed. Its downloaded production PS1 **ELF and EXE are byte-identical** to the tested `9457f02` package; the later commit changes Android audio and documentation only. The extracted disc soundtrack is the same verified default 126-track bank. Production heap/stack space is **21,252 bytes**; stock and taxi fixtures retain **18,580** and **17,804 bytes**. [Latest package and source-provenance proof](rendering/2026-12-06/ps1-latest-package-results.json).

Normal DS CI did not trigger because its watched source files were unchanged. Separate 127-track integration-candidate results are kept distinct from the normal 126-track downloads and measurements. These native checks use emulators; physical-device performance remains unmeasured.

## Verified builds and Android save transfer

| Platform | Normal 126-track build | Tested source |
|---|---|---|
| Android | [Version 34 APK artifact](https://github.com/masong0508-lab/bore2/actions/runs/47726036663/artifacts/16019872956) | `b412d49` |
| PS1 | [Disc BIN/CUE and ELF artifact](https://github.com/masong0508-lab/bore2/actions/runs/47726036708/artifacts/16019079495) | `b412d49`; production ELF/EXE byte-identical to tested console source `9457f02` |
| Dreamcast | [Disc artifact](https://github.com/masong0508-lab/bore2/actions/runs/47724430792/artifacts/16020175075) | `9457f02`; console sources unchanged by `b412d49` |

The actual version 33 and 34 APKs carry **different debug signing certificates**, as recorded in the [public-certificate comparison](rendering/2026-12-06/android33-34-signing-comparison.json). They therefore cannot be used for an ordinary in-place update from 33 to 34 under [Android's signing requirements](https://developer.android.com/studio/publish/app-signing). Before replacing an existing development installation, use **Life saves → Export life** and keep the old app until the exported file has been copied and verified. After replacement, use **Restore life**. Uninstalling removes the old app's private data. Life export carries the life save; separate music preferences are not included. Builds through version 22 lack in-app export; their separate authorized-ADB transfer instructions remain in [Updating development APKs](../ports/android/README.md#updating-development-apks). The successful API 30 save checks verify the current export/restore path; they do not imply automatic migration between differently signed installations.

## Remaining work

The PS1 city route remains approximately 12.6 emulated FPS, so QA-001 stays open. World rendering accounts for 73.3% of baseline CPU cost; the observed GPU wait peaks at one hblank. Ground-storey rendering and roofs are substantial measured costs, while existing timing scopes also include setup, props and local trees. This pass does not claim a 30 FPS city, complete cross-port visual parity, or physical-console/phone performance.

## Reproduction

```sh
bash test/projection_regression.sh
bash test/ps1_stream_motion.sh "$PWD/out-ps1-stream-motion"
```

The native command requires the SDK and regtest runner described in `tools/perf/README.md`; use the normal bank and default RAM/timing. Android host checks and native APK/emulator checks are recorded in `.github/workflows/build-android.yml`. The comparison files bind each result to source and artifact hashes so independently compiled variants cannot be mistaken for a different revision.
