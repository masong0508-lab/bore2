# Android AI pass — December 7, 2026

Version: **0.36-resident-ai**, version code **36**. Base: `38e18ac`.
This pass changes Android's existing offline resident simulation and indoor
presentation. It does not replace the console population engine or alter PS1,
Dreamcast, DS/DSi, world generation, soundtrack content or save keys.

## Coherent household choices

Previously, `HomeCare` chose meals, rest and chores from personal needs, while
the visible roommate chose furniture solely by time of day. The new pure
`HomeRoutine` chooser supplies both actual hourly actions and visible plans.
`HomeRoutineView` checks the correct roommate, shared address and HOME phase
before using that person's needs for a visible plan.

| Condition | Decision |
|---|---|
| Food at or below 25 | Meal before other home activities |
| Energy at or below 20, after urgent hunger | Recovery before an ordinary meal or leisure |
| Ordinary hunger | Meal at food 55 or below; Foodie at 65 |
| Ordinary tiredness | Recovery at energy 45 or below; Lazy at 60 |
| Household dirt | Clean at 12; Neat at 6; Messy at 30 |
| Needs satisfied | Stable trait-based reading, hobbies, stretching, seeking company or relaxation |
| Working, commuting or away | No household cleaning or recovery |
| Sleeping | Existing scheduled sleep recovery |

The baseline reproduction starts with energy 20, food 50 and dirt 36. At the
next hourly boundary the old code ate while energy fell to 17. The new code
restores energy to 42, leaves food at 42 and performs no meal or chore.
Critical hunger still wins when both needs are critical.

Relaxing and seeking company are distinct from recovery rest: they do not
grant energy, skills, money or relationship rewards. Meals remain self-funded
by the roommate; neither player cash nor groceries is consumed. Needs and
completed-action counters continue to advance on game-clock hour boundaries,
independent of how the player splits a wait into smaller actions.

The Household and Home care panels show the next plan and its reason. The day
conversation uses the real household intention; its follow-up rechecks state
after the conversation advances the clock. Public-venue activity rules and
ordinary contact rewards/cooldowns are retained.

## Visible goals and safe movement

Newly visible household residents are placed near their current goal. Later
intention changes keep their position and use the ordinary route planner.
Activity pose is separate from the furniture: a roommate can clean near the
sofa, read at the desk or do bodyweight exercise on a clear standing tile.
Activity poses apply only after reaching the goal.

Indoor access constraints remain strict. A one-tile passage can prevent an
NPC from moving between rooms without blocking player access. That resident
waits, with no false arrival or activity pose, until a valid move is possible.
This pass preserves that safety rule; it does not implement dynamic yielding
through single-file corridors or multi-floor household navigation.

The existing ten-field, version-1 HomeCare record and 128-character bound are
unchanged. Current intentions are derived rather than saved. All 60 portable
backup keys and existing contact records remain intact. Changing roommates
preserves home dirt but resets the previous member's personal needs/history.

## Decision and navigation optimization

`ResidentSchedule.Grid` now lazily retains reachable terrain and two neighboring
schedule decisions per residence, keyed by seed, stable identity, day and
existing time boundaries. Commutes retain exact original route blocks and
timing. A new grid invalidates terrain-dependent state. Normal grids contain
441 plan slots; the maximum accepted grid contains 1,089. Only queried
residences populate plans, each with at most 25 reachable cells and six cached
commute entries. Grid use remains confined to the Activity UI thread.

`IndoorCrowd` reuses three 324-element scratch arrays. Goal distances remain
separate from safety-search parents, and only the selected returned route is
allocated. Returned paths never alias mutable scratch. This adds 3,888 raw
scratch bytes per active room, excluding VM headers, while removing repeated
array allocation from movement and reachability checks.

### Desktop production-method measurements

These are actual baseline/candidate Java methods with matching checksums on
the same host JVM. They are not Android frame-rate measurements.

| Schedule workload | Baseline thread CPU | Candidate thread CPU | Baseline allocation | Candidate allocation |
|---|---:|---:|---:|---:|
| 432,000 warm full-day resident queries | 150.949 ms | 9.210 ms | 169,781,760 B | 723,488 B |
| 2,000 warm street snapshots | 47.779 ms | 8.087 ms | 42,211,448 B | 2,796,304 B |
| 500 cold grid + first street snapshot | 11.349 ms | 13.782 ms | 18,672,000 B | 23,244,000 B |

Schedule results are medians of seven alternating-order samples. Warm query
CPU fell 93.90%; warm street snapshot CPU fell 83.07%. Cold setup is more
expensive: an empty normal grid allocates 1,792 additional bytes on this JVM,
and the first snapshot is approximately 27.56 rather than 22.70 microseconds.
The full-day workload is a stress case, not measured gameplay query frequency.

| Indoor workload | Baseline allocation | Candidate allocation |
|---|---:|---:|
| 100 cold room creations | 1,653,384 B | 998,184 B |
| 6,000 goal updates, 910 moves | 18,153,680 B | 21,840 B |
| 6,000 player routes to furnishings | 16,320,000 B | 288,000 B |

Goal-update allocation fell 99.88%; player-route allocation fell 98.24%.
Indoor CPU evidence also records current-thread CPU separately from elapsed
wall time, but is a single observation per process without CPU isolation.
Current-thread CPU excludes separate JVM GC/JIT workers. No benchmark here
establishes whole-game FPS, physical-phone frame pacing or battery savings.

## Verification and reproducibility

