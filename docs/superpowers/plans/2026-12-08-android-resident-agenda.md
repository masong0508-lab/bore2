# Android Resident Agenda Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Give Android residents accurate, actionable day plans and call opportunities, backed by faster exact meetup search.

**Architecture:** A read-only `ResidentAgenda` adapts the existing grid to absolute life days and certified schedule intervals. Both contact forecasts and the meetup planner use that adapter. UI copy is pure/testable, while the existing Activity owns readiness, clock changes and station navigation.

**Tech Stack:** Java 17, Android API 24–35, existing C world fixtures and Python emulator drivers.

**Spec:** `docs/superpowers/specs/2026-12-08-android-resident-agenda-design.md`

## Global Constraints

- Java 17, minimum Android API 24, target/compile API 35; no added dependency.
- Keep save/backup schemas and all costs, durations, gains, caps and schedules unchanged.
- All changes are Android-only apart from evidence documentation and existing Android CI wiring.
- Keep normal 126-track soundtrack and separate 127-track candidate. No soundtrack content changes.
- No new timer, network service, model API or continuous simulation of unseen residents.
- Keep current four-person indoor rendering, motion paths and eight-person local menu limits.
- Version code 40, version name `0.40-resident-agendas`.
- The dedicated fresh checkout and feature branch provide isolation; no second worktree is needed.

## Review Focus

- A call crosses a commute or midnight: recompute closing forecast after the real 30-minute advance; test at Wednesday 12:40→13:10 and Sunday→Monday.
- A cooldown or daily limit ends inside a free span: choose the first actually free point; test exact span end, overnight budget reset and unavailable schedules.
- An arbitrary schedule has a one-minute gap at the required final minute: default minute scanning still rejects it; test inclusive `start+60` and nonadvancing hints.
- A saved appointment conflicts with a worker's routine: floor, station role and crowd priority require actual LUNCH/LEISURE availability; test worker retains work role.
- A contact is selected outside a venue during a valid appointment: station navigation precedes charging a chat; verify the full saved state before conversation, then one completion and one cooldown in the native app.

## Execution and ownership

Use fresh implementers and independent task reviews sequentially. Root coordinates and writes evidence/design documents; implementers own production changes. No worker spawns subagents. A single whole-branch review follows all tasks, with a consolidated fix wave if needed. The standing user/repository authorization covers verified main integration; do not repeat an approval gate.

### Task 1: Exact agenda and interval-backed meetup search

**Files:**
- Create `ports/android/app/src/main/java/com/bore2/game/ResidentAgenda.java`.
- Modify `NeighborhoodMotion.java`, `ResidentSchedule.java`, `MeetupPlan.java` in the same package only where needed for the interval contract.
- Create `ports/android/test/ResidentAgendaTest.java` and `ports/android/test/MeetupIntervalTest.java`.
- Modify `.github/workflows/build-android.yml` to compile/run these new portable tests.

**Interfaces:**
- Preserve `MeetupPlan.Schedule.at(int day,int minute)` and add default `int stableUntil(int day,int minute,ResidentSchedule.Entry entry)` returning `minute+1` for normal valid minutes.
- `ResidentAgenda` implements that interface, with constructor `(ResidentSchedule.Grid grid,int seed,int identity,int residence,int day,int weekday)`.
- Nested immutable `record Point(int day,int minute,ResidentSchedule.Entry entry)`.
- `Point next(int day,int minute)` returns the next different settled routine; if currently commuting it returns the first settled arrival. It returns null when unavailable or beyond the captured today/tomorrow bound.
- `Point nextPhone(int day,int minute,java.util.function.IntBinaryOperator nextConversation)` returns the earliest eligible HOME/LUNCH/LEISURE start at or after the query, intersecting the passed budget. No writes and no player-position/energy prediction.
- `at` validates captured identity/residence/base clock and query clock, maps absolute days to weekdays, and delegates to `Grid.locatedAt`.
- `NeighborhoodMotion.nextBoundary(int minute)` owns the next nominal change or 1440 for a valid minute. `Grid.stableUntil(int minute,Entry entry)` certifies the next boundary for a canonical settled entry, or the earlier 6-minute waypoint boundary for COMMUTE. The adapter falls back to one minute for invalid/unavailable certification.

