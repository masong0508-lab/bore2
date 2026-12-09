# Task 1 · Explicit activity admission

**Status** DONE. Commit `2ba3e394d1eb35dc1c2499404d603ab774f3f116` on `improve/android39-venue-continuity`, based on `6f6c3a376e31edd26b5ef6ba6cad5f157301fed4`. The commit contains only the workflow gate, `MainActivity.java`, `VenueAttendance.java` and `VenueAttendanceTest.java`.

## Implementation

- `MainActivity.venueEntries()` uses the existing selected-lot and social/work-lot guards and the real radius-zero schedule. It passes the same lease exclusion and household override into `Grid.snapshot`. `localEntries()` reads from this source and keeps its READY meetup priority, current-floor and phase rules, and eight-entry cap. Ordinary local menus, indoor presentation and contact access still call `localEntries()`.
- `VenueAttendance.admit` returns a fresh ordered list. It validates the venue key, supported life day, and endpoints on the same clock day. It admits only exact-venue `LEISURE` and `LUNCH` entries. It skips the planned contact when their same-place, same-day inclusive arrival window intersects the activity interval. Every other candidate remains eligible regardless of roster or render capacity.
- `finishActivity` checks the normal venue station, native row and readiness before capturing the start venue, life day, minute and meetup. It admits from the start snapshot, applies the original native costs/effects and time advance, then calls the existing award with the raw completion snapshot if the life day is the same and an admitted candidate exists. The anticipated finish minute also rules out a clock rollover when the life-day counter is saturated. The existing award selects one candidate, checks endpoint availability and completion-time relationship budgets, and retains the contact memory and save format.
- Social choices show `Free guests in this venue may join.` The paid hotel fixture's successful completion suffix is ` · Wes Brook joined · +3 relationship`. Browsing and backing out never call admission. Confirming an opening wait advances the ordinary wait and returns to the choices. A refused transaction returns before admission, payment or contact writes.

## Test-driven development

1. Added `VenueAttendanceTest.java` before changing production. Compiling it directly against the baseline classes failed with `cannot find symbol` for `VenueAttendance`. The full output is `/tmp/bore39-task1/red-missing.log`.
2. Verified a behavioral red with a scratch-only adapter over the existing `MeetupPlan.available` policy, which checks phase and venue and has no session reservation. The compiled test exited 1 with `AssertionError: reserve Wes alone when the meetup overlaps 720–750`. This is the activity-finish/meetup-start equality case. The adapter was only compiled in `/tmp`; the test uses the real helper and award in the commit. The exact failure is in `/tmp/bore39-task1/red-behavior.log`.
3. Independently reran the baseline generated-world probe from `/tmp/bore39-attendance`. For seed 1234/generation 9 hotel (498,432), key 28312050, its real plan put MEAL/MEET on floor 0 and ACTIVITY on floor 1. The probe reproduced empty upstairs lists and a null award at Wednesday 732→777. The radius-zero schedule contained Wes Brook (28377585) at the start and Wes plus lower-key Bea West (28312047) at completion. The old award given raw start and end returned Wes +3. The 735→780 control returned null while both guests were on the same raw block in COMMUTE. This was the host probe that transcribes the old floor filter, with full output in `/tmp/bore39-task1-baseline-repro.log`.
4. The checked-in test uses the native fixture's radius-six passability/lot crop and `ResidentSchedule.Grid` to regenerate the real hotel snapshots during every portable run. At Wednesday 732→777 it verifies Wes +3, Bea +0, exact saved contact `28377585,43,2,1,777,5` and the next conversation at 807. At Wednesday 735→780 it verifies a null award and untouched contacts. The Tuesday community activity at 735→770 verifies Wes +6. Focused cases cover invalid venue/day/time, inclusive overlap at either endpoint, interval containment in both directions, partial overlap in both directions, disjoint and wrong-venue/day controls, phase and location exclusions, ninth-guest eligibility, input-list ownership, 759-versus-760 cooldown expiry, the daily cap and full contact-book refusal. Meetup tests load through the production saved-plan parser.

## Verification and self-review

- Focused PASS for `VenueAttendanceTest`, `MobileContactsTest`, `MeetupPlanTest`, `MeetupAvailabilityTest`, and `LifePacingTest`. Log at `/tmp/bore39-task1/focused.log`.
- Complete updated portable gate PASS. The native `scene_boundary` test covered generations 8 and 9. All 40 Java test mains ran from the updated workflow block, including `VenueAttendanceTest` and `NeighborhoodWindowTest` consuming the generated boundary data. Script and output at `/tmp/bore39-task1/portable.sh` and `/tmp/bore39-task1/portable.log`.
- The local Java 21 compiler module ran in Java 17 source/target mode and emitted the known `[options] system modules path not set in conjunction with -source 17` warning. The repository workflow uses Temurin 17.
- Self-reviewed the committed diff, including unchanged call-site floor behavior, start/end clock and venue arguments, readiness before mutation, and immutable meetup capture. `git diff --cached --check` passed before commit and `git show --check` passed after commit. Paid Android UI, normal transaction effects and cold reload on the exact installed APK are pending Task 3's native gate. No publish was performed.

## Review round 1

Commit `0658218dbe34546b160380b26a6d700493b3245b` changes only `VenueAttendanceTest.java`. It passes each WORK, SLEEP, HOME, and other-venue LEISURE start independently through the composed admission and real reward path. The same guest finishes as LEISURE at the hotel in every case and has an eligible saved contact budget. Each case requires a null award and exact preservation of the original saved contact, including its Books memory.

Focused verification used the production classes from the passed portable gate and rebuilt only the changed test. The controller commit between these runs changed evidence files.

```sh
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -cp /tmp/bore39-task1/portable-mobile -d /tmp/bore39-task1/review-1 ports/android/test/VenueAttendanceTest.java
java -cp /tmp/bore39-task1/review-1:/tmp/bore39-task1/portable-mobile com.bore2.game.VenueAttendanceTest
```

```text
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Venue attendance: uncapped admission, meetup reservation and shared activity rewards PASS
```

The focused test exited 0. Full output is in `/tmp/bore39-task1/review-1.log`. `git diff --check` and `git show --check` passed.
