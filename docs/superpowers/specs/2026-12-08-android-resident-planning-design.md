# Android resident planning — December 8, 2026

## Intent and observed gaps

Continue the Android AI pass from verified main `08780eab` / version 0.36.
Roommates now share need decisions with their visible goals, but a generated
one-cell doorway still prevents travel: occupying either side of the opening
can temporarily divide the room, so the single-step safety check rejects it.
Meetup offers also ignore the contact's existing conversation cooldown and
three-interaction daily limit, although completion requires a conversation.

## Approach and scope

Use bounded doorway transit between safe stopping cells. Retain the existing
ordinary-step policy and whole-room safety invariant, then consider at most
four legal cardinal edges through cells that cannot be safe stopping points.
Only the safe landing becomes committed occupancy; the view follows every
waypoint at the existing speed. Existing movement cancellation settles to the
committed endpoint before another actor moves. This extends the current
atomic occupancy/visual interpolation model rather than adding simultaneous
agents, temporarily blocked exits, or a new navigation state machine.

Alternatives considered: relaxing all reachability checks would let an NPC
trap the player; a full reservation/yielding scheduler would require a larger
movement redesign. Multi-floor autonomy remains outside this bounded pass.

Meetup planning uses a pure query of the actual contact budget. Search for a
reachable, conversation-eligible arrival within the existing 30-minute
window, preserving the full 60-minute schedule validation. A used-up daily
budget moves the offer to tomorrow. Existing plans show when conversation is
available, so a later interaction cannot silently make the displayed plan
misleading. The plan does not reserve or grant any interaction or reward.

The approach is the implementer's choice under the user's standing request
to keep improving Android AI and push verified work to main.

## Binding constraints

- Preserve all 60 portable backup keys, HomeCare v1's ten fields and 128-character bound, contact serialization, and MeetupPlan v1's six fields.
- Preserve the normal 126-track bank, existing content and prior renderer fixes. The 127-track integration candidate remains separate.
- Keep Java 17, Android API24 minimum / API35 target, existing ABIs and dependencies.
- No additional per-frame decision loop. One indoor resident moves at a time.
- Every committed occupancy preserves player access to all clear floor cells, entry, stairs, furnishings and other residents.
- Every transit edge obeys real walls/floor and avoids the player, stairs, furniture and other residents. The entry may be an intermediate waypoint only when it is not the player or stairs; never seed a goal or commit a landing on entry. Limit a transit to four edges; keep waiting when no safe landing exists.
- Animation follows the actual cardinal waypoints at 320 ms per edge. Hit-testing follows the visible segment. Cancellation settles before player motion, decoration, population replacement or another resident movement.
- Contact readiness is read-only, shares conversation rules, permits conversations at 100 affinity, and includes interactions consumed by existing activity rewards.
- Preserve cooldown duration (30 minutes), daily interaction cap (3), conversation costs/gains, activity rewards and meetup completion rules.
- Native assertions use the installed APK and real UI. Emulator-only fixture seeding must refuse physical devices. Host measurements are not phone FPS.

## Interfaces and evidence

`IndoorCrowd.advanceTowardWithTransit(...)` has the same arguments as the
existing `advanceToward(...)`, which remains the ordinary-step implementation.
`Step` retains `index/from/to`; exposes bounded waypoint geometry for the view
and portable tests. The existing ordinary navigation trace stays intact.

`MobileContacts.nextConversationMinute(int key,int day,int minute)` returns
the first eligible minute at or after the request, or -1 for that day.
`MeetupPlan.find` gains a final `IntBinaryOperator nextConversation` argument;
the existing overload remains. `firstConversationMinute(int day,int minute,
IntBinaryOperator nextConversation)` reports readiness for an existing plan. The existing venue-only Wait option
can also target that readiness, retaining its maximum 60-minute wait.

Prove a baseline failure for each behavioral gap, safe successful crossing in
actual generated layouts, blocked/reserved/no-landing cases, interpolation
through turns, legacy navigation traces, cooldown/day rollover boundaries,
full schedule validation, and mutation-free offer searches. Native checks
must exercise a real goal change across a generated doorway and a real
same-day exhausted contact producing a tomorrow offer, alongside existing
household, life, music, save and Android compatibility checks.
