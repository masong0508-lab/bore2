# Task 1: gentler DS time, needs and stable saved pacing

Status: implemented and committed in isolated branch `task/ds-clock-20261209`.
Commit: `7eb789311d8ada6fe4ecb57143c8ae8a504f40b7`.
Base: `434d318f26441d770b0e27d91eb500ad812df0c6` (plus coordinator design/plan commit inherited by the worktree).

## Behavior

Day length retains option37 and the historical6/12/24/48-minute values, appends96/192 minutes, and defaults to index4:240 active ticks per game minute. Normal neutral needs now fall every1200 active ticks (20seconds at1x), Slow2400/Fast600/Off0; social remains half-rate. Explicit action costs, trait modifiers, walking and action duration remain as before.

The Time page puts Day length, Game speed, Needs speed and Pause in menus first. Its preview states the1x duration, selected fast-forward, approximate neutral need interval and Live-panel pause status. Real-time mode stays an explicit wall-clock override and retains its previous slower passive intervals.

Live simulation uses an active tick rather than rendering frames. Default Pause in menus On covers Live panels and Furnish/Build, including open/close/mode-exit frames. Pause Off allows Live panels and the editors to continue; **Settings and Title always pause** (Options help states this). Minigames keep their separate timing.

HUD fast-forward updates both `speed` and serialized `o_spd`, so unrelated option refreshes preserve it. A new life clears pacing and RTC transition state. Clock fractions and need cadence survive saved phase restore.

## Integration contract

- `static DsPacing live_pacing;` contains two unsigned32-bit words: `ticks`, then `minute_ticks`.
- `static void pacing_reset(void)` resets both words and the RTC transition flag; call only for a genuinely new life. The existing new_household call already does this.
- `simulation_advance(int steps, int mode_before, int modal_before)` owns household ticks in Live/editor main-loop branches. `live_modal_open()` must remain true for all new menu subpages.
- Save option52 is hidden `o_pacing`, current/default1. Option53 is visible `o_pause`, default1. The original52 entries retain order, bringing OX payload to18bytes within its historical32-byte cap.
- Old saves lacking current marker migrate only default Day length1 to4. Legacy custom0/2/3, explicit RTC and speed selections stay. Missing/invalid values use safe defaults. Current marker prevents repeat migration.
- The optional **PC** extension is appended after the known minigame/trait blocks. It is12bytes: little-endian tag0x4350, length8, version1(u16), minute remainder(u16), active tick(u32). `mg_unpack()` stops at this unknown trailing block; sav_apply then restores it after options migration. Missing/truncated/corrupt data resets phases cleanly. Sim/SavCore/save magic do not change. The existing journal budget explicitly reserves the12bytes.
- Tick limit is47,376,000, the common multiple of normal/RTC/social need periods and128/70/240. Wrap preserves need/social cadence and the independent minute remainder. City hash multiplication by131 uses unsigned arithmetic to avoid signed overflow within this longer bounded cycle.

## Verification

- `python3 ports/dsi/test/ds_pacing_test.py`: **156checks PASS**. Compiles production sims_step, active dispatch, options migration, real traits/action-progress helpers, and the save codec.
- Same test on the prechange baseline: **37behavioral failures** (91baseline-applicable checks), covering fast clock, aggressive needs, pause and migration. Raw log:task-1-red.log.
- Additional rollover test initially failed9checks with a power-of-two counter limit; the cadence-preserving limit passes normal and RTC/social boundary tests. Raw log:task-1-rollover-red.log.
- `python3 ports/dsi/test/ds_modal_input_test.py`, and `--dstest`: **504checks PASS** each. Its4 new HUD/saved-speed assertions fail against baseline. Raw log:task-1-speed-red.log.
- `python3 ports/dsi/test/ds_outing_approach_test.py`: PASS.
- Compiled and ran existing ds_traits_test.c: **130checks PASS**,78supported hooks and633offered traits verified with0failures.
- Fresh native normal-bank build using restored Clang18.1.8 SDK: **PASS**. Output `/workspace/scratch/afa59f52f896/ds-clock-build/{bore.nds,bore.elf}`; build log task-1-build.log; binary hashes in task-1-build-identities.json. Native ROM22,544,896bytes.
- `git diff --check`: PASS; isolated worktree clean after commit.

The156checks include239/240-minute boundary, all6durations at1x/2x/3x,1/4-step batching, full save-phase split/reload equality, unchanged walking/action duration, trait and Off behavior, every menu family, editor/mode exits, legacy/current/invalid options, truncated/malformed phase and tick rollover.

## Remaining integration checks

Task3 will prove actual cartridge-save writes, cold reload, visible Time-page glyph bounds and real elapsed emulator timing on the combined release ROM. Historical-save and whole-project gates belong to coordinator integration. I have not claimed those native acceptance runs from this host/compile task.

The sibling UI task rewrites menu/title/editor nearby. Preserve pacing_reset in its new-life path, both main-loop simulation_advance calls and before-input modal/mode snapshots. The existing modal harness received only the o_spd stub/reset and four speed assertions; keep those if resolving its larger rewrite.
