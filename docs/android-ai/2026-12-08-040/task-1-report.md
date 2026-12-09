# Task 1 report — exact resident agendas and interval-backed meetup search

Status: DONE. Base `a24ba462e409f81123fdadfddbe52244ced8cf36`. Commit `5f444b3bd6c291376246150c3ceba48932988a61` on `improve/android40-resident-ai`.

## Implementation

- `ResidentAgenda(Grid, int seed, int identity, int residence, int day, int weekday)` captures the query context. Its `at` validates context and query bounds, maps the weekday relative to the captured date, and calls `Grid.locatedAt`. Day 1,000,000 is readable. `Point` is an immutable record with day, minute and entry. `next` skips unchanged settled states and commute waypoints, with same-location phase changes and settled arrivals retained. `nextPhone` intersects HOME, LUNCH and LEISURE intervals with a caller-supplied earliest conversation minute. The callback can use `MobileContacts.conversationBudget(..., true).minute()` to enforce phone affinity. The adapter performs no contact writes and uses no player position or energy.
- `NeighborhoodMotion.nextBoundary` reads the existing scheduler boundary table. `Grid.stableUntil` accepts a paired `locatedAt` result from that grid and minute. Settled entries certify through the next nominal boundary and commute entries certify through the next six-minute waypoint or nominal boundary, whichever comes first. The adapter steps a single minute if certification is unavailable. It adds no schedule cache or entry reread for provenance.
- `MeetupPlan.Schedule` remains a functional interface and defaults to `minute+1`. The planner advances through certified intervals inside the existing candidate search. A nonadvancing or out-of-day hint falls back to one minute. The last required minute is inclusive, including when a certificate ends exactly there. Candidate order and the lot, travel-cache and budget gates keep their original order.
- The Android portable CI gate compiles and runs `ResidentAgendaTest` and `MeetupIntervalTest`.

## Files

- `.github/workflows/build-android.yml`
- `ports/android/app/src/main/java/com/bore2/game/MeetupPlan.java`
- `ports/android/app/src/main/java/com/bore2/game/NeighborhoodMotion.java`
- `ports/android/app/src/main/java/com/bore2/game/ResidentAgenda.java`
- `ports/android/app/src/main/java/com/bore2/game/ResidentSchedule.java`
- `ports/android/test/MeetupIntervalTest.java`
- `ports/android/test/ResidentAgendaTest.java`

## RED

From the repository root, the two new suites were compiled against the unmodified baseline production sources. The expected missing APIs were `ResidentAgenda`, `Grid.stableUntil`, and `NeighborhoodMotion.nextBoundary`. Full compiler output is in `task-1-red-api.log`.

```bash
set -o pipefail
J=ports/android/app/src/main/java/com/bore2/game
T=ports/android/test
R=.superpowers/sdd/2026-12-08-android-resident-agenda
O=$(mktemp -d /tmp/bore-android40-task1-api-red.XXXXXX)
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -d "$O" "$J"/{Household,LifeRules,ResidentDialogue,MobileContacts,MeetupPlan,NeighborhoodMotion,ResidentSchedule}.java "$T"/{ResidentScheduleBaseline,ResidentScheduleCacheTest,ResidentScheduleTest,MeetupIntervalTest,ResidentAgendaTest}.java 2>&1 | tee "$R"/task-1-red-api.log
```

The standalone meetup suite also compiled against baseline with a hint method that baseline did not invoke. It reached the schedule-read assertion and failed with `interval should substantially reduce schedule reads: 61 -> 61`. The unchanged offer had already been checked. Full assertion output is in `task-1-red-meetup.log`.

```bash
set -eo pipefail
J=ports/android/app/src/main/java/com/bore2/game
T=ports/android/test
R=.superpowers/sdd/2026-12-08-android-resident-agenda
O=$(mktemp -d /tmp/bore-android40-task1-meetup-red.XXXXXX)
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -d "$O" "$J"/{Household,LifeRules,ResidentSchedule,NeighborhoodMotion,MeetupPlan}.java "$T"/MeetupIntervalTest.java
java -cp "$O" com.bore2.game.MeetupIntervalTest 2>&1 | tee "$R"/task-1-red-meetup.log
```

