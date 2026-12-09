# Android resident query and player pause implementation plan

> **For agentic workers:** Use superpowers:executing-plans for production changes and the final independent review. Investigation, test preparation and release collection are delegated in parallel with explicit file ownership.

**Goal:** Reduce irrelevant resident queries and preserve player walks across dialog/visibility interruptions.

**Architecture:** Tighten the existing snapshot scan using the scheduler's proven reach bound. Add a separate player segment pause clock in InteriorView, reusing existing availability and cancellation paths. Keep public interfaces and save formats unchanged.

**Tech stack:** Java 17, Android Views, native C-generated world fixtures, Python host/emulator drivers, existing GitHub workflows.

**Spec:** `docs/superpowers/specs/2026-12-09-android-resident-query-and-player-pause.md`.

## Global constraints

- Version 43 / `0.43-resident-focus`; no new dependencies or save fields.
- Preserve 126-track normal and separate 127-track candidate banks.
- Preserve 145 ms player segments, NPC continuity, world coverage checks and existing cancellation policy.
- Root owns production files, shared workflow/version edits and publication; test contributors do not edit those paths.
- Fast-forward verified work to main. Runtime claims remain pinned to the actual application commit.

## Review focus

- A relocated roommate's original identity may lie outside the pruned region; its effective residence still governs the separate lookup.
- World-edge clipping and invalid query radii must retain existing behavior.
- A zero-length request may arrive while a dialog still has focus; execute exactly once after dismissal.
- Multiple availability conditions and stale callbacks must neither restart hidden motion nor duplicate actions.
- Background cancellation, room replacement and NPC/player interaction must not resurrect a suspended route.

## Task 1: resident query bound

**Files:** `ResidentSchedule.java`; `ports/android/test/ResidentSnapshotTest.java`; `ports/android/test/run_resident_snapshot.py`.

**Interface:** Preserve both existing `Grid.snapshot(...)` overloads and `streetActors(...)`; the runner optionally accepts `BORE_SNAPSHOT_REVISION` for baseline replay.

- [x] Add operation-bound tests with actual temporary-source instrumentation and literal roster checks. Run on the starting source: expected failure `expected 25 got 49`.
- [x] Replace only the snapshot loop's row bounds. Keep exclusions, roommate lookup and entry filters unchanged.
- [x] Run `python3 -B ports/android/test/run_resident_snapshot.py`: expected PASS for venue/street counts, radii, exclusions and edges. Run existing frozen-baseline differential and actual-Activity map tests: expected identical outputs.

## Task 2: player walk suspension

**Files:** `InteriorView.java`; `ports/android/test/PlayerContinuityViewTest.java`; `ports/android/test/run_player_continuity.py`; new installed player-continuity driver and parser tests.

**Interface:** Keep `InteriorView`'s listener/action API. Add only private player timing/scheduling helpers. The installed driver writes its own fixture/results rather than changing prior continuity evidence schemas.

- [x] Add the generated-home regression. At cell 170, begin HOBBY, suspend after 37 ms, then advance 10 seconds: expected baseline failure for hidden callbacks/action or changed drawn position.
- [x] Capture player segment elapsed time on availability loss, remove callbacks, and draw from the paused clock. Restore the start time and one callback on resume; guard stale ticks. Keep empty routes deferred while unavailable, and clear pause state on completion/cancellation.
- [x] Run `python3 -B ports/android/test/run_player_continuity.py` and existing `run_indoor_continuity.py`: expected PASS for lifecycle, exact position, once-only completion, zero-length requests, cancellation and NPC continuity.
- [x] Add emulator-only Music-dialog proof, complete-save assertions and negative evidence-parser tests. Fixture-only execution must explicitly report that native execution is pending.

## Task 3: reviewed release

**Files:** Android workflow/build version/README; `docs/android-ai/2026-12-09-043/`; `docs/ANDROID_AI_2026-12-09_043.md`.

- [x] Wire new host and installed gates into the existing shared Android workflow; regenerate the portable gate from that workflow.
- [x] Run the complete portable gate and preserve raw logs plus exact source hashes. Include all new test inputs in the manifest committed with the application.
- [ ] Obtain a fresh independent whole-branch review, resolve material findings with reproducing tests, then commit and publish reviewed source to main.
- [ ] Require all normal/default/full-content jobs to pass. Audit eight Android artifacts, both package identities, old and new installed results, and all compatibility traces against the application SHA.
- [ ] Publish the final evidence and deliver both exact verified APKs. Include export/restore instructions if the signing identity changes.

## Progress and decisions

- Investigation complete: source restored from current main, 0.42 APK bytes recovered and hash-verified.
- Snapshot candidate: explicit parity across 851,240 snapshots and 322,040 street arrays; host timing is supplementary, not an FPS claim.
- Player defect reproduced with actual View and generated home: focus/visibility loss leaves 53 callbacks and executes HOBBY while hidden.
- Stair lead closed without a demonstrated defect; no stairs change is planned.
- User authorization already covers continued implementation, verification and main publication; no additional approval gate is introduced.
