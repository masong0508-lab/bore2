# Android 0.41 — household meals at actual arrivals

## Intent and authority

Continue the user's authorized Android resident-AI improvement and optimization work from freshly fetched `main` at `7d0d9d2a4f9a1aef8474b872e854cec5c8b81c12`. The 0.40 release identified a reproducible simulation gap: Neat roommate Dale Dale reaches lunch between hourly samples and never eats there. This pass makes the care simulation respond to that real opportunity while retaining the existing needs, priority and save contracts. The user has repeatedly authorized continued implementation and fast-forward publication; this design records controller choices under that standing scope.

The existing six focused household/routine/residence suites pass at the baseline. Independent reconnaissance reproduced the defect with the production C world and Java schedule. The current Activity refuses to invoke care for an action that stays within one hour, and HomeCare itself samples only the hours. Both must change.

## Approaches and chosen scope

1. Add only lunch arrivals. This fixes Dale but leaves equally valid personal meals delayed after leisure and home arrivals.
2. **Chosen: add personal meal opportunities at actual settled arrivals**, using existing priorities, while preserving the hourly cadence for everything else. This expands autonomous behavior without adding timestamps or changing chore/rest balance. The interval implementation avoids a minute scan for production schedules.
3. Run every household task at arrivals. This would grant extra rest and cleaning, alter comfort and the next hourly choice, and deserves a separate balance pass. It is outside this implementation.

The controller chooses option 2. A genuinely separate later hourly tick may still choose another meal under the existing food thresholds. This pass prevents replay of an event; it does not introduce a minimum time between meals or a daily meal cap.

## Behavior contract

- Process integer game minutes in `(start,end]`, chronologically, retaining the existing maximum of 10,080 elapsed minutes per care call. A call ending exactly at an arrival processes it; a later call starting there does not. Merely loading a save or opening a panel cannot replay an earlier arrival or retroactively correct an old missed meal.
- At exact hour boundaries, retain the current order: add three dirt at each three-hour boundary; debit roommate food and energy using the phase at that minute; choose and apply one existing HomeRoutine effect. An hour that also changes phase receives this single hourly decision. Sleep/rest/cleaning behavior and their amounts stay unchanged.
- At a non-hour transition **from COMMUTE to settled HOME, LUNCH or LEISURE**, choose HomeRoutine using current needs and trait. Apply only MEAL when selected: food +40 clamped to 100, one bounded meal count, last task Had a meal. Ordinary home appetite must not override critical exhaustion; critical hunger keeps its existing priority. Healthy arrivals do nothing.
- HOME qualifies only at the rented home, through the existing effective-roommate-residence schedule. A missing location or HOME at another address maps to AWAY. A commute waypoint on the rented block remains COMMUTE and earns no home task. Settled-to-settled changes, repeated conservative interval boundaries, and arbitrary action starts are not commute arrivals.
- Arrival care never changes player money, groceries, needs, skills, contacts, rent or rewards. Normal player action costs, passive decay and rent still occur through their existing paths. Viewing/cancelling care and household panels remains read-only.
- The ten-field HomeCare save and full 60-key life backup schema are unchanged. Identity, residence replacement, corrupt saves, count caps, midnight and week rollover retain their contracts. The output must be invariant under every partition of a valid elapsed span, including save/load at the split.

## Architecture and interfaces

Keep `HomeCare.Schedule` a functional interface with `int phase(int weekday,int minute)`. Add default `int stableUntil(int weekday,int minute,int phase)` returning a one-minute exclusive bound. Providers certify that the supplied phase remains the same until that bound. Invalid, nonadvancing or past-day hints fall back to one minute. The point-only path remains an exact reference for the new event behavior; schedule callbacks are pure reads, so tests must not assume they are invoked only at hourly ticks.

HomeCare visits stable-interval boundaries and hour boundaries together, carries the prior phase for arrival detection, and mutates only at the specified events. Existing overloads remain. Add read-only `boolean wantsMeal(int trait)`, derived from the existing HomeRoutine choice for LUNCH with current needs, to avoid duplicating appetite thresholds. A span without an hour and without possible appetite can skip schedule queries.

Add `HomeCareSchedule implements HomeCare.Schedule`, constructed with `(ResidentSchedule.Grid grid,int seed,int member,int rentedHome)`. It maps `locatedAt` through the effective residence and uses the same grid's `stableUntil`; it is local to one advance and has no global/persistent cache. It may retain the last entry queried solely to reuse it for the matching interval hint. Invalid/mismatched queries must be conservative. The underlying schedule destinations, path timing and caches are unchanged.

