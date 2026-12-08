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

The installed APK passed the actual UI scenario. Its observed approach was
**172 → 173 (entry) → 174 → 175**, followed by arrival at hobby approach cell
**176**, service 2. This is a different valid approach from the host replay,
so the host path is not presented as a runtime observation. The native test
independently checked the recorded path's real walls, cardinal edges,
unsafe intermediate stops and safe endpoints. Ordered debug events record
the transit start, arrival at 175, and hobby goal at 176.

The actual Clean action moved time from 08:00 to 08:30, player energy from
100 to 94 and dirt from 6 to 0. The player remained at cell 170. Animation
changed no player resources, contacts or rewards; the subsequent onPause
checkpoint added only the derived weekend flag. The
[runtime path log](android-ai/2026-12-08/planning-navigation-logcat.txt),
[geometry inspection](android-ai/2026-12-08/planning-path-inspection.json)
and [raw state results](android-ai/2026-12-08/planning-results.json)
retain these observations.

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
The main life-status summary also displays the later chat time or an
unavailable window, so the player need not open the detailed plan to see it.

The actual-world meetup fixture uses Juno Moss. An otherwise identical
uncapped contact offers **Saturday 10:15**; after three Saturday interactions
the offer becomes **Sunday 10:15** at the same public destination. The native
test checks both UI offers, confirmation, the saved six-field plan, cold
reload, cancellation, and cancellation persisting across another restart.
All of those checks passed in the installed APK. The actual offers were at
the pond and picnic grove in block **(492, 415)**, with a **10:15–10:45**
arrival window. Confirmation changed only the saved meetup; cancellation
returned the complete saved state to the pre-confirmation state. See the
[today control](android-ai/2026-12-08/planning-offer-today.txt),
[tomorrow offer](android-ai/2026-12-08/planning-offer-tomorrow.txt),
[reloaded plan](android-ai/2026-12-08/planning-reloaded-plan.txt) and
[reloaded cancellation](android-ai/2026-12-08/planning-reloaded-cancellation.txt).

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

Independent task and final source reviews are complete. The final review
found that Python optimization could remove the fixture scripts' assertion
guards. Both scripts now reject optimized execution at startup and use an
unconditional emulator check before rotation, app clearing or save seeding.
The predecessor also delays its runtime marker until after that check, so
refusal skips device diagnostics. All 22 focused refusal cases passed, and
both ordinary host fixtures retained their generated controls. The
[fix report](android-ai/2026-12-08/final-fix-report.md),
[replayable guard checks](android-ai/2026-12-08/check-fixture-guards.py) and
[published-source replay log](android-ai/2026-12-08/fixture-guards.log)
retain the scope and evidence. The scoped follow-up review found both final
review findings addressed, with no new breakage.

No new save keys are added. The 60-key portable backup, HomeCare v1,
contact records and six-field MeetupPlan v1 remain compatible. Normal audio
remains the 126-track bank, with the 127-track integration candidate built
separately. Android API24 minimum, API35 target, existing ABIs, and prior
renderer work remain in place.

### Runtime status

