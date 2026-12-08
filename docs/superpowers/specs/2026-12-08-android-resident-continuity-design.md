# Android 0.38: resident movement and conversation continuity

Baseline: `cf91a642d2cc8bc5047affd9aad85143ef747e00` (0.37), freshly restored from `origin/main`.

## Goal

Make residents behave consistently when the player interrupts them, and expose truthful conversation availability before entering a multi-screen interaction. The user authorized another Android AI improvement pass and direct, verified fast-forward publication to main.

## Confirmed problems

The production view commits an NPC's destination before animating the path. Its general stop operation drops that path during focus loss and player input. A generated seed-1234 home reproduces a visible jump from doorway cell 173 to endpoint 175. A host probe ran the actual view with a deterministic clock; this is not installed-APK evidence.

Shared cooking currently records a Cooking conversation even when the last actual conversation was Books. Greetings and day check-ins also erase the remembered interest. Contact actions offer conversation screens before checking the interaction budget, producing a late generic refusal.

## Movement contract

- Keep the existing logical endpoint reservation, ordinary movement policy, maximum four-edge transit, one moving NPC, path validation, and collision rules.
- Preserve the active step and elapsed active time through temporary focus/visibility loss and app backgrounding. No hidden animation callbacks or progress while suspended. Resume the same step without a visible discontinuity or duplicate arrival.
- Separate foreground activity from the Crowds preference. Turning Crowds off prevents new NPC steps; an already started step may finish when the view is active. Backgrounding suspends it and cancels player input, as today.
- A tap or service/exit/stair action received during a resident step occupies one pending action slot. The newest valid input replaces that slot. Resolve its route after the resident lands, using current player/plan/crowd state; TALK captures the resident identity from the visible hit cell. Do not precompute a stale route. The wait is bounded by the remainder of at most four 320 ms edges, excluding suspended time.
- Pending input counts as busy for external action/room mutation guards, but must not block the in-flight resident from finishing. Back/cancel, backgrounding, room replacement, decoration changes and detach clear pending input. Plan, furniture or population replacement may discard old movement because its geometry/identity no longer exists. An unchanged roster with changed intentions updates goals and lets its validated step land.
- Debug-only transit pause/resume and queued/dispatch evidence must identify the same resident and elapsed position. No release log overhead or test-only gameplay hooks.

## Conversation contract

- One read-only readiness decision must explain current channel/access, phone schedule, interaction budget and energy; reuse it before opening dialogue and retain commit-time checks.
- Preserve existing local eligibility, including valid conversations with present workers. Phone calls still require home, known affinity of at least 3, and a phase other than sleeping, work or commute. Unknown schedule must not invent a destination or future availability.
- Distinguish cooldown, daily limit, full book, unknown phone contact, absence/access and low energy. A cooldown timestamp describes only the budget, not a promised future schedule window. Do not scan every contact's future schedule.
- The contact detail dialog shows the selected channel and a reason, with an unavailable conversation action disabled. Meetup actions continue working with the existing 0.37 readiness planner.
- Remember the last successful interest topic (1 through 5) across shared meals, greetings (0) and day check-ins (6), using the existing optional topic field. Phrase the greeting as a remembered chat, not necessarily the immediately previous interaction. Load all valid old five-/six-field records, including legacy 0/6, without fabricated history.
- Shared cooking uses a dedicated interaction method preserving memory, with exactly the previous Cooking-topic affinity gain, count, cooldown, cap and all existing meal/resource effects. Refusals and cancelled screens mutate nothing. No new reward or save field.

## Compatibility and scope

Preserve all 60 backup keys, contact five-/six-field compatibility, six-field meetups, deterministic identities, generation 9, schedules, household intentions, renderer/audio work and normal 126-track content. The full-content 127-track candidate remains separate. Do not change routing policy to hide a view bug.

The hotel activity-floor attendance mismatch and roster replacement reseating are confirmed follow-ups. Neither belongs in this pass: each needs a separate physical attendance/admission design. No physical-phone FPS or native-runtime claim may be inferred from host tests.

## Evidence and release

Focused host tests run actual production view code under Android stubs for lifecycle/input timing and production pure classes for social rules. Installed APK tests exercise the generated home through normal UI, record real pause/resume/arrival and queued talk, then verify shared-meal memory and contact status with saved state/reload. Preserve existing native regression suites. Run the ordinary Android matrix, normal PS1 workflow and separate full-content candidate. Version: code 38, name `0.38-resident-continuity`. Publish only a reviewed tree; retain exact source/APK hashes and CI IDs in a new 0.38 report.