Add `HomeCareSchedule.mayArrive(int minute,int elapsed)` as a conservative pure clock guard. It uses `NeighborhoodMotion.boundary/nextBoundary`, `MINUTES_PER_BLOCK` and the same `2*REACH` commute horizon used by `Grid.locatedAt`. It reports whether the span could include a non-hour commute ending, without obtaining a grid. It must never prune a real off-hour arrival; false positives are acceptable. Cover rollover and future base boundaries by deriving candidates from the shared boundary helpers, not copying a separate table. Invalid/nonpositive spans cannot cause effects.

MainActivity keeps the no-home/no-roommate shortcuts. A household care call is needed for an hour crossing, or for a roommate with possible appetite and a possible off-hour arrival. Obtain the home grid only after that gate, then pass HomeCareSchedule. This avoids switching the Activity's single cached native grid on every harmless short walk while the player is far from home. Preserve the original action clock, player decay, rent and save order.

The implementation language/toolchain stays Java 17, C and Python 3; no dependency, network service, timer or additional save field is introduced. Bump Android to version code **41**, name **0.41-household-arrivals**, minimum API **24**, target/compile API **35**. Normal music remains **126** tracks with **74** archive tracks; the separate candidate remains **127** tracks.

## Verification and installed fixture

Use seed 1234, generation 9, native two-storey home `(491,424)`/27787755, entry 282, roommate Dale Dale `(491,422)`/27656683, Neat trait 10. The existing C candidate generator emits this valid household. Wednesday work is FARM `(488,424)`, lunch is DOZE MOTEL `(494,424)` at `[12:36,13:00)`. At 12:18 Dale is physically on the rented block but still commuting. Home arrival is 21:12. Reproduce these values rather than substituting synthetic native data.

The historical failure starts at 11:59 with care suffix `30,100,26,0,0,0` and ends at 13:00 with `33,84,10,0,0,0`. Correct output is `33,84,50,0,1,2`. Compare all 62 split/reload positions, all traits and representative weekly schedules against a straightforward minute-event oracle. Pin exact hourly controls and arbitrary provider interruptions, not just the optimized implementation's own expectations.

Installed core sequence: Wednesday 12:06, care suffix `33,92,10,0,0,0`, player outside the real rental. Compare Wait 60 with Wait 15 + 15 + 30, including a cold reload at 12:36. At 12:21 care is unchanged. At 12:36 it is `33,92,50,0,1,2`; food 50 remains below the ordinary appetite threshold so a replay is observable. At 13:06 it is `33,84,42,0,1,2`. Player energy/food/fun/social finish at `99,98,70,70` from `100,100,70,70`, with funds 317 and stock 5 unchanged. Compare all typed save keys after identical navigation normalization.

Open the actual Household and Home care panels at 12:36 to show Dale's lunch block, one meal and Had a meal; confirm reading/cancelling does not change state. Preserve legacy Ben household controls. Add a satisfied/dirty Dale commute-through-home and lunch control with no meal or remote cleaning. A home-arrival control verifies a personal meal at 21:12 and no off-hour cleaning/rest; exact care values are generated and independently asserted by host tests. Existing urgent food/rest and positive cleaning controls retain their hourly results.

The native driver must use the real installed APK and UI; verify source cleanliness and complete hashes, source sidecar, qemu/API, and installed-versus-packaged APK identity before device writes. Fixtures are generated from current C/Java. Fixture-only mode never claims native execution. Preserve complete typed saves, actual UI text/screenshots, results and failure logs. Compare the independent minute oracle/production interval workload, record lookup counts and any CPU/allocation tradeoff without claiming handset FPS.

Release requires local relevant/full portable gates, independent reviews, exact JDK17 CI, installed API30 gameplay including the new care sequence, API24/4KiB and API35/16KiB compatibility, all normal Android/PS1 and separate candidate jobs, downloaded APK/source/bank/alignment audit, and final evidence on main without changing tested application inputs. Physical ARM, phone FPS and battery remain outside emulator evidence.

## Delegated implementation choices

The builder chooses local cursor organization, test helper names and how to share existing fixture/UI helpers, while preserving the interfaces and behavior above. Avoid restructuring unrelated rendering, conversations, routes or native content. The controller owns final publication, evidence and APK delivery; independent implementers/reviewers own the production changes.
