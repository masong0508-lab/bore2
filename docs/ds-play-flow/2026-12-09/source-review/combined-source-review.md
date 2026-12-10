# Independent combined DS source review

Reviewed on 2026-12-10 against the approved design and Tasks 1–2 briefs.

**Game source reviewed:** `425a13f` through `a1f57ef120f181830fbf9084937a009e457624d0`. The subsequent native-test integration commit `2b5c165` leaves `ports/dsi/source` identical to `a1f57ef`; this was checked with a direct diff. References below use the integrated source at `a1f57ef`.

## Verdict

**Task 2 spec compliance: approved at source level.** The requested navigation, household inspection, direct status actions, safe Map return/travel, direct Continue, replacement confirmation, failed-save retention, and editor action/exit paths are implemented. Both material issues found during independent review have been corrected at their actual production paths.

**Combined Tasks 1–2 quality: approved at source level.** No open Critical, Important, or Minor game-source finding remains from this review. The timing and UI changes compose correctly: new modal flags still satisfy the pause predicate, new-life resets pacing, loaded options and phases are restored in the intended order, HUD speed stays synchronized, and mode transitions suppress simulation before stale branches can advance it.

**Release verdict: pending.** This approves the game source for final native acceptance and exact-source CI. It does not assert that the native checker, normal/candidate replay results, final packages, or CI have passed. The separate native-verifier findings below must be resolved and reviewed before a whole-release approval.

## Findings and resolution evidence

| Finding | Severity | Resolution and review result |
| --- | --- | --- |
| Real `sav_write` failure replaced live day/birth/death counters with the prior journal's values | Important | Fixed in `70385c3`. At `main.c:4093-4100`, the readback-mismatch branch preserves all three live counters while `sav_probe` refreshes actual storage metadata. The fix protects Save, Save and title, and autosave. The production-path regression retains assertions for both active stats and `sav_have`/`sav_seq`. |
| Touching Live/Map in Build could paint on the exit frame because Build A ran before touch dispatch | Important | Fixed in `3b57e47`. At `main.c:6449-6457`, B/Start retain early priority, touch is processed next, mode changes consume other input, and ordinary editor actions run only after the mode is rechecked. `build_apply` is no longer reached by the stale A press after a touch exit. |
| A touch editor exit still ran held camera controls and assigned editor rendering state | Important, same transition defect | Fixed by the same production ordering. Exiting Live/Map skips the remaining editor branch; switching between editor modes consumes held/new camera input. The actual editor main-loop branch and actual toolbar prefix are extracted into the added regression, rather than testing only a helper. |
| Needs-speed help quoted normal-clock intervals while RTC was active | Minor | Fixed in `70385c3`. The text now explicitly qualifies the figures as Real time Off, neutral needs, and distinguishes social half-rate. |
| Named social lists removed the prior relationship/stage/personality context | Minor | Fixed in `a1f57ef`. `main.c:3813-3841` retains the named action list and restores household stage/age/relationship plus citizen stage/relationship/sign/strongest personality context in the header. The existing target validation runs before the header accesses a resident. |

### Open game-source findings

- **Critical:** none.
- **Important:** none.
- **Minor:** none from the reviewed changes.

## Combined production paths checked

The Task 1 detailed review remains in `task-1-review.md`; the preliminary Task 2 findings and their original source references remain in `task-2-preliminary-review.md`. This combined verdict supersedes their unresolved statuses.

