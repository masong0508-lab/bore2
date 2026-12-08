# Android resident planning — December 8, 2026

Version **0.37-resident-planning**, version code **37**. Base main: `08780eab`.
This continues the Android household AI work from version 0.36.

## Residents can reach goals through narrow passages

The previous movement rule required every single occupied step to preserve
access to the entire room. This prevented crossing a one-cell internal door:
temporarily standing in the opening would split the reachable floor. The
generated-home check found a second constraint: the internal opening commonly
contains the reserved home entry itself, which the old goal search excluded.

The ordinary safe-step policy remains first. When it cannot move anyone, a
bounded fallback can follow up to four real cardinal edges to a safe stopping
cell. It follows reciprocal wall edges and excludes the player, stairs,
furniture and other residents. A clear entry may occur between the endpoints
when the player is elsewhere; it is never a goal seed or committed landing.
The original full-room safety check validates each committed landing,
including the exit, stairs, all furnishings and approach to other residents.
If no safe landing exists, the resident waits.

This uses the existing atomic occupancy model: the logical position commits
to a validated destination and the view interpolates the move. It now follows
each individual path segment, including turns, at 320 milliseconds per edge.
Tap selection follows the visible segment. Starting player movement,
decoration, a view/population change or focus loss settles the resident to
the committed endpoint before another actor moves. A natural arrival alone
produces the arrival diagnostic and triggers the destination activity pose.

The actual generated-home fixture is seed 1234, home block **(490, 416)**.
Ben Moss is the Neat roommate. The real Clean action at 08:00 ends at 08:30,
changing his plan from sofa-area cleaning to the hobby desk without crossing
an hourly care boundary. Host validation finds the path
**191 → 173 (entry) → 174 → 175**, with the player at 170 and stairs at 171.
It uses default generated furniture, with no decoration override. All four
direction-order variants stall under ordinary movement and reach the desk
with the new transit policy.

The native test requires the installed APK to perform this actual UI action,
emit matching ordered start/arrival/goal events, and end beside the desk.
It independently checks the recorded path's geometry, unsafe intermediate
stops and safe endpoints, along with the expected cleaning cost and stable
player state during animation. Runtime evidence remains distinct from the
host fixture calculation.

## Meetups account for when a contact can actually talk

Previously, a valid public schedule and route could produce a same-day
appointment even after the contact's third daily interaction. Completing
that appointment required a conversation that the contact rules rejected.
The retained reproduction has affinity 24 and an offered 10:00 meeting, but
the attempted fourth conversation returns the existing cooldown/limit code.

`MobileContacts.nextConversationMinute` is a read-only query of the actual
conversation rules. It handles the 30-minute cooldown, three-interaction
daily limit, day rollover, future-dated records and a full unknown-contact
book. A contact at 100 affinity can still talk. Rewarded shared activities
consume the same interaction budget, and planning does not mutate it.

The meetup search checks the earliest reachable, conversation-eligible
arrival within its existing 30-minute window. It keeps quarter-hour start
times, actual public destinations, cached route costs and the full 60-minute
schedule check. If today's conversation limit is exhausted, it searches the
contact's real schedule tomorrow. Travel comparisons use long arithmetic;
impossible arrival/readiness candidates are rejected before scanning the
entire schedule window.

Existing plans recheck the current contact state. The UI shows a later chat
time or explains that no conversation remains in the window. **Until meetup**
can wait to the precise conversation opening at the actual venue, including
a cooldown ending after the arrival window has begun. The existing maximum
60-minute wait, confirmation recheck, player costs and reward rules remain.

The actual-world meetup fixture uses Juno Moss. An otherwise identical
uncapped contact offers **Saturday 10:15**; after three Saturday interactions
the offer becomes **Sunday 10:15** at the same public destination. The native
test checks both UI offers, confirmation, the saved six-field plan, cold
reload, cancellation, and cancellation persisting across another restart.

Review also found an overflow in the existing saved-start bound. A malformed
v1 value of `2147483595` could pass the old addition-based check. A direct
upper bound now rejects it, while valid v1 records retain their format and
range. The failing and corrected tests are retained in the meetup report.

## Reduced repeated navigation work

Residents already standing on a goal now return before a distance flood.
Goal refresh reuses the room's existing furnishing approach arrays. The
transit search uses bounded room-owned scratch and allocates owned waypoint
storage only for a successful multi-edge result. It adds no per-frame AI
loop; the existing callback still sleeps when everyone is settled or blocked.

The optional host benchmark deliberately forces 5,000 settled queries per
sample with four residents. The baseline median is about 177.5 ms; the final
candidate median is about 0.30 ms, with matching checksum `4462500`. This is
elapsed wall time on the host JVM, using five samples after a warmup, not
isolated thread CPU or observed gameplay query frequency. Real scheduling
already stops calling after a settled result. These numbers do not establish
phone FPS, frame pacing or battery improvements.

Raw [baseline](android-ai/2026-12-08/idle-baseline.log) and
[candidate](android-ai/2026-12-08/idle-candidate.log) samples and the
[navigation report](android-ai/2026-12-08/navigation-host-report.md) retain
the exact workload and source hashes.

## Verification and compatibility

The combined host suite passed, including:

- The expanded doorway/turn/entry/blocker/rollback and immutable-path tests.
- The original ordinary-navigation trace: 171 moves, 32,166 checks, checksum
  `94d26858ac9d5209`.
- 32 existing furnishing arrivals plus the partitioned-home kitchen arrival.
- Existing 1,200-step indoor movement, pose and generated building checks.
- The new contact-readiness/meetup/precise-wait tests and malformed-save case.
- Existing contact, dialogue, venue, household, backup and restore tests.
- 4,048,040 schedule-cache equivalence checks and native scene-boundary data
  consumed by the Java boundary checks.

Local Java 21 uses Java 17 source/target syntax because the runtime lacks
`javac` and `ct.sym`. Its module-path warning is retained in the
[combined log](android-ai/2026-12-08/host-mobile.log); exact Java 17 API
compatibility is a separate Temurin 17 CI gate.

Other retained evidence: [original doorway failure](android-ai/2026-12-08/transit-baseline-red.log),
[original impossible meetup](android-ai/2026-12-08/meetup-baseline-red.log),
[meetup implementation and fix report](android-ai/2026-12-08/meetup-host-report.md),
and [native fixture construction](android-ai/2026-12-08/native-fixture-report.md).

No new save keys are added. The 60-key portable backup, HomeCare v1,
contact records and six-field MeetupPlan v1 remain compatible. Normal audio
remains the 126-track bank, with the 127-track integration candidate built
separately. Android API24 minimum, API35 target, existing ABIs, and prior
renderer work remain in place.

### Runtime status

Task reviews and combined host checks are complete. Final integration review
and the exact published APK/API30/API24/API35 results are pending at this
checkpoint. This report will record the source commit, run and artifacts
after those checks complete.

### Remaining movement bounds

Transit is limited to four edges and always ends at a safe stopping cell.
The player standing in the opening, stairs, another resident or a longer
passage without a safe landing can still make the resident wait. Multi-floor
autonomy and simultaneous yielding are not part of this pass. Runtime checks
use Android emulators; physical-phone performance has not been measured.
