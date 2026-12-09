# Android 0.42 — reuse resident maps between household care and street updates

## Authority and baseline

Continue the user's Android resident-AI improvement work from freshly fetched main
`9786fba94363f83f208318045e0ed64de75c496e`. AGENTS.md requires verified changes
to reach main by fast-forward. The 0.41 source and all fifteen jobs completed;
its downloaded release evidence is being audited separately. This pass does not
repeat the reviewed arrival-meal implementation.

## Reproduced problem

The Activity retains one radius-ten resident map. A time advance can request the
leased home's map; the following street refresh requests the player's distant
map and discards the household map and its lazy resident plans. The next action
repeats that work. The actual Activity methods, using generated native map bytes,
perform seven map loads for an initial street refresh and 15 + 15 + 30 minute
waits. A two-slot experiment needs two, with the same household outcomes.

## Contract

- Retain at most two resident grids, owned by the existing Activity UI thread.
  A hit uses the current coverage check and promotes the matching grid. A new
  successful load evicts the least recently used grid.
- Preserve radius ten, center clamping, native tile contents, all schedule
  calculations, resident identities, actor order, and household effects.
- Invalidate both slots when seed or generation changes and explicitly during
  native-world reset. A failed grid load returns unavailable and does not cache
  an invalid grid or destroy usable maps for the same world.
- Keep the existing household and full-life save schemas, player costs, music,
  dependencies, timers, and rendering resolution unchanged. Version code 42,
  name `0.42-resident-map-reuse`; minimum API 24 and target/compile API 35.
- This measures fewer map rebuilds and retained planning work. It makes no
  handset frame-rate or battery claim.

## Execution and verification

1. Preserve the completed 0.41 release audit independently of application edits.
2. Promote a regression that executes extracted production Activity methods,
   with real generated native windows. Observe the old implementation failing
   the bounded map-load assertion. Include populated street output and exact
   household state, nearby coverage, eviction, edges, and world reset controls.
3. Make the two-slot change in MainActivity; run the regression and the existing
   actual-action household, schedule, and portable Android host gates.
4. Perform one independent review of the complete change. Fix material findings
   with reproductions. Publish the reviewed application to main by fast-forward.
5. Require the exact-source normal Android and separate full-content candidate
   native gameplay/compatibility gates. Download and audit the resulting APKs;
   record their immutable source and signing identity before delivery.

## Review focus

Cache reuse must not leak another world or generation, lose native-world reset
invalidation, return insufficient edge coverage, mix roommate identity and home,
replay care effects, or change street ordering. Two cached grids mean bounded
additional memory, including their lazy plans; avoid an unbounded map cache.

## Decisions

- Continue under the user's standing implementation and main-publication
  authorization. The tradeoff is reversible scope rework if preferences change.
- Use two slots for the measured household/street pair. A third unrelated area
  can still evict a map; this intentionally bounds retained planning memory.
- Keep downloaded 0.41 evidence pinned to its application commit while 0.42 is
  developed. Successful earlier artifacts cannot certify the new application.

## Progress

- Recovery: current source and successful normal/full-content workflows found.
- Baseline: actual 0.41 household Activity regression passed in this workspace.
- Investigation: alternating distant household/street access reproduced.
- Regression: observed native-map-load assertion fail against baseline (7 versus 2), then all 61 checks pass after implementation. Populated actors, literal care values, edges, eviction, world resets, and failed loads are covered.
- Implementation: two bounded Activity grids, seed/generation/reset invalidation, version 42, and a normal/candidate CI host gate added.
- Full portable Android host gate: passed, including native world/geometry, all portable Java suites, actual Activity/View integration, generated fixtures, package and compatibility evidence tests. Initial missing checkout asset was restored; both logs are retained.
- Independent review: approved with no Critical, Important, Minor or declined findings. Reviewer independently reproduced RED/GREEN and checked UI-thread ownership, all caller margins, plan-cache identity and bounded memory.
- 0.41 audit: completed and committed separately in 03780e3; both APKs, all fifteen jobs, complete native saves and API 24/35 evidence passed.
- Native 0.42 verification and delivery: pending publication and exact-source CI.
