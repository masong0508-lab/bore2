# Task 1 — event-aware household care

**Complete.** Commit `ae9d4357a82ef840a294ec4aa2a39057432f30d7` on `improve/android41-household-ai`, parent `ab62c52`. The one substantive historical failure and both focused green runs are reproduced below. After finishing all tests, the complete workflow mobile-life/geometry Java step ran once with its genuine world-edge C fixture. All 46 Java invocations and the C fixture passed.

## Changed files

- `ports/android/app/src/main/java/com/bore2/game/HomeCare.java` merges exclusive interval ends with absolute hour ticks in (start,end]. Every genuine arrival can trigger only the existing personal meal effect. The existing hourly decision still observes dirt and needs after debit. `wantsMeal` queries the canonical LUNCH intention. Missing providers and absent roommates accrue property dirt only.
- `ports/android/app/src/main/java/com/bore2/game/HomeCareSchedule.java` queries the grid at the effective rental address, retaining one previous lookup for the matching hint. The pure clock gate uses shared neighborhood boundaries and the route-step horizon. Midnight initiates no trip in the production grid. An off-hour boundary that cuts off a previous trip is also a conservative candidate.
- `ports/android/test/HomeCareArrivalTest.java` contains the original expected/actual RED, phase and priority controls, both appetite traits, bounded counters, bad/nonadvancing hints, legacy ten-field saves and the independent minute-event reference. The oracle shares the existing pure HomeRoutine priority table as the authoritative trait policy. It implements its own sampling, transitions, accounting and effects.
- `ports/android/test/HomeCareScheduleTest.java` exercises the production grid using the radius-three lot projection from the native Dale candidate (seed 1234, generation 9). It validates the home waypoint, lunch destination and home return, including the literal installed meal/no-chore cases. Independently checks the clock guard against the actual minute transitions, and compares long-run interval, point-only and interrupted/partitioned outputs with the oracle.
- `ports/android/test/HomeCareTest.java` checks the valid day/minute pairs around the end of Sunday and observes the Monday tick through its food/energy result. It accepts earlier context reads.
- `.github/workflows/build-android.yml` builds the adapter and both tests and runs them in the existing JDK17 portable step.

## Coverage and costs

The historical starting suffix is `30,100,26,0,0,0` at Wednesday 719. Both point and production-grid paths run all 62 possible splits (including both endpoints), with encoded saves loaded between actions. Each finishes `33,84,50,0,1,2` at minute 780. A separate case starts at minute 726, stops at 741/756/786 and pins all three encoded states. The real 20:57→21:12 run with `30,100,10,0,0,0` ends `33,92,42,0,1,2`. A healthy Neat return leaves the dirt untouched after the 21:00 tick, and an exhausted home arrival receives no off-hour rest.

Sixteen seed/trait schedules run a full week starting Sunday 23:55, with day and week rollovers and the 10,080 cap enforced even for Integer.MAX_VALUE. Individual deterministic chunks of 1–89 minutes have variable conservative hint lengths down to one minute and are compared with the independent minute sampler at every checkpoint. All 295 actual commute-to-meal-eligible off-hour transitions in the seed matrix passed the clock-only guard. Separate endpoint cases cover invalid spans, before/at/after a possible ending and overnight wrap.

A full week's point-only event-aware schedule makes 10,081 phase lookups. For the same 16 weekly advances, point-only makes 161,296 point lookups and the production interval adapter makes 3,388, ranging from 197 to 229 per week. A settled six-hour sleep from 00:00 to 06:59 uses one lookup. Healthy non-hour and inactive care controls use zero. These counts compare two implementations of the new semantics. The old hourly code misses these events and would issue a different workload. The adapter holds one schedule entry per local instance. The cursor performs primitive arithmetic and neither instantiates per-event objects nor alters the grid's existing internal caches. CPU time, allocations by the JVM, handset FPS and battery were not measured.

## Self-review and remaining verification

