# Task 2 — household care through the Activity action clock

Complete in commit `7f0beccc768909950082501489fbb97d1df91e5f` on `improve/android41-household-ai`, parent `c17a758bd1a5a685512634215d22cab26184142a`.

## Changed files

- `ports/android/app/src/main/java/com/bore2/game/MainActivity.java` calls care when a leased home crosses an hour or when a roommate has possible appetite and the clock guard allows an off-hour arrival. The hour path stays eligible independently of starting appetite. A roommate's grid is requested only inside the gate, with the original coordinates and coverage margin. The adapter receives the actual household member and leased-home keys. An hourly call for a home without a roommate accrues dirt using a null schedule.
- `ports/android/app/build.gradle` sets code 41 and name `0.41-household-arrivals`. Min API remains 24 and compile/target API remain 35.
- `ports/android/README.md` describes meals at arrivals, hourly rest and cleaning, the three-hour dirt clock, save compatibility and pending emulator verification.
- `ports/android/test/run_homecare_activity.py` compiles the checked-in C candidate generator and extracts the Activity's actual `advanceTime`, `commitWait`, `waitPreview`, and their clock/home helpers. `BORE_ACTIVITY_REVISION` selects only the Activity source from a named revision, while all dependencies compile from the working tree.
- `ports/android/test/HomeCareActivityTest.java.in` checks the generated two-floor home and route, Dale's identity and actual schedule, then executes those Activity methods. The seams supply the real generated Grid and count requests, count calls to save, capture Toast text and stand in for Android view refresh.
- `.github/workflows/build-android.yml` runs the actual-Activity gate in the Android bootstrap after JDK17 setup.

## Runtime cases and self-review

The old caller with the new care core stops at 12:36 with `33,92,10,0,0,0`. The corrected caller finishes the same 12:21 to 12:36 Wait with `33,92,50,0,1,2`. The same C candidate stream generated both runs. The production Java location checks pin the shared-home waypoint, settled lunch, the commute at 13:00 and the 21:12 home location. Wait 60 and Wait 15 + 15 + 30 with a care save/load at 12:36 both finish at 13:06 with `33,84,42,0,1,2`, player needs `99,98,70,70`, cash 317 and stock 5. A direct 11:59 to 12:36 span starts with food 60 and stays eligible for a meal when the 12:00 debit first creates appetite, finishing at food 92 with one meal.

| Grid seam case | Requests |
| --- | ---: |
| Satisfied 15-minute Wait through the rental block | 0 |
| Satisfied 15-minute Wait ending at lunch | 0 |
| Hungry 12:34 to 12:35 commute | 0 |
| Hungry 12:35 to 12:36 commute ending at lunch | 1 |
| Hungry 12:36 to 12:37 starting at the settled arrival | 0 |
| Zero and negative elapsed at the exact arrival | 0 |
| 13:00 ordinary hourly roommate debit | 1 |
| No roommate, both at an hour and on a short action | 0 |
| No lease, both at an hour and on a short action | 0 |

The hungry 12:06 to 12:21 Wait conservatively requests one grid and awards no meal. The clock guard admits potential route lengths, including minutes when the generated Dale fixture is still on the rented-block waypoint. Without a roommate, the 12:00 tick still adds three dirt. Saturday midnight verifies day advancement and full rent. Sunday midnight verifies week rollover, the Monday sleep tick, partial shared-rent payment, debt and natural bucket decay. The Activity code after the care block is unchanged. A null roommate grid retains the prior AWAY mapping through the adapter. No task files from Task 1 or existing native drivers were edited. The staged diff passed `git diff --cached --check`, and the tracked worktree was clean after the commit.

Local compiler is OpenJDK 21.0.13.1 with source/target 17 and the system-modules warning below. Exact JDK17 CI and installed APK verification are pending. The host harness checks calls requesting the native grid and care reloading through `HomeCare.load`. It does not measure JNI cache misses or execute Android lifecycle, preference writes, dialogs or rendering.

## Panel and Wait strings for installed verification

Outdoor `Wait` opens `Wait here`. The positive button is `Wait` and the negative button is `Cancel`. The rows used in the Wednesday trace are `60 minutes · 13:06` from 12:06, `15 minutes · 12:21` from 12:06, `15 minutes · 12:36` from 12:21, and `30 minutes · 13:06` from 12:36. The extracted method verifies the second line for the 12:36 row as `Energy −0 · Food −1 · Fun −0 · Social −0` and the resulting notice as `Waited 15 minutes`.

Enter at the real leased home through `Enter` or the outdoor `Sleep` entry shortcut. `Exit home` returns outside. The production Household and Home care message builders give the following text for the 12:36 checkpoint. These panel strings are source-derived and await UI capture.

**Household**

```text
Dale Dale · Neat
Lunch · Block 494, 424
Relationship 60/100

Rent: $8/day after roommate contribution.
```

Buttons are `Close`, `Move out`, and `Cancel`. Closing or cancelling leaves the simulation at 12:36.

