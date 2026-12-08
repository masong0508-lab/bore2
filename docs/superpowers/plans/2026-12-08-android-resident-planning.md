# Android Resident Planning Implementation Plan

> **For agentic workers:** Use superpowers:subagent-driven-development with the exclusive file ownership below; root integrates and publishes. Steps use checkbox syntax.

**Goal:** Let Android residents reach goals through narrow doorways and offer meetups that their actual conversation budget permits.

**Architecture:** Add bounded transit after the existing safe adjacent-step policy; animate a returned immutable waypoint path. Share a read-only contact-readiness query with conversation and meetup planning. Use existing UI and normal APK CI for integration evidence.

**Tech Stack:** Java 17, Android API24–35, existing host regressions and emulator workflow.

**Spec:** `docs/superpowers/specs/2026-12-08-android-resident-planning-design.md`.

## Global Constraints

- Preserve all 60 portable backup keys, HomeCare v1's ten fields and 128-character bound, contact serialization, and MeetupPlan v1's six fields.
- Preserve the normal 126-track bank, existing content and prior renderer fixes. The 127-track integration candidate remains separate.
- Keep Java 17, Android API24 minimum / API35 target, existing ABIs and dependencies.
- No additional per-frame decision loop. One indoor resident moves at a time.
- Every committed occupancy preserves player access to all clear floor cells, entry, stairs, furnishings and other residents.
- Every transit edge obeys real walls/floor and avoids the player, stairs, furniture and other residents. The entry may be an intermediate waypoint only when it is not the player or stairs; never seed a goal or commit a landing on entry. Limit a transit to four edges; keep waiting when no safe landing exists.
- Animation follows the actual cardinal waypoints at 320 ms per edge. Hit-testing follows the visible segment. Cancellation settles before player motion, decoration, population replacement or another resident movement.
- Contact readiness is read-only, shares conversation rules, permits conversations at 100 affinity, and includes interactions consumed by existing activity rewards.
- Preserve cooldown duration (30 minutes), daily interaction cap (3), conversation costs/gains, activity rewards and meetup completion rules.
- Native assertions use the installed APK and real UI. Emulator-only fixture seeding must refuse physical devices. Host measurements are not phone FPS.

## Review Focus

- A transit route turning through a doorway must not interpolate diagonally through a wall or hit-test only the original cell.
- No safe endpoint, a player on the passage or entry, a stair, or another resident must leave occupancy unchanged; clear entry transit must never stop on entry.
- Reused route/search buffers must not alter a previously returned Step or ordinary route.
- A contact at full affinity or with an activity-reward interaction must use the actual conversation rules, including midnight and future-dated save records.
- Existing plans can become unavailable after another interaction; UI readiness must recheck current contact state without silently canceling or rewarding the plan.

### Task 1: Safe doorway transit and settled-resident work reduction

**Ownership:** `IndoorCrowd.java`, `InteriorView.java`, new `IndoorTransitTest.java` and optional host-only `IndoorIdleBenchmark.java`; adjust only the narrow-passage section of `HomeRoutineViewTest.java` for the new production policy. Do not edit workflow, MainActivity, shared docs or social code. Root commits after review.

**Interfaces:** Add `advanceTowardWithTransit(int player,int entry,int stairs,int[][] stations,int[][] goals,int tick)`. Retain existing `advanceToward` for ordinary-step policy and its frozen trace. It runs first across all residents; only if no ordinary step succeeds does bounded transit run in round-robin order. Retain `Step.index/from/to`, add `hops()`, `cellAt(int waypoint)` (0 is from, hops is to), `x(float progress)` / `y(float progress)` (tile indices, view adds 0.5), `facing(float progress)` and `visibleCell(float progress)`. Clamp finite progress to [0,1]. Successful transit owns its waypoint storage; failed candidates allocate no result.

**Native diagnostic contract:** In debug APKs only, using `ApplicationInfo.FLAG_DEBUGGABLE` (BuildConfig generation is disabled), emit tag `Bore2AI` with `transit start id=ID from=CELL to=CELL hops=N path=COMMA_SEPARATED_CELLS` for a multi-edge move (path includes start and landing). Emit `transit arrived id=ID to=CELL` when it finishes. Emit `resident goal id=ID cell=CELL service=ACTION` when a movement finishes at its goal. These are test evidence logs, not UI text or save keys; release builds emit none.

- [x] Reproduce the generated doorway stall using the existing seed-0 partitioned fixture before editing production; retain the failing log.
- [x] Implement a bounded descending-distance transit through unsafe stopping cells to the first safe landing, maximum four cardinal edges. Keep the existing whole-room safety check and exact rollback on failure. Skip distance flooding for residents already on their goal.
- [x] Update view duration, piecewise position/facing/gait and visible-cell hit-testing. Reuse `crowdStations[slot]` in goal refresh. Keep arrival poses after actual completion and preserve all stop/restart paths.
- [x] Add independent geometry/safety tests for straight and turning crossings, player/stairs/other-resident blockers, entry transit only when clear and not the player, and rejection of entry as a stopping goal, no safe landing, four-edge bound, immutable returned paths, interpolation endpoints/turns and goal arrival. Verify every waypoint edge and every committed player route.
- [x] Keep existing ordinary `IndoorCrowdTraceTest` exact, and run IndoorCrowd/Motion/Routine/Pose/HomeRoutineView tests. Add only a small actual-method host benchmark if useful; label repeated settled-query workload synthetic and retain baseline/candidate checksums and raw samples.
- [x] Write the task report with changed files, baseline failure, exact validation commands/results, native logging contract and any remaining limitation. Do not push or commit.