Checked event ordering at the first/last point, the coincident hour, prior windows whose hints end without a change, and day-local bounds. Out-of-day, nonadvancing, stale and missing hints conservatively fall back to one minute. No new persisted state, player-resource coupling, permanent cache, dependencies or test hooks. A non-null production Grid returns settled HOME at the supplied residence by construction, so the defensive foreign-HOME map is verified by inspection. The actual moved-resident integration, separate identity/residence, and invalid location path are exercised with real grids. No known Task 1 blocker. `git diff --cached --check` passed before commit.

The compiler here is OpenJDK 21.0.13.1 with the jdk.compiler module and without the javac executable or ct.sym. Local source/target 17 emits the system-modules warning below. The exact JDK17 CI build is outstanding. Installed APK/UI behavior and actual Activity timing are subsequent tasks.

## Exact commands and outputs

Run from the repository root. The first test evolved during the task, so RED line numbers refer to the initial test version.

### Initial Dale RED

```bash
#!/bin/bash
set -eu
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore41-care ports/android/test/HomeCareArrivalTest.java
java -cp /tmp/bore41-care com.bore2.game.HomeCareArrivalTest
```

Exit code 1.

```text
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Exception in thread "main" java.lang.AssertionError: Dale eats at 12:36 between commute hours: expected 1,1234,27787755,27656683,33,84,50,0,1,2 got 1,1234,27787755,27656683,33,84,10,0,0,0
	at com.bore2.game.HomeCareArrivalTest.equal(HomeCareArrivalTest.java:20)
	at com.bore2.game.HomeCareArrivalTest.expect(HomeCareArrivalTest.java:17)
	at com.bore2.game.HomeCareArrivalTest.dale(HomeCareArrivalTest.java:28)
	at com.bore2.game.HomeCareArrivalTest.main(HomeCareArrivalTest.java:71)
```

### First Dale GREEN

```bash
#!/bin/bash
set -eu
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore41-care ports/android/test/HomeCareArrivalTest.java
java -cp /tmp/bore41-care com.bore2.game.HomeCareArrivalTest
```

Exit code 0.

```text
warning: [options] system modules path not set in conjunction with -source 17
1 warning
HomeCareArrival: transition controls and all 62 Dale reloads PASS
```

### New adapter interface RED

```bash
#!/bin/bash
set -eu
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore41-care ports/android/test/{HomeCareArrivalTest,HomeCareScheduleTest}.java
java -cp /tmp/bore41-care com.bore2.game.HomeCareScheduleTest
```

Exit code 1.

```text
warning: [options] system modules path not set in conjunction with -source 17
ports/android/test/HomeCareScheduleTest.java:19: error: cannot find symbol
        HomeCareSchedule adapter=new HomeCareSchedule(grid,SEED,MEMBER,RENT);
        ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:19: error: cannot find symbol
        HomeCareSchedule adapter=new HomeCareSchedule(grid,SEED,MEMBER,RENT);
                                     ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:52: error: cannot find symbol
        for(HomeCareSchedule missing:new HomeCareSchedule[]{
                                         ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:53: error: cannot find symbol
            new HomeCareSchedule(null,SEED,MEMBER,RENT), new HomeCareSchedule(grid,SEED,-1,RENT),
                ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:53: error: cannot find symbol
            new HomeCareSchedule(null,SEED,MEMBER,RENT), new HomeCareSchedule(grid,SEED,-1,RENT),
                                                             ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:54: error: cannot find symbol
            new HomeCareSchedule(grid,SEED,MEMBER,ResidentSchedule.pack(500,500))
                ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:52: error: cannot find symbol
        for(HomeCareSchedule missing:new HomeCareSchedule[]{
            ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:64: error: cannot find symbol
        })check(HomeCareSchedule.mayArrive(row[0],row[1])==(row[2]==1),"arrival clock at "+row[0]+" + "+row[1]);
                ^
  symbol:   variable HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:84: error: cannot find symbol
                    check(HomeCareSchedule.mayArrive(m-1,1),"pruned actual off-hour arrival");
                          ^
  symbol:   variable HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:89: error: cannot find symbol
            Schedule adapter=new HomeCareSchedule(grid,world,MEMBER,RENT);
                                 ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
ports/android/test/HomeCareScheduleTest.java:117: error: cannot find symbol
        Counting adapter=new Counting(new HomeCareSchedule(grid,SEED,MEMBER,RENT));
                                          ^
  symbol:   class HomeCareSchedule
  location: class HomeCareScheduleTest
11 errors
1 warning
```

