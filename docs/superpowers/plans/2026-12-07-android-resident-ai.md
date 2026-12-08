# Android Resident AI Implementation Plan

> **For agentic workers:** Use the existing delegated implementation and independent review workflow. Steps use checkbox syntax for tracking.

**Goal:** Make Android roommate choices respond coherently to needs and personality while reducing resident decision and navigation allocation.

**Architecture:** Share one pure household intention chooser between the hourly simulation and visible indoor goals. Keep neighborhood decisions behavior-equivalent while caching immutable topology and schedules; reuse indoor search scratch arrays. Integrate status and verification through the existing Android application and workflow.

**Tech Stack:** Java 17, existing Android API24–35 application, standalone JDK regressions and existing emulator CI.

**Spec:** `docs/superpowers/specs/2026-12-07-android-resident-ai-design.md`.

## Global Constraints

- Preserve all 60 portable-save keys, ten-field HomeCare v1 data and 128-character bound.
- Preserve normal 126-track content, player resources, contact cooldowns and prior renderer fixes.
- No new dependencies, services or per-frame decision loop.
- Native validation comes from the actual Android APK; host measurements are not phone FPS.

## Review Focus

- Hungry and exhausted together: urgent needs win over personality/leisure.
- Home identity changes or missing terrain: no cache leaks or previous roommate's needs.
- Long waits and midnight/week rollover: chunking produces the same persisted state.
- Crowded/narrow decorated rooms: exits, stairs, stations and people remain reachable.
- Reused search buffers and changed goals: no caller observes mutable scratch or stale decisions.

### Task 1: Shared household intentions and safe indoor optimization

**Files:** New `HomeRoutine.java` and `HomeRoutineTest.java`; modify `HomeCare.java`, `IndoorCrowd.java` and their relevant tests under `ports/android`.

**Interfaces:** `HomeRoutine.choose(int phase,int minute,int trait,int food,int energy,int dirt)` returns an intention constant. `HomeCare` exposes a trait-aware overload of `advance` while retaining the old signature; current intention is derived from its saved needs. Keep existing `IndoorCrowd` call signatures.

- [x] Reproduce the clock-only/need mismatch and add urgent needs, personality thresholds, away/sleep restrictions, legacy save and chunking cases.
- [x] Implement the pure chooser and use it for actual hourly household actions without new save fields.
- [x] Reuse separate search buffers and allocate only the selected player route; verify exact navigation trace equivalence and all existing safety checks.
- [x] Run household/navigation regressions and produce bounded production-method allocation measurements.

### Task 2: Neighborhood schedule cache

**Files:** `ResidentSchedule.java`; new or extended schedule equivalence/benchmark tests.

**Interfaces:** Preserve all existing `Grid` methods and immutable `Entry` fields. Cache only private implementation data, with explicit residence/identity/seed/day/boundary keys.

- [x] Preserve the old production implementation as a test oracle and compare complete days, boundaries, barriers, moved roommates, changed identities and camera snapshots.
- [x] Cache bounded reachable topology, two active schedule segments and exact commute results.
- [x] Run schedule, motion, roommate and meetup tests; compare real production cold/warm CPU and allocated bytes against the same baseline inputs.

### Task 3: Application integration and exact-build evidence

**Files:** `MainActivity.java`, `InteriorView.java`, `ResidentDialogue.java`, app version, Android README/workflow, targeted emulator AI test and final evidence report.

- [x] Map one household intention to a reachable station/standing goal and its separate arrival pose; retain public venue behavior.
- [x] Display the current intention/reason and use it in the roommate's day dialogue; distinguish last completed work from next intention.
- [x] Add one native household fixture checking real UI clock advance, need/cleanliness changes, player resources, visible plan and reload.
- [x] Integrate new pure Java regressions into the normal workflow and run the relevant host suite locally with Java 17 source/target syntax; the installed compiler lacks `ct.sym`, so exact Java 17 API validation uses the workflow's Temurin 17 JDK.
- [x] Independently review changed code, fix concrete findings, then publish to main and verify normal Android build/API30/API24/API35 results.
- [x] Record source, benchmark conditions, exact results, APK artifact and remaining limitations. Published code `7781fb49`; normal Android run `47975513399` passed all four jobs on attempt 1. See `docs/ANDROID_AI_2026-12-07.md` and its retained source/CI records.