### Task 2: Conversation-aware meetup planning

**Ownership:** `MobileContacts.java`, `MeetupPlan.java`, new `MeetupAvailabilityTest.java`; extend existing related portable tests only if needed. No MainActivity, workflow, native scripts or shared docs. Root commits after review.

**Interfaces:** Add `MobileContacts.nextConversationMinute(int key,int day,int minute)` returning the earliest eligible minute >= input or -1. Invalid coordinates/date/minute, a full unknown-contact book, a future-dated entry, used-up daily budget or cooldown extending beyond midnight return -1; a new day resets eligibility, and 100 affinity is eligible. Reuse its underlying readiness logic in actual `converse` without changing codes, gains or storage. Add final `java.util.function.IntBinaryOperator nextConversation` to a `MeetupPlan.find` overload, retaining the old signature with unrestricted callback. Add `firstConversationMinute(int nowDay,int minute,IntBinaryOperator nextConversation)` on a plan, returning -1 when missed or no eligible arrival remains. Add `waitMinutesAt(int location,int nowDay,int minute,IntBinaryOperator nextConversation)` targeting that readiness while retaining the actual-venue and maximum-60-minute restrictions; retain the old overload.

- [x] Reproduce the old planner offering today after three same-day interactions although `converse` rejects completion. Retain a real baseline failure before implementation.
- [x] Implement pure contact readiness and test exact cooldown boundaries, daily rollover, future-dated/invalid inputs, full affinity, known/full book, activity-reward consumption and unchanged serialization after queries.
- [x] Find the first reachable eligible arrival within each existing 30-minute arrival window, while retaining quarter-hour plan starts, actual public destinations, full 60-minute schedule checks and per-destination travel caching. Use long arithmetic for route/time comparisons; reject malformed readiness callback results. Cheap impossible-arrival/readiness rejection precedes full schedule scans.
- [x] Test cooldown ending inside the window and at its last minute, travel arriving inside/after the window, daily cap moving the offer to tomorrow, unavailable tomorrow, full-duration schedule interruption, stale plan readiness, exact readiness wait inside a READY window, zero wait for wrong venue/ready-now/missed/no-eligibility or more than 60 minutes, and unchanged old v1 save/load. Never mutate contact history merely by planning.
- [x] Run MobileContacts, MeetupPlan, ResidentDialogue, venue/household interaction tests and the new tests. Report exact results and API contract; do not push or commit.

### Task 3: Application integration and exact APK evidence

**Ownership:** Root owns MainActivity, app version/README, workflow, plan/report and evidence. Native-validation worker owns new `NavigationFixture.java`, `emulator_ai_planning.py` and any new test-only helper; may reuse existing `ai_fixture.c` output without altering it. Do not change existing household fixture expectations or music/life order.

- [x] Root wires contact readiness into meetup search, descriptions, plan status and the existing Until-meetup Wait option (rechecked when the player confirms). Recheck readiness when displaying an existing plan; preserve completion/reward gates. Bump version to code 37 / `0.37-resident-planning`.
- [x] Native worker finds a real generated Neat household whose visible goal changes from sofa-area cleaning to hobby-desk activity after the actual Clean control at 08:00–08:30 (no hourly care boundary), requiring a multi-edge doorway transit. Validate actual HOME phases and layout with production C/Java, choose a safe non-entry starting player cell, derive positions from the generated room, and wait for real start/arrival/goal logs. Assert cardinal path, safe landing, correct identity/service and unchanged player state during animation; retain screenshots and logs. If that exact fixture is unavailable, report the observed reason before selecting an equally real UI transition.
- [x] Native worker seeds a real known non-roommate contact at three interactions today, then uses actual Contacts/Arrange a meetup/Confirm controls. Assert a tomorrow offer/legacy saved plan, no affinity/resource/reward changes from arranging, cancellation and cold reload. Validate the chosen resident has an otherwise valid same-day schedule, proving the contact budget changed the offer.
- [x] Root adds portable tests to the normal JDK step and the new native script after existing music and household AI, before GL failure checks. Retain existing API24/4KiB and API35/16KiB gates.
- [x] Run the combined host suite and host fixture generation. Review tasks and the combined diff; fix concrete findings, publish verified source to main by fast-forward, and await actual normal Android APK/API30/API24/API35 results.
- [x] Record exact source, native PASS evidence/artifact, any host measurements with their limitations, and remaining movement bounds in `docs/ANDROID_AI_2026-12-08.md`. Publish the final evidence update.

## Completed evidence

Published source `bd210a2029a739e557e4f17b8aeaca921f99d5a9`, tree `6d61b2bab2f835e334179972a9b5420d68bee406`. Normal Android run `48064996676` passed all four jobs on attempt 1; normal PS1 run `48064996629` and separate 127-track integration run `48064996602` also passed. The installed APK crossed the generated entry using observed path `172 → 173 → 174 → 175` and reached hobby cell176; the host replay uses a different valid approach from191. Today/tomorrow offer controls, confirmation, reload, cancellation and state invariants passed. Full observations and limitations: `docs/ANDROID_AI_2026-12-08.md`. The final documentation-only evidence update retains the tested production source unchanged.
