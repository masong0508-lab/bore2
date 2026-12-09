# Android 0.40 — resident agendas

## Intent and authority

Continue the user's request to improve, optimize and expand the Android port's resident AI. Residents already have real destinations, travel time and household intentions, but their day-plan follow-up usually says they have no definite plan. Contact actions report only the present obstruction to a phone call. Meetup search repeatedly samples each minute of overlapping windows despite the deterministic schedule.

The controller selected this bounded pass under the standing continuation instruction. The user did not personally choose its interfaces or wording. Routine design and implementation decisions proceed without another approval question. `AGENTS.md` authorizes verified fast-forward integration to `main` and separate normal 126-track and candidate 127-track verification.

Baseline: freshly cloned `origin/main` at `e50b63dc5eb7abd5b909b7fd1f351edd8a7cf879`, Android 0.39. Its 41 portable Java mains and native boundary fixture pass locally. The documentation-only baseline PS1 run also passed. Existing remote branches remain available; this pass starts from the already integrated 0.39 source.

## Approaches considered

1. Change destination scoring to introduce daily outing variety. This expands simulation, but changes established schedules, current appointments and many native fixtures. It needs its own behavioral design.
2. Make a separate predictive schedule for dialogue and contact menus. This is small initially, but duplicates the scheduler and risks describing places or times the resident never reaches.
3. **Selected by the controller:** derive read-only agendas and availability directly from the existing scheduler, and reuse certified stable intervals for meetup search. This provides actionable planning, richer grounded dialogue and a measurable optimization while preserving current resident routines and saves.

## User-visible behavior

- Contact actions show the resident's actual current routine and the next settled routine, including a clock time and named place when available. A commuter's next item is the actual arrival, not an intermediate street block.
- For known non-roommate contacts, show the earliest schedule-and-contact-budget opportunity to call today or tomorrow. The text explicitly says calls require being at home with enough energy. It does not enable a currently unavailable call or perform a wait. Unknown schedules yield no fabricated forecast.
- Asking **How is your day? → What are you doing after this?** gives the actual next settled routine. The existing closing reply is recomputed after the conversation's 30-minute time advance, so a crossed lunch, commute, day or week boundary is reflected. Current need-driven household intentions retain precedence over a future routine prediction.
- Looking at a plan, reopening a contact or cancelling a dialog changes no saved game state, clock, contact budget or schedule.
- A ready meetup must correspond to an actually available contact at the venue before it changes floor selection, crowd priority or station role. A stale saved appointment may remain visible as a plan but cannot relocate a worker's role.
- For a valid ready appointment at a supported venue, **Contacts → Talk here** while outside routes the player to the existing Meet station before opening the conversation. It must not consume a conversation while missing the station needed for appointment completion. Ordinary non-appointment local conversations preserve their current policy.

## Schedule and interval contract

The existing `whereAt` and `locatedAt` results remain the authority. No destination scores, opening hours, phase boundaries, commute speeds or population limits change.

Add a read-only schedule adapter capturing an immutable terrain grid, seed, stable resident identity, effective residence, current absolute life day and current weekday. Queries are bounded to that day and the next, with minute range `[0,1440)` and valid absolute days through 1,000,000. Week rollover uses the captured weekday/day mapping. An invalid or unavailable query returns no fabricated schedule or forecast.

Each certified interval is half-open `[from, until)`. For a settled entry the exclusive end is the next scheduler decision boundary or 1440. For a commute it is the earlier of that boundary and the next 6-minute waypoint boundary. The boundary list remains owned by `NeighborhoodMotion`; do not duplicate it in a second predictor. The certification is only for entries obtained from the captured production grid.

Agenda queries skip commute waypoints and merge consecutive equal settled phase/location states. A change in phase at the same location is a real change: for example a cafe worker becomes a lunch guest at noon without changing block. Return the next settled change within today/tomorrow, with its actual arrival minute. If the current entry is already commuting, return the next settled arrival even when its location equals the current street block. The returned entries and points are immutable. No global cache or per-frame prediction work is needed.

