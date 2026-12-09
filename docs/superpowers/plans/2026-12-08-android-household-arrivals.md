# Android Household Arrival Meals Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let roommates eat at actual between-hour arrivals while preserving exact household accounting, save compatibility and inexpensive short actions.

**Architecture:** HomeCare merges stable schedule intervals with hourly ticks. A per-action HomeCareSchedule adapter supplies effective-residence phases and certified bounds. MainActivity uses appetite and shared commute-clock guards before requesting the home grid. Native tests exercise the actual Wait, Household and Home care UI.

**Tech Stack:** Existing Java 17, C world generator, Python 3 harnesses, Gradle/Android CI; no new dependencies.

**Spec:** `docs/superpowers/specs/2026-12-08-android-household-arrival-design.md`

## Global Constraints

- Process integer game minutes in `(start,end]`, chronologically, retaining the existing maximum of 10,080 elapsed minutes per care call.
- At exact hour boundaries, retain the current order: add three dirt at each three-hour boundary; debit roommate food and energy using the phase at that minute; choose and apply one existing HomeRoutine effect. An hour that also changes phase receives this single hourly decision.
- At a non-hour transition from COMMUTE to settled HOME, LUNCH or LEISURE, choose HomeRoutine using current needs and trait. Apply only MEAL when selected: food +40 clamped to 100, one bounded meal count, last task Had a meal.
- HOME qualifies only at the rented home, through the existing effective-roommate-residence schedule. A commute waypoint on the rented block remains COMMUTE and earns no home task.
- The ten-field HomeCare save and full 60-key life backup schema are unchanged. Arrival care never changes player money, groceries, needs, skills, contacts, rent or rewards.
- Bump Android to version code 41, name 0.41-household-arrivals, minimum API 24, target/compile API 35. Normal music remains 126 tracks with 74 archive tracks; the separate candidate remains 127 tracks.
- No dependency, network service, timer or additional save field is introduced. Schedule destinations, path timing and caches are unchanged. Physical ARM, phone FPS and battery remain outside emulator evidence.

## Review Focus

- Split/reload immediately before, at and after an arrival must not lose or repeat the meal even when post-meal food remains hungry; pin all split points in Task 1 and actual cold reload in Task 3.
- Passing through the rented block while COMMUTE, or returning HOME at the wrong address, must not earn home tasks; pin adapter controls in Task 1 and the real Dale waypoint in Task 3.
- A healthy or non-event one-minute walk must not request/replace the cached native home grid; pin the actual Activity method and grid-call counts in Task 2.
- Hour/arrival coincidence, midnight/week rollover and invalid hints must retain the single hourly effect and terminate; pin exact ordering and one-minute oracle equivalence in Task 1.
- Recorded native success must require actual installed/source identity, full typed saves and all captures; corruption and fixture-only rejection controls belong to Task 3.

---

### Task 1: Event-aware care and bounded production schedule adapter

**Files:**
- Modify `ports/android/app/src/main/java/com/bore2/game/HomeCare.java`.
- Create `ports/android/app/src/main/java/com/bore2/game/HomeCareSchedule.java`.
- Create `ports/android/test/HomeCareArrivalTest.java` and `ports/android/test/HomeCareScheduleTest.java`; keep any simple minute-event oracle helper test-only.
- Update `ports/android/test/HomeCareTest.java` only where its callback asserts the old hourly-only read pattern.
- Modify `.github/workflows/build-android.yml` to compile the new Java class/tests and run both tests in the portable gate.

**Interfaces:**
- Keep `HomeCare.Schedule.phase(int weekday,int minute)` and existing advance overloads. Add default `int stableUntil(int weekday,int minute,int phase)` with one-minute fallback. Returned end is exclusive, greater than minute and at most 1440; invalid hints fall back to the next minute.
- Add `HomeCare.wantsMeal(int trait)` using the existing HomeRoutine LUNCH choice with current needs, without duplicating thresholds.
- `HomeCareSchedule(ResidentSchedule.Grid grid,int seed,int member,int rentedHome)` implements phase and stableUntil through actual `Grid.locatedAt` and `Grid.stableUntil`, mapping missing/foreign HOME to AWAY.
- Add static `HomeCareSchedule.mayArrive(int minute,int elapsed)`: conservative clock-only check for a possible off-hour commute ending in the span, derived from shared boundary helpers, `MINUTES_PER_BLOCK` and `2*REACH`. It does not query a grid.

