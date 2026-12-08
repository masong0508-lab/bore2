## Task 2 result

Implemented the conversation-aware planner in `MobileContacts.java` and
`MeetupPlan.java`, with portable regression coverage in
`ports/android/test/MeetupAvailabilityTest.java`. No commits or pushes.

### Baseline failure

Before production edits, compiled the original workflow's portable Java source
set with `MeetupBaselineProbe.java`. The probe used real `MobileContacts` and
three favorite-topic conversations at 510, 540, and 570 on day 0 to build
24 affinity. A resident schedule returned public park leisure throughout
both days, and travel cost was zero. The original seven-argument planner
searched from day 0 at minute 600. Calling `converse` at its offered time
exited with this failure:

```
offer day=0 start=600 affinity=24 converse=-1
Exception in thread "main" java.lang.AssertionError: Expected a completable offer tomorrow; offer day=0 start=600 affinity=24 converse=-1
    at com.bore2.game.MeetupBaselineProbe.main(MeetupBaselineProbe.java:20)
```

Probe and captured output are in `/tmp/bore-task2-baseline`. The permanent test
uses the readiness-aware overload and checks a corresponding day 1 offer.

### API and behavior

- `MobileContacts.nextConversationMinute(key, day, minute)` returns the first
  in-person conversation minute on that day or `-1` when none exists. It uses
  the date/input validity and budget logic used by `converse`. Activity rewards
  retain their separate affinity cap while sharing the interaction budget.
- `MeetupPlan.find(..., travel, nextConversation)` accepts an
  `IntBinaryOperator` mapping candidate day and earliest reachable minute to
  earliest eligible minute. The overload with no callback assumes unrestricted
  readiness. Route cost is cached per destination and compared in long
  arithmetic. Quarter-hour windows, actual public destinations, and contiguous
  60-minute schedule checks remain in use.
- `plan.firstConversationMinute(nowDay, minute, nextConversation)` checks
  current readiness on the plan's day, including upcoming plans, and returns
  `-1` for passed or unavailable windows. Callback answers earlier than the
  request or later than the end of the arrival window are rejected.
- `plan.waitMinutesAt(location, nowDay, minute, nextConversation)` computes
  the exact wait to eligibility at the plan venue, with a 60-minute bound.
  The existing overload assumes unrestricted readiness.
- Planner and readiness queries leave the contact history unchanged. The
  contact and meetup formats, conversation result codes and rewards, and
  completion window are preserved.

### Verification

Compiled the portable workflow's Java sources and `MeetupAvailabilityTest`
with `java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all`.
Compiler exited 0 with the environment's system-modules-path warning.
All 10 focused executables exited 0:

- `MobileContactsTest`
- `MeetupPlanTest`
- `MeetupAvailabilityTest`
- `ResidentDialogueTest`
- `VenueRulesTest`
- `HouseholdTest`
- `RoommateScheduleTest`
- `HomeRoutineViewTest`
- `LifeBackupTest`
- `LifeRestoreTest`

`git diff --check` passed. MainActivity and workflow integration belong to
root, along with native UI verification.

### Malformed v1 appointment start

A v1 record with quarter-hour start `2147483595` passed the old load check.
Adding the 60-minute total overflowed a Java `int` to `-2147483641`, while
adding the 30-minute arrival interval still fit. Added a test using that
record. Before changing the loader, compile exited 0 and
`MeetupAvailabilityTest` exited 1 with:

```
java.lang.AssertionError: v1 start must remain within the day even when adding its duration would overflow
    at com.bore2.game.MeetupAvailabilityTest.check(MeetupAvailabilityTest.java:14)
    at com.bore2.game.MeetupAvailabilityTest.dailyBudgetAndOldSave(MeetupAvailabilityTest.java:122)
    at com.bore2.game.MeetupAvailabilityTest.main(MeetupAvailabilityTest.java:138)
```

The loader now enforces `t>=1440-ARRIVAL-DURATION` as a rejection condition.
After the change, the focused Java 17 compile exited 0 with the same system
modules path warning, and both `MeetupPlanTest` and
`MeetupAvailabilityTest` exited 0. The latter also verifies a valid legacy v1
record round-trips exactly. Scoped `git diff --check` passed.