- **Pacing integration:** `pacing_reset` remains in `new_household` (`main.c:5480-5487`) while Task 2 also resets the new game's clock and remembered lots. Load still migrates options, resets stale phase, restores validated PC bytes and synchronizes runtime speed (`main.c:4139-4141`). The appended option order, core save layout, save magic, and trailing-PC placement are unchanged by Task 2.
- **Modal frames:** `live_modal_open` includes the hub and every new popup (`main.c:3844-3845`). Main captures before-input modal state and combines it with after-input modal/mode state (`main.c:6420-6422`) before `simulation_advance` (`main.c:6435`). Opening, open, and closing frames therefore remain paused with the default setting.
- **Editor frames:** The entry-mode snapshot is taken before any editor input (`main.c:6447`). B/Start cancellation/exit, touch mode changes, regular A handling, and the final simulation call are now ordered consistently (`main.c:6449-6478`). The simulation helper still requires unchanged Live/editor mode and respects Pause in menus. Ordinary Build A retains the shared validated active-storey action (`main.c:5533-5534`).
- **World/household state:** `map_navigation_back` changes screen without world regeneration; `map_visit` uses household-preserving `lot_go` and avoids relocation on the same lot (`main.c:5493-5509`). The actual `lot_go`, `lot_enter`, `place_sims`, and `sav_apply` bodies were inspected, not only their host stubs. Traveling relocates the existing family through the normal arrival service; returning from Map does not rebuild it.
- **Continue and storage failure:** `title_continue` resumes the actual saved lot after `sav_apply`, without resetting the household or routing city saves through Map (`main.c:5511-5518`). Save and title changes mode only after a successful save (`main.c:5520-5524`). Missing storage and failure leave the live game available, and the corrected writer preserves active counters during failure recovery.
- **Input and visible actions:** The four sections share metadata, row geometry, and `menu_do`; legacy grid hit boxes are removed. Household selection handles six members and baby inspection. Direct status entries set the intended page. Object/social actions still use the existing availability/cost/dispatch services. Career and Games now show pad selection without altering their core activities.
- **Speed and unaffected mechanics:** The widened camera-mode HUD path retains Task 1's simultaneous `speed`/`o_spd` update (`main.c:5686`). Existing movement, action completion, trait hooks, minigame timing, and bank content remain outside these behavioral changes. Source review found no shared gameplay or other-platform source edits in the combined game patch.

## Verification evidence reviewed

No already-passed suite was rerun merely for this review. Existing evidence was inspected and the one concrete save-recovery concern received a targeted independent probe, subsequently promoted into the repository regression test.

The inspected integrated host logs record:

- Pacing: **156 checks, 0 failures** (`host-gates/01.log`).
- Play transitions: **43 checks, 0 failures**; actual editor main-loop frame handling: **42 checks, 0 failures**; layout: **139 checks, 0 failures** (`host-gates/02.log`).
- Real save readback recovery: **2 cases, 0 failures**, preserving active counters 20/4/2 with or without an older journal (`host-gates/03.log`).
- Integrated production modal dispatcher: **613 checks, 0 failures** (`host-gates/04.log`).
- Coordinator reports all **38 maintained host steps passing**; the command inventory is preserved in `ds-host-gates.json`. This review inspected the key integrated logs above and the outing result, rather than claiming independent execution of all 38 steps.

The targeted editor evidence demonstrates that the original faulty production ordering fails **28 of 42** editor checks and the corrected ordering passes **42 of 42** (`task-2-editor-red.log`, `task-2-editor-green.log`). The failed-write regression similarly has explicit **2/2 RED** and **2/0 GREEN** evidence (`save-failure-red.log`, `save-failure-green.log`). A read-only `git diff --check 425a13f a1f57ef` passed.

## Pending native-verifier and release review

Two verifier concerns have been sent to the coordinator/native worker and remain outside this source approval until their resolution is inspected:

1. The initial corruption self-check mutated `play[1820].seed` in telemetry, while `evaluate` compared Map seed values from RAM only. The earlier RAM/telemetry agreement test was not part of `evaluate`, so this synthetic mutation was undetected and would reject an otherwise valid completed run. Mutations and consistency checks need to exercise the same evidence path.
2. The initial `identities` projection excluded positions, floors, trait events and completed-wish state. Continue assertions therefore did not prove restoration of every member's saved position/storey, and “complete household” Map assertions covered position/storey only for the controlled member. Targeted comparisons should cover the preserved state without treating deliberate travel-arrival relocation or documented autonomous behavior as a regression.

The final release review must also inspect actual normal and candidate replay results and screenshots, historical-save and maintained gameplay gates, final source/ROM/ELF/bank identity matching, and packaged ROM bytes. Host extraction and source reasoning do not establish native elapsed timing or physical EEPROM behavior by themselves. Emulator acceptance is not physical-console or enhanced-DSi certification.
