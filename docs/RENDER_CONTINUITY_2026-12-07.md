# Resident, sprite and ground continuity — 2026-12-07

This pass continues the [previous rendering and optimization work](RENDER_OPTIMIZATION_2026-12-06.md). It repairs reproduced scene-handoff, sprite-cache and near-ground shading defects, then measures the combined console changes against a freshly reproduced baseline. The normal 126-track bank, save formats and rendering detail limits remain in place.

## Android 35: commit the neighborhood and its residents together

The renderer previously uploaded a replacement neighborhood before the UI callback supplied its matching residents. During that interval, the resident revision check rejected the old population, so the new neighborhood's first frame omitted every resident.

The scene request now carries its resident snapshot. A successful GPU-buffer upload commits the mesh, scene origin, revision, ground/ray indexes and residents together. Failed uploads retain the previous valid scene and population. The UI callback adopts the same snapshot and then reconciles any newer schedule changes; an intentionally empty snapshot clears the old residents.

The regression executes the actual production `SceneRenderer`, ground/index helpers and avatar helpers with controlled Android UI/GLES boundaries. The old source and a mutation that removes population adoption both draw zero residents before the queued ready callback. The corrected source draws the expected resident immediately. Additional cases cover changed origins and ground heights, failed uploads, superseded requests, context recreation, empty populations and malformed entries. [Source hashes and reproduced host results](rendering/2026-12-07/android35-resident-host-results.json).

This host fixture proves ordering and submission behavior. APK/emulator evidence and package provenance are recorded separately; it does not measure physical-phone frame pacing or establish every animation's visual continuity.

### Preserve the first native failure and repair its observation path

