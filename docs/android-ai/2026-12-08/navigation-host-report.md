# Task 1 — DONE

Base 08780eab, branch continue/bore2-android-ai-20261208. Implemented ordinary-first bounded transit with separate per-room traversal scratch. Distances strictly descend, every candidate uses reciprocal wall edges and legal floor, and all committed landings retain the unchanged whole-room safety check. Every rejected occupancy edit is rolled back. Returned multi-edge paths own their waypoint array. Position, facing and tap selection follow individual edges at 320 ms each. Existing stop paths settle to the committed landing before starting player movement. Source paths and hashes below identify all changed tracked/deliverable source. No commit or push.

### Before and after

Copied the existing HomeRoutineViewTest.java to /tmp/transitred and inverted its blocked-room expectation to require arrival. The fixture and production classes remained untouched. Baseline compile and run (J is the production package path below and T is ports/android/test):

```sh
J=ports/android/app/src/main/java/com/bore2/game
T=ports/android/test
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -sourcepath "$J/../../.." -d /tmp/transitclasses $T/InteriorPlanTest.java /tmp/transitred/HomeRoutineViewTest.java
java -cp /tmp/transitclasses com.bore2.game.HomeRoutineViewTest
```

Retained failure log:
Exception in thread "main" java.lang.AssertionError: seed 0 stalled at 242 goals [-1, -1, 265, 248]
	at com.bore2.game.HomeRoutineViewTest.check(HomeRoutineViewTest.java:5)
	at com.bore2.game.HomeRoutineViewTest.main(HomeRoutineViewTest.java:58)

Candidate:
```sh
J=ports/android/app/src/main/java/com/bore2/game
T=ports/android/test
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -sourcepath "$J/../../.." -d /tmp/transitclasses $T/{InteriorPlan,HomeRoutineView,IndoorTransit,IndoorCrowd,IndoorCrowdTrace,IndoorMotion,IndoorRoutine,IndoorPose}Test.java
for name in IndoorTransit HomeRoutineView IndoorCrowd IndoorCrowdTrace IndoorMotion IndoorRoutine IndoorPose; do java -cp /tmp/transitclasses com.bore2.game.${name}Test || exit 1; done
```

Seven passed, including 32 small-room furnishing arrivals and the seed-0 partitioned kitchen, ordinary trace 171 moves / 32166 checks / 94d26858ac9d5209, 1200 safe motion steps and 1230 bounded poses. The generated partition check validates edges and every clear cell, furnishing and person route after each commit. Synthetic straight and turning fixtures independently assert expected paths, one-way wall rejection, visibility/interpolation, preserved path history, a fifth-edge rejection, rejected occupancy rollback and reserved/player/furnishing/resident blockers. Java compilation emitted the host system-module warning for -source 17. APK compilation and device validation belong to the integration pass.

### Debug log contract

Only ApplicationInfo.FLAG_DEBUGGABLE enables tag Bore2AI. A naturally completed multi-edge move produces both transit records below. A completed move of any length that ends at a goal also produces the goal record. Service is plan.actionAt for the selected furnishing slot. Interrupted animation settles without claiming natural arrival.

```
transit start id=ID from=CELL to=CELL hops=N path=COMMA_SEPARATED_CELLS
transit arrived id=ID to=CELL
resident goal id=ID cell=CELL service=ACTION
```

### Synthetic settled-query benchmark

Repeated settled model queries with four residents, 5000 calls/sample, one warmup sample, five timed samples, elapsed nanoseconds. Production scheduling already sleeps after a settled query. These samples characterize CPU work per forced query on this host only.

```sh
B=/tmp/transitred
git show 08780eab:"$J/IndoorCrowd.java" >$B/IndoorCrowd.java
sed 's/advanceTowardWithTransit/advanceToward/' $T/IndoorIdleBenchmark.java >$B/IndoorIdleBenchmark.java
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -d $B/classes $B/{IndoorCrowd,IndoorIdleBenchmark}.java
java -cp $B/classes com.bore2.game.IndoorIdleBenchmark
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -d /tmp/transitclasses "$J/IndoorCrowd.java" $T/IndoorIdleBenchmark.java
java -cp /tmp/transitclasses com.bore2.game.IndoorIdleBenchmark
```

Baseline:
sample=0 ns=165910004 checksum=1487500
sample=1 ns=206620459 checksum=2231250
sample=2 ns=159546413 checksum=2975000
sample=3 ns=177533809 checksum=3718750
sample=4 ns=219316874 checksum=4462500
Candidate:
sample=0 ns=676547 checksum=1487500
sample=1 ns=366149 checksum=2231250
sample=2 ns=273775 checksum=2975000
sample=3 ns=295948 checksum=3718750
sample=4 ns=274660 checksum=4462500

### Entry doorway refinement

The fallback's distance flood may travel through a clear entry only when unoccupied by the player and distinct from stairs. Its goal seeding still excludes entry, and the search never considers entry as a landing. A fallback one-edge approach may be necessary when the ordinary flood cannot see a goal beyond the entrance. No changes to ordinary flood semantics, placement, landing safety, cancellation, hop count or diagnostic formats. A generated partition with the entrance at its only opening now verifies every committed player, station and talk route through arrival. Synthetic cases require the same doorway to wait when occupied by the player, when it doubles as stairs or when the entrance is the sole goal. All seven focused host suites were rerun and passed with the original trace checksum. The native worker independently selects a real native footprint.

Candidate SHA-256:
25f56ca56755918012572537b98f7d48802d2b817ca4c253f878fe26089742cf  ports/android/app/src/main/java/com/bore2/game/IndoorCrowd.java
38d94324c4845d731f368ae75356cce2523e5676a5179fa5552b3a564bd6b98b  ports/android/app/src/main/java/com/bore2/game/InteriorView.java
1b442ca5d1282a1ae6e4bdffe9e31b9ad5bef28327843f378b86111f15eec72a  ports/android/test/IndoorTransitTest.java
8e50a388153dc0d7eae92017eeeaab8a8f7e37916f1603217b36253ec5d4e607  ports/android/test/HomeRoutineViewTest.java
aaf90d8ffa93a325ba7a5844bb0a8e9e4e08fa5026355f5fe10415037943e253  ports/android/test/IndoorIdleBenchmark.java
