## Spec compliance

❌ Issues found. A roster update while an NPC has a queued action never reaches the new reconciliation code through the Activity. This breaks the required cancellation of obsolete input and can leave a newly eligible resident waiting through the landing.

## Strengths

- `IndoorCrowd.java:30` preserves prior admitted order, compacts IDs and cells together, and tracks the mover by identity. The replacement loop releases one candidate victim at a time and restores its blocker on failure. `IndoorCrowd.java:69` excludes live waypoints from candidate placements while leaving them available to the existing connectivity search.
- `InteriorView.java:207` retains the painted identities that survive a delta and cancels TALK to removed targets. `IndoorContinuityViewTest.java:83` verifies the generated Ben doorway retains its sub-tile center, 357 ms elapsed time and single dispatch after a same-seed addition. `IndoorContinuityViewTest.java:148` exercises the exact landing retry with the latest candidate.

## Issues

**Important — forward fresh rosters while input is pending.** `MainActivity.java:1024` drops the update before computing any residents when `InteriorView.busy()` is true. At `InteriorView.java:285` that covers a queued action during NPC transit as well as an actual player path. Consequently, if an Activity refresh changes the snapshot during a queued TALK, the view still has the old target, mover and priority when its landing callback runs. It can dispatch obsolete input or route using obsolete occupancy. The same guard also loses a repeat refresh that would replace the list used by a planned landing retry. The existing view-level pending-input test at `IndoorContinuityViewTest.java:134` calls the setter directly. Allow the production roster update while an NPC action is pending, retaining the player-route guard already enforced at `InteriorView.java:179`. Add a focused Activity-boundary regression or an equivalent executable test of the production refresh eligibility decision.

**Minor — compiler evidence.** `task-2-report.md:42` records a system-modules warning in the Java 17 host compilation. The reported gate exited successfully. Capture a warning-free Java 17 result in the clean CI release run.

## Scoped checks and evidence boundaries

- For the pending-input integration risk, inspected the Activity’s refresh caller (`MainActivity.java:1592`), the entry guard and the definition of view busy. The control flow resolves this finding without rerunning the host suites.
- For priority scope, checked the existing producer at `MainActivity.java:1044`. It prepends only the available READY contact for the current place and floor before applying the ordinary eight-person cap. For blocker rollback, checked `IndoorCrowd.java:242`. The unchanged safety search examines actual blocked cells for reachable adjacency and validates the entry, stairs, stations and all clear cells.
- ⚠️ Installed Android behavior and packaging are outside this task diff. The later release gate should identify exact installed APK, package, source commit and clean inputs for device evidence. Host tests do not establish native results, the 126/127 soundtrack artifacts or APK SDK metadata. No suite was rerun. The earlier frozen checksum and portable results are implementer-reported at `task-2-report.md:40`.

## Assessment

**Task quality — Needs fixes.** The planner and view preserve identity across the exercised transitions. The production Activity currently suppresses a required class of those transitions.
