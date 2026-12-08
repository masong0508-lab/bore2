# Sprite refresh recovery — December 7, 2026

This pass starts from published `main` commit `f31388f32dccb4426a564de6cf6aef98b851dece`. The previous Android resident, console cache and lighting changes had already reached `main`; their final verification reports had not been committed. Those reports and the original native reproduction helpers are now preserved in the [completed December 7 handoff](RENDER_CONTINUITY_2026-12-07.md#completed-ci-handoff).

The new production changes affect the shared **PS1 and Dreamcast** renderer. DS/DSi and Android use separate actor renderers, so this pass does not establish those ports' complete turning or rendering parity.

## Reproduced household refresh defects

The old `draw_sims()` visited household members in index order and let the first eligible sprite consume the only refresh. A production-entry fixture gave an earlier member an error score of 6 and a later turned member 90; the earlier member still won. The short-circuit condition then skipped scoring later members. Scoring also pins their allocated pixels for the scene, so a refresh could reclaim a later visible household member's unpinned image.

The repaired scheduler prepares each member's current pose and anchor once, scores and pins every eligible household image, then chooses the greatest error. Equal priorities rotate. Submission still follows the original member order, including the car of a driver whose own culling sphere is outside the view. Player, floor, away-state and near/far rules retain their existing behavior.

A missing image has priority 100000. Repeated failures could therefore stay ahead of valid turning sprites even after adding priority selection. The scheduler now observes whether `crowd_renders` actually increased. An unsuccessful attempt backs off for eight eligible refresh opportunities, giving other members a turn while retaining the existing cached-image or visible-model fallback. A returned old sprite is not mistaken for a successful new render.

The existing **one household attempt per game frame** and **six-frame forced-refresh interval** remain. A second scene call in the same game frame cannot spend another attempt. The scratch arrays are static; native compilation shows the `draw_sims()` stack frame changing from 224 to 232 bytes, rather than placing the arrays on the stack.

## Complete images become ready only after successful rendering

Two independent production-path failures were reproduced:

1. A valid cached image moved from `(0, 256)` to `(0, 272)`. Image setup then ran out of packet space, but the old readiness flag caused a scene sprite to reference the new, unrendered rectangle. Allocation now retains readiness only when the original pixels still fit at the same coordinates. A moved or insufficiently sized cell stays invalid until rendering completes.
2. Image setup succeeded, but space ran out after only one of two body quads. The previous renderer submitted that partial image and marked it ready. The image pass now records its packet cursor, primitive counters and failure count. Failed setup rewinds its partial allocation. Failed body rendering restores the scene's ordering table and lens, cancels the unsubmitted image list and reclaims its packets. Previous scene work and allocation-failure diagnostics remain intact.

`crowd.c` commits new sprite metadata only after `gfx_imp_end()` reports success. A cancelled same-cell refresh leaves the previous pixels usable; a cancelled relocated refresh permits the normal model fallback. Successful complete images follow the existing GPU submission path. This adds 16 bytes of renderer transaction state on the 32-bit targets without reducing geometry, sprite-pool capacity or image detail.

## Host regressions

Run the integrated entry point:

```sh
bash test/projection_regression.sh
```

The final suite passes the existing 576 exact near-render packet streams, 848 full-detail depth-limit events, 10,496 allocator-oracle queries and 80 emitted floor-color checks, together with the scene/citizen fixtures and the new cases below.

| New coverage | Evidence |
|---|---|
| Ten household scenarios: turn priority, equal-priority rotation, repeated calls, forced pacing, blocked missing images, retained cached images, eligibility/count changes, pose anchors and car ordering | [Actual production-entry results](rendering/2026-12-07/sprite-refresh/household-host-results.json) |
| Nine image-cache scenarios: initial/partial setup failure, missing model, old-image preservation, completed relocation, partial body cancellation, recovery and ownership shrinkage | [Actual renderer-path results](rendering/2026-12-07/sprite-refresh/cache-image-host-results.json) |
| Baseline household and final cache-image failures | [Household red log](rendering/2026-12-07/sprite-refresh/household-baseline-red.log), [cache-image red log](rendering/2026-12-07/sprite-refresh/cache-image-baseline-red.log) |
| Parent's fresh combined run | [Complete passing log](rendering/2026-12-07/sprite-refresh/host-green.log) |

The final cache-image fixture fails 25 assertions against the original `f31388f` renderer. Household edge cases sometimes fail the same original pin-order assertion; ten scenarios are not ten distinct original bugs. The image fixture executes the real allocator, GTE, packet allocation, image begin/end and sprite submission. It replaces only model geometry with fixed production-emitted quads and observes the final hardware submission boundary. Host results establish those contracts, not physical-console rendering.

## Native PS1 builds, replay and package

The normal production ISO/CHD, ordinary city replay and six controller-driven taxi cases pass using the pinned PSn00bSDK/compiler and DuckStation/OpenBIOS with 2 MiB RAM. The actual soundtrack extracted from each disc matches the generated default 126-track bank. The production CHD's raw-image hash also matches the audited disc. Exact source/tool/package hashes and commands are in the [native record](rendering/2026-12-07/sprite-refresh/ps1-native-results.json).

| Build | Static space for SDK heap and CPU stack | Margin above the 16,384-byte guard |
|---|---:|---:|
| Production | 21,260 bytes | 4,876 bytes |
| Ordinary city | 18,660 bytes | 2,276 bytes |
| Taxi | 17,868 bytes | 1,484 bytes |
| Fixed-scene diagnostic | 20,796 bytes | 4,412 bytes |

These are static headroom values, not maximum runtime stack measurements for every game path.

The [city replay](rendering/2026-12-07/sprite-refresh/ps1-stock-candidate.json) completes 1,166 live draws over 5,465 live vblanks: **12.79 mean emulated FPS**. The [fresh baseline](rendering/2026-12-07/sprite-refresh/ps1-stock-baseline.json) completes 1,185 draws: **13.00 FPS**. The candidate crosses four world windows and the baseline three; adaptive timing changes the path and sampled workload. This route result is not evidence of an overall frame-rate improvement. Both runs record zero packet-overflow frames or denied allocations. Nine 25-capture bursts have no detected flash or local-switch candidates; those finite samples cannot rule out every possible flicker.

All [six taxi cases](rendering/2026-12-07/sprite-refresh/ps1-taxi.json) pass actual controller purchase, payment, movement and destination checks. Native street, interior and later-city captures were inspected. Two representative captures from the candidate follow:

![Native PS1 street capture](rendering/2026-12-07/sprite-refresh/ps1-street.png)

![Native PS1 interior capture](rendering/2026-12-07/sprite-refresh/ps1-interior.png)

### Fixed world and camera comparison

The differing ordinary routes prompted one focused comparison using the existing full-detail frozen scene. Both builds use unprofiled 3,600/4,800-vblank endpoints. All 27 recorded scalar fields and all six camera/map/options hashes match at all four endpoints. Each measured interval completes 172 draws, retains detail radius ten and shed level zero, and emits identical world geometry counts: 258 floor, 99 wall, zero prop-bucket and 232 roof/far-bucket primitives per draw. There are no packet overflows.

| Measured cost, hblanks per completed draw | Baseline | Candidate | Observed change |
|---|---:|---:|---:|
| Complete CPU frame work | 1,693.2035 | 1,682.2616 | −0.646% |
| Entire people stage | 237.8023 | 227.0058 | −4.540% |
| Household stage including preparation | 117.7151 | 106.6686 | −9.384% |
| World rendering | 1,336.6512 | 1,336.4186 | −0.017% |

The repair intentionally changes which household images are refreshed, and their primitive workload differs. These are lower observed costs in this fixed scene, not equal-instruction throughput measurements or a general gameplay FPS claim. Household preparation moved outside the old narrow profiling bucket, so this comparison uses the inclusive household, scene and complete-frame counters.

[Comparison, exact command arrays and source hashes](rendering/2026-12-07/sprite-refresh/fixed-scene-comparison.json) · [Baseline endpoints](rendering/2026-12-07/sprite-refresh/fixed-scene-baseline.json) · [Candidate endpoints](rendering/2026-12-07/sprite-refresh/fixed-scene-candidate.json) · [Reproduction probe](rendering/2026-12-07/sprite-refresh/fixed_scene_probe.py).

To reproduce, configure each source with `-DAUTO_CITY=1 -DAUTO_LOTS=0 -DAUTO_LOTS_K=6 -DAUTO_CAMTEST=2 -DAB_LOCK4=1 -DAB_FREEZE=150 -DAB_NOSHED=1`, build `iso` into `OUTPUT/build`, export the pinned `PS1_SDK` and `PS1_REGTEST`, then run `python3 fixed_scene_probe.py OUTPUT SOURCE`. The probe's first argument owns its output directories and its second selects the source containing the memory guard. The detailed comparison records tool hashes and commands. Frozen timing is separate from production gameplay.

## Current download and remaining limits

The README previously led with `disc/BORE2.chd`, last rebuilt by `ccdc33d` on October 27, 2026. Updating source did not replace that historical file. The primary download instructions now point to the latest successful `main` build artifacts and ask readers to match the run's source commit to the change they want to play. The historical disc remains available.

QA-001 remains open: PS1's ordinary city is still well below 30 FPS. QA-009 remains partial: these are specific repaired sprite lifecycle/scheduling defects, not proof of complete scene, animation or cross-port parity. PS1 and Dreamcast compile the changed shared renderer. DS/DSi's separate household geometry path and Android's Java/GLES actors do not use this cache; DS simplified town-resident facing remains a separate follow-up. Native results here are emulator evidence, not physical-console or physical-phone measurements.
