# Task 2 · Indoor resident continuity

Implemented on `improve/android39-venue-continuity`, base `0658218dbe34546b160380b26a6d700493b3245b`, commit `10efe9be472968f93d90181a399c88d7a9e7ab74`. The host production-view regression, focused planner tests, existing continuity parser suite and complete portable gate passed. Installed-APK verification belongs to the release gate.

## Behavior and files

- `ports/android/app/src/main/java/com/bore2/game/IndoorCrowd.java` retains IDs and committed cells in prior admitted order, releases departed blockers, and fills safe vacancies from the snapshot. A valid priority gets first use of a vacancy. At capacity, it tries nonmoving incumbents starting with the last. A failed placement restores the exact old blocker before the next attempt. The arrays compact only on success. `create` uses the same placement scorer, candidate ordering and complete connectivity check with no incoming occupants or priority.
- A surviving `Step` keeps its from/to geometry and path. Reconciliation returns the same step unless its dense index changes, in which case it returns a correctly indexed step sharing the immutable path. Its waypoints are excluded only from seat candidates. Normal player pathfinding continues to see the clear waypoints. A removed mover releases its committed endpoint and returns no step.
- `ports/android/app/src/main/java/com/bore2/game/InteriorView.java` stores the latest snapshot and keeps elapsed time and suspension state on a surviving walk. Pending input waits for that walk, subject to the current target still being admitted. A departing mover cancels the callback and dependent input. A waiting candidate gets one retry from the latest snapshot at landing, before a queued action routes against the current occupants. The existing motion scheduler drives this work.
- The view keeps up to four last-painted ID/cell pairs and discards departed IDs at each delta, including when an ID leaves and returns between two frames. A tap before the next redraw resolves the painted identity against the live crowd. Styles derive from admitted IDs, and goal and intention arrays match requested IDs. Geometry, seed, decoration and detach paths clear the painted and motion state as before. Debug builds emit admitted-order snapshots such as `resident roster people=27197933:228,27329001:245,42:226,43:229`. Empty rooms emit `resident roster people=`. Existing transit event fields and timing are preserved.
- `ports/android/app/src/main/java/com/bore2/game/MainActivity.java` passes the optional priority to the indoor setter. The floor-filtered local list already prepends the eligible READY meeting contact. The caller verifies the current place, READY state and availability of that first entry. The current player-busy guard and existing attendance and floor filters were retained.
- `ports/android/test/IndoorCrowdTest.java`, `ports/android/test/IndoorContinuityViewTest.java` and `ports/android/test/continuity_stubs/android/graphics/Canvas.java` cover reconciliation and interactions through normal planner and production-view APIs. The Canvas stub records four resident translations and one player translation. Existing test mains already run in CI.

## TDD evidence

1. Expanded the Canvas recorder and added a production-view assertion before changing production. Ran `python3 -B ports/android/test/run_indoor_continuity.py` from the repository root. It exited 1 with `adding Juno moved Ben away from his paused painted center`. Generated seed 1234, generation 9, home 27263466, player 170. The real trace was `191,173,174,175`, TALK target 27329001, elapsed 357 ms, painted cell 173, followed by focus loss. The failing step was the same-seed roster addition. Full output is in `/tmp/bore39-task2/view-red.log`.
2. Added planner cases calling the required reconcile interface. Compiled with `java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -sourcepath ports/android/app/src/main/java -d /tmp/bore39-task2 ports/android/test/IndoorCrowdTest.java`. The baseline compilation exited 1 with the expected missing `reconcile` symbol, recorded in `/tmp/bore39-task2/crowd-red.log`. After implementing it the planner test passed. After wiring the view the original painted-center repro passed, including exact resume, landing and listener checks.
3. The initial empty-room protocol test independently failed with `initial empty room snapshot missing; movement=[]`. The output is in `/tmp/bore39-task2/empty-red.log`. After distinguishing an unopened roster from a reported empty snapshot, the production view passed.

## Selected regressions

