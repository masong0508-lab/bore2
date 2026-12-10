# Independent review: DS play flow Task 1

Reviewed on 2026-12-10. Scope: `425a13f` to integrated commit `11e5af78cbc0f6818775817211469f2971909718` (original isolated commit `7eb789311d8ada6fe4ecb57143c8ae8a504f40b7`). The supplied `task-1-review.diff`, brief, report, design specification, and repository `AGENTS.md` were read. References below are to the integrated Task 1 source at `11e5af7`.

## Verdicts

**Spec compliance: Task 1's source behavior satisfies the clock, passive-needs, saved-option migration, bounded pacing extension, speed synchronization, and pause-gating requirements.** One minor Time-page help inconsistency should be corrected. This is a Task 1 verdict, not approval of the whole play-flow release.

**Quality: approve with a minor wording correction.** No Critical or Important defect was found in the reviewed change. The pacing helper keeps the new state small and explicit, validates serialized data before using it, and leaves existing core save layouts and option indices intact. The production call sites, rather than only the extracted host functions, were inspected. No source, test, index, or HEAD changes were made; this review file is the sole written artifact.

## Findings

### Critical

None found.

### Important

None found in Task 1's scope.

### Minor: Needs speed help omits the Real time exception

**Reference:** `ports/dsi/source/main.c:5117`; related production intervals at `ports/dsi/source/ds_pacing.h:21-25`, and the correctly conditional preview at `ports/dsi/source/main.c:5299-5307`.

The selected Needs speed help unconditionally says that at 1x, Slow/Normal/Fast lose a point in 40/20/10 seconds. With Real time enabled, the production intervals are 31,500/15,750/10,575 active ticks, so Normal is about 263 seconds at 1x. The preview correctly changes to that interval, leaving the help and preview inconsistent on the same settings page. A player using the explicit RTC option can reasonably read the selected help as describing the current setting.

Qualify the fixed figures as applying with Real time Off, or make the help conditional. Describing the figures as neutral non-social needs would also make the existing trait/social exceptions clear. This does not affect simulation correctness and is non-blocking for Task 1 integration.

## Source checks and reasoning

| Requirement | Review evidence and conclusion |
| --- | --- |
| Six durations, historical first four meanings, new default | `main.c:32` and `ds_pacing.h:10-20` preserve indices 0–3 and append 4–5. The tick counts are 15/30/60/120/240/480, corresponding to the requested 6/12/24/48/96/192 nominal minutes at 60 ticks per second. Both option initialization and table default select 4. Invalid indices use that same default, without the former four-choice bit mask. |
| Exact minute boundary and batching | `ds_pacing.h:35-40` increments the explicit remainder once per simulation tick and advances a minute only on reaching the selected period. `main.c:4405-4415` advances each elapsed step and each speed multiplier exactly once. A fresh default clock therefore remains unchanged through tick 239 and advances at 240. The loop is also correct for two-step batches; the supplied focused test explicitly exercises one- and four-step batches. |
| Active ticks and bounded rollover | `main.c:4411-4412` passes the new active tick to household and city simulation. The rendering counter no longer determines passive-need phase. `ds_pacing.h:9,27-40` bounds ticks and keeps the minute fraction independent. The 47,376,000 limit is divisible by each normal/RTC need period, its doubled social period, and the other documented periodic gates. `main.c:2100` uses unsigned hash multiplication where the larger tick range would otherwise overflow signed arithmetic. |
| Needs, social, traits, actions, movement | `ds_pacing.h:21-25` supplies 0/2400/1200/600 and preserves the previous RTC intervals. `main.c:4388-4393` retains the per-member offset, social half-rate, trait decay hook, minimum floor, and existing low-need event handling. Walking and action-progress bodies at `main.c:4364-4387` remain unchanged by this diff. Day length changes only the clock's minute gate, not the number of movement/action steps. Existing deliberate action costs and minigame timing are untouched. |
| Opening, open, and closing modal frames | `main.c:3704-3705` includes all current Live modal flags, including Options. `main.c:6180-6182` snapshots modal ownership before input and combines it with the post-input state; `main.c:6195` passes that full-frame value into the production gate. `main.c:4406-4408` also requires Live both before and after input, so changing mode cannot accidentally advance the old Live branch. Default On therefore pauses a modal's opening and closing frame as well as its interior frames. |
| Editor pause and exit frames | The editor branch captures its entry mode at `main.c:6207` and passes it at `main.c:6231`. `simulation_advance` allows editor simulation only when the mode stayed the same and Pause in menus is Off. With On, both editors pause. With Off, household simulation uses the same speed and tick phase. An editor-to-Live transition cannot tick in the old editor branch. |
| Settings and RTC | Settings use the Title branch (`main.c:5384,6059-6071`), which does not call the Live/editor advancement helper even when Pause in menus is Off. `main.c:4396-4400` keeps RTC separate from the fractional game-clock path, and the help explains wall-clock catch-up. Changing Day length or Real time deliberately clears the fractional minute (`main.c:5177`). |
| New life and load | `main.c:60-64,5347-5348` expose and call `pacing_reset` for a new household, including RTC transition state. `main.c:4014-4016` migrate options first, reset stale pacing, validate/restore the extension against the migrated day value, and synchronize `speed` immediately. Invalid or absent PC data leaves a clean phase. |
| One-time option migration | `main.c:43-48,3979-3986` append hidden marker 52 and pause option 53. Existing option order remains intact. Only an unmarked/non-current save whose saved day is the former default 1 is moved to 4; custom 0/2/3 choices and valid speed/RTC values survive. Current marker 1 prevents repeat migration. Invalid/absent values take table defaults, including Pause On. |
| PC placement and existing readers | `main.c:3943,3960-3964` reserve the block in the journal budget and append it after the existing minigame/trait payload. The PC codec writes explicit little-endian bytes and validates tag, length, version, minute range, and tick bound (`ds_pacing.h:46-65`). The unchanged `mg_unpack` stops without consuming an unknown tag (`ds_games.c:2237-2251`), so `sav_apply` receives the correct PC offset. The previous reader likewise finishes its known payload and ignores the trailing PC. OX grows from 16 to 18 bytes, within the unchanged 32-byte reader cap (`main.c:4005`); `Sim`, `SavCore`, and save magic are unchanged. |
| Speed persistence and refresh | The visible HUD cycle updates `o_spd` together with `speed` (`main.c:5487`). Save serialization already writes that existing option, load sets the runtime value (`main.c:4016`), and an unrelated `apply_opts` refresh reads the synchronized option (`main.c:5110`). The new modal harness assertions exercise the visible touch path (`ds_modal_input_test.py:293-298`). |

