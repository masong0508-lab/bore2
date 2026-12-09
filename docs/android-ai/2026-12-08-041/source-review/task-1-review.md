### Spec compliance — ✅ Approved for Task 1

- All six requested files appear in the review package. The default one-minute hint preserves point-only callbacks. The two advance overloads, ten-field encoding and meal accounting are intact. A meal changes only roommate food, the bounded meal counter and last task. See HomeCare.java:8, :22, :29, :30 and :74 under ports/android/app/src/main/java/com/bore2/game.
- HomeCare.java:34–61 caps elapsed time, seeds the open endpoint, advances to the earlier of the next hour and exclusive phase bound, falls back on an invalid bound and samples the destination phase before handling an hour. The mutually exclusive branches give a coincident hour exactly one decision. At other times only a qualifying transition and the existing MEAL choice can change state. The release's lack of persistent cursor state permits reload at any split.
- HomeCareSchedule.java:16–31 uses resident identity and the effective residence, checks HOME against the rental and never converts a COMMUTE waypoint to HOME. The clock guard at :35–56 has no grid dependency. I checked the concrete risk of missing a route truncated by a schedule boundary or the maximum commute duration against ResidentSchedule.java:147–170 and NeighborhoodMotion.java:15–19. The grid's midnight rule, step size, maximum duration and next-boundary convention agree with the guard.
- CI compiles both new tests and the adapter and executes both test mains in .github/workflows/build-android.yml:58 and :80–81. HomeCareTest.java:18–22 now verifies the weekday actually used at midnight while permitting earlier reads.
- Later gates cover the Activity, APK version/SDK, installed UI and normal/archive/candidate totals. The 60-key backup format is outside this diff. The portable backup and restore results appear in task-1-report.md:247–248. The exact JDK 17 run also remains a CI gate.

### Strengths

- The literal historical result and all 62 split/reload points are asserted against both the synthetic and real grid schedules in ports/android/test/HomeCareArrivalTest.java:25–36 and ports/android/test/HomeCareScheduleTest.java:28–37. The latter also pins the waypoint, the meal at 12:36 and its absence on the next action at :49–55.
- The minute oracle samples phases independently of interval hints and computes its own debits and effects. It compares against changing chunk lengths across a capped full week for each of 16 traits. The grid matrix separately checks that the clock guard permits every real off-hour arrival in the fixture. See HomeCareArrivalTest.java:73–99 and HomeCareScheduleTest.java:80–129. The reported results include 295 arrivals, 3,388 interval-adapter points and 161,296 point-only queries in task-1-report.md:262.
- The submitted RED demonstrates the historical failure in task-1-report.md:43–49. Positive results for task-specific behavior, the frozen schedule comparison and other existing regressions are recorded at :260–268 and :282–286. No tests were rerun during review.

### Issues

- Critical — None.
- Important — None.
- Minor — The local JDK 21 compile using source/target 17 emits a system-modules warning (task-1-report.md:243–244). The brief explicitly anticipates it. Verify the configured Temurin 17 compiler job (.github/workflows/build-android.yml:51–58) for the official release evidence.

### Task quality — Approved

The cursor preserves the positive-progress and same-time ordering invariants. The shared personal meal effect keeps the resource and save impact bounded, and the regression suite exercises real movement, partitioning, rollovers, malformed hints and query counts.
