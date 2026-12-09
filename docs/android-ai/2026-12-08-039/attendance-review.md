### Spec Compliance

- ❌ Issues found. The production changes meet the attendance requirements visible in the diff. One requested test is incomplete. The WORK, SLEEP, HOME and other-location fixtures are checked only at admission, although the brief requests exercising the real award with admitted snapshots for these cases. See `ports/android/test/VenueAttendanceTest.java:55` and the composed award path at line 147.
- ⚠️ Cannot verify from diff. Task 3 still needs a paid Android run at the upstairs hotel station. Check that Wednesday 732–777 credits Wes alone with +3, Wednesday 735–780 pays no relationship award, the transaction preserves native effects and Books memory across cold reload, and ordinary conversation remains floor-scoped. Check that opening waits apply only the existing wait and that cancels and refusals leave activity and contact state untouched. Identify the exact installed APK, its packaged source commit and clean tracked inputs. The portable tests and the generated host reproduction do not establish these outcomes on Android.
- ⚠️ Cannot verify from diff. Release build identity, SDK settings, 126-track and separate 127-track artifacts, and live indoor motion and reachability limits require their later gates. The reviewed changes affect the Java host gate and venue attendance paths. The reported portable indoor and boundary tests passed.

### Strengths

- `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1035` retains the selected-lot guards, radius-zero schedule, lease exclusion and roommate input. The current-floor, phase, READY meetup priority and eight-entry presentation rules stay in `localEntries()` at line 1041. For the concrete risk of losing the household override or getting a capped raw snapshot, I checked the existing `ResidentSchedule.java:165` implementation. Its result is uncapped and includes the relocated roommate when the household rules permit it.
- `ports/android/app/src/main/java/com/bore2/game/VenueAttendance.java:8` returns a fresh ordered list and reserves only the named contact on inclusive same-place and same-life-day overlap. For the concrete risk of inheriting an incompatible definition of a free guest or valid venue, I checked `MeetupPlan.java:15`, `MeetupPlan.java:64` and `Household.java:11`. They enforce exact location, LEISURE or LUNCH and in-bounds packed keys. The saved meetup fixtures take the production loading path.
- `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1530` keeps station, row identity and readiness gates before admission. It keeps native cost, effects and elapsed-time application in place, and the award uses the same day and venue at completion. For the concrete risk of awarding after midnight when the life-day counter saturates, I checked `MainActivity.java:429`. It rolls the clock independently of the life-day counter, and the helper's finish-minute bound blocks the rollover before payment. For the completion-state and budget risk, I checked `MobileContacts.java:105`. It requires the same guest to be free at both endpoints, applies the completion-time budget, and leaves the last topic untouched.
- `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1500` shows the requested choice line for +3/+6 activities and line 1547 names the participant when an award succeeds. For the concrete risk of a wait or cancellation entering the transaction, I checked the end of the opening-wait handler at lines 1516–1528. It revalidates the wait and returns to the menu. `ActivityOpening.java:38` confirms that the label uses the native reward values.
- `ports/android/test/VenueAttendanceTest.java:21`, line 73 and line 100 cover inclusive meetup reservation, the generated hotel fixture, the later lower-key arrival, the lunch-to-commute boundary and eligibility beyond eight guests. The tests also exercise caller list ownership, exact +3/+6, completion-time cooldown, daily cap, full book and preserved Books memory. The Java host workflow compiles and invokes the new test at `.github/workflows/build-android.yml:61` and line 91.
- The saved logs show a red inclusive-overlap assertion at `/tmp/bore39-task1/red-behavior.log:3` and the baseline upstairs null award at `/tmp/bore39-task1-baseline-repro.log:42`. Focused and portable passes are recorded at `/tmp/bore39-task1/focused.log:3` and `/tmp/bore39-task1/portable.log:49`. I used the retained evidence and did not rerun the suite.

### Issues

#### Important

- `ports/android/test/VenueAttendanceTest.java:55` tests the WORK, SLEEP, HOME and other-location exclusions only against `VenueAttendance.admit`. `ports/android/test/MobileContactsTest.java:35` already exercises WORK and wrong-location completion through the award without admission. It leaves SLEEP and HOME untested on that path. Add one focused check that feeds each excluded start entry through the existing composed test method with a matching free completion entry and asserts a null award and unchanged contacts.

#### Minor

- `/tmp/bore39-task1/focused.log:1` and `/tmp/bore39-task1/portable.log:18` contain the disclosed local JDK 21 source/target module-path warning. The workflow specifies Temurin 17 at `.github/workflows/build-android.yml:53`.

### Assessment

**Task quality** Needs fixes.

The attendance implementation fits the existing activity transaction and keeps social awards with the existing authority. The requested award-path check for phase and location exclusions is the remaining Task 1 change.