Retained records: [combined host log](android-ai/2026-12-07/host-mobile.log),
[household results](android-ai/2026-12-07/household-results.json),
[original failing priority case](android-ai/2026-12-07/household-baseline-red.log),
[navigation baseline](android-ai/2026-12-07/indoor-baseline-benchmark.json),
[navigation candidate](android-ai/2026-12-07/indoor-candidate-benchmark.json),
[schedule results](android-ai/2026-12-07/schedule-results.json), and
[all seven schedule benchmark samples](android-ai/2026-12-07/schedule-benchmark.json).

- Actual pre-change `HomeCare` fails the urgent-rest reproduction; the new code passes.
- Household tests cover 1,286 intention/trait assertions, phase restrictions,
  clock chunking and unchanged legacy saves.
- Navigation traces match the original exactly: 32,166 checks, 171 moves and
  checksum `94d26858ac9d5209`, including caller-owned paths and blocked goals.
- Schedule equivalence covers 4,048,040 exact checks against the preserved
  production oracle, including every minute of seven weekdays, terrain
  barriers, changed identity/seed/residence, camera views and invalid inputs.
- Presentation tests exercise 32 real safe furnishing arrivals and preserve
  waiting at a generated narrow passage. Existing dialogue tests also cover
  actual home plans and rejecting stale home context while at work.
- The normal Android workflow compiles these tests with Temurin 17. Local
  JDK21 checks use Java17 source/target syntax because that runtime lacks
  `ct.sym`; they alone do not establish Java17 API compatibility.

The native fixture uses the actual world generator and Java schedule to find
a valid two-storey home and a Neat roommate. The installed APK's real Wait UI
then exercises a chore, critical meal, critical rest and working-away case,
preserving player resources and rewards. It checks displayed intentions and a
cold reload through freshly loaded in-memory state. Host fixture generation
is separate from installed-APK execution.

Host-only fixture command:

```sh
python3 -B ports/android/test/emulator_ai.py --fixture-only --output OUTPUT
```

On the existing debug emulator with the actual APK installed:

```sh
python3 ports/android/test/emulator_ai.py
```

The script refuses to seed a physical device. Native results and screenshots
are saved into the normal `BORE2-android-render-evidence` workflow artifact.

### Exact-build results

The reviewed implementation was published as
[`7781fb49`](https://github.com/masong0508-lab/bore2/commit/7781fb49dcd6cb33a104c63b404848090c0f8bc2),
with source tree `672e97e48dc66d4670924165a49d6a8a6cfc6743`.
The [source manifest](android-ai/2026-12-07/source-7781fb49.json) records the
changed Android/workflow file hashes. Final review and the separate evidence
consistency review are complete. The subsequent evidence update changes only
documentation, not this tested application or workflow.

The [normal Android run](https://github.com/masong0508-lab/bore2/actions/runs/47975513399)
completed successfully on its first attempt at that exact source commit.
Runtime checks used x86_64 Android emulators. Physical-phone frame pacing
and battery use were not measured in this pass.

| Job | Result | Coverage |
|---|---|---|
| [Bootstrap](https://github.com/masong0508-lab/bore2/actions/runs/47975513399/job/147171785589) | PASS | Temurin 17 host regressions, actual APK assembly, packaged soundtrack and native alignment |
| [Android 11 / API30](https://github.com/masong0508-lab/bore2/actions/runs/47975513399/job/147172941258) | PASS | Backup/restore, activity waits, rendering, life/economy, music lifecycle, new household AI and renderer-failure recovery |
| [Android 7 / API24](https://github.com/masong0508-lab/bore2/actions/runs/47975513399/job/147172941222) | PASS | 4 KiB pages, native loading, world rendering and audio lifecycle |
| [Android 15 / API35](https://github.com/masong0508-lab/bore2/actions/runs/47975513399/job/147172941266) | PASS | 16 KiB pages, native loading, world rendering and audio lifecycle |

The installed APK, using the generated Neat roommate Ben Moss, produced these
observed states after the actual 15-minute Wait crossed an hourly boundary:

| Case | Dirt | Energy | Food | Completed action |
|---|---:|---:|---:|---|
| Neat roommate, mild dirt | 0 | 89 | 92 | One chore, no meal |
| Critical hunger and exhaustion | 33 | 12 | 52 | One meal, no chore |
| Critical exhaustion, adequate food | 33 | 37 | 92 | Recovery rest, no meal or chore |
| Roommate working away | 6 | 92 | 92 | No household action |

All four cases passed the player cash, groceries, seven skills, contact and
reward preservation assertions, while retaining the normal player costs of
Wait. The home panels showed real intentions; the working case showed the
actual workplace without a fabricated home plan. The cleaned-home case also
passed cold reload, checking freshly loaded state and the displayed panel.
Existing life/economy/reload and AudioTrack/library/lifecycle checks passed
before the AI fixture; all four renderer-failure cases passed afterward.
The [CI record](android-ai/2026-12-07/ci-results.json) preserves job IDs,
artifact metadata and the relevant native PASS evidence.

Download the verified
[`BORE2-Android-candidate` artifact](https://github.com/masong0508-lab/bore2/actions/runs/47975513399/artifacts/16130306378)
and extract `BORE2-Android.apk`. The artifact archive SHA-256 is
`38b3f479a8db1905dc1819bbb756092d509300812547dc7d530e72b0a1c23455`.
Screenshots, per-case state and UI evidence are in
[`BORE2-android-render-evidence`](https://github.com/masong0508-lab/bore2/actions/runs/47975513399/artifacts/16131131861).
This verified APK contains the normal 126-track bank; it is separate from the
automatically built 127-track integration candidate.
That separate [integration run](https://github.com/masong0508-lab/bore2/actions/runs/47975513449)
also completed successfully at the same source commit.
