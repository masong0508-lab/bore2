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

- [ ] **Step 1: Write failing care-event tests and run them against the baseline.** Literal failure: synthetic/real equivalent COMMUTE→LUNCH at minute 756 in `(719,780]`, seeded suffix `30,100,26,0,0,0`, must finish `33,84,50,0,1,2`, while current code gives food10/meals0. Cover false arrivals, satisfied arrivals, HOME meal/rest priority, same-time hourly phase change, no roommate/lease, input/counter bounds and unchanged legacy save encoding. Prove the tests fail for the intended missing event.
- [ ] **Step 2: Implement the interval/hour event merge and adapter.** Mutate only under the exact spec events. Carry the prior phase, use actual exclusive schedule bounds, and preserve existing hourly choices. Avoid querying when a span has no hour and appetite cannot choose a meal. Keep the helper local and bounded; no persistent event state or global cache.
- [ ] **Step 3: Pin partition equivalence and interval correctness.** Compare with a simple independent minute-event oracle over every trait, representative weekly schedules, arbitrary one-minute interruptions, all 62 splits of the Dale span and save/load at splits. Test hour/day/week crossings, cap 10,080 and malformed hints. Keep a healthy no-event/null-provider path. Callbacks are pure reads; adjust the old rollover test to validate date mapping without requiring only one callback.
- [ ] **Step 4: Pin production adapter/clock guard and query counts.** Build generated or production Grid controls with identity different from residence, including Dale-style commute and home waypoint. Verify every actual off-hour arrival in the fixture matrix is allowed by mayArrive; include just-before/exact/just-after endpoints and day wrap. Compare optimized adapter output to point-only callbacks; record bounded point lookup counts, including long settled spans, without claiming old hourly-only code did equal work.
- [ ] **Step 5: Wire/run portable coverage and commit.** New tests, HomeCareTest, HomeCarePriorityTest, HomeRoutineTest, HomeRoutineViewTest, HouseholdTest, RoommateScheduleTest, ResidentAgendaTest and frozen ResidentSchedule baseline must pass. Keep the exact compiler command/logs and report the known local JDK21/source17 warning; exact JDK17 is the later CI gate. Do not edit Activity, version or native runners in this task.

