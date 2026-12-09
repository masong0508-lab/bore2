# Task 2 report — DS modal input ownership

## Outcome and status

Implemented the DS repair in `ports/dsi/source/main.c` and added production-source host regressions plus a native replay that consumes the existing release ROM. Host verification is green. **Native DS replay is not run locally** because the DS toolchain, melonDS runner and saved core are unavailable; normal/candidate CI must produce the native acceptance evidence.

No commit, push, branch change or subagent spawn was performed. Only the assigned production file, new Task 2 tests, and Task 2 working evidence/report were written. Coordinator owns workflow integration and publication.

Product and native-test edits are frozen for review at these SHA-256 hashes:

| Owned file | SHA-256 |
| --- | --- |
| `ports/dsi/source/main.c` | `bef311ba309873a9a4fbbf4f816eda26bcf00110fb12a9ec8118db82aa238780` |
| `ports/dsi/test/ds_modal_input_test.py` | `0665e831ce961f3bc4dfa8d066ddaf78920fd4ab22928540e6c1efebbfb6a9f4` |
| `ports/dsi/test/ds_modal_input_smoke.sh` | `63f78187e67ca96fe316ad3b87fa6aad9d5ece3eef5df75e5ee3ab263126f9a3` |
| `ports/dsi/test/ds_modal_input_check.py` | `a59057379356a8e831dfbdb12be677bcef5696c4bf96b0ef05e0b8824f4dba90` |

Remaining concern: the new native route, exact-frame telemetry and screenshots still need actual CI execution and visual review on both release banks. No known host failure remains.

## Production changes

- Added the requested `static int live_modal_open(void)` ownership predicate covering Menu, every popup (including Contacts), Jobs, Songs, Travel, Crafting, Farm, minigames and `opt_on`.
- Added the requested `static int live_controls(int held, int down, int steps, int tx, int ty, int *forced)` dispatcher. The main Live branch retains the returned `down` mask, including existing B/A consumption for diagnostic hooks.
- B and Start are handled before touch. The dispatcher remembers whether a modal owned the entry frame, and returns after a modal touch or transition; closing a screen, selecting Buy/Build/Options, and opening a modal cannot fall through to live camera controls in that pass.
- Modal touch always reaches `live_touch` even while `cam_on` is set. The visible Menu HUD button also reaches `live_touch` while the camera is selected; world drags elsewhere retain their prior path.
- Camera tool preference, pan/follow preference, yaw target, tilt, distance and free camera position are preserved through the modal boundary. Suspended `cam_drag` is cleared, so a held stylus cannot resume an earlier drag after B/Start closes the modal.
- Removed the Contacts menu action's `cam_on = 0` reset. Contacts now preserves the same camera preference as the other screens.
- Camera toolbar and “Drag to look round” prompt use `cam_on && !live_modal_open()`.
- Menu navigation/actions, Songs navigation, Contacts navigation/call routing, trait-page member switching, live camera buttons/stylus tools and skateboard/minigame dispatch remain reachable. Nonmodal skateboard Select retains its existing follow toggle.
- The diagnostic X close-up zoom is inside the same live camera ownership block. Diagnostic Select+L+R camera cancellation has a before/after modal ownership guard; the existing diagnostic action hooks retain their consumed `down` behavior.
- Natural yaw easing, camera follow, simulation calls, step timing, save/data layouts, assets and soundtrack selection are unchanged.

The extraction also makes Menu pad navigation available while riding, with skateboard input suspended by the open Menu. No broader HUD refactor was made.

## Host RED → GREEN evidence

`ds_modal_input_test.py` compiles exact source bodies for the dispatcher, `live_touch`, `menu_do`, `open_opts`, `hit`, Contacts selection/touch, and the toolbar drawing statement. Peripheral UI effects, hardware trig and simulation entry points have narrow host stubs. For the old source, the script wraps the **actual inline dispatcher**, rather than failing because the new function is missing.

| Evidence file | Source / result |
| --- | --- |
| `task-2-red.log` | Initial unmodified production dispatcher: 485 checks, 369 behavioral failures. |
| `task-2-menu-touch-red.log` | First extracted repair before the coordinator's direct Menu-touch refinement: 486 checks, exactly one failure for the visible Menu touch while Cam is active. |
| `task-2-legacy-red.log` | Final 500-check suite against exact base `72d67e5657ebb1ac2438ed45625e8bf24f958481`: 375 behavioral failures, exit 1. |
| `task-2-green.log` | Final release production dispatcher: 500 checks, 0 failures, exit 0. |
| `task-2-dstest-green.log` | Final dispatcher compiled with `DSTEST`: 500 checks, 0 failures, exit 0. |

