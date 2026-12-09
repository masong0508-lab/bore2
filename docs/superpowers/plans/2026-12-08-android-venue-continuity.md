# Android Venue Continuity Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Deliver Android 0.39 with honest shared-activity attendance and stable indoor residents across population changes.

**Architecture:** Separate raw venue presence from local floor presentation. Reconcile an existing crowd by identity, with explicit meetup admission priority and retained motion/paint state. Exercise the integrated result with generated native fixtures and the existing exact-APK CI gates.

**Tech Stack:** Java 17 Android, existing C world bridge, Python host/native regression drivers, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-08-android-venue-continuity-design.md`

## Global Constraints

- Java 17; minSdk 24; target/compile SDK 35; no new dependency.
- Maximum four visible indoor residents; one moving NPC; at most four cardinal edges per transit; 320 ms per edge.
- Preserve player, entrance, stair, station and all-clear-floor reachability, with a reachable neighbor for every resident.
- Preserve native activity readiness, cost, duration, need/skill effects, existing contact budgets, remembered interests, save/backup formats, household rules and ordinary floor-scoped conversation access.
- Preserve normal 126-track packaging and the separate 127-track candidate; no unrelated console, rendering, world-generation or soundtrack change.
- Build version code 39, version name `0.39-venue-continuity`.
- Emulator evidence must identify the exact installed APK, packaged source commit and clean tracked inputs. Fixture generation alone is not a native pass.

## Review Focus

- A meetup starts or ends inside the activity interval: its contact stays reserved (Task 1 overlap tests).
- A lower-key visitor arrives late or is still on the venue block while commuting: no shared award (Tasks 1 and 3).
- Reordering more candidates than visible slots: eligible incumbents keep their cells; a READY meetup has an explicit safe admission exception (Task 2).
- Roster compaction during a paused multi-edge step: animation, paint identity, callback suspension and queued TALK still refer to the same person (Task 2).
- New seating temporarily conflicts with a live path: no obstruction, lost admission or repeated timer; retry once at landing (Task 2).

### Task 1: Explicit activity admission

**Files:** Create `ports/android/app/src/main/java/com/bore2/game/VenueAttendance.java` and `ports/android/test/VenueAttendanceTest.java`. Modify only the attendance/local-snapshot portions of `MainActivity.java` and the Java host gate in `.github/workflows/build-android.yml`.

**Interfaces:**
- Produces `VenueAttendance.admit(java.util.List<ResidentSchedule.Entry> present, int place, int day, int start, int finish, MeetupPlan meetup)` returning `java.util.ArrayList<ResidentSchedule.Entry>`.
- Produces private `MainActivity.venueEntries()` returning the uncapped real radius-zero snapshot with existing at-selected/social-lot/lease/household inputs. `localEntries()` retains its floor/phase/priority/eight-entry presentation behavior using this source.
- Existing `MobileContacts.awardActivity` remains the reward authority; no save format changes.

Binding constraints: Java 17/no dependencies; native activity effects, conversation access, budgets and memories unchanged; no permanent floor relocation.

- [x] Write admission tests first. Reject invalid place/day/time or finish before start/outside the same day; admit LEISURE/LUNCH at this venue only; reserve the planned contact on inclusive same-place/day overlap. Cases include overlap at either endpoint, whole-window containment and disjoint/wrong-place/wrong-day controls. Use valid keys and real MeetupPlan loading/finding.
- [x] Prove meaningful red behavior before implementation and retain the failure in the report. In addition to the new helper, the baseline generated hotel reproduction is `/tmp/bore39-attendance-recon.md` and `/tmp/bore39-attendance`.
- [x] Implement the helper as a read-only admission filter. Preserve all eligible candidates beyond presentation capacities. Integrate only after native readiness succeeds in `finishActivity`: capture start venue/day/minute and meetup, filter the start raw snapshot, then award against the end raw snapshot only on the same life day.
- [x] Add the social choice line `Free guests in this venue may join.` and identify the participant on a successful shared award. Opening waits, cancelled menus and refused transactions remain mutation-free.
- [x] Exercise the real award with admitted snapshots: later lower-key arrival rejected; LUNCH→COMMUTE at the same raw location rejected; WORK/SLEEP/HOME/other-location rejected; beyond-eight candidate eligible; exact +3/+6; cooldown expiry at completion; daily cap/full book; Books memory retained; caller lists unmodified. Native fixture values: hotel place 28312050, Wes 28377585, Bea 28312047, Wednesday 732→777 awards Wes +3; 735→780 awards nobody.
- [x] Add the Java test to the existing portable gate. Run focused tests, then that complete portable gate once (adapt local javac to the installed compiler module if necessary); report the known source/target module-path warning honestly. Commit only Task 1 files and write the full report next to the task brief.

### Task 2: Reconcile indoor residents by identity

**Files:** Modify `IndoorCrowd.java`, `InteriorView.java`, the indoor-update call in `MainActivity.java`, `IndoorCrowdTest.java`, `IndoorContinuityViewTest.java` and its Canvas stub. A focused additional `IndoorRosterTest.java` is permitted with workflow compilation/execution if clearer.

**Interfaces:**
- Produce `IndoorCrowd.Step reconcile(int player, int entry, int stairs, int[][] stations, int[] people, int preferred, int priorityId, IndoorCrowd.Step transit)`; mutate only population occupancy, return the surviving transit with corrected index or null. Keep initial `create` behavior unchanged. Sharing a placement helper is appropriate; no general scheduler abstraction.
- Add `InteriorView.setPeople(int seed, int[] ids, int[] roles, int[] intentions, int priorityId)`; existing overloads delegate with -1. MainActivity supplies the already-valid READY/current-venue/current-floor contact or -1.
- Emit debug-only snapshots exactly as `resident roster people=ID:CELL,ID:CELL`, in actual admitted order, with empty suffix for zero. This protocol is consumed by Task 3. Do not alter existing transit log records.

Binding constraints: maximum four, single mover, four edges/320 ms each, unchanged access and initial placement/trace policy, existing lifecycle cancellations, no per-frame new allocation or new polling timer.

- [x] Reproduce a real failing view assertion before fixes: same-seed addition during the paused generated Ben doorway step retains the painted center, pending TALK and exact elapsed time; baseline fails. Canvas needs room for four residents plus player. Also assert identical ID→cell mapping on reorder/add/remove when the identity remains admitted.
- [x] Reconcile in prior admitted order. Release departures, keep incumbent cells, and fill vacancies safely from unique nonnegative candidates. A newly eligible priority tries safe transactional replacement of nonmoving incumbents from last to first at capacity; failed attempts restore the exact victim and blockers. Ordinary reorder/overflow never evicts an eligible incumbent.
- [x] Preserve the surviving transit path/time/pause and remap dense index. Prevent newcomer placement on all its waypoints, including origin and endpoint, without changing normal reachability. At landing retry postponed admission from the latest snapshot once; no idle polling. A departing mover cancels its transit and dependent pending input with no arrival. Keep valid pending actions through surviving motion; cancel TALK whose target leaves or is evicted.
- [x] Retain painted `(id,cell)` pairs across compaction only for still-admitted IDs. Hit tests resolve that ID in the current crowd. New actors cannot inherit old pixels. Clear state on genuine seed/room/decoration/detach reset. Roles, goals and styles continue to bind by ID.
- [x] Cover capacity/permutation, removal, invalid/duplicate inputs, changed preference, safe priority admission and rollback, mover protection, path exclusion/retry, lower-index departure during paused motion, stale survivor hit before repaint, departed-pixel hit, mover/target departure, exact one arrival/dispatch, zero callbacks while hidden. Assert entry/stair/station/all-floor access and valid adjacency after transitions. Keep the old frozen crowd trace unchanged.
- [x] Run focused crowd/transit/motion/actual-view tests while iterating and the complete portable gate once before commit. Commit only Task 2 files and write the detailed report beside its brief.

### Task 3: Installed-APK venue regression and release wiring

**Files:** Create `ports/android/test/venue_fixture.c`, `VenueFixture.java`, `emulator_ai_venue.py`, and `test_emulator_ai_venue.py`. Modify the Android workflow, `app/build.gradle`, Android README and add `docs/ANDROID_AI_2026-12-08_039.md` with implementation/host status and native evidence explicitly pending. Keep helper code focused; use existing harness utilities.

**Interfaces:**
- Consume Task 1 production admission and Task 2 roster event protocol through actual installed UI. Fixture generation uses real C bridge/Java scheduling, building and crowd classes.
- Driver CLI `--apk PATH` requires adjacent `source-commit.txt`; support fixture-only output with `native_runtime_executed=false`. Reuse the existing continuity provenance policy (emulator-only, installed/package SHA equality, clean source manifest and matching checkout/sidecar/fixture commit) before any device mutation. Include new fixture/test inputs in the manifest. Reject optimized Python execution.
- Workflow adds the native venue driver after the existing continuity driver, before backup resets, and adds focused host parser/fixture checks. Retain all existing gates.

Binding constraints: version code 39/name `0.39-venue-continuity`; no gameplay hooks; no weakening existing checks; exact build provenance; emulator-only save seeding.

- [x] Build a deterministic fixture from the real generator, guided by `/tmp/bore39-attendance-recon.md`, `/tmp/bore39-roster-recon.md` and their probe files. Hand-check fixed expected IDs/cells/activity rows; do not compute expected awards via the same production helper under test. Include raw geometry, schedule endpoints, route/station details and source hashes in JSON.
- [x] Add focused tests that fail for incorrect roster identity parsing (including padded logcat timestamps and marker isolation), moved incumbents, invented duplicates or accepting partial/commuting attendance; prove those assertions reject captured baseline/crafted wrong evidence. Keep production behavior tests in Java/native UI rather than asserting source text.
- [x] Native paid hotel case: seed generation 9/seed1234 at (498,432), Wednesday lifeDay2 minute730, cash100/energy80/fun35/social20/food50, no lease/debt, contacts `28377585,40,1,2,730,5`. Use real Upstairs (+2 minutes), Activities and Tasting table. Cancel once and compare full state; complete once at minute777/floor1/cell125, cash86/energy71/fun53/social34/food75/skill4=85/sessions1 and contacts `28377585,43,2,1,777,5`. Verify unchanged topic and cold reload. Bea's later arrival must not be awarded. Preserve ordinary floor-scoped locals (ground can list Wes; activity floor cannot). Use independent setup for the roster UI check if it would alter the transaction.
- [x] Native refusal case: start the same session at 735, finish at 780 with guests commuting on the same hotel block. Pay the normal activity costs and gain no relationship. Record exact needs/time changes and full contact equality.
- [x] Native stable cafe case: seed (497,418), lot21/floor0, Monday486, player209 beside Seat, Crowds still. Before IDs27394544/27460081 occupy267/249. Press actual Seat to546; both must remain267/249, new admissions must be distinct, bounded and match the real scheduled candidates. Collect marker-scoped debug logs, saved clock/room state and screenshots before/after. No adb timing loop should race the movement test; live motion edges remain covered by the existing native continuity gate and the new host view tests.
- [x] Use canonical seed fields `weekend=false`, `insideHome=false`, `insideVenue=true`, matching `x/lifeX/insideX` and `y/lifeY/insideY`, and explicit room/lot/day fields. Wait for an unseeded canonical save key plus expected floor/cell before comparisons. Select the actual service button immediately below the cutaway in the upper room pane, above the outdoor ScrollView; the outdoor panel has duplicate labels. For refusal seed the ground at733 so stairs produces735. For the separate local-floor control, ground Meet reaches322 at732 with Wes, then upstairs adds2 and upper Meet reaches312 with no People here dialog; do not depend on catching a transient Toast. Cafe uses no lease, cash100/energy80/food50/fun35/social20; Seat produces92/47/35/19 with cash unchanged. Detailed source/host preparation is `/tmp/bore39-native-recon.md`.
- [x] Run fixture generation, focused Python tests, host view and portable tests as needed for changed inputs. Update version and concise release notes with evidence boundaries. Commit, self-review and report. Controller handles whole-branch review, authorized publication, terminal native matrix verification and final artifact/evidence delivery.

## Final review addition and release verification

- [x] Reproduce and fix the eight-entry menu leaking into physical floor membership. The generated cafe at (505,434) retains Milo West at cell 284 when he becomes ninth of eleven; the actual menu stays at eight and an adjacent tap completes his own conversation. The shared selection helper and production caller are covered by host red/green mutations and both installed APKs.
- [x] Publish reviewed source `d80865c0cd60a5d8be1cfadd24d31031a4b53137` and verify all 15 terminal CI jobs (four normal Android, two normal PS1, nine separate candidate), all on attempt 1. Audit both APK identities, all 101 venue and 100 continuity source inputs, raw logs, full saves, screenshots, measured API 24 / 4 KiB and API 35 / 16 KiB runtime results.
- [x] Preserve final evidence and release provenance in `docs/android-ai/2026-12-08-039/`; deliver the normal 126-track APK. Final documentation publication leaves all tested application/build inputs unchanged.
