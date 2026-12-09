## Spec compliance

✅ The Important production roster-refresh finding is resolved in `b5cb476`. `MainActivity.java:1024` and `InteriorView.java:179` both use `canRefreshPeople()`. Its definition at `InteriorView.java:285` accepts a refresh while input waits for an NPC and excludes an active player path. Other callers retain the full busy-state check.

## Evidence and assessment

`IndoorContinuityViewTest.java:134` sends a target departure through the shared eligibility decision during a queued TALK at 357 ms, then verifies cancellation and the surviving mover’s arrival. `IndoorContinuityViewTest.java:148` covers the other branch with a real player walk, checks that occupancy stays fixed during the route, and admits Juno on the next refresh after arrival. The implementer reports the expected behavioral failure with the previous eligibility decision and a passing generated-view test with the fix. No suite was rerun.

**Task quality — Approved.** No new breakage found in the fix diff. Exact installed-APK and clean Java 17 evidence remain release-gate items.