- Ben pauses with TALK queued at 357 ms. Adding Juno preserves the sub-tile center and player-busy state. No callback is queued or executed while hidden. Ben resumes at 357 ms, stays in transit for 602 ms, lands one millisecond later and delivers one TALK. A second generated walk uses `191→173→174→192`. Resident 100 departs from a lower index while Ben is paused. A tap at Ben's previous frame queues the correct ID at the correct elapsed time after compaction.
- A stationary target leaving a live walk cancels its pending TALK. Removing and readmitting it before repaint does not revive it. A full-room READY-priority admission also cancels TALK to the evicted target while Ben still arrives exactly once. A replacement deliberately seated at the same cell 228 as the previously painted resident cannot inherit its pixels. A separately permuted request makes Ben reach Kitchen and resident 100 reach Bed. The baseline full replacement, focus/background, preference, pending action and release-log tests still run, with a genuine seed change added to cancellation coverage.
- A furnished 3×4 room has one safe vacancy after `95→94→93`. A candidate cannot take the origin during the crossing. Two updates change the waiting candidate from ID 2 to ID 3. At landing, without another call to `setPeople`, the log contains `resident roster people=1:93,3:95` exactly once. With motion disabled for subsequent steps, there are zero idle callbacks.
- Pure planner tests cover reorder, changing preferred seat, overflow, removal, null/negative/duplicate inputs, optional priority, preserved ordinary-step mover and dense index remap. They verify every clear tile, entry, stairs and each station remain reachable, every occupied tile agrees with its ID, and every admitted resident has reachable cardinal TALK adjacency.
- A four-edge corridor retains path geometry and ordinary access while excluding the mover's waypoints from admission. A second valid room has mover 2 traverse `112→111→129`. Two departing residents make the intermediate cell 111 safe for seating. The same candidate and preference take 111 after landing and another safe cell during transit. This tests an intermediate that would genuinely be claimed with incomplete path exclusion.
- **Rollback boundary.** In an unchanged valid room, a stationary priority victim can ordinarily yield its own safe seat. The defensive rollback cases therefore pass changed station requirements to the planner. Requiring two incumbent seats to be clear makes every single removal fail and verifies all original IDs, cells and blockers remain intact. Requiring a single different victim's seat to be clear makes the last eviction fail and the preceding one succeed. The normal tight-room tests use fixed valid geometry.

## Verification

From repository root:

```sh
bash /tmp/bore39-task2/focused.sh
python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_continuity.py -v
bash /tmp/bore39-task2/portable.sh
git show --check 10efe9b
```

- Focused results in `/tmp/bore39-task2/focused.log`: crowd, transit, motion, frozen trace and generated-room production view all passed. The frozen trace retained 171 moves, 32,166 checks and checksum `94d26858ac9d5209`. The motion test completed 1,200 safe moves. The focused javac command explicitly includes the existing `InteriorPlanTest` dependency used by `IndoorTransitTest`.
- All six existing exact-build continuity parser/tap tests passed in `/tmp/bore39-task2/trace-parser.log`.
- Full portable results in `/tmp/bore39-task2/portable.log`: the native C scene boundary test produced its generation 8/9 fixture, and all 40 Java test mains in the Android workflow's portable block exited 0, including the final neighborhood test consuming that fixture. This task adds no new main. The script uses Task 1's workflow-equivalent command with a separate Task 2 output directory. The local compiler module emitted the existing system-modules warning for Java 17 source/target mode. CI uses Temurin 17.
- Self-review checked atomic blocker restoration, compaction ordering, identity-aware arrival and pending input, last-frame invalidation, one retry per affected landing, and absence of new polling or drawing allocations. `git diff --cached --check` and `git show --check` passed. The commit contains only the six Task 2 files. Android runtime timing, snapshots and UI behavior on the exact APK remain for native verification.

## Review round 1 · Forward roster updates while a resident action waits

Commit `b5cb476179b5cef33a02ffcf4b83a6e646c5a8f3` fixes the Activity-boundary issue. The earlier full-player-busy guard described above suppressed both a player route and a queued TALK. `MainActivity.updateIndoorResidents` and `InteriorView.setPeople` now use the same `canRefreshPeople()` decision. An open room accepts a snapshot while input waits for a moving resident. An active player path defers the refresh and protects the route's occupied cells. Other gameplay callers keep the existing `busy()` semantics.

The production-view test queues TALK to resident 100 while Ben is 357 ms into a three-edge transit, then gates the changed snapshot through the same decision the Activity uses. With the old eligibility rule extracted into that predicate, the test failed with `refresh guard kept a pending TALK for a departed target`. The log ended at `transit queued id=27329001 elapsed=357 cell=173 action=-5 target=100`. With the corrected decision the snapshot reaches reconciliation and cancels that TALK. A second test taps a real floor tile to start a player walk, observes the guard reject a refresh, tries the setter directly, and verifies that occupancy stays fixed until the player arrives at 172. The next refresh admits Juno.

Commands and results from the repository root:

```text
python3 -B ports/android/test/run_indoor_continuity.py
  Test before adding canRefreshPeople: exit 1, missing production method.
  Old Activity eligibility extracted unchanged: exit 1, refresh guard kept a pending TALK for a departed target.
  Shared open-room/player-path eligibility: exit 0.
  Indoor continuity PASS: identity-bound hits, stable roster, exact pause/resume, landing admission and deferred actions on generated rooms
git diff --cached --check
  exit 0
git show --check --oneline b5cb476
  exit 0
```

Detailed runs are in `/tmp/bore39-task2/gate-red-missing.log`, `gate-red-behavior.log` and `gate-green.log` in the same directory. The same local Java 17 source/target warning appeared. The correction changes the Activity eligibility guard, the shared predicate and its generated-view coverage. The portable planner, motion and trace implementations are identical to the version verified above. Exact-APK and clean Java 17 CI evidence remain with the release gate.