## GREEN

The focused run passed both mains. `ResidentAgendaTest` checks all 241,920 covered minutes against `Grid.locatedAt` across four terrain variants, three seeds, seven weekdays, and original or moved identities. It checks Sunday/Monday and maximum-day behavior, actual commute arrival, same-block phase changes, unavailable inputs, skipped equal settled states, and schedule/budget intersections. Contact tests exercise real `MobileContacts` cooldowns, the exclusive phone interval end, the third daily interaction, future history, low affinity, a full contact book, and save equality.

```bash
set -eo pipefail
J=ports/android/app/src/main/java/com/bore2/game
T=ports/android/test
R=.superpowers/sdd/2026-12-08-android-resident-agenda
O=$(mktemp -d /tmp/bore-android40-task1-focused.XXXXXX)
java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -d "$O" "$J"/{Household,LifeRules,ResidentDialogue,MobileContacts,MeetupPlan,NeighborhoodMotion,ResidentSchedule,ResidentAgenda}.java "$T"/{ResidentScheduleBaseline,ResidentScheduleCacheTest,ResidentScheduleTest,MeetupIntervalTest,ResidentAgendaTest}.java
for test in ResidentAgendaTest MeetupIntervalTest; do java -XX:-UsePerfData -cp "$O" "com.bore2.game.$test"; done | tee "$R"/task-1-green-focused.log
```

`MeetupIntervalTest` compares saved offers and full lot/travel/budget callback sequences across 30 synthetic search cases, plus 168 production-grid cases with synthetic terrain fixtures in `ResidentAgendaTest`. The default rejects a one-minute gap at the candidate start, first inner minute, middle and inclusive final minute. Tests also cover malformed hints, same-place phase changes across two certificates, route memoization, and rollover. A long free span returned the same serialized offer and callback trace with **61 → 1** point reads. These counts measure `Schedule.at` calls in the host fixture.

The updated CI Java gate ran once in full with its 43 test mains. The existing native boundary input was supplied from the controller's baseline run. All 43 passed, including `ResidentScheduleCacheTest`, `ResidentScheduleTest`, `MeetupPlanTest`, `MeetupAvailabilityTest`, and `RoommateScheduleTest`. The frozen schedule differential remained **4,048,040 exact checks, digest `4c64968b07f2866d`**. The crowd checksum remained `94d26858ac9d5209`. `task-1-green-host.log` has the full test output.

```bash
set -eo pipefail
R=.superpowers/sdd/2026-12-08-android-resident-agenda
O=$(mktemp -d /tmp/bore-android40-task1-host.XXXXXX)
test -s /tmp/bore40-scene-boundary.bin
awk '
  /- name: Verify mobile life rules and resident geometry/ {gate=1;next}
  gate && /^      - / {exit}
  gate && /^        run: \|/ {next}
  gate {sub(/^          /,"");print}
' .github/workflows/build-android.yml | sed \
  -e "s|/tmp/bore-mobile|$O/classes|g" \
  -e 's|/tmp/bore-scene-boundary.bin|/tmp/bore40-scene-boundary.bin|g' \
  -e 's|^javac |java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 |' \
  -e 's|^java -cp |java -XX:-UsePerfData -cp |' > "$O/mobile-host.sh"
test "$(rg -c '^java -XX:-UsePerfData -cp ' "$O/mobile-host.sh")" = 43
bash -e "$O/mobile-host.sh" 2>&1 | tee "$R"/task-1-green-host.log
```

## Self-review and limits

Reviewed the staged diff and ran `git diff --cached --check` successfully. The commit contains the seven task files. The controller's separate tracked design clarification remains unstaged. There are no correctness concerns from self-review. The available OpenJDK is 21.0.13.1 and there is no `javac` executable, so local tests used its compiler module at source/target 17. The compiler emitted the expected system-module-path warning. Native JDK 17, Android APK integration, and generated-terrain UI evidence are later verification gates. The commit is local.
