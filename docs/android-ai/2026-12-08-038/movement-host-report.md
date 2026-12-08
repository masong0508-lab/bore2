# Task 1 report

Completed the production movement change and deterministic host regression against the generated seed-1234, generation-9 home. The installed-APK checks and Activity wiring belong to the other integration tasks.

## Changed files

- `ports/android/app/src/main/java/com/bore2/game/InteriorView.java`
- `ports/android/test/IndoorContinuityViewTest.java`
- `ports/android/test/run_indoor_continuity.py`
- Under `ports/android/test/continuity_stubs/android/`: `content/Context.java`, `content/pm/ApplicationInfo.java`, `graphics/Canvas.java`, `graphics/Paint.java`, `os/SystemClock.java`, `util/Log.java`, `view/MotionEvent.java` and `view/View.java`.

## Baseline reproduction

Before modifying the view, ran the actual baseline probe recorded in reconnaissance:

```sh
p=/workspace/scratch/4b6401816633/android38-indoor-baseline
java -cp "$p/classes" com.bore2.game.IndoorBaseline "$p/raw.txt"
```

Verified that output by recompiling the view from the exact git object:

```sh
j=ports/android/app/src/main/java
testout=$(mktemp -d)
git show cf91a642:"$j/com/bore2/game/InteriorView.java" > "$testout/InteriorView.java"
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath "$p/stubs:$j" -d "$testout" "$testout/InteriorView.java" "$p/stubs/com/bore2/game/IndoorBaseline.java"
java -cp "$testout" com.bore2.game.IndoorBaseline "$p/raw.txt"
```

Both runs reported the same three-edge route through 191, 173, 174 and 175. Focus loss at 320 ms discarded the step at visible cell 173 and jumped to 175. Tapping the moving resident at 173 discarded the step and immediately installed the TALK route [171, 172, 173, 174].

## View and lifecycle contract

The view starts inactive until its owner calls `setActive(true)`. `setMotionEnabled` stores the Crowds preference. `setActive(false)` clears player input, cancels pose callbacks and preserves the resident step with its accumulated active time. Window/view visibility and window focus independently suspend and resume it. Repeated notifications neither advance the step nor start another one. The renderer and hit tester use the same frozen progress. Disabling Crowds lets a resident finish their current crossing when active.

A pending action contains only the action and its cell/identity, including the identity under a moving resident hit. Stations are represented by the slot in the action. Dispatch uses the current crowd to route after landing, with existing checks at each player edge and at arrival. Back/cancel, background, population/geometry replacement, decoration transitions and detach remove pending input. A same-roster intention change preserves the current step and checks its landing against the updated goals. A blocked hit on the logical endpoint while the resident is visibly elsewhere leaves prior accepted input intact.

Activity integration from the 0.37 layout (line numbers change with the social patch):

- In `toggleCrowds` (baseline line 301), update only the preference with `interiorView.setMotionEnabled(crowdMotion)`. In `showMode` (baseline lines 302–305), supply both `setActive(resumed&&inInterior)` and `setMotionEnabled(crowdMotion)`. The root integrator confirmed these sites and the lifecycle calls below have been wired.
- In `onResume` (baseline line 1553), apply the preference, then `setActive(inInterior)` after `resumed=true`.
- In `onPause` (baseline line 1567), use `setActive(false)` before the existing indoor cancel. This preserves the preference and drops queued input before any subsequent room callback.

## Debug grammar

All messages use the existing `Bore2AI` tag. The four new messages require the app debuggable flag and more than one edge:

```text
transit paused id=<movingResidentId> elapsed=<activeMilliseconds> cell=<visibleCell>
transit resumed id=<movingResidentId> elapsed=<activeMilliseconds> cell=<visibleCell>
transit queued id=<movingResidentId> elapsed=<activeMilliseconds> cell=<visibleCell> action=<int> target=<int>
transit dispatch id=<movingResidentId> elapsed=<durationMilliseconds> cell=<landedCell> action=<int> target=<int>
```

TALK is -5 and its target is the tapped resident ID. WALK is -1 and its target is the floor cell. Station actions use their slot and target -1. EXIT, UP and DOWN are -2, -3 and -4 respectively, with target -1. The existing `transit arrived` precedes dispatch. Start, arrived and goal grammar are preserved. Task 3 received the grammar directly.

## Verification

```sh
python3 -B ports/android/test/run_indoor_continuity.py
```

Passed. The runner regenerates the installed-APK planning fixture, runs the actual view on a deterministic callback queue and observes its drawn actor centers, input effects and lifecycle events. Cases cover overlapping and repeated view/window/focus changes, precise elapsed time across two interruptions, no callbacks or progress while suspended, one arrival, newest valid action, visible TALK, WALK, station, exit and both stairs, cancellation, background activation, preference toggling, same-roster goals and six replacement/teardown cases. Both one-edge walking and a release-flag three-edge route have coverage.

```sh
j=ports/android/app/src/main/java
testout=$(mktemp -d)
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath "$j" -d "$testout" ports/android/test/{InteriorPlanTest,IndoorTransitTest,IndoorCrowdTraceTest,IndoorMotionTest,IndoorRoutineTest,IndoorCrowdTest}.java
for name in InteriorPlanTest IndoorTransitTest IndoorCrowdTraceTest IndoorMotionTest IndoorRoutineTest IndoorCrowdTest; do java -cp "$testout" com.bore2.game."$name"; done
git diff --check
```

Passed all six host suites and whitespace validation. The unchanged crowd trace produced 171 moves, 32,166 checks and checksum `94d26858ac9d5209`. The stripped local JDK has no `javac` executable or Java 17 release image. Its compiler module successfully compiled all tests with source/target 17 and issued the expected system-module-path warning. Native Android lifecycle timing and APK verification remain part of the release matrix.

## Review fix, round 1

Added a test that paints the actual generated resident at 479 ms, advances the callback clock to 481 ms without drawing again, and sends ACTION_UP at that painted center. Before the fix, `python3 -B ports/android/test/run_indoor_continuity.py` failed with `transit queued id=27329001 elapsed=481 cell=174 action=-1 target=173`. The corrected view records the moving resident's tile from the actual painted center, using the same screen-to-cell mapping as touch events. Each new step initializes this value from its origin, and clearing/replacing/landing the step resets it. The queued message now records `elapsed=481 cell=173 action=-5 target=27329001`, followed by the single expected TALK after landing. Tests also tap the prior position after replacing the roster and tap the step origin before its first animation frame.

`python3 -B ports/android/test/run_indoor_continuity.py` passed after the change, printing `Indoor continuity PASS: actual view pause, resume, visible hits, deferred routes, goals and invalidation on generated doorway 173`. `git diff --check` passed. The native agent and root received the log clarification: the queued message carries actual active input time and the last painted resident cell. Between frames that cell may differ from the interpolation at input time. Pause/resume messages describe the preserved progress and dispatch describes the landing, as before.
