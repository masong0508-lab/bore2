# Preliminary independent review: DS play flow Task 2

Date: 2026-12-10. Reviewed Task 2 worktree source as it was finalized into `7fc20a8ca37ae08308d4700fd2be374b6e560670`, against `425a13f`. The Task 2 brief, design specification, final task report, actual production transitions and new test harnesses were inspected. Unless stated otherwise, source line references below are to Task 2 commit `7fc20a8`, before pacing integration changes the line numbers.

## Preliminary verdict

**Spec compliance: substantially implemented, with editor touch-transition fixes still required.** The named hub, household/help views, direct status actions, new title flow, preserving Map travel, direct Continue, and guarded Save and title paths are present in production code. The current editor loop does not consume all touch-driven mode changes before handling other editor inputs.

**Quality: request the remaining editor correction, then review the exact integrated source and native evidence.** No Critical finding was identified. A real save-failure preservation gap was found and has already been resolved in root commit `70385c3`; its production-path RED/GREEN regression evidence was inspected. Task 1's minor RTC help wording was also resolved in that commit.

This is a preliminary source review. It does not certify final ROMs, combined input/pacing behavior, packaged artifacts, or CI results.

## Critical

None found.

## Important findings

### I1 — Actual failed-write recovery rolled back live progress counters: resolved in `70385c3`

**Original references:** `main.c:4052-4061` (`sav_write`), `main.c:4003-4007` (`sav_probe`), and new `menu_save_title` at `main.c:5440-5446`.

Keeping `mode == M_LIVE` after `sav_write()` returns failure was insufficient. On a readback mismatch, the real writer called `sav_probe()`. That routine loaded the previous save's `st_days`, `st_born`, and `st_died` into the active game, or set them to zero when no valid prior save existed. The game remained open but its progress counters changed. `st_days` also controls seasons, festival dates, and farm accounting (`main.c:1240,2954,3060-3062`), making this more than a title-preview discrepancy.

The original host flow test stubbed `sav_write()` as a return code and could not detect this lower-level mutation. A targeted probe extracting the production writer, recovery probe, validation, CRC and RLE reproduced both cases: active counters 20/4/2 became 3/1/0 with an older save and 0/0/0 without one.

**Resolution inspected:** `70385c3` preserves all three active counters around recovery probing inside `sav_write`, while retaining fresh `sav_have` and `sav_seq`. This protects ordinary Save, Save and title, and autosave. The promoted `ports/dsi/test/ds_save_failure_test.py` asserts both live-counter preservation and correct journal metadata. Stored `save-failure-red.log` has 2 cases/2 failures; `save-failure-green.log` has 2 cases/0 failures. No redundant suite rerun was performed during this follow-up inspection.

### I2 — Touching an editor mode tab does not own the transition frame: open pending editor follow-up

**References:** `main.c:5447-5457` (`editor_controls`), `main.c:1722-1725` (`ui_down` mode tabs), and the production editor branch at `main.c:6368-6400`.

Two related paths remain:

- The main loop calls `editor_controls(down)` before processing touch. In Build, a new A press causes `build_apply` immediately. If the same input pass includes a touch on the visible Live tab, the current cell is painted first and only then does `ui_down` switch to Live. This is a regression from the previous ordering, in which the inline Build-A action ran after the touch handler and saw that the mode had already changed.
- The new editor-mode guard is evaluated before `ui_down`. Once a visible top tab changes mode to Live or Map, execution still reaches the old held-X/Y zoom and L/R camera handlers and applies editor yaw/distance for that transition frame. The Task 1 simulation gate prevents old-editor simulation after the mode change, but it does not prevent these direct camera operations.

B/Start exits are correctly prioritized by `editor_controls`; the missing case is a touch-driven mode change. Give the touch transition exclusive ownership before applying A, camera inputs, or other editor updates. Recheck the resulting mode, and consume the inputs when it changes.

Required targeted coverage: Build + touch Live + new A must not alter either floor; Buy/Build + touch Live/Map + held X/Y or new L/R must not alter/apply the old editor camera. A correction limited to a guard after `ui_down` would leave the early Build-A mutation intact.

## Minor observation

### M1 — The new social action list drops previously visible context

`interaction_draw` at `main.c:3796-3808` gives a person name and generic action prompt, while the replaced social panel also showed relationship/stage and a townsperson's sign/personality summary. Action availability and costs still come from the existing services, so the action mechanics are preserved. Restoring concise relationship/personality context where it fits would avoid losing useful feedback while adopting the named list. This is non-blocking for normal play and should be an explicit integration decision if deferred.

## What the reviewed source does correctly

- `ds_menu.h` defines the four sections and their 17 named actions, with stable historic action identifiers and shared row geometry. Pad and touch both dispatch through `menu_do`; the old grid coordinates are removed.
- `household_choose` clamps selection, supports all six members, and allows baby inspection without switching the controlled member. Direct Needs/Life goals/Traits/Lifetime wish actions set `info_pg` explicitly. Life/Needs use the inspected member, replacing the former placeholder display for another household member.
- `interaction_count`, paging, and choosing use existing `obj_acts`/`popup_pick` and `soc_list`/`start_soc` behavior. Invalid household/citizen social targets are rejected by the actual `soc_list` body before the new renderer accesses them. The selected action is visible and both A and touch use the same mapping.
- `map_navigation_back` removes world regeneration from Start. It closes the neighborhood editor first, otherwise returns to the active lot or Title for an unplaced first-run household without resetting ownership, edited lots, or the family.
- `map_visit` uses the existing `lot_go` service instead of `lot_reset`. Reviewing the real `lot_go`/`lot_enter`/`place_sims` chain confirms that travel preserves household identity/needs/traits while deliberately relocating everyone through the normal arrival path. Re-entering the current lot avoids relocation.
- `title_continue` uses the actual loaded lot, controlled member and restored storeys from `sav_apply`; it does not force city saves back through Map or respawn the family. A missing/failed load stays at Title without resetting the household or overwriting save bytes.
- New life and Create a Bore explain the later save/autosave replacement consequence and default to keeping the saved life. No write occurs merely by selecting either item. Existing creator entry/finish paths remain available.
- The title's destructive Delete action remains separate and retains distinct-press confirmation. The new title is composed through the existing off-screen path, and its redraw condition follows input/message visibility instead of painting continuously through a toast.
- `live_modal_open` remains truthful for every new hub/subpage because the hub uses `menu_open` and the household/help/action views use `popup`. The Live dispatcher retains full-pass modal ownership, including B/Start and touch closes. The integrated source must retain Task 1's before/after simulation snapshot and speed synchronization.

## Evidence limits and next review

The existing host transition harness uses production transition helpers but stubs the lower-level save, travel, build, and mode services. It is useful for dispatch behavior; it is not proof of full journal I/O or complete state restoration. The separate modal harness exercises actual dispatch, while the layout harness measures shipped font metrics and Help wrapping. The original failure evidence and task report were reviewed; passed suites were not routinely repeated.

The Task 2 report's pre-integration native routes and ROM identities are useful development evidence. They are not a substitute for the combined pacing + UI release ROM. The next independent review will examine the exact integrated source after the editor fix, the new native verifier's assertions and source/ROM/ELF identity checks, actual upper-storey/nonzero-member Continue, Map preservation/travel, pacing/settings/pause evidence, and normal/candidate packaging and CI results.
