### Spec Compliance

- ✅ **Spec compliant.** `MainActivity.java:429–450` keeps elapsed normalization, the clock, passive decay, weekday and life-day rollover, and rent. Every leased-home hour crossing enters care even when appetite is initially satisfied. Off-hour calls require a roommate, possible appetite for their trait, and a possible arrival. Only a qualifying roommate call requests `residentGridAt(homeX,homeY,6)`, and the adapter receives the actual member and rental keys. The hourly no-roommate path supplies a null schedule.
- ✅ `HomeCareActivityTest.java.in:129–211` covers the generated Dale arrival, one-minute boundaries, zero and negative elapsed, an ordinary hourly tick, cheap skips, no-roommate dirt, player fields, and day and week rollover with full and shared rent. `run_homecare_activity.py:14–30` and `:34–54` compile verbatim production methods and the existing C fixture. `task-2-report.md:78–106` records the old caller's specific meal failure with the new core and the corresponding green run. The existing care and View suites are reported passing at `:121–154`.
- ✅ `ports/android/app/build.gradle:4–11` sets code 41 and name `0.41-household-arrivals` at min API 24 and compile and target API 35. `ports/android/README.md:1–7` describes arrival meals, ongoing hourly rest and cleaning, the three-hour dirt clock, save compatibility, and pending installed checks. `.github/workflows/build-android.yml:113–114` adds the narrow CI gate. The six-file diff stays within the requested scope and adds no dependency, network service, timer, cache, save field, or native fixture edit.
- ⚠️ **Cannot verify from this diff.** The exact Temurin 17 release run still needs CI evidence. The installed APK's panel strings, save behavior, and action trace are Task 3 verification, as noted in `ports/android/README.md:7` and `task-2-report.md:32–38`. The inherited 60-key backup and music inventory counts are outside this Activity diff.

### Strengths

- The hour branch short-circuits the appetite guard, so an hourly debit can create hunger before a later arrival in the same action. The test starts Dale at food 60 and checks one meal and food 92 after 11:59→12:36. `MainActivity.java:435–440`, `HomeCareActivityTest.java.in:160–163`.
- The C-generated fixture verifies the rented-block commute waypoint, the lunch transition and the effective home location before driving production Wait. Split Wait with a care reload and a single 60-minute Wait assert identical terminal care and player values. `run_homecare_activity.py:41–50`, `HomeCareActivityTest.java.in:98–115`, `:129–158`.
- Focused check for false coverage at the open endpoint. The post-lunch food value of 50 remains eligible for a meal for trait 10. The exact-start assertion therefore tests an appetitive roommate. `HomeCareActivityTest.java.in:177–183`, `HomeCare.java:20`, `HomeRoutine.java:15–17`.
- Focused check for regressions when native grid generation yields null or the household has no roommate. The adapter maps a null grid to AWAY, preserving the old fallback, and the core's null-schedule no-roommate path still adds dirt. The same core applies arrival meals to food and the bounded meal tally, consistent with the README's description of player costs. `HomeCareSchedule.java:10–23`, `HomeCare.java:28`, `:32–37`, `:53–65`.
- Focused check of the gate's host prerequisites. The bootstrap runs on Ubuntu, uses the host C compiler, and sets up Temurin 17 before the new gate. `.github/workflows/build-android.yml:16–24`, `:51–54`, `:113–114`.

### Issues

#### Critical (Must Fix)

None.

#### Important (Should Fix)

None.

#### Minor (Nice to Have)

- The local JDK 21 fallback uses `-source 17 -target 17`, which emitted the reported system-modules warning. The configured CI path uses `javac --release 17`. Keep the warning-free Temurin 17 run as the release gate. `run_homecare_activity.py:51–54`, `task-2-report.md:98–105`, `.github/workflows/build-android.yml:51–54`.

### Assessment

**Task quality: Approved.** The production change is confined to care admission. The generated-fixture harness exercises the real action methods and checks both effect correctness and grid-request cost. The reported suites cover this task's behavior, so no additional tests were run for this review.