- [x] **Step 1: Write failing care-event tests and run them against the baseline.** Literal failure: synthetic/real equivalent COMMUTE→LUNCH at minute 756 in `(719,780]`, seeded suffix `30,100,26,0,0,0`, must finish `33,84,50,0,1,2`, while current code gives food10/meals0. Cover false arrivals, satisfied arrivals, HOME meal/rest priority, same-time hourly phase change, no roommate/lease, input/counter bounds and unchanged legacy save encoding. Prove the tests fail for the intended missing event.
- [x] **Step 2: Implement the interval/hour event merge and adapter.** Mutate only under the exact spec events. Carry the prior phase, use actual exclusive schedule bounds, and preserve existing hourly choices. Avoid querying when a span has no hour and appetite cannot choose a meal. Keep the helper local and bounded; no persistent event state or global cache.
- [x] **Step 3: Pin partition equivalence and interval correctness.** Compare with a simple independent minute-event oracle over every trait, representative weekly schedules, arbitrary one-minute interruptions, all 62 splits of the Dale span and save/load at splits. Test hour/day/week crossings, cap 10,080 and malformed hints. Keep a healthy no-event/null-provider path. Callbacks are pure reads; adjust the old rollover test to validate date mapping without requiring only one callback.
- [x] **Step 4: Pin production adapter/clock guard and query counts.** Build generated or production Grid controls with identity different from residence, including Dale-style commute and home waypoint. Verify every actual off-hour arrival in the fixture matrix is allowed by mayArrive; include just-before/exact/just-after endpoints and day wrap. Compare optimized adapter output to point-only callbacks; record bounded point lookup counts, including long settled spans, without claiming old hourly-only code did equal work.
- [x] **Step 5: Wire/run portable coverage and commit.** New tests, HomeCareTest, HomeCarePriorityTest, HomeRoutineTest, HomeRoutineViewTest, HouseholdTest, RoommateScheduleTest, ResidentAgendaTest and frozen ResidentSchedule baseline must pass. Keep the exact compiler command/logs and report the known local JDK21/source17 warning; exact JDK17 is the later CI gate. Do not edit Activity, version or native runners in this task.

### Task 2: Integrate actual action timing and protect short-action cost

**Files:**
- Modify `ports/android/app/src/main/java/com/bore2/game/MainActivity.java` only around care advancement and necessary explanatory copy.
- Modify `ports/android/app/build.gradle` and `ports/android/README.md` for version 41 and the new behavior/limits.
- Create `ports/android/test/run_homecare_activity.py` with a sibling Java template if needed, following the existing production-method/View harness patterns.
- Modify `.github/workflows/build-android.yml` to run the narrow actual-Activity gate.

**Interfaces:**
- Consume HomeCare.wantsMeal, HomeCareSchedule constructor and mayArrive from Task 1 verbatim.
- Invoke care when a leased home crosses an hour, or when there is a roommate, possible appetite and a possible off-hour arrival. Load `residentGridAt(homeX,homeY,6)` only after that gate. Keep the no-member path for household dirt without a native grid.
- Preserve the rest of `advanceTime`: action clock, passive player decay, weekday/lifeDay and rent. Do not replace it with a copied test implementation.

- [x] **Step 1: Add a failing harness using the actual extracted advanceTime body.** With the real Dale grid from `ai_fixture.c`, hungry 12:21→12:36 must award one meal; old Activity fails even with Task 1 core. Count native-grid requests through the seam. Assert no grid request for a healthy sub-hour action, a one-minute non-event, no lease or no roommate, while an hourly no-roommate call still accrues dirt. Verify player fields and clock/rent separately.
- [x] **Step 2: Integrate the event-capable adapter and cheap gate.** Preserve member identity/effective residence and existing order. The gate must not miss hunger created by an hourly debit in a longer action. A real arrival may qualify while both action endpoints lie in the same hour. Do not introduce a cache or timer to compensate for unconditional grid requests.
- [x] **Step 3: Verify real caller boundaries and describe the behavior.** Cover starting exactly at arrival, zero/negative elapsed, ordinary hourly calls and the weekday/week boundary. Keep actual generated values and no player-resource effects. Bump version/name exactly and explain meals at arrivals, continuing hourly rest/cleaning, and old saves staying compatible in README; native verification remains pending.
- [x] **Step 4: Run relevant gates and commit.** Run actual Activity harness, Task 1 care/adapter tests, existing household/routine tests and the production View continuity gate once. Record red/green evidence and exact UI strings for the native implementer. Do not edit native fixture/driver tests in this task.

### Task 3: Native household arrival, save/reload and release proof

