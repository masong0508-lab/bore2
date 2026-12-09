# Android 0.39 venue continuity

## Intent and authority

Continue the user's authorized Android AI improvements from freshly fetched main `19a3b65ed8a95de7b937cd2068354136b7ea817b`. This pass resolves the two reproduced issues deferred by 0.38: activity companions excluded by hotel floor filtering, and continuing residents reseated when a venue population changes. The implementation choices below are the controller's decisions within that continuation request. Repository instructions authorize verified fast-forward publication to main.

## Evidence

The baseline production-view regression and all 39 portable Java mains pass. The local compiler is OpenJDK 21 in Java 17 source/target mode; exact Java 17 API compilation remains a CI gate.

The real seed-1234, generation-9 hotel at (498,432), lot 15, has four floors. Its meal/first meeting stations are on floor 0 and Activity is on floor 1. Wednesday Tasting table runs from minute 732 to 777. Wes Brook (28377585) is a lunch visitor throughout, but `finishActivity` supplies two empty activity-floor lists to the contact award. Bea West (28312047) arrives after the start and must not receive the award. At minute 780 both visitors are commuting even while their raw location remains the hotel block.

At the real cafe (497,418), lot 21, Monday Seat advances 486 to 546 in the same room. Existing residents 27394544 and 27460081 start on cells 267 and 249; reconstructing the crowd moves them to 266 and 265. A generated home probe also shows a same-seed addition discarding Ben's paused 191→173→174→175 transit and pending TALK.

## Approaches and selected policy

Changing permanent floor schedules would move lunch guests away from meals and alter ordinary proximity. Keeping floor-scoped activity rewards would retain the reproduced exclusion. A completed activity already advances simulated time atomically, so use an explicit venue-wide session admission policy: free guests on that venue at both endpoints may join that session. Floor-scoped conversations and ordinary resident goals remain intact.

Rebuilding positions or always selecting the first four request IDs makes order changes disruptive. Retain eligible admitted residents and their cells, then admit newcomers into vacancies. Preserve the existing deliberate meetup priority through an explicit optional priority ID; this may replace a nonmoving incumbent only when the priority resident can safely be seated. This exception is preferable to evicting residents on every ordinary array permutation.

## Activity attendance

Separate raw radius-zero venue schedule snapshots from the floor-filtered local presentation list. The successful activity commit obtains admission candidates from the full venue snapshot, without the eight-person local or four-person render cap. Admission includes only LEISURE/LUNCH entries at the exact venue. Workers, sleepers, commuters, other blocks, late arrivals and departures cannot earn shared credit. The existing `MobileContacts.awardActivity` continues to select at most one lowest-key eligible attendee at the completion time, subject to its cooldown, daily cap, book capacity and affinity cap.

Reserve a planned contact when their meetup is at the same venue/day and its inclusive arrival interval overlaps the activity interval. Filtering happens on successful commit only. Browsing, cancellation, opening waits and refused joins never admit or reward anyone. A session does not create lasting floor/proximity access, a persistent attendee record or a fabricated conversation topic. Explain in the social activity choices that free guests in the venue may join, and name the shared participant on successful credit.

## Stable crowd reconciliation

Retain the existing initial placement and route policy. Reconcile the same room/seed in place: discard departures, retain incumbents in prior admitted order and exact cells, and try new candidates with the existing safety check. Ignore invalid/duplicate IDs and retain the limit of four. A permutation, a changed preference or a new role cannot reseat a continuing incumbent.

An eligible READY meetup contact on the current floor receives explicit priority. With a full room, try last-admitted nonmoving incumbents as bounded replacement candidates; commit a replacement only after safe placement succeeds. Roll back failed attempts exactly. Ordinary candidates never displace eligible incumbents. Do not evict the active mover to satisfy priority.

If a moving resident survives, preserve their full path, elapsed active time, paused state and endpoint, remapping only the dense index. Exclude every live path waypoint from newcomer placement without turning these transient exclusions into logical blockers. Retry postponed admission at the existing landing callback, using the latest snapshot; do not add a polling timer. If the moving identity departs, cancel its transit and dependent queued input without fabricating arrival. Preserve pending input for a surviving transit, except TALK to a departed/evicted target. Store painted ID/cell pairs so stale pixels cannot acquire a replacement resident's identity. True room/seed/decoration/detach resets retain their existing invalidation behavior.

Only debug builds emit a bounded population snapshot when the roster is initially built or reconciled: `resident roster people=ID:CELL,ID:CELL`. Emit `resident roster people=` for an empty roster. This is observation, not a gameplay hook. Existing motion events remain unchanged.

## Global constraints

- Java 17; minSdk 24; target/compile SDK 35; no new dependency.
- Maximum four visible indoor residents; one moving NPC; at most four cardinal edges per transit; 320 ms per edge.
- Preserve player, entrance, stair, station and all-clear-floor reachability, with a reachable neighbor for every resident.
- Preserve native activity readiness, cost, duration, need/skill effects, existing contact budgets, remembered interests, save/backup formats, household rules and ordinary floor-scoped conversation access.
- Preserve normal 126-track packaging and the separate 127-track candidate; no unrelated console, rendering, world-generation or soundtrack change.
- Build version code 39, version name `0.39-venue-continuity`.
- Emulator evidence must identify the exact installed APK, packaged source commit and clean tracked inputs. Fixture generation alone is not a native pass.

## Verification and limits

Host regressions cover admission/refusal boundaries, overlapping meetup reservations, overflow presentation lists, stable cells, failed priority admission, transit index changes, painted identity and queued input. Retain 0.38's generated doorway tests and frozen ordinary movement trace. Native API 30 exercises the real upstairs paid hotel session, cancellation, late-arrival and commute-endpoint refusal, reload, and cafe Seat roster refresh with real UI input and marker-scoped population logs/screenshots. Existing API 24/4 KiB and API 35/16 KiB compatibility gates remain.

The activity policy models a time-skipped shared session; it does not animate guests walking between floors or assert continuous per-minute co-presence. This pass makes no physical-phone FPS or battery claim. Main publication follows review and host verification; release claims and the downloadable APK follow terminal native CI verification.