The [first version 35 workflow](https://github.com/masong0508-lab/bore2/actions/runs/47949252867), on `929fa1e`, passed bootstrap, API 30 gameplay/render/save/music/failure-recovery checks, and API 35 compatibility on measured 16,384-byte pages. Its API 24 compatibility job failed while settling the initial viewport: UIAutomator PID 3824 timed out connecting `UiAutomation`, logged its own exception and killed itself with exit 137. Game PID 3123 remained foreground/resumed, the captured frame contained the neighborhood and residents, and music continued advancing. The original failed job and artifact are retained.

The compatibility helper now treats that specifically identified inspection failure as a missing observation. Recognition requires the exact UI dump command and exit 137, plus the connection exception in subprocess output or fresh same-PID AndroidRuntime rows containing the connection exception and both UIAutomator stack frames. Generic kills, stale logs, mismatched PIDs and unrelated errors still fail. The raw diagnostic is recorded in the result.

After a recognized failure, the viewport must establish a fresh three-second unchanged interval. The existing 20-second observation deadline remains, late successful observations are rejected, and persistent failures or resizing still fail. An already-running adb operation retains its existing 45-second timeout, so this is not a strict 20-second wall-clock bound. Process-scoped app health, actual AudioTrack progress and process continuity remain required. [The reproduced failure, exact helper hashes and 41 compatibility/log regression checks](rendering/2026-12-07/android35-ui-connection-host-results.json). This correction changes the verification harness only; Android game sources and version 35 are unchanged.

## PS1 and Dreamcast: preserve every live sprite owner

The shared sprite cache has 128 citizen slots and eight household slots. Its shelf accounting included all 136, but its gap finder only considered citizens and stopped after 64 occupants. A direct production-code reproduction gave household slot 129 and citizen slot 0 the same `(0, 256, 32, 64)` rectangle. A separate fixture reproduced overlaps after 64 narrow occupants.

The gap finder now considers all 136 owners and advances past overlapping intervals until it finds a valid gap. It has no truncated occupancy array and removes the previous 256-byte local sorting arrays. An independent 640-pixel occupancy oracle checks 10,496 gap queries, including mixed owner order and shelves with more than 64 narrow cells.

Three related lifecycle repairs keep those valid allocations usable:

- `crowd_forget()` now invalidates household sprite images and measurements. Its existing citizen model/face arrays remain limited to citizen IDs. Previously, appearance, aging and household-compaction callers passed household IDs that the function silently rejected.
- `draw_sims()` starts one cache epoch before household, traffic and citizen submission. Previously, `citizens_draw()` advanced the epoch after household images had already been submitted, making those textures eligible for replacement during the same scene.
- A failed citizen refresh remains eligible for the ordinary cached-sprite/LOD fallback. Previously, the scheduler marked it drawn even when `crowd_sprite()` returned failure. The failed request is not retried repeatedly in that frame.

Actual production caller fixtures verify the epoch order, including empty scenes. A failed-refresh fixture changes from one visible citizen with no submission to one visible citizen with one LOD submission. Successful refreshes still submit one sprite. [Reproductions, source hashes and scoped regression results](rendering/2026-12-07/sprite-cache-results.json).

These fixes do not change the household scheduler's lowest-index-first refresh policy. Refresh fairness remains a separate candidate for reproduction and measurement.

## Ground lighting remains continuous at the near-render threshold

Ordinary grass included corner variation, but the near path omitted it. Near 2×2 paving computed contact shadows and then overwrote them with variation. Changing camera distance could therefore change the same ground's color and erase wall-contact shading.

Both geometry paths now consume the same packed corner shades. Near tiles also reuse the existing floor-shading cache, avoiding repeated lighting, noise and contact-shadow calculations. Water retains its animated path. Cache capacity is unchanged. Upper-storey rendering keeps its existing uncached behavior while receiving the same near-shading correction.

The regression calls the actual `floor_tile()` and `floor_block()` functions, the Dreamcast C GTE and the actual GPU packet emitters. Its first red run had 16 wrong emitted corner colors among 48 checks. Literal expected colors now pass through near/ordinary/return transitions with caching enabled and disabled. Further cases cover cold near-cache entries, ambient-light changes, contact-shadow toggling, material edits and sloped ground.

Review also reproduced a missing cache input: `gfx_light_key()` omits `gfx_cel`, although the lighting function uses it. Packing cel mode into the existing floor-cache key removes that stale-shade case without enlarging the key. This is a verified cache-contract defect; no active gameplay caller changing cel mode was observed. The final floor fixture checks **80 emitted corner colors with zero failures**. [Integrated host results and preserved red logs](rendering/2026-12-07/console-host-results.json).

## Near-renderer bounds calculation

The common uncut quad has exactly four known corners. Its bounds calculation now uses pairwise minimum/maximum operations directly. Clipped polygons retain their variable-vertex scan, with pointer setup folded into that scan. Original sentinel bounds, clipping, splitting, piece budgets, depth limits and packet order are retained.

The complete host projection suite preserves all **576 packet streams** and **848 full-detail depth-limit events**, along with the existing interpolation, depth-decision, frustum-row and cross-scale checks. The new sprite, scene-caller and floor-color fixtures run from the same `test/projection_regression.sh` entry point.

In the isolated near-helper experiment, the fixed full-detail scene's world-render cost fell from 1,387.274 to 1,352.462 hblanks per completed draw, or **2.509%**. Camera, world state, maps and completed world-geometry counters matched. The nonrecursive helper's native stack frame fell from 384 to 368 bytes; recursive frames remained 128 bytes. Resident code grew by 400 bytes. [Exact isolated experiment, artifacts and limits](rendering/2026-12-07/near-helper-results.json).

That result applies to the measured world-render stage. Crowd representation and complete-frame workload differed, so it is not a gameplay FPS claim. The integrated native result must account for the floor and sprite repairs as well; percentages from separate experiments must not be added together.

## Combined native PS1 result

The exact five changed console sources were built in isolated production, stock-city, taxi and fixed-home configurations. All use the same pinned SDK/compiler and DuckStation/OpenBIOS runner, 2 MiB RAM and the default 126-track bank. The bank extracted from every actual runtime disc matches the generated bank. [Source, toolchain, package, RAM and counter evidence](rendering/2026-12-07/integrated-native-results.json).

### Fixed world and camera

Both sides of the comparison use unprofiled 3,600/4,800-vblank endpoints. The camera, world scalars, map bytes and options match at all four endpoints. Subtracting cumulative counters and dividing by completed draws gives:

| Metric | Baseline `89e1b10` | Combined changes | Reduction |
|---|---:|---:|---:|
| World-render hblanks per draw | 1,387.226 | 1,336.651 | **3.646%** |
| Ground/storey hblanks per draw | 645.155 | 603.913 | **6.393%** |

Each draw retains 258 floor, 99 wall, zero prop-bucket and 232 roof/far-bucket primitives. Far counts remain 40 quads, 24 clips, 538 cone tests, 53 land primitives, 67 building primitives and zero trees. Detail radius remains ten tiles and shed level remains zero. This is a controlled reduction in world-stage cost with the recorded geometry workload preserved. People and miscellaneous work differ after the sprite repairs, so complete-frame timing is outside that matching claim.

### Ordinary adaptive replay and memory

The 7,200-vblank stock replay passes with 1,185 live draws over 5,465 live vblanks: **13.00 mean emulated FPS**, compared with 12.64 for the freshly reproduced baseline. Mean CPU cost changes from 1,140.22 to 1,103.90 hblanks, and world cost from 840.77 to 797.79. The candidate crosses three world windows; the baseline crosses four. Adaptive timing changes the trajectory and sampled work, so those aggregate means are an observed route result, not an identical-work whole-frame speedup.

There are zero packet overflows, denied allocations, detected flash candidates or local-switch candidates. The temporal audit contains nine 25-capture bursts; it cannot exclude every possible flicker. All six controller-driven taxi cases also pass their payment, movement and destination checks.

| Build | Static space for SDK heap and CPU stack | Margin above the 16,384-byte guard |
|---|---:|---:|
| Production | 22,324 bytes | 5,940 bytes |
| Stock replay | 19,652 bytes | 3,268 bytes |
| Taxi replay | 18,876 bytes | 2,492 bytes |
| Fixed diagnostic | 21,788 bytes | 5,404 bytes |

Each configuration retains 1,072 more bytes than its previous counterpart. These figures are static headroom, not runtime stack watermarks.

Inspection of the existing endpoint RAM adds route-specific runtime evidence. Both stock and taxi runs have a 6,176-byte SDK heap span including headers. The untouched gap from that allocated heap to the deepest modified stack area is **9,232 bytes for stock** and **8,440 bytes for taxi**; modified stack extents are 4,224 and 4,240 bytes. The same inspector reproduces the previous stock gap of 8,160 bytes. No replay or extra production instrumentation was added. These paint observations do not bound every game path or prove that every stack byte was written. [Native heap/stack evidence](rendering/2026-12-07/ps1-runtime-memory-results.json).

### Actual sprite ownership in native RAM

The inspector derives `Spr` members, addresses, widths and signedness from the actual native ELF's DWARF. It checks every one of the 136 owner slots, using allocated `cw/ch` dimensions for bounds and overlap and checking ready texture dimensions separately.

| Stopped state | Allocated and ready cells | Household owners | Current-frame pins |
|---|---:|---|---|
| Stock traversal | 6 | 129, 130 | 129, 130 |
| Taxi | 1 | 129 | None |
| Fixed scene, 3,600 | 2 | 129 | 129 |
| Fixed scene, 4,800 | 2 | 129 | 129 |

All occupied rectangles are disjoint and within their shelf/VRAM bounds. These states establish real household participation, not simultaneous use of all 136 slots or continuous full-cache pressure. The targeted host fixture separately verifies that an already submitted owner survives competing allocation. Representative stock, fixed-home and taxi captures were reviewed without an additional blocking finding.

The [normal PS1 build workflow](https://github.com/masong0508-lab/bore2/actions/runs/47951321670) passes on published console source `4e6ab2e`. The production executable and all 36 named ISO payloads are byte-identical to the isolated verified build. Directory-record timestamps differ; whole ELF and raw-disc byte identity are not claimed. The downloaded full-disc CHD's raw hash matches the audited disc, and its actual soundtrack matches the normal 126-track bank. The host job passes all 18 world-coherence checks and the integrated renderer regressions. [Package and source-provenance proof](rendering/2026-12-07/ps1-package-results.json).

QA-001 remains open: the ordinary city route is still well below 30 FPS. QA-009 remains partially addressed; this pass does not establish every scene or camera transition, complete port parity, or physical-console performance. Remaining normal console workflow results are recorded separately as they complete.

## Reproduction

```sh
bash test/projection_regression.sh
python3 ports/android/test/scene_population_test.py
```

Native PS1 checks use the pinned SDK/runner described in `tools/perf/README.md`, the normal soundtrack bank, 2 MiB RAM and the existing 16,384-byte static heap/stack guard. The ordinary stream replay and six taxi cases retain their normal timing. Fixed-scene diagnostic timing is reported separately from ordinary gameplay. Native Dreamcast and Android coverage comes from their normal build workflows.
