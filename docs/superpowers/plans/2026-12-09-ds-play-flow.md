# DS Playable Flow Implementation Plan

> **For agentic workers:** Use the executing-plans or subagent-driven-development workflow for the bounded tasks below. Independent work uses isolated worktrees; the coordinator integrates and reviews the combined production paths before publication.

**Goal:** Make the DS port navigable and safe for ordinary play, with a slower adjustable clock and gentler needs.

**Architecture:** Retain the existing DS renderer and simulation. Add compact menu/pacing helpers where they make production behavior independently testable, repair transitions in `main.c`, and reuse native ROM/ELF replay tooling.

**Tech Stack:** C, libnds, Clang/LLVM 18, Python host checks, melonDS runner, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-09-ds-play-flow-design.md`

## Global Constraints

- Base main: `434d318f26441d770b0e27d91eb500ad812df0c6`; verified changes fast-forward main.
- Keep normal 126-track and separate 127-track candidate artifacts.
- Preserve Sim/SavCore layouts, save magic, option order, existing content, and historical-save gates.
- New default day index 4: 240 active ticks per game minute; six day durations 6/12/24/48/96/192 minutes at 1x.
- Need intervals Off/Slow/Normal/Fast: 0/2400/1200/600 active ticks; social half-rate, traits/costs unchanged.
- Four Live sections Home/People/Activities/Game, full-width named rows, pad and touch parity, direct status pages.
- Safe Map return and travel preserve the household/world. Continue resumes a valid saved lot directly. Save failure retains the live session.
- Native evidence uses actual visible controls and pins source/ROM/ELF; no hidden old-grid hit targets.

## Review Focus

- Held touch/direction on a modal close or mode change must not move the camera/world or advance a paused frame (Tasks 1–3).
- Save from an upper storey with a nonzero controlled member, then Continue or Map travel, must preserve the actual household (Tasks 2–3).
- Missing/corrupt pacing extension and legacy options must migrate safely once, with bounded data (Tasks 1, 3).
- No save chip or failed write must not discard the active session; New life must not silently overwrite an existing save (Tasks 2–3).
- Changed timing and visible coordinates must not invalidate old native tests or change minigame/action pace (Tasks 1–3).

### Task 1: Clock, needs, settings and pause

**Files:** `ports/dsi/source/main.c`; optional new `ds_pacing.h`; new `ports/dsi/test/ds_pacing_test.py` or focused C harness; existing modal host harness as required.

**Interfaces:** Existing `live_modal_open()` is true for every live panel (including menu subpages). Task 2 preserves this contract. Expose a named reset/restore helper for new/load and keep pacing/save fields append-only. Task 2 can call that helper once integrated; coordinator resolves these small shared hunks.

- [x] Reproduce old rates and independent decay using production constants/logic; preserve failure evidence.
- [x] Implement six day values/default, decay intervals, Time-page explanations and Pause in menus (On), plus hidden pacing-version migration.
- [x] Replace global-frame phase with simulation-only ticks; explicit clock remainder; safe new/load handling; keep speed HUD and saved option synchronized.
- [x] Gate Live simulation before/after input, including opening/closing frames; respect the documented RTC override.
- [x] Verify 239/240 tick boundary, all durations/speeds, 1/2/4-step batching, unchanged movement/action pace, decay/social/Off/trait behavior, paused transitions, old/custom/current option migration, corrupt/missing extension, phase/save round-trip and unrelated option refresh.
- [x] Commit the isolated task and write a report with exact tests, baseline failures, schema changes and remaining risks.

### Task 2: DS navigation and stable everyday play

**Files:** `ports/dsi/source/main.c`; optional `ds_menu.h`; `ports/dsi/source/ds_games.c` for reachable help/pad flow; new production-flow/layout host harness; existing modal host test as required. Native replay rewrites belong to Task 3.

**Interfaces:** Preserve numeric game actions where other code consumes them, but route all visible menu choices through one dispatcher. Keep `live_modal_open()` truthful for hub/household/help/popups. Task 1 owns pacing variables, simulation loop and option table; do not change those independently.

- [x] Capture baseline failures for destructive Map Start, household-reset travel, Continue detour, failed-save exit and upper-floor A action.
- [x] Implement four named Live sections with full-width rows, named Menu, explicit status-page actions, household list and short usable Help. Pad/touch share dispatcher and geometry.
- [x] Replace duplicate title cards with clear Continue/New life/Create a Bore/Settings/Help navigation; keep deletion deliberate and replacement safe. Preserve creator capabilities.
- [x] Add visible selected-action pad control to essential object/social interactions; maintain availability and costs. Keep all old menu capabilities reachable.
- [x] Repair Map B/Start, lot visit, Continue, save-and-title, editor return and pad floor action at their actual production paths.
- [x] Verify all entry/exit paths, six-member/baby selection, first-run/creator/Continue, full-state travel preservation, write failure, no unintended floor edit, and stale input; exercise fitted text and hit boxes under shipped fonts.
- [x] Commit and report tests, evidence and exact coordinates/action flow for Task 3.

### Task 3: Native proof and release integration

**Files:** `.github/workflows/build-ds.yml`; candidate workflow only where required; `ports/dsi/test/ds_flow.sh`, `ds_modal_input_*`, other affected native routes; new `ds_play_flow_*` replay/verifier; `ports/dsi/README.md`; evidence under `docs/ds-play-flow/2026-12-09/` and a concise release record.

**Interfaces:** Consume Tasks 1–2's final symbols/geometry and built release ROM/ELF. Fixture initialization may be explicit, but assertions must follow actual controller/touch actions; any test instrumentation is absent from retail builds.

- [x] Restore the maintained pinned SDK and current runner; obtain official compiler prerequisites through permitted access.
- [x] Integrate tasks, review combined diff, and run focused host regressions plus the existing DS host gates.
- [x] Update existing replay inputs to new visible controls without dropping assertions; add new-game, Continue, map return/travel, settings/clock/need pause, household switching and save/reload native checks.
- [x] Run actual normal/candidate ROM replays and inspect screenshots; verify historical saves and existing gameplay gates using exact source.
- [x] Obtain independent whole-branch review, fix material findings, then publish verified source to main and collect normal/candidate CI completion and artifacts.
- [x] Package and verify ROM bytes with concise controls/save/time instructions and manifests. Publish evidence and deliver standard ROM plus separate candidate.

## Execution ledger

Working records live in `.bore2-generated/ds-play-flow/`. The coordinator records commits, tests and resolved integration conflicts there. The final evidence/report is committed so workspace cleanup cannot erase the release record.

## Completed release

Published source `b3d368233f55f60037a24ac062e1cc179f0d3d13` has successful normal DS, regular build and full-content candidate workflows. Both final ROMs match the reviewed CI artifacts and are available to the user. The [release guide](../../DS_PLAY_FLOW_2026-12-09.md) and [durable evidence](../../ds-play-flow/2026-12-09/release/README.md) record controls, save handling, identities and verification limits.
