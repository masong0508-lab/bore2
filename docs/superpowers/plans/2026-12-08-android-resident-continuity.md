# Android 0.38 resident continuity implementation plan

> Execution: subagent-driven-development, independent file ownership, root integration/publication.

Spec: `docs/superpowers/specs/2026-12-08-android-resident-continuity-design.md`.
Base: `cf91a642d2cc8bc5047affd9aad85143ef747e00`.
Repository: `/workspace/scratch/4b6401816633/bore2`.

## Global Constraints

Preserve logical endpoint reservation, four-edge maximum, one moving NPC, all route/collision checks and the ordinary movement trace. Preserve all 60 backup keys, five-/six-field contacts, six-field meetups, existing rewards, generation 9, deterministic schedules, renderer/audio work and default 126-track content. The 127-track candidate remains separate. No new persisted fields. No physical-phone performance claims from host/emulator evidence. Workers do not commit, push, edit another task's files or spawn agents; root records reviewed commits and publishes. Use OpenJDK compiler module with source/target 17 locally when javac is absent; CI must test Java 17. Avoid new dependencies.

## Task 1: Preserve interrupted indoor movement

Ownership: `InteriorView.java`; new production-view regression test/stubs/runner under `ports/android/test/` with unique continuity names. Do not edit MainActivity, workflow or other production classes. Read the spec's Movement contract and Global Constraints. Recon/baseline files: `/workspace/scratch/4b6401816633/android38-indoor-recon.md` and `android38-indoor-baseline/`.

1. Reproduce focus/tap failure with the existing production-view stub probe before the fix. Keep actual view logic in the permanent test; do not copy its state machine.
2. Separate temporary suspension from clearing the step. Preserve elapsed active time across duplicate focus/visibility callbacks and repeated pauses. `setMotionEnabled(boolean)` remains the preference; add `setActive(boolean)` for foreground availability. A disabled preference stops new steps but permits an existing step to land in an active visible/focused view. Default active state should be explicit and compatible with construction before onResume.
3. Implement one pending action descriptor, not a precomputed path. Defer floor/station/exit/stair/TALK actions during movement. Resolve after landing exactly once. Latest accepted input wins. A resident tap captures visible identity. Busy includes pending input, while resident animation eligibility ignores pending and excludes an active player path. Cancel/background/room/decor/detach clear input. Existing per-edge player validation remains.
4. Same-roster intention changes preserve the validated transit. Replacements clear obsolete movement and callbacks. No allocations per frame beyond existing draw behavior.
5. Add debug-only logs for multi-edge `transit paused`, `transit resumed`, `transit queued` and `transit dispatch`, with resident ID, elapsed milliseconds and visible cell as appropriate. Retain existing start/arrived/goal logs. Tell Task 3 the exact grammar promptly.
6. Test production view focus and visibility pause/repeat/resume, background active flag, no paused progress/callback loops, exact one arrival, newest queued target, cancel, room replacement/decor/detach, moving resident hit, disabled preference, and changed goals. Use real generated layout for the doorway regression. Retain planner tests/trace unchanged.

Root integration contract: change MainActivity lifecycle/showMode/toggleCrowds to call setActive(resumed && inInterior) separately from setMotionEnabled(crowdMotion); onPause sets inactive before cancel, onResume restores active after preference. Include suggested exact sites in your report; do not edit MainActivity.

Report `task-1-report.md` beside brief: status, changed files, exact commands/results, red baseline, log/API contract and concerns. Return only compact status and report path.

## Task 2: Truthful contact readiness and remembered interests

Ownership: `MobileContacts.java`, `ResidentDialogue.java`, `MainActivity.java` social/contact/cooking methods only; focused pure helper such as `ContactReadiness.java` if useful; associated portable Java tests. Do not edit MainActivity lifecycle/rendering, InteriorView, Python fixtures, workflow or version. Read spec Conversation contract and Global Constraints. Recon: `/workspace/scratch/4b6401816633/android38-social-recon.md`.

