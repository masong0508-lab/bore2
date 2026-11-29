# Port continuation implementation plan

**Spec:** `docs/superpowers/specs/2026-11-29-port-continuation-design.md`

**Goal:** Continue all ports from current main, prioritize Android playability
and startup reliability, and push verified changes directly to main.

## Global constraints

- Base: `61f07242729de4c63eaa87aef06678c889dab193`; publish only a fast-forward
  with an expected-head lease. Preserve concurrent work if the head changes.
- Existing save keys, world generations, all content, soundtrack IDs, the
  126/default and 127/full-content separation, and staged imports are preserved.
- PS1 static headroom stays at or above 8192 bytes.
- No assertion of complete Android parity or physical-device verification.
- Independent tasks own disjoint implementation files; root owns integration
  workflows, README/version changes, final review and artifact delivery.

## Task 1 — Require new Android audio evidence

Files: `ports/android/test/emulator_music.py`, `emulator_log.py`,
`test_emulator_log.py` (or a focused new host regression if necessary).

- Reproduce retained-log false passes for Play and rotation before changing
  the matcher or its call sites.
- Use the latest settled rendered-frame watermark immediately before Play,
  and the latest watermark after confirmed rotation, including quiet rows.
- Require newer positive played/peak progress; do not compare playback heads
  across AudioTrack flushes. Keep health checks against the entire capture.
- Assert the app's PID still matches while backgrounded, before force-stop.
- Cover stale rows, zero-valued watermark rows, fresh progress and flush reset.
- Run affected host suites; root will run the full device job.

## Task 2 — Fit and correct native Build Mode hints

Files: `src/main.c`, `src/ui.c`, a focused host hint regression under `test/`,
and `test/dc_build_ui_smoke.sh` if necessary for floor selection evidence.

- Reproduce row overflow using actual shipped fonts and actual hint rendering.
- Correct Dreamcast room heading and the X tool glyph; use compact controller
  wording, distribute room actions across rows and retain every action.
- Describe B corner cancellation and START completion accurately when a room
  corner is active. If carry state is touched, use its actual cancel/store
  semantics without changing controller behavior.
- All rows must fit the 304-pixel safe width in all three font looks for PS1
  and Dreamcast. Do not replace production behavior with test-only copies.
- Run real renderer/width and existing controller tests. Root integrates CI
  and inspects native screenshots on the exact published source.

## Task 3 — Recover silent Android EGL surface failures

Files: `WorldView3D.java`, `RenderFailure.java`, `RenderFailureTest.java`,
`emulator_gl_failure.py` under the existing Android source/test directories.

- Establish a meaningful failing host case for no frame of the current surface
  generation; cover old frames, pause/hide/destruction, resume and completion.
- Add a conservative 12-second first-frame deadline scoped to a valid, visible,
  resumed surface. Only a current actual `onDrawFrame` completes the token.
- Use existing single fallback and pending window-draw completion behavior;
  do not install a process-wide exception handler or change save state.
- Add debug-only `surface` failure via EGLWindowSurfaceFactory returning
  EGL_NO_SURFACE and extend real fallback/save/retry emulator assertions.
- Keep slow mesh production independent from first-frame readiness. Run host
  rendering/failure checks; root will run native APK/emulator integration.

## Task 4 — Make Android schedule waiting playable

Files: `MainActivity.java`, `LifeRules.java`, `LifePacingTest.java`,
`MeetupPlan.java`/test only if the existing plan does not expose needed time,
and `emulator_life.py`.

- Add 15/30/60-minute waits and, at the correct venue, a future meetup start
  within 60 minutes. Show elapsed time and costs before committing.
- Waiting gives no action rewards. Charge one food per crossed 30-minute clock
  boundary and one energy per crossed 60-minute boundary, clamped at zero.
- Advance the existing clock, passive needs, household and rent exactly once;
  preserve normal movement guards, cancel behavior, location and save format.
- Verify split-wait invariance, midnight, next-day appointment bounds and
  committed state across actual APK relaunch; retain existing gameplay smoke.

## Task 5 — Review, integrate and deliver

- Integrate new meaningful host checks into existing workflows, bump Android
  to 0.22 and document behavior and remaining parity limits.
- Review combined diff and preservation constraints; resolve material findings.
- Run host gates, then push to main with an expected-head lease.
- Inspect exact-head default and full-content builds plus affected native QA;
  fix any concrete failures and advance main again as needed.
- Package successful all-port builds and Android APK with source/hash evidence.

## Status

Tasks 1–4 are implemented. Host life, rendering-failure, audio-evidence and
native hint checks pass. Independent review found and verified fixes for
first-frame deadline ordering, complete wait-cost previews and idle Walk cancel
behavior. Exact-head platform CI and updated artifact delivery remain pending;
this status does not imply device validation.