## Verification evidence considered

The stored logs were inspected rather than rerunning already-passed suites:

- `task-1-green.log`: 156 checks, 0 failures.
- `task-1-red.log`: 91 baseline-applicable checks, 37 failures, including default editor pause, editor exit, migration, and legacy pause defaults.
- `task-1-rollover-red.log`: 141 checks, 9 failures from the earlier incorrect rollover choice.
- `task-1-speed-red.log`: four behavioral failures among 504 checks, covering HUD/saved-speed synchronization and unrelated option refresh.
- `task-1-report.md` records the completed production modal, outing, traits, and native compilation checks. Those reported runs were not independently repeated by this review.
- `task-1-build-identities.json` records the normal ROM as 22,544,896 bytes with SHA-256 `392de5f5109f537cd447fdab200ea9437414612b83d9ff5b4ee8743967c073d5` and its ELF as SHA-256 `86b6daab64df283f52b9e169785b771e11898c9f7c108ebb21596bd292018ee4`. These are the Task 1 build identities, not identities for a later combined release.
- A read-only `git diff 425a13f 11e5af7 --check` passed during review.

No new executable probe was needed: the concrete concern found is a deterministic help-string/production-constant mismatch. The clock and save-reader boundary questions were resolved by inspecting their actual production bodies and call sites.

## Deliberately not judged yet

- **Task 2's unfinished worktree.** The new menu/title screens, safe Map return/travel, saved household/member/storey restoration, new-life replacement confirmation, failed-save retention, and editor input/camera ownership need review after that task is integrated. Existing legacy behavior in those areas is not presented as a new Task 1 defect.
- **Combined input ownership.** Task 1 preserves the current Live input dispatcher and adds correct simulation gates. Task 2 must keep `live_modal_open` true for every new menu subpage and retain both before/after snapshots and editor entry-mode capture. The final review must examine the combined production handlers, including held inputs at close/mode changes. Existing camera smoothing is separate from direct input and from the simulation gate.
- **Physical journal I/O and true cold Continue.** The focused pacing test compiles production pacing/simulation/options logic and directly round-trips the PC codec; it does not execute the entire cartridge `sav_pack`/write/probe/`sav_apply` chain. Native saved-phase, migration, storage-failure, and historical-save acceptance remain Task 3/coordinator evidence.
- **Elapsed emulator timing and screen fit.** This review establishes source tick semantics, not measured wall time under the native renderer or readable glyph bounds for the changed Time page. Those remain native acceptance work.
- **Final banks, packaging, and CI identity.** No claim is made about the combined normal/candidate ROMs, packaged hashes, exact-source CI, physical console behavior, or enhanced DSi certification.

The integration can proceed with this Task 1 source. The combined release should retain the remaining native and independent review gates from the specification.