Phone availability intersects HOME/LUNCH/LEISURE intervals with the phone-eligible `MobileContacts.conversationBudget(..., true).minute()`; an unknown or below-3-affinity contact cannot receive a speculative call time from the in-person budget helper. It uses the same inclusive start and exclusive end as the schedule, honors cooldowns, three interactions per day, full books and invalid dates, and does not mutate the contact ledger. It predicts a possible start time only; existing call start/30-minute completion rules remain unchanged. It does not promise the player's future position or energy.

## Meetup optimization

Keep `MeetupPlan.Schedule` a functional interface. Add a conservative default stability method returning the next minute, so all existing arbitrary lambda schedules retain minute-by-minute semantics. The production adapter supplies the certified end. Search keeps the existing 15-minute candidate starts, today-before-tomorrow order, travel and budget checks, route cache and inclusive verification of `start + ARRIVAL + DURATION` (60 minutes after start).

Only skip time inside a certified interval. Clamp a malformed end to a forward in-day bound to avoid loops; do not infer intervals for arbitrary schedules. A one-minute absence anywhere in a generic schedule, including the final required minute, must still reject the candidate. Offered appointment fields must be exactly equal to the old search across deterministic differential cases.

## Integration constraints

- Java 17, minimum Android API 24, target/compile API 35; no added dependency.
- Keep save/backup schemas and all costs, durations, gains, caps and schedules unchanged.
- All changes are Android-only apart from evidence documentation and existing Android CI wiring.
- Keep normal 126-track soundtrack and separate 127-track candidate. No soundtrack content changes.
- No new timer, network service, model API or continuous simulation of unseen residents.
- Keep current four-person indoor rendering, motion paths and eight-person local menu limits.
- Version code 40, version name `0.40-resident-agendas`.
- The dedicated fresh checkout and feature branch provide isolation; no second worktree is needed.

## Verification

Host verification must prove interval coverage equals `locatedAt` at every minute over multiple seeds, all weekdays, terrain edges/obstacles, moved roommates and null schedules. Test same-block phase changes, commute arrivals, tonight/tomorrow and Sunday/Monday transitions, invalid inputs and daily-limit/cooldown boundaries. Compare optimized and generic meetup results on identical inputs, including a one-minute interruption and the inclusive final minute. Preserve the existing frozen schedule/crowd differential gates.

Use generated seed 1234/generation 9 fixtures rather than invented UI identities. Wes Brook (`28377585`) lunches at hotel `(498,432)` on weekday 2 from 12:12 to 13:00, then arrives at work at diner `(499,433)` at 13:12. A call beginning 12:40 ends at 13:10 and must still report the 13:12 arrival. Milo West (`28443128`) is at cafe `(505,434)` on Monday with WORK→LUNCH at 12:00 and LUNCH→WORK at 13:00 in the same block. Existing generated planning and venue fixtures remain regression controls.

The installed debug APK must demonstrate: a busy contact's accurate next phone time; a real call crossing into a commute with a grounded post-call plan; read-only viewing/cancellation plus cold save reload; and outside ready-appointment entry through the real Meet station with exactly one conversation and one meetup completion. Use source/APK hash checks and clean-input manifests before emulator state writes, as in the existing venue/continuity drivers. Extend the manifest when new source inputs are added. Fixture-only results explicitly do not claim native execution.

Measure the optimization by equal-output schedule lookup counts, and optionally warmed host timing/allocation. Report what the measurement includes; do not claim handset FPS or battery gains from a model-only host probe.

Run the existing host, production-view and native gameplay/compatibility gates, plus the new focused scenarios. Publish the reviewed source as a fast-forward, inspect CI's completed results, download and audit the normal APK, and commit the final evidence without changing tested application inputs. All final claimed checks must refer to the published application commit and artifact. Physical ARM performance remains unmeasured unless actually tested.

## Deferred work

Daily variation in destination choice and the separately observed household lunch-hour sampling issue are future passes. Do not combine them with the agenda contract. The current pass expands the resident's planning information and makes existing planning more efficient; it does not claim new simulation of autonomous unseen social relationships.