### First adapter GREEN

```bash
#!/bin/bash
set -eu
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore41-care ports/android/test/{HomeCareArrivalTest,HomeCareScheduleTest}.java
java -cp /tmp/bore41-care com.bore2.game.HomeCareScheduleTest
```

Exit code 0.

```text
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Weekly fixture: 295 actual off-hour arrivals allowed; 16 weeks, interval points 197..229 (3388 total), point-only 161296
HomeCareSchedule: effective residence, stable bounds, guard and minute oracle PASS
```

### Final workflow Java and C fixture verification

```bash
#!/bin/bash
set -eu
cc -std=gnu11 -O2 -DBORE_MESH_VERIFY_HILL_CACHE -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_boundary_test.c ports/android/app/src/main/cpp/scene_mesh.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -lm -o /tmp/bore41-care/scene_boundary
/tmp/bore41-care/scene_boundary /tmp/bore41-care/scene-boundary.bin
J=ports/android/app/src/main/java/com/bore2/game
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -d /tmp/bore41-care/full-classes "$J/LifeRules.java" "$J/ActorMesh.java" "$J/AvatarStyle.java" "$J/AvatarMesh.java" "$J/MobileContacts.java" "$J/ContactReadiness.java" "$J/ResidentDialogue.java" "$J/Household.java" "$J/HomeSupplies.java" "$J/HomeCare.java" "$J/HomeCareSchedule.java" "$J/HomeRoutine.java" "$J/HomeRoutineView.java" "$J/Career.java" "$J/InteriorPlan.java" "$J/IndoorCrowd.java" "$J/IndoorPose.java" "$J/HomeDecor.java" "$J/BuildingPlan.java" "$J/VenueRules.java" "$J/OutdoorPath.java" "$J/ResidentSchedule.java" "$J/MeetupPlan.java" "$J/NeighborhoodMotion.java" "$J/GroundIndex.java" "$J/RayIndex.java" "$J/PreparedScene.java" "$J/CameraCache.java" "$J/SceneCoverage.java" ports/android/test/PreparedSceneTest.java ports/android/test/CameraCacheTest.java ports/android/test/SceneCoverageTest.java ports/android/test/RayIndexTest.java ports/android/test/HomeDecorTest.java ports/android/test/BuildingPlanTest.java ports/android/test/NeighborhoodMotionTest.java ports/android/test/GroundIndexTest.java ports/android/test/VenueRulesTest.java ports/android/test/ResidentScheduleTest.java ports/android/test/ResidentScheduleBaseline.java ports/android/test/ResidentScheduleCacheTest.java ports/android/test/OutdoorPathTest.java ports/android/test/InteriorPlanTest.java ports/android/test/LifeRulesTest.java ports/android/test/LifePacingTest.java ports/android/test/ActorMeshTest.java ports/android/test/AvatarStyleTest.java ports/android/test/AvatarMeshTest.java ports/android/test/MobileContactsTest.java ports/android/test/HouseholdTest.java ports/android/test/RoommateScheduleTest.java ports/android/test/HomeSuppliesTest.java ports/android/test/CareerTest.java ports/android/test/ResidentDialogueTest.java ports/android/test/MeetupPlanTest.java ports/android/test/MeetupAvailabilityTest.java ports/android/test/IndoorTransitTest.java ports/android/test/IndoorCrowdTest.java ports/android/test/IndoorCrowdTraceTest.java ports/android/test/IndoorMotionTest.java ports/android/test/IndoorRoutineTest.java ports/android/test/HomeCareTest.java ports/android/test/HomeCareArrivalTest.java ports/android/test/HomeCareScheduleTest.java ports/android/test/HomeCarePriorityTest.java ports/android/test/HomeRoutineTest.java ports/android/test/HomeRoutineViewTest.java ports/android/test/IndoorPoseTest.java \
  "$J/ActivityOpening.java" "$J/LifeBackup.java" "$J/LifeRestore.java" "$J/NeighborhoodWindow.java" ports/android/test/NeighborhoodWindowTest.java \
  ports/android/test/LifeBackupTest.java ports/android/test/LifeRestoreTest.java \
  "$J/VenueAttendance.java" ports/android/test/VenueAttendanceTest.java \
  "$J/LocalResidents.java" ports/android/test/LocalResidentsTest.java \
  "$J/ResidentAgenda.java" "$J/ResidentAgendaText.java" ports/android/test/ResidentAgendaTest.java \
  ports/android/test/ResidentAgendaTextTest.java ports/android/test/MeetupIntervalTest.java
java -cp /tmp/bore41-care/full-classes com.bore2.game.LifeRulesTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.LifePacingTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.LifeBackupTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.LifeRestoreTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.ActorMeshTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.AvatarStyleTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.AvatarMeshTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.MobileContactsTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.ResidentDialogueTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.MeetupPlanTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.MeetupAvailabilityTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.MeetupIntervalTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HouseholdTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeSuppliesTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeCareTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeCareArrivalTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeCareScheduleTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeCarePriorityTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeRoutineTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeRoutineViewTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.CareerTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.RoommateScheduleTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.InteriorPlanTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.IndoorCrowdTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.IndoorTransitTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.IndoorCrowdTraceTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.IndoorMotionTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.IndoorRoutineTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.IndoorPoseTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.BuildingPlanTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.HomeDecorTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.VenueRulesTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.LocalResidentsTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.VenueAttendanceTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.OutdoorPathTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.ResidentScheduleTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.ResidentScheduleCacheTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.ResidentAgendaTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.ResidentAgendaTextTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.NeighborhoodMotionTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.GroundIndexTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.RayIndexTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.PreparedSceneTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.CameraCacheTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.SceneCoverageTest
java -cp /tmp/bore41-care/full-classes com.bore2.game.NeighborhoodWindowTest /tmp/bore41-care/scene-boundary.bin
```

