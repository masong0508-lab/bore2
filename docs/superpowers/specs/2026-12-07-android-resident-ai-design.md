# Android resident AI: coherent intentions and bounded decision cost

Base: freshly fetched `main`, `38e18acdfa139165798a6388702a8065aeb629b4`.
The user requests an Android-focused AI improvement, optimization and expansion
pass. The choices below are implementation decisions under that instruction.

## Findings and approach

`HomeCare` already simulates one roommate's food, energy and household chores
at game-clock hour boundaries. `MainActivity.indoorRole`, however, selects
visible furniture solely by time. The same hungry roommate can be sent to a
hobby desk while the actual simulation is choosing a meal. Neighborhood
schedules repeatedly search immutable terrain, and indoor path/safety checks
allocate fresh 324-cell arrays even when reusing the same room.

Keep and expand the existing offline simulation. A new full population engine
would broaden save and performance risk; additional dialogue alone would leave
these decision and navigation problems intact. The selected approach unifies
household intentions and removes redundant searches without changing the
neighborhood's established schedules, identities or destinations.

## Household decisions

Add a pure `HomeRoutine` chooser using phase, clock, trait, food, energy and
dirt. Critical food (25 or less) and energy (20 or less) override preferences.
Ordinary meal/rest thresholds remain 55/45, with Foodie meals at 65 and Lazy
rest at 60. Cleaning thresholds are 12 normally, 6 for Neat and 30 for Messy.
Never clean or rest at home while working, commuting or away. Sleep retains
its fixed recovery; lunch/leisure can retain self-funded meals.

Once needs are satisfied, stable personality-driven leisure intentions include
reading, a hobby, stretching, resting in the shared room and seeking company.
These are actual reachable indoor goals, with an appropriate pose only after
arrival. Seeking company cannot invent a phone call or grant relationship
rewards. Decorative animation cannot advance the clock or award money/skills.

Use the same chooser in hourly `HomeCare.advance` and the visible roommate
intention. Preserve the existing version-1 ten-field HomeCare save and its
128-character bound; derive plans from existing state. Keep completed meal,
rest and chore history distinct from the next intended task. Expose the next
intention and its reason in the existing Household/Home care panels and use it
when the player asks that roommate about their day.

## Bounded optimization

- Cache reachable neighborhood topology and current/prior schedule decisions
  inside the immutable `ResidentSchedule.Grid`. Scope keys to residence,
  identity, seed, day and the existing schedule boundaries. Cache commute
  results without changing exact travel timing. Replacing the Grid invalidates
  terrain-dependent data. Grid dimensions already have an explicit maximum.
- Reuse separate distance and parent arrays plus queue storage in each
  `IndoorCrowd`. A safety search must not overwrite an active goal-distance
  search. Preserve every existing occupancy, wall, station and exit check.
- Compute the selected shortest player route once, then allocate its returned
  path. Never expose scratch storage as a caller-owned route.

## Constraints

- Android Java changes only; preserve all prior console rendering fixes.
- Minimum API 24; Java 17 source compatibility; no new dependencies/services.
- Preserve all 60 portable-save keys and existing contact records.
- Preserve normal 126-track content and all gameplay resource/cooldown rules.
- No AI loop added to rendering frames; retain clock-driven simulation and
  sleeping indoor movement callbacks after arrival or obstruction.
- Publish verified changes directly to `main`, preserving unrelated work.

## Acceptance

Require old-behavior reproductions, trait/urgent-need tests, game-clock chunk
invariance, legacy saves, exact schedule/commute equivalence and unchanged
indoor navigation traces. Measure allocation and CPU cost of actual old/new
production methods with identical inputs, separating cold setup and warm use.
Desktop JVM numbers must not be described as Android FPS.

Add one finite API 30 emulator scenario using real saved household state and
normal UI time advancement; verify autonomous effects, player-resource
preservation, displayed intention and cold reload. Retain the normal Android
build, render/life, API24/4 KiB and API35/16 KiB checks. Physical-phone speed
and complete console population parity remain separate evidence requirements.