- [x] **Step 1: Add failing interval/agenda tests.** Use the existing synthetic terrain fixture patterns, multiple seeds and all weekdays. For each interval assert every covered minute equals `locatedAt` in identity, location and phase. Cover relocated identity, water/edge terrain, invalid keys/clocks, unknown grid, Sunday/Monday and last valid absolute day. Assert cafe WORK→LUNCH at one location is a change, a current commute forecasts its true settled arrival, unchanged settled states are skipped, and no next point beyond tomorrow is fabricated.
- [x] **Step 2: Add failing phone and meetup equivalence tests.** Pin cooldown within a free span, cooldown exactly at its exclusive end, three-per-day rollover, future-dated history, null schedules, null/malformed budget callback, and no contact-save mutation. Compare interval and generic searches for exact saved offer and lot/travel/readiness callback order on a bounded real/synthetic matrix. Generic schedules containing one-minute gaps at the first, middle and inclusive final required minute must reject the offer. Malformed nonadvancing/end-of-day interval hints cannot hang the search. Count schedule calls for one long free interval and require a material reduction without changing its offer.
- [x] **Step 3: Run the focused tests to demonstrate failure before production changes.** Use `java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17` if `javac` is unavailable; capture the baseline failure in the task report.
- [x] **Step 4: Implement the adapter, certified boundaries and conservative planner skip.** Preserve candidate start ordering and every existing callback/gate; only replace redundant inner minute verification with the certified exclusive end, retaining the required inclusive endpoint.
- [x] **Step 5: Run new tests plus ResidentScheduleCacheTest, ResidentScheduleTest, MeetupPlanTest, MeetupAvailabilityTest and RoommateScheduleTest.** Exact schedule differential digest remains `4c64968b07f2866d`. Wire the new mains into the existing CI host gate. Report results and any compiler limitation precisely.
- [x] **Step 6: Commit the task and write its report.** Include commits, test commands/results, interface decisions and any concern. No remote publication.

### Task 2: Grounded contact plans, dialogue and meetup station access

**Files:**
- Create `ports/android/app/src/main/java/com/bore2/game/ResidentAgendaText.java` and `ports/android/test/ResidentAgendaTextTest.java`.
- Modify `MainActivity.java`, `ResidentDialogue.java`, `LocalResidents.java` and relevant `ResidentDialogueTest.java`, `LocalResidentsTest.java`.
- Modify `.github/workflows/build-android.yml` for the new text test and `ports/android/app/build.gradle`, `ports/android/README.md` for version/release behavior.
- If a small pure policy helper is needed to exercise production station routing/role selection, keep it within this task and test it directly; record its exact interface in the report for Task 3.

**Interfaces:**
- Consume the Task 1 `ResidentAgenda` constructor, `at`, `next`, `nextPhone` and `Point` exactly as declared above.
- Add a compatible `ResidentDialogue` overload with a final `String nextPlan` after the existing `String homePlan`; old constructors retain behavior. `close(6,1)` prioritizes a current nonempty HOME intention, then a nonempty next plan, then the existing honest fallback.
- `ResidentAgendaText` is a pure formatter. Exact helpers: `static String current(ResidentSchedule.Entry entry,String place)`, `static String next(ResidentAgenda.Point point,int today,String place)`, `static String followUp(ResidentAgenda.Point point,int today,String place)`, `static String call(ResidentAgenda.Point point,int today)`. Use `Today`/`Tomorrow` and 24-hour `HH:mm`; do not expose raw identifiers or private home coordinates. Null forecasts use concise unavailable copy, never an invented plan.
- MainActivity creates the adapter using effective roommate residence where relevant and the captured current lifeDay/weekday. Resolve native display names only for available settled public/work destinations, on dialog use, never each frame.
- Use the adapter as the production `MeetupPlan.find` schedule without changing travel/budget callbacks.

- [x] **Step 1: Add failing pure formatter/dialogue/selection tests.** Verify time/place and next-day wording, same-place phase distinction, current commute text, unknown schedule text, home-intention precedence and legacy constructors. Prove unavailable WORK entries cannot acquire a saved appointment's MEET priority/floor/role. The canonical ready-contact predicate must include exact contact/place/time and `MeetupPlan.available`.
- [x] **Step 2: Demonstrate the failing tests, then integrate contact plans and call opportunities.** Append current routine, next settled routine and next phone opportunity to contact actions. State that calling requires being home with enough energy. Preserve the existing current-readiness enabled state; forecast data cannot authorize a call.
- [x] **Step 3: Feed the next routine into dialogue and recompute after committed time advancement.** Reuse existing post-advance day-plan closing call. Preserve every relationship/currency/need/skill consequence and household plan priority. Queries/cancel must not write saves.
- [x] **Step 4: Route a valid ready outdoor appointment into the existing Meet station flow before opening a conversation.** Use the current service navigation; the normal People here menu may open at the station with the appointment contact prioritized. Label/explain the action clearly. Freshly revalidate at action/commit; if the station or contact is unavailable, stop without charging a chat. Ordinary outdoor local conversation policy stays unchanged. Also require actual availability for ready appointment floor/role priority.
- [x] **Step 5: Run new tests, LocalResidentsTest, ResidentDialogueTest, HomeRoutineViewTest, VenueAttendanceTest and the existing production-view continuity gate.** Add a meaningful narrow integration check for the station-routing and role path if pure helpers alone do not cover the Activity caller. A native interaction will verify the player flow in Task 3.
- [x] **Step 6: Update code/name to 40/`0.40-resident-agendas`, document behavior and limits, commit and report.** Record exact UI strings and methods the native driver needs. No remote publication.