Exit code 0.

```text
Generation 8 boundary 0,512: native mesh and walk mask share origin 1,512; 27 ocean blocks pad the bounded scene
Generation 8 boundary 1023,512: native mesh and walk mask share origin 1022,512; 27 ocean blocks pad the bounded scene
Generation 8 boundary 512,0: native mesh and walk mask share origin 512,1; 27 ocean blocks pad the bounded scene
Generation 8 boundary 512,1023: native mesh and walk mask share origin 512,1022; 27 ocean blocks pad the bounded scene
Generation 8 boundary 0,0: native mesh and walk mask share origin 1,1; 45 ocean blocks pad the bounded scene
Generation 8 boundary 1023,0: native mesh and walk mask share origin 1022,1; 45 ocean blocks pad the bounded scene
Generation 8 boundary 0,1023: native mesh and walk mask share origin 1,1022; 45 ocean blocks pad the bounded scene
Generation 8 boundary 1023,1023: native mesh and walk mask share origin 1022,1022; 45 ocean blocks pad the bounded scene
Generation 9 boundary 0,512: native mesh and walk mask share origin 1,512; 27 ocean blocks pad the bounded scene
Generation 9 boundary 1023,512: native mesh and walk mask share origin 1022,512; 27 ocean blocks pad the bounded scene
Generation 9 boundary 512,0: native mesh and walk mask share origin 512,1; 27 ocean blocks pad the bounded scene
Generation 9 boundary 512,1023: native mesh and walk mask share origin 512,1022; 27 ocean blocks pad the bounded scene
Generation 9 boundary 0,0: native mesh and walk mask share origin 1,1; 45 ocean blocks pad the bounded scene
Generation 9 boundary 1023,0: native mesh and walk mask share origin 1022,1; 45 ocean blocks pad the bounded scene
Generation 9 boundary 0,1023: native mesh and walk mask share origin 1,1022; 45 ocean blocks pad the bounded scene
Generation 9 boundary 1023,1023: native mesh and walk mask share origin 1022,1022; 45 ocean blocks pad the bounded scene
Native scene boundary coordinates, mask/ground agreement and ocean padding PASS
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Android life rules and calendar venue search PASS
Life pacing: walk fractions, bounded waits, calendar arrival projections and activity confirmation PASS
LifeBackupTest passed
LifeRestoreTest PASS 10 transaction checks
Android actor footing and geometry PASS
Avatar style: stable appearance, validated persistence, name handling PASS
Avatar mesh: detailed and low-LOD bodies, four joint groups, outfits and hair PASS
Android contact budgets, remembered interests and shared activity rewards PASS
ResidentDialogue: readiness, remembered topics, grounded schedules, 112 topic/trait combinations, 336 follow-ups PASS
MeetupPlan: actual schedule, 60-minute availability, arrival window, travel, save validation PASS
MeetupAvailability: shared conversation budget, eligible arrival, stale plans and save compatibility PASS
MeetupInterval schedule reads: 61 -> 1
MeetupInterval: saved offers, callback order, minute gaps and malformed hints PASS
Household: eligibility, capacity, identity, bounded rent, saved residence and move-out PASS
Home supplies: shop eligibility, atomic inventory, meal portions, functional upgrades, save and move-out PASS
HomeCare: clock chunk invariance, chores only at home, needs, comfort, bounds and save identity PASS
HomeCareArrival: transition controls and all 62 Dale reloads PASS
Weekly fixture: 295 actual off-hour arrivals allowed; 16 weeks, interval points 197..229 (3388 total), point-only 161296
HomeCareSchedule: effective residence, stable bounds, guard and minute oracle PASS
HomeCarePriority: urgent recovery before ordinary hunger PASS
HomeRoutine: 1286 urgent choices, trait effects, stable goals, clock and legacy-save checks PASS
HomeRoutineView: 32 furnishing arrivals and partitioned-home kitchen arrival PASS
Career: wage preview, employer identity, promotion, daily limit, shift opening and restore PASS
Roommate schedule: same identity, new residence, commuting, no duplicate and move-out PASS
Interior plans: 75 deterministic layouts, exact footprints, collision-safe walking and reachable furniture PASS
IndoorCrowd: stable roster, priority admission and rollback, reserved waypoints, protected routes and adjacency PASS
IndoorTransit: straight/turn, four-edge bound, blockers, rollback, path geometry and arrival PASS
IndoorCrowdTrace: moves=171 checks=32166 checksum=94d26858ac9d5209
IndoorMotion: 1200 safe moves in 1200 ticks, all residents, walls, player, stairs and stations PASS
IndoorRoutine: wall detour, changed destination, stable arrivals, 30 safe multi-resident steps and blocked-goal handling PASS
IndoorPose: 1230 bounded poses, action mapping, arrival gating, distinct animations and direction PASS
BuildingPlan: 756 building layouts, aligned stairs, all stations reachable, restore bounds PASS
HomeDecor: safe relocation, passage/door/stair protection, room themes, save/reload, reset and corrupt save recovery PASS
Venue rules and 456 furnished plans PASS
LocalResidents floor, menu, adjacency and priority checks passed
Venue attendance: uncapped admission, meetup reservation and shared activity rewards PASS
Outdoor routes: cardinal paths, safe spawn, slope costs and fastest-time detours PASS
Resident schedules: unique location, daily rhythm, safe street slots, water barriers and stable snapshots PASS
ResidentSchedule cache: 4048040 exact checks, digest 4c64968b07f2866d PASS
ResidentAgenda interval coverage: 241920 minutes
ResidentAgenda: exact intervals, settled changes, clock bounds, phone budget and grid meetups PASS
ResidentAgendaText: named routines, phase changes, dates, private locations and unavailable forecasts PASS
NeighborhoodMotion: commute, bounded animation, day/night PASS
GroundIndex: exact heights and fine/coarse fallback; candidates 47357 vs 126399
RayIndex: exact hit equivalence, roof/wall/edge/fallback; candidate triangles 446688 of 27799200
PreparedScene: immutable ownership, replacement, cancellation and scan fallback PASS
CameraCache: 1 calculation for 601 stationary frames; motion, rotation and invalidation PASS
SceneCoverage: 200000 foreground configurations, physical-eye/fog continuity through +/-18 and +/-36 rebases, fully faded streaming strips and deferred follow activation PASS
Neighborhood boundaries: 64 native routes / 3392 steps retain world tiles, terrain heights and stable follow coverage PASS
Map radius, walking origin and overview separation PASS
```
