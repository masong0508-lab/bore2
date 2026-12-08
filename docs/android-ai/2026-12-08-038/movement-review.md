### Spec compliance

❌ Needs a correction to visible resident hit testing. A tap on the center of the last painted resident can queue a floor walk when the elapsed movement crosses a tile midpoint before the next draw. See the focused reproduction below.

⚠️ Installed-APK lifecycle and frame timing require the separate native run. The local report records the ordinary movement checksum and host suite results in `task-1-report.md:74`. The reviewed package leaves the planner, persistence, rewards, scheduling rules and audio untouched.

### Strengths

- `InteriorView.java:77–114` separates preference, availability and player path state. The first suspension freezes elapsed time and removes the movement callback. Repeated notifications preserve that snapshot. A disabled preference permits an existing step to land. The generated-room test checks repeated, overlapping visibility/focus notifications and exact arrival timing at `IndoorContinuityViewTest.java:81–99`.
- `InteriorView.java:117–143,237–274` keeps one in-flight step and one pending descriptor. Landing clears both before dispatching through current-state routing. `InteriorView.java:277–286` still validates every player edge against the plan and crowd. The unchanged `IndoorCrowd.java:199–207` checks reachability of clear tiles, stations and adjacent standing spaces. The planner call remains responsible for reservations and the four-edge bound. Debug log construction stays behind the debuggable flag and multi-edge checks.
- `InteriorView.java:169–188,211–213,229–242,288` distinguishes same-roster goal changes from removal, replacement, decoration and detach. The action, cancellation, teardown and changed-goal assertions exercise those transitions in `IndoorContinuityViewTest.java:118–181`.
- Cross-interface review of the working tree found the preference in `MainActivity.java:301–306`, foreground activation after preference restoration at `MainActivity.java:1585–1589`, and deactivation before indoor cancellation at `MainActivity.java:1599–1605`. Back cancellation and external action guards consume the expanded busy state at `MainActivity.java:812,838,981`.

### Issues

**Important — tap can select a different action from the one displayed.** The draw loop samples progress at `InteriorView.java:391–395`. The touch handler samples it again at `InteriorView.java:470–476`. Android can deliver an input event after the midpoint and before the next drawn frame. The current test draws immediately before emitting ACTION_UP at `IndoorContinuityViewTest.java:70–72`, so its samples always agree.

A focused scratch probe used the generated seed-1234 room, the production view, and the existing test event queue. It drew the crossing at elapsed 479 ms, advanced the clock 2 ms without calling onDraw, and tapped that frame's resident center. Production emitted `transit queued id=27329001 elapsed=481 cell=174 action=-1 target=173`, followed only by `arrived -1 173`. The player walked onto the old tile and no conversation opened. Store the rendered hit cell for the active step, initialize it to the source cell before the first frame, and clear or replace it with the associated step/roster. Add the inter-frame case and assert TALK reaches resident 27329001 exactly once. The render loop can store a primitive cell without allocating.

**Minor — local Java compiler warning.** The stripped-JDK fallback at `run_indoor_continuity.py:18–22` emits the system-modules-path warning documented at `task-1-report.md:74`. The source/target pair is authorized for local testing. Use the full Java 17 CI toolchain for compatibility evidence.

### Assessment

**Task quality — Needs fixes.** Suspension, deferred routing and cancellation are coherent. The reproduced inter-frame targeting defect changes the player's requested action. Native verification remains outstanding independently of this defect.