The suite covers each modal flag and each camera key separately; all 11 Menu choices through pad and touch; B/Start opening/closing, new/held touch and simultaneous camera keys; direct Map/Buy/Build/Options transitions; stale drags; Contacts row/page/call handling; Songs Select/Right; trait pages; live orbit, tilt, zoom, pan/follow/reset/done; skateboard dispatch and Select; and minigame close-frame ownership. It explicitly verifies Menu Left as well as Right (Left happened to be blocked already in the old Menu code).

Commands:

```sh
python3 ports/dsi/test/ds_modal_input_test.py
python3 ports/dsi/test/ds_modal_input_test.py --dstest
# --source PATH accepts a saved pre-fix main.c for behavioral RED proof.
```

Additional successful checks and retained raw logs:

- `task-2-contacts.log`: production persistent contact table/phone-call tests.
- `task-2-skate.log`: shared PS1/Dreamcast skate controller regressions and skate camera framing test. These supplement the DS dispatcher ownership regression; they do not represent a native DS skate run.
- `task-2-existing-host.log`: existing DS outing approach and building cutaway tests using production source.
- `task-2-harness.log`: native verifier synthetic self-test (one accepted state and 10 rejected mutations), shell syntax, Python compilation, and `git diff --check`.
- `task-2-main.diff`: production-file diff for coordinator review.
- `task-2-native-availability.log`: exact missing native tool paths and explicit NOT RUN status.

## Native replay contract for CI

New files:

- `ports/dsi/test/ds_modal_input_smoke.sh`
- `ports/dsi/test/ds_modal_input_check.py`

Invocation:

```sh
DSRUN=/tmp/dsrun bash ports/dsi/test/ds_modal_input_smoke.sh OUT [SELECTED_BANK_DIRECTORY]
```

The optional selected bank directory defaults to `BORE_TOUKEBOX_DS`, then `.bore2-generated/handheld`. It is a **directory**, not a 126/127 count. The script reads `OUT/bore.nds` and `OUT/bore.elf`, never rebuilds or changes them, and writes only `OUT/modal-input`. If the archived runner lacks RAMDUMP or DBGMEMSHOTS, the script relinks the current repository runner against the restored SDK core inside that evidence directory.

The replay uses 1,620 native frames, 18 screenshot checkpoints and eight 4 MiB RAM snapshots. It begins with the established Title/Map/Live route, enables Cam, switches to free camera through real Select input to isolate user camera changes from natural follow, opens Menu with Start, exercises Up/Down/Left/Right/L/R/Select/X/Y separately, taps Job, closes with B while the stylus stays held, then verifies a fresh drag and live zoom. It subsequently opens Menu by its visible touch button while Cam remains enabled, closes with Start while holding the stylus, and verifies another fresh drag. Simultaneous fresh press priority is also covered deterministically by the host suite; native close-boundary checks keep a continuous stylus hold to avoid depending on ARM7 touch acquisition timing.

Acceptance asserts actual Menu selection and ownership, unchanged camera values/preferences across Menu/Job/closing frames, cleared drag state, restored orbit/tilt/zoom, preserved live mode/camera preference, and advancing simulation minutes during the Menu interval. Native song initialization must report the selected bank's actual 126/127 count. Saved RAM is decoded by ELF symbol addresses and must match DBGMEM values at the same frames. Every screenshot must be a complete nonblank 256×384 capture; PNG copies preserve its exact pixels for review. The host suite verifies the actual toolbar predicate; native PNGs provide the corresponding visual review evidence.

Evidence schema:

- `manifest.json`: `commit`, `tracked_worktree_status`, `source_sha256` map, `rom_sha256`, `elf_sha256`, `bank_path`, `bank_tracks`, `bank_sha256`, embedded music offsets/size, runner hash, input route, screenshot/RAM frames and symbol addresses. The selected bank must exactly equal the bytes embedded at the ROM's patched music marker.
- `results.json`: `passed`, `method`, `commit`, `rom_sha256`, `bank_tracks`, `bank_sha256`, individual checks and screenshot names/hashes.
- `states.json`: labeled symbol values at each screenshot frame.
- `symbols.txt`, `route.txt`, `shots.txt`, `ram-frames.txt`, `dbgmem.txt`, `emulate.log`, `ram_FRAME.bin`, `modal_FRAME.ppm`, `modal_FRAME.png`, final `modal.ppm` and replay save.

The workflow worker has been notified of the CLI, directory and schema. Compare `rom_sha256` to the delivered normal/candidate NDS files, require `bank_tracks` 126 and 127 respectively, and review the Menu/Job and restored-camera PNGs before claiming native acceptance. This workspace provides no native execution or physical-console performance claim.