The reviewed source was published to main as
[`bd210a2029a739e557e4f17b8aeaca921f99d5a9`](https://github.com/masong0508-lab/bore2/commit/bd210a2029a739e557e4f17b8aeaca921f99d5a9).
Its tree `6d61b2bab2f835e334179972a9b5420d68bee406` exactly matches the reviewed
local source. The expected-parent update was a fast-forward from `08780eab`.

Normal Android [run 48064996676](https://github.com/masong0508-lab/bore2/actions/runs/48064996676)
completed successfully on attempt 1, with all four jobs green. The bootstrap
built the APK with Temurin 17 and
passed the new and existing host tests, three-ABI/16-KiB alignment checks,
and actual rendering of all 126 soundtrack tracks.

| Gate | Observed result |
|---|---|
| APK assembly and Java 17 regressions | PASS, job `147472596156` |
| API 24 / 4 KiB pages | PASS, job `147474095516`; actual native world and audio lifecycle |
| API 35 / 16 KiB pages | PASS, job `147474095529`; actual native world and audio lifecycle |
| API 30 gameplay/render sequence | PASS, job `147474095629`; installed-APK planning, existing AI, save/life/music/render recovery |

The API 30 log includes the actual planning PASS and all four existing
household cases: Neat cleaning, urgent food, urgent rest and working away.
It also records real document-picker export/restore and cold relaunch,
activity/calendar/life controls, 126-track AudioTrack/lifecycle checks and
all four shader/link/EGL/surface failure recovery cases. These observed
results are retained in the [focused runtime log](android-ai/2026-12-08/render-focused.log).

The downloaded native evidence records `native_runtime_executed=true`,
`fixture_validated=true`, `passed=true` and API 30. Its installed APK hash
matches the downloaded candidate. All **50** recorded planning-source hashes
and **22** existing-AI source hashes match both the published git objects and
the unchanged production checkout; `tested_sources_modified=false`.
See [native identity](android-ai/2026-12-08/native-identity.json) and the
[original planning fixture](android-ai/2026-12-08/planning-fixture.json).
Complete screenshots, UI dumps and runtime logs are in
[render artifact 16170393265](https://github.com/masong0508-lab/bore2/actions/runs/48064996676/artifacts/16170393265).
Its downloaded archive hash matches the Actions digest
`4e141df4a55dd568eea1a29995f360a59781d0602ec1029997e7cad012a97c06`.

Both compatibility devices are x86_64 emulators. API 24 measured its
4,096-byte pages through `AT_PAGESZ`; API 35 measured 16,384-byte pages with
`getconf PAGE_SIZE`. Both confirmed advancing AudioTrack output, background
pause and foreground resume. Focused [API 24](android-ai/2026-12-08/api24-focused.log)
and [API 35](android-ai/2026-12-08/api35-focused.log) logs and the concise
[API 24](android-ai/2026-12-08/api24-summary.json) and
[API 35](android-ai/2026-12-08/api35-summary.json) result records are retained.

The downloaded normal APK's packaged source manifest matches `bd210a2`.
Its measured SHA-256 matches the packaged manifest:
`dbc069f652f461596304a6259ef07e2a78975689400498120eb482d071d5b31b`.
Candidate artifact: [`16168997303`](https://github.com/masong0508-lab/bore2/actions/runs/48064996676/artifacts/16168997303),
containing `BORE2-Android.apk` and source, soundtrack and alignment metadata.
The archive's measured SHA-256 matches the Actions digest:
`7c735e60d9be3d299cdfcaf434b6bd48e2a43dbc4c3836849d926e747bebffb8`.

The normal PS1 [build 48064996629](https://github.com/masong0508-lab/bore2/actions/runs/48064996629)
also passed on this source. The separate 127-track integration candidate
[run 48064996602](https://github.com/masong0508-lab/bore2/actions/runs/48064996602)
also passed all nine jobs: native bank preparation, DS disc, Dreamcast disc,
PS1 runtime/disc, and all four Android jobs. Its 127-track artifacts remain
separate from this normal 126-track APK.

The final evidence update changes only documentation and retained evidence.
The APK and all runtime conclusions refer to the exact source commit above.
The [implementation decisions](android-ai/2026-12-08/implementation-decisions.md)
record the choices and their practical limits, and the
[CI result index](android-ai/2026-12-08/ci-results.json) records exact jobs and artifacts.

### Remaining movement bounds

Transit is limited to four edges and always ends at a safe stopping cell.
The player standing in the opening, stairs, another resident or a longer
passage without a safe landing can still make the resident wait. Multi-floor
autonomy and simultaneous yielding are not part of this pass. Runtime checks
use Android emulators; physical-phone performance has not been measured.
