# Task 4 — shared PS1/Dreamcast cancel precedence

## Delivery

- Commit: `ea226d3474da4998309bfc81f301138fbc950af5`.
- Branch/worktree: `work/console-cancel-20261209`, `.worktrees/console-cancel`.
- Base: `917f5a71f7d0982f970a763ab934c4cfd9036d87`.
- Worktree was clean after commit. No workflow, DS source, other worktree or main-branch changes were made by this task.
- Production source scope: only `build_update` and `pie_update` in `src/main.c`.

## Result

Build resolves Start and Circle before cursor/camera movement, storey/tool changes, placement, purchases, selling, painting, doors, roof edits, room placement and held-action early returns. Start returns a carried item and exits, clearing the room corner. Circle returns an item or releases an active room corner first; a subsequent Circle exits. Start also wins when Circle and Start arrive together. Existing Triangle rotation/undo/fill meanings, held painting and Dreamcast trigger chords remain intact.

The action menu resolves Circle, Start and Triangle before selection movement or Cross dispatch. Simultaneous confirm/cancel performs no action and does not enter a citizen submenu.

Shared action completion/reward semantics and Help parent routing remain deferred, as specified. Save formats, item IDs and soundtrack data were not changed.

## Actual-handler RED/GREEN proof

Command: `bash test/console_cancel_test.sh`.

| Variant | Baseline RED | Fixed GREEN |
| --- | --- | --- |
| PS1 | 364 checks, 129 failures | 364 checks, 0 failures |
| Dreamcast physical-button translation | 365 checks, 129 failures | 365 checks, 0 failures |

The C test includes the actual main.c handlers and links production world.c, items.c, sim.c, bigmap.c, pop.c, fmt.c and save.c. It retains real tile storage, footprint checks, carry return/refund, room building/undo and catalog prices. Only audio/reward notification and the action-dispatch boundary are doubled. The action boundary records destination and selected index, proving cancellation prevents dispatch and ordinary confirmation routes correctly. The Dreamcast path uses the real dc_pad_translate helper for physical button combinations and trigger chords.

The initial harness was corrected before valid RED capture to avoid using ground-floor write accessors for snapshot reads: those accessors increment world_stamp. Final snapshots read the exported ground arrays directly. The recorded baseline's positive-operation checks pass; the 129 failures per port concern the intended cancellation defects.

Covered cases include each Build tool with new/held action plus Circle/Start; unowned city ground; cursor/camera conflicts; selling; upper-storey flooring; rotation plus exit; carried object return to its original upper storey/facing; occupied-origin refund; active room corner; second Circle; combined Start/Circle; and unchanged world/cash/roof state. Positive controls cover purchases, held wall/wallpaper drawing, upper floor, Door, Roof, Triangle rotation, room creation/undo, storey controls, translated Select chord, normal interaction focus/confirm and citizen continuation.

Records in this directory:

- `host-red.log`, `host-red.json`: expected exit 1, baseline commit and source/test/log hashes.
- `host-green.log`, `host-green.json`: exit 0, final source/test hashes and focused-gate log receipts.
- `build-hints.log`: PS1 and Dreamcast shipped-font Build hint/layout gate PASS.
- `pad-map.log`: existing 21-case physical Dreamcast pad translation PASS.
- `native-attempt.log`: explicit local native block, exit 2.

`git diff --check`, shell parsing for both changed/new runners, Python compilation and the native verifier's prepare command also passed. No unrelated full native tour was rerun locally. Root owns the integrated maintained gates and fresh combined review.

## Native route extension and limitation

`test/dc_build_ui_smoke.sh` keeps its three existing routes and adds `cancel_before`, `cancel_circle` and `cancel_start`. All three added routes share the exact input prefix: hold physical A (RetroPad B), then in the exit routes press physical B or Start while A remains held. The before RAM must show A held across two input samples, unowned city Build, and the expected tool/storey. The after RAM must show Live with identical cash, full ground tile/floor/wall hashes, roof settings and world_stamp.

The existing AUTO_CITY/Build entry fixture remains explicit. `CIT_STAND=1` disables AUTO_CITY's unrelated scripted eastward stroll so returning to Live cannot stream the compared world. No new runtime hook, game-state poke, or substituted gameplay telemetry was introduced. This native route specifically covers the held-action early-return defect; owned-lot edits, carry/room steps and upper-storey mutation conflicts are the host gate's scope.

Local execution stopped before build or replay with:

```text
DC BUILD FAIL: no Flycast emulator
```

Neither the retained Dreamcast compiler nor runner/core is installed locally. Therefore no native PASS or screenshot-review claim is made here. Normal and candidate native CI must pass before release acceptance. The precise added timing/precondition checks have not been exercised locally and may need a fixture timing adjustment if CI establishes one; preserve the cash/world and exit assertions when diagnosing such a failure.

## Native verifier and bank identity

`test/dc_build_ui_verify.py` preserves the original editor-state and screenshot checks. It additionally checks complete 16MiB RAM, exact symbol sizes/bounds, held-button preconditions, exit state, before/after state, source stability, and receipts for retained ELF/disc/bank/RAM/images/routes/logs.

The Dreamcast Makefile's supported override is **BORE_TOUKEBOX_PS1**, as used by the existing candidate workflow. No BORE_TOUKEBOX_DC alias is introduced. The script normalizes an override path and exports it to make. The verifier requires 126 songs by default or 127 with that override, validates the actual console bank records, compares selected override bytes, and uses the existing packaged-music verifier to compare the GDI payload. Results contain song count, source commit and hashes, explicit compile flags, override identity, bank/catalog receipts and packaged-bank verification.

## Coordinator workflow integration

Host gate: `bash test/console_cancel_test.sh` in normal build/world-coherence, Dreamcast host steps and candidate/native-banks. Root confirmed these insertions and added Dreamcast trigger patterns `test/console_cancel_test.*` and `test/dc_build_ui_verify.py`; the existing smoke script trigger remains.

Normal native invocation:

```sh
source /tmp/dc/environ.sh
bash test/dc_build_ui_smoke.sh "$PWD/out-dc-build-ux"
```

Candidate native invocation:

```sh
source /tmp/dc/environ.sh
export BORE_TOUKEBOX_PS1="$PWD/candidate-package/port-candidate/ps1"
bash test/dc_build_ui_smoke.sh "$PWD/out-full-dc-build-ux"
```

Retain the following under each OUT (root confirmed both normal/candidate artifact wiring):

```text
build_ux_results.json
source-start.json
symbols.txt
build_*_ram.bin
build_*.ppm
*.log
*.route
rom/bore2_dc.elf
rom/bore2_dc.gdi
rom/track01.bin
rom/track02.raw
rom/track03.bin
rom/content/SONGS.BIN
rom/content/songs.inc
rom/content/selection.sha256
```

The committed user-facing/technical note is `docs/CONSOLE_CANCEL_2026-12-09.md`. It records current host results and native CI-pending status. Because this agent implemented Task 4, its report is not the final independent review.
