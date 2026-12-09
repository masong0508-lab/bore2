# Android 0.39 whole-branch review

Reviewed `19a3b65ed8a95de7b937cd2068354136b7ea817b` through `4e09096559cdc308ad0b95cabaa356d5219e00f1` against the December 8 Android venue continuity design and implementation plan. This review covered the production callers, schedule and award rules, crowd model, view lifecycle, native fixture and driver, CI wiring, and recorded host evidence. A targeted host probe tested one additional production integration boundary. The reported suites were not rerun.

## Strengths

- The shared activity transaction captures the guest list after the native readiness decision and rechecks eligibility at completion. The meetup reservation uses inclusive overlap, and the existing contact policy owns the award, cooldown, daily budget and memory. The generated hotel, late arrival and end-of-lunch cases exercise these rules together. See `MainActivity.java:1533`, `VenueAttendance.java:8` and `VenueAttendanceTest.java:104`.
- The crowd reconciler retains blockers and seats by resident identity, tries replacement transactionally, and protects occupied path waypoints during admission. The production view associates painted cells with identity, carries elapsed motion across dense-index changes and retries postponed seating at landing. The view tests exercise actual taps, focus loss, callback timing and target departure. See `IndoorCrowd.java:30`, `InteriorView.java:125`, `InteriorView.java:207` and `IndoorContinuityViewTest.java:91`.
- The installed-APK driver combines typed saves with schedule, geometry, process-specific roster markers and real input. It checks emulator and package provenance before clearing data. The workflow retains the prior continuity and compatibility gates. The durable host reports cover the real view, 40 portable test mains, 12 venue verifier tests and six earlier trace tests. The independent check of 100 source inputs records a host-only fixture result. See `ports/android/test/emulator_ai_venue.py:215`, `.github/workflows/build-android.yml:191` and `docs/android-ai/2026-12-08-039/host-fixture-check.json`.

## Issues

### Critical

None.

### Important

**An eligible seated resident still disappears when the floor list grows past eight.** `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1026` passes the conversation menu selection into the crowd model. The cap at line 1052 drops a resident as soon as eight other eligible residents are listed ahead of them. The crowd then processes a false departure. A moving resident or a queued talk target in this position also loses the identity-dependent state handled by `InteriorView.java:210`.

A targeted host probe used the C world generator, production Java schedule, generated commercial floor and 0.39 reconciler, with the same floor/phase filtering and size bound as the activity. Seed 1234, generation 9, cafe (505,434), lot 21, floor 0, Monday, no lease or roommate, player at Seat cell 227. Waiting from 08:06 to 09:06 changes the floor population from two to eleven. Resident 28443128 is WORK at venue 28443129 at both endpoints and becomes the ninth entry. The observed ID/cell pairs were:

| Input to reconciliation | Result in admitted order |
| --- | --- |
| Before Seat | 28377593/285, 28443128/284 |
| After Seat using the first eight | 28377593/285, 28246521/267, 28312056/232, 28312058/266 |
| After Seat using the full same-floor list | 28377593/285, 28443128/284, 28246521/250, 28312056/232 |

Use all eligible floor entries to determine incumbent membership. Keep the eight-entry Meet locals limit, the existing ordering for initial placement, READY priority, and the four visible slots. Direct conversation with a retained overflow resident should continue to work via actual adjacency and a fresh floor/phase eligibility check. The current check at `MainActivity.java:1080` also traverses the capped menu list. Add a regression exercising the production selection boundary with this generated cafe and assert both the retained cell and the menu cap.

### Minor

- **Native activity explanation.** `ports/android/test/emulator_ai_venue.py:315` checks only the first two lines of the Tasting table choice. The implementation includes the required explanation at `MainActivity.java:1503`. Include the third line in the native assertion to catch a future omission. This can be folded into the same fix wave.
- **Stripped local compiler.** `ports/android/test/emulator_ai_venue.py:199` supports the local JDK 21 compiler module using source/target 17. The recorded module-path warning accurately describes the missing release-17 signature archive. Retain this disclosed environment limitation and require the existing exact-JDK-17 bootstrap in CI. No compiler change is needed for this review.
- **Whitespace.** The range check `git diff --check 19a3b65..4e09096` reports one trailing space at `docs/android-ai/2026-12-08-039/native-recon.md:24`. Trimming it will restore a clean range check.

## Recommendations

Fix the floor-list integration and add the regression in one follow-up wave. After host verification, use the authorized fast-forward publication and verify the installed-APK evidence for that exact commit. The complete hotel save, cafe roster, API 24/4 KiB and API 35/16 KiB runs, and the normal and full-content artifacts are still pending. The unchecked Task 3 items in the tracked plan can be marked according to the evidence as the installed runs finish.

## Declined to judge

- Continuous minute-by-minute or animated inter-floor activity attendance. The stated gameplay policy uses the start and completion snapshots.
- Physical handset performance and battery life. The recorded allocation comparison measures a host crowd model.
- Unrelated console gameplay, world-generation changes and soundtrack redesign. The reviewed branch changes none of those implementations. Packaging verification remains an assigned CI outcome.
- Actual execution of the installed APK, native UI, compatibility matrix and packaged soundtrack variants. These are in scope for release and explicitly assigned to terminal CI after publication.

## Assessment

**Ready to merge/publish? With fixes.** The activity change and model-level continuity satisfy their core requirements. The production caller still drops a continuing occupant in a reproducible generated cafe. Correct the eligibility boundary before publishing to main. This verdict makes no installed-runtime or release claim.