**Home care**

```text
Cleanliness: 67/100
Home comfort is normal.

Dale Dale
Energy 92/100 · Food 50/100
Chores completed: 0 · Meals: 1
Last task: Had a meal
Roommates manage their own meals and contribute to cleaning while at home.
```

Buttons are `Clean home` and `Close`. The lunch phase produces neither a `Next:` line nor a `Why:` line in either panel.

## Exact commands and outputs

Run from the repository root.

### RED with the old Activity and Task 1 care classes

```bash
set -o pipefail
BORE_ACTIVITY_REVISION=c17a758bd1a5a685512634215d22cab26184142a python3 -B ports/android/test/run_homecare_activity.py 2>&1 | tee /tmp/bore41-task2-red.log
```

Exit status 1.

```text
Native household candidates SHA-256: c1db4235a6a11a4ad2934659923564a77d14260cf9f22cb6ecf5914a2c86be8f
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Exception in thread "main" java.lang.AssertionError: 12:21 to 12:36 reaches Dale's lunch within one hour: expected 1,1234,27787755,27656683,33,92,50,0,1,2 got 1,1234,27787755,27656683,33,92,10,0,0,0
	at com.bore2.game.HomeCareActivityTest.equal(HomeCareActivityTest.java:102)
	at com.bore2.game.HomeCareActivityTest.expectCare(HomeCareActivityTest.java:109)
	at com.bore2.game.HomeCareActivityTest.lunch(HomeCareActivityTest.java:177)
	at com.bore2.game.HomeCareActivityTest.main(HomeCareActivityTest.java:259)
```

### GREEN with the production gate

```bash
set -o pipefail
python3 -B ports/android/test/run_homecare_activity.py 2>&1 | tee /tmp/bore41-task2-green.log
```

Exit status 0.

```text
Native household candidates SHA-256: c1db4235a6a11a4ad2934659923564a77d14260cf9f22cb6ecf5914a2c86be8f
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Activity actual-method lunch, split Wait and reload, hourly appetite, player time and needs PASS
Activity native grid requests: healthy short 0, hungry non-event 0, actual arrival 1, no roommate 0, no lease 0 PASS
Activity midnight, week wrap, passive buckets and full/shared rent PASS
```

### Care, adapter, household, routine and clock suites

```bash
set -euo pipefail
{
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore41-task2-care ports/android/test/{HomeCareTest,HomeCareArrivalTest,HomeCareScheduleTest,HomeCarePriorityTest,HouseholdTest,HomeSuppliesTest,HomeRoutineTest,HomeRoutineViewTest,RoommateScheduleTest,InteriorPlanTest,IndoorRoutineTest,LifePacingTest}.java
for suite in HomeCareTest HomeCareArrivalTest HomeCareScheduleTest HomeCarePriorityTest HouseholdTest HomeSuppliesTest HomeRoutineTest HomeRoutineViewTest RoommateScheduleTest InteriorPlanTest IndoorRoutineTest LifePacingTest; do
  java -cp /tmp/bore41-task2-care com.bore2.game.$suite
done
} 2>&1 | tee /tmp/bore41-task2-care.log
```

Exit status 0.

```text
warning: [options] system modules path not set in conjunction with -source 17
1 warning
HomeCare: clock chunk invariance, chores only at home, needs, comfort, bounds and save identity PASS
HomeCareArrival: transition controls and all 62 Dale reloads PASS
Weekly fixture: 295 actual off-hour arrivals allowed; 16 weeks, interval points 197..229 (3388 total), point-only 161296
HomeCareSchedule: effective residence, stable bounds, guard and minute oracle PASS
HomeCarePriority: urgent recovery before ordinary hunger PASS
Household: eligibility, capacity, identity, bounded rent, saved residence and move-out PASS
Home supplies: shop eligibility, atomic inventory, meal portions, functional upgrades, save and move-out PASS
HomeRoutine: 1286 urgent choices, trait effects, stable goals, clock and legacy-save checks PASS
HomeRoutineView: 32 furnishing arrivals and partitioned-home kitchen arrival PASS
Roommate schedule: same identity, new residence, commuting, no duplicate and move-out PASS
Interior plans: 75 deterministic layouts, exact footprints, collision-safe walking and reachable furniture PASS
IndoorRoutine: wall detour, changed destination, stable arrivals, 30 safe multi-resident steps and blocked-goal handling PASS
Life pacing: walk fractions, bounded waits, calendar arrival projections and activity confirmation PASS
```

### Production View continuity

```bash
set -o pipefail
python3 -B ports/android/test/run_indoor_continuity.py 2>&1 | tee /tmp/bore41-task2-view.log
```

Exit status 0.

```text
warning: [options] system modules path not set in conjunction with -source 17
1 warning
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Indoor continuity PASS: identity-bound hits, stable roster, exact pause/resume, landing admission and deferred actions on generated rooms
```
