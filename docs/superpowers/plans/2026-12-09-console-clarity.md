# Console Clarity Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make existing console interfaces easier to read and operate, and reduce repeated population work when opening People.

**Architecture:** Keep the shared PS1/Dreamcast directory and DS live controls in their current engines. Snapshot immutable modal data on open, bound text to distinct columns, and give DS modals exclusive ownership of input. Add production-source host regressions and native emulator replays.

**Tech Stack:** C, Python, shell; PSn00bSDK, KallistiOS, libnds; existing GitHub Actions and console emulator runners.

**Spec:** `docs/superpowers/specs/2026-12-09-console-clarity-design.md`

## Global Constraints

- Preserve save formats, generation, activity IDs, assets and the normal 126-track bank. The 127-track candidate remains a separate build and artifact.
- Preserve the stock PS1 2 MiB configuration and its 16,384-byte minimum heap/stack headroom.
- Keep every existing directory/menu action and existing camera, skating, minigame and build controls outside the affected modal states.
- Do not change Android application inputs or report physical-console FPS from host/emulator checks.
- Tasks 1 and 2 own disjoint product files. The coordinator owns workflow integration, public docs, commits and publication.

## Review Focus

- A loaded smaller or empty population must not reuse an invalid household/member selection.
- A modal opening or closing during a touch/button chord must not leak that input to live camera controls.
- Six members and long generated text must stay readable in every PS1/DC font look without overlapping columns or the footer.
- Returning from a modal must restore normal camera controls without stale drag state or swallowing the first deliberate action.
- Console test instrumentation must stay out of release code and preserve the PS1 memory guard.

---

### Task 1: Shared People directory

**Files:** Modify `src/main.c`, `src/pop.c`, `src/pop.h`; create `test/people_directory_test.c`, `test/people_directory_test.sh`, a focused population-total regression, and `test/native_people_smoke.sh` with its narrowly scoped native fixture/verifier.

**Interfaces:** Add `void pop_counts_where(int counts[5])`; keep `int pop_count_where(int where)`. Cache `dir_n` in `dir_open()`. Preserve `dir_open`, `dir_update`, `dir_draw` callers and `sub_back`. Use `DIR_ROWS` equal to 13.

- [x] Write and run failing production-source regressions for selection clamping, zero households, list/detail Circle and Start, 13-row page movement, and render-after-exit routing.
- [x] Add real-font glyph-bound checks for the list, six member rows, longest generated labels, address and taxi footer in all three looks and both console mappings.
- [x] Implement disjoint measured text columns, remove repeated surnames from member rows, and preserve taxi behavior.
- [x] Implement one-pass population totals and open-time household count. Compare all five totals with the prior API over generated populations, time/day cases and dead members; count schedule evaluations rather than infer an FPS gain.
- [x] Run `bash test/people_directory_test.sh` and `bash test/build_ui_hints_test.sh`; expected: PASS in PS1 and Dreamcast variants. Run focused population-total tests; expected: exact totals and one schedule evaluation per live person.
- [x] Add native test-only directory entry/trace, controller replay and screenshots; verify list/detail navigation and native rows through `bash test/native_people_smoke.sh ps1 OUT` and `bash test/native_people_smoke.sh dreamcast OUT` in CI. Preserve exact bank/source identities.
- [x] Submit diff, raw host RED/GREEN logs and review notes; coordinator reviews and commits the task.

### Task 2: DS modal controls

**Files:** Modify `ports/dsi/source/main.c`; create `ports/dsi/test/ds_modal_input_test.py`, `ports/dsi/test/ds_modal_input_smoke.sh` and its test-only fixture/verifier if needed.

**Interfaces:** Add `static int live_modal_open(void)` and `static int live_controls(int held, int down, int steps, int tx, int ty, int *forced)`. The main Live branch calls the latter and retains its returned consumed-button mask for existing hooks. Rendering uses the same ownership predicate for the camera toolbar/prompt.

- [x] Write and run a failing production-dispatcher regression: Menu Up/Down/Left/Right, L/R, Select and X/Y leave camera values unchanged; Menu taps work when `cam_on` is set.
- [x] Cover every modal flag, opening/closing frames, simultaneous input, stale drag state, Contacts navigation, live camera controls, trait-page switching, skating and minigame ownership.
- [x] Extract the existing Live dispatcher with minimal structural change. Handle Back/Start before touch, preserve modal-at-entry, route modal touches to `live_touch`, and gate all live-camera changes by ownership. Preserve camera preferences and clear suspended drag state.
- [x] Hide the camera toolbar/prompt while a modal owns the screen, and retain all menu controls/actions.
- [x] Run `python3 ports/dsi/test/ds_modal_input_test.py` and relevant existing contacts/skate checks; expected: PASS with production code.
- [x] Add a native DS replay using real input and saved camera/menu state plus screenshots. Run `bash ports/dsi/test/ds_modal_input_smoke.sh OUT` in normal and candidate CI; expected: exclusive modal input, working touch choice, restored live camera controls.
- [x] Submit diff, raw host RED/GREEN logs and review notes; coordinator reviews and commits the task.

### Task 3: Documentation, integration and delivery

**Files:** `src/pack_ui.c`, `.gitignore`, `.github/workflows/build.yml`, `.github/workflows/build-ds.yml`, `.github/workflows/build-dreamcast.yml`, `.github/workflows/toukebox-integration.yml`, `ports/dsi/README.md`, a labeled historical DS port note, and `docs/CONSOLE_CLARITY_2026-12-09.md` with supporting evidence.

**Interfaces:** Use Task 1 and 2 script names above. Native tests must run under both applicable music-bank selections without changing their expected controls or states.

- [x] Replace technical reservation readouts on planned expansion pages with concise availability and navigation text. Keep the card table, installed pack paths and all gameplay untouched; verify with the existing pack status/reward regressions and current font metrics. This is a reversible copy/layout simplification, not a new gameplay test surface.
- [x] Replace the stale DS README opening/build directions with current play/build/test information and preserve old development notes in a linked archive.
- [x] Ignore generated Python bytecode caches so local verification does not add release noise.
- [x] Wire focused host/native gates and upload matching evidence in normal and candidate workflows; keep existing tests and memory checks.
- [x] Run the applicable portable checks, review both task diffs and then obtain one independent whole-branch review. Resolve blocking findings before publication.
- [x] Commit source; fetch main, integrate any intervening verified work, and publish as an authorized fast-forward.
- [ ] Verify exact-source normal PS1/DC/DS and candidate jobs, inspect affected native captures, and retain run/artifact/hash evidence. Diagnose any actual failure before retrying.
- [ ] Package playable console files with source/verification notes, preserve separate candidate labeling, and deliver only the builds whose identity and checks have been verified.