1. Add a typed read-only contact-budget result distinguishing ready, cooldown, daily cap/invalid prior clock, unknown phone, full book/invalid input. Keep `nextConversationMinute` and actual converse using the same budget logic and existing negative return compatibility. Avoid mutating unknown contacts during status lookup.
2. Combine budget with real current channel/access, phone phase and energy in a testable readiness decision. Reuse MainActivity's actual schedule/residence override and local access rules. Keep local WORK eligibility, phone null-schedule behavior and meetup rules unchanged. Refuse before topic UI when unavailable and recheck before committing. Current schedule/location may be shown but do not invent a future free time.
3. Replace contact action list with a clear detail message and disabled unavailable Call now/Talk here positive action; keep an `Arrange a meetup` action and Back. Status reads and cancelling must leave saves untouched. Existing native scripts select Arrange a meetup by text and must still work.
4. Successful conversations only store interest topics 1..5; greet/check-in preserves memory. Shared cooking gets a dedicated memory-preserving method with exactly prior Cooking-topic/reaction=-1 gains and budget semantics. Change the MainActivity shared-meal call only, retaining other meal effects. Greeting says a remembered prior chat, not necessarily last interaction. Legacy 0/6 fields still load.
5. Meaningful tests: previous Books topic -> shared meal -> cold load stays Books; greeting/day check-ins and refusals don't erase it; favorite Cooking and nonfavorite meal gains preserved; cooldown/cap/book full/future/unknown phone cases; typed reasons and no save mutation; phase/channel/access/energy boundaries; all existing meetup tests pass. Expose concrete UI text and fixture targets to Task 3 promptly.

Report `task-2-report.md` beside brief: status, changed files, exact commands/results, red baseline, integration contracts and concerns. Return compact status and report path.

## Task 3: Installed APK regression and release integration

Ownership for worker: new `ports/android/test/emulator_ai_continuity.py` and only necessary new fixture Java/C files; no existing production/workflow changes. Root owns lifecycle integration, version, workflow and report. Read full spec and Global Constraints. Existing `emulator_ai.py`/`emulator_ai_planning.py` provide generated household and doorway fixtures and emulator helpers.

1. Reuse generated fixtures, normal UI and debug logs; seed only debug emulator preferences with unconditional qemu guard. Refuse optimized Python. `--fixture-only` must work without adb and clearly mark native_runtime_executed false. Hash the production/test sources and exact source commit, and record installed APK SHA256.
2. Native continuity case: use seed-1234 generated doorway and real Clean home action. Capture Home care button coordinates before triggering transit; observe logs with bounded low-latency polling or stream. Open/dismiss an actual dialog during multi-edge transit. Verify ordered start/pause/resume/arrival of same path, frozen elapsed/visible cell and exactly one arrival, no gameplay clock/reward changes beyond real Clean. Record captures and raw trace.
3. Queue case: tap the actual moving resident's visible cell during transit, using known cutaway geometry. Verify queued target ID, dispatch after arrival, actual correct resident conversation through UI, and cancellation with no reward/clock change (player cell may change). No gameplay hooks or artificial animation slowdowns. Coordinate exact logs with Task 1.
4. Social case: use real shared cooking with generated roommate and remembered non-Cooking interest. Verify original meal costs/time/food/skill/affinity and memory after cold reload. Contact detail verifies readiness/disabled action for representative cooldown/cap/phase cases and ready channel. Normal cancellation does not change saves. Coordinate status text/API with Task 2. Prefer bounded deterministic states over exhaustive UI permutations.
5. Save JSON/results, readable UI text, screenshots, logs and failure diagnostics with continuity prefix. Timeouts must fail clearly, never silently skip native assertions. Compile/check Python and run fixture-only locally. Root adds script to API30 render QA; API24/35 retain existing startup/compatibility checks.

Root after tasks: apply lifecycle calls; set code38/name0.38-resident-continuity; register Java/view tests and new native script in normal workflow; run combined portable gates, generated fixtures and targeted existing tests; task reviews and strongest whole-branch review; commit and fast-forward main with expected parent. Inspect exact-head Android/PS1/127 candidate CI and evidence; download normal APK; publish report `docs/ANDROID_AI_2026-12-08_038.md` and evidence `docs/android-ai/2026-12-08-038/`. Final docs-only commit must not change tested production tree.

Report `task-3-report.md` beside brief: status, files, commands/results, native cases pending CI, exact log/UI dependencies and concerns. Return compact status and report path.