### Task 3: Generated native agenda verification and release-ready evidence

**Files:**
- Create `ports/android/test/AgendaFixture.java`, `ports/android/test/emulator_ai_agenda.py`, `ports/android/test/test_emulator_ai_agenda.py`.
- Reuse existing C fixture executables/seed data where possible; add a narrowly scoped C fixture only if needed to obtain real world metadata/routes.
- Modify `.github/workflows/build-android.yml` to run the fixture/parser host gate, the new native scenario in both normal/reusable candidate jobs and upload its evidence.
- Extend explicit source manifests in existing drivers where needed to cover all new production classes.

**Interfaces:**
- Driver accepts `--fixture-only --output DIR` and `--apk PATH`, with adjacent `source-commit.txt` for native execution. Mirror existing venue/continuity source cleanliness, installed/package hash and emulator checks before any writes; reject Python `-O`/`-OO`.
- Use the actual Task 2 UI strings and existing save schema, not a debug-only UI or production test hook.
- Emit `agenda-fixture.json`, `agenda-results.json`, source SHA-256 manifest, full typed before/after saves, captured text and screenshots. `native_runtime_executed` remains false in fixture-only mode.

- [x] **Step 1: Add verifier tests that fail on corrupted identity, phase, time, source/APK provenance, lost contact memory, changed full-save fields or a false native-pass claim.** Do not implement a fake app result to pass the tests.
- [x] **Step 2: Generate exact world fixtures.** Seed 1234/gen 9, known contact Wes Brook 28377585, rental `(497,432)`, weekday/lifeDay 2. Validate lunch at `(498,432)` 12:12–13:00 and arrival at work `(499,433)` 13:12 against production C/Java. Include same-location Milo schedule control and a real supported cafe appointment (Cleo Woods 27394542 at `(497,418)` on Saturday, 16:45) with reachable Meet station.
- [x] **Step 3: Implement read-only and busy/free native checks.** Start Wes fixture at 11:57. Open contact actions: working, actual lunch/next phone 12:12, Call now disabled. Close and compare the full typed save. Wait 15 via normal UI, reopen: lunch and call enabled. Querying or cancelling does not alter history or needs.
- [x] **Step 4: Implement the call crossing a commute.** Seed canonical 12:40 at the same rental with known Books memory and ready contact budget, open the actual phone conversation and choose day-plan follow-up. At 13:10 the reply must name 13:12 work arrival at The Dipper Diner. Check exactly one interaction, 30-minute time, all need/skill effects, preserved remembered Books topic and full typed state. Cold launch retains the complete saved result. A normal 12:12→12:42 call may be added only if it proves a distinct risk not covered by host tests.
- [x] **Step 5: Implement outside ready-appointment routing.** Seed the generated cafe appointment. The contact action must enter and reach the real Meet station before any conversation charge. Check only permitted room/navigation save changes, unchanged clock/history/needs, and actual station cell. Select the planned contact through the real menu, converse once and verify one meetup completion, one interaction/cooldown and persistence. Preserve ordinary non-appointment controls in existing gates.
- [x] **Step 6: Run the fixture-only/parser suite and the complete current portable/production-view gates.** Native execution is done by CI against the committed APK. Wire the new driver after existing venue/continuity verification and upload evidence even on failure. Commit and report exact local coverage and remaining CI gates.

## Controller release steps

- [ ] One final whole-branch review; fix substantiated findings in one consolidated implementation wave, then scoped re-review.
- [ ] Measure the interval optimization with equal-output query counts and a reproducible host workload; record the baseline/source and measurement limits.
- [ ] Fast-forward reviewed source to `main` under `AGENTS.md`, verify normal Android/PS1 and separate full-content candidate at that application commit.
- [ ] Audit the downloaded APK, exact source hashes, native agenda/previous gameplay results and API 24/35 page-size compatibility; review native screenshots relevant to new behavior.
- [ ] Save final evidence/report in the repository, confirm app/test input hashes stay identical to the tested source, publish documentation-only evidence and deliver the normal 126-track APK with exact version/hash and verification limits.