**Files:**
- Create `ports/android/test/CareFixture.java`, `ports/android/test/emulator_ai_care.py`, `ports/android/test/test_emulator_ai_care.py`.
- Reuse `ports/android/test/ai_fixture.c`; change it only if an actual required field is missing, not to fabricate a scenario.
- Update explicit source lists in `emulator_ai.py` and `emulator_ai_planning.py` where needed for HomeCareSchedule. Full-tree source manifests in venue/continuity/agenda already include production classes; preserve their current coverage and tests.
- Modify `.github/workflows/build-android.yml` to run the new host fixture/parser checks and actual native care runner after the existing native agenda checks, preserving all prior checks and evidence uploads.

**Interfaces:**
- Runner accepts `--fixture-only --output DIR` and `--apk PATH`; default output is the existing render evidence directory. It requires nonoptimized Python, correct source sidecar, clean full source manifest, qemu/API and installed/packaged APK hash before writes, using existing proven helpers.
- CareFixture consumes the existing real C candidates, validates the Dale household through Household/BuildingPlan/Grid and exposes complete typed expected saves/clock metadata. Fixture-only result keeps native_runtime_executed=false.
- Emit `care-fixture.json`, `care-results.json`, care-prefixed screenshots and UI text, all typed save snapshots, source hashes, capture identities and failure evidence. Required capture names are chosen once in the runner and enforced by its summary verifier; populated positive and missing-capture negative tests are mandatory.

- [x] **Step 1: Write failing verifier controls.** Reject corrupt household/member/phase/arrival time, altered care/player/full-save fields, mismatched source or APK hash, missing required capture and a fixture-only native pass. Include a valid fully populated native-summary acceptance control. Run red before implementing the validator.
- [x] **Step 2: Generate exact native fixtures.** Seed1234/gen9, home27787755 (491,424), entry282, member27656683 Dale Dale/Neat. Validate lunch at(494,424), key27787758, `[756,780)`, commute through home at738, home arrival1272 and true hourly priorities. Retain legacy Ben controls in the existing driver. Pin the historical 719→780 failure with expected `33,84,50,0,1,2` and literal independent oracle expectations rather than deriving every assertion from the implementation being tested.
- [x] **Step 3: Exercise the actual Wait UI and cold reload.** Start Wednesday726 outside the genuine lease, care `33,92,10,0,0,0`, player needs100/100/70/70, funds317, stock5. Compare one60-minute Wait with15+15+30. At741 care unchanged; at756 `33,92,50,0,1,2`; at786 `33,84,42,0,1,2`, player99/98/70/70. Cold reload at756, open the real home/Household/Home care, verify lunch block, one meal and Had a meal, dismiss and exit. Normalize identical legitimate navigation in both branches and compare every typed key. Reading/cancel/reload must not replay the meal even though food50 is still hungry.
- [x] **Step 4: Exercise negative and home-arrival controls.** A satisfied but dirty Dale receives no meal or chore while commuting through the rental or at lunch. For the actual21:12 HOME arrival, a Wednesday20:57 seed `30,100,10,0,0,0` plus Wait15 ends `33,92,42,0,1,2`. A healthy Neat control starting `6,100,100,0,0,0` ends `9,92,92,0,0,0`; arrival cleaning is not added. Pin all player-field exclusions. Preserve existing hourly urgent-meal/rest and positive-cleaning checks; home rest priority is also pinned by Task1, and no off-hour rest is added.
- [x] **Step 5: Wire CI, run local gates and commit.** Run parser tests, actual generated fixture-only, Activity/portable tests, existing venue/continuity/agenda fixture/parser gates and complete current portable bootstrap once. Record native_runtime_executed=false locally and all precise CI inputs. Source lists must include HomeCareSchedule and every helper used by the new runner. Native APK execution is the controller's published-source CI gate.

## Controller release steps

- [x] One whole-branch review, with a single consolidated fix wave and scoped re-review if findings require it.
- [ ] Pin a reproducible event-aware interval versus minute-oracle workload and report exact outputs/query counts, with timing/allocation scope if measured.
- [ ] Preserve review/host evidence and fast-forward reviewed source to main under AGENTS.md. Verify exact application-source normal Android/PS1 and separate candidate jobs.
- [ ] Audit both actual APKs, installed care/legacy gameplay results, full source/manifest/bank identity and API24/35 page-size/runtime evidence. Review new screenshots.
- [ ] Publish completed report/evidence without changing application inputs, verify the resulting main tree, preserve this plan's ledger/rulings before cleanup, and deliver the normal version41 APK with upgrade/export instructions and material limits.
