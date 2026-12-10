# Task 2 — DS navigation and stable everyday play

## Outcome

Implemented the named DS Live hub, first-run and Continue flow, household and direct status access, paged object/social action lists, usable Help, and the destructive-transition fixes. The old Live menu grid and its hidden coordinate dispatch were removed. All existing Live menu actions remain reachable. Jobs and the Games entry screen also have visible pad focus and A/B/Start support.

Commit: `7fc20a8` — `Improve DS menus and preserve household play flow`.

Worktree: `/workspace/scratch/afa59f52f896/bore2/.worktrees/ds-flow`.

Base: `434d318f26441d770b0e27d91eb500ad812df0c6`.

## Product changes

- `ports/dsi/source/ds_menu.h`: named menu metadata, stable action identifiers, common full-width row and Back geometry. Four sections: Home, People, Activities, Game.
- `ports/dsi/source/main.c`: hub, household, Help, paged interaction lists, title and confirmation screens, pad routing, direct Needs/Life/Traits/Wish access, Map and editor safety, Continue and Save-and-title handling. Life and Needs now show the inspected household member's actual information, including babies.
- `ports/dsi/source/ds_games.c`: selected-action pad navigation for the existing Games choices; help now points to visible Furnish and town-venue flows.
- `ports/dsi/test/ds_play_flow_test.py`: extracts production transition helpers and runs them with narrow platform/storage stubs; validates real menu labels and Help wrapping against the shipped DS fonts. `--source` can run the preserved baseline paths.
- `ports/dsi/test/ds_modal_input_test.py`: exercises production input dispatch across every visible menu entry, household/help, action paging, Career, Games, and existing camera/Contacts/skating/minigame behavior.

### Stable everyday transitions

1. Map B or Start returns to the current Live session without regenerating the town, clearing ownership, dropping edited lots, or resetting the household. In the neighborhood editor, the first Back only closes that editor. First-run Back returns to Title when no lot exists.
2. Visiting another map lot uses the existing household-preserving `lot_go` path instead of `lot_reset`. All six members, their ages, needs, and life state remain. Arrival positions change through the existing lot-arrival path. Re-entering the same lot preserves the selected member and positions.
3. Continue loads the current saved lot directly, preserving the saved controlled member and storey. A missing or failed load remains at Title and never silently starts a new household.
4. Save and title leaves Live only after a successful write. Missing storage or a failed write leaves the live session available and gives an explicit message.
5. B cancels a pending placement, then leaves Buy/Build on a subsequent press. Start leaves immediately. Exit inputs are handled before painting or touch mutations. Build A uses `build_apply` and the active storey instead of writing the ground-floor array directly.
6. New life and Create a Bore ask whether to keep the saved life when a save exists, defaulting to Keep. Choosing the new life clears in-memory household/ownership/edited-lot state; the old save bytes remain until a later save or autosave. The established deterministic initial seed is retained for the current generator. The old generator upgrade path is retained.

### Input ownership and readability

- `live_modal_open()` includes the hub, household, Help, interaction lists, Career, Jukebox, travel/crafting/farming, games and Options. The closing frame remains modal, so held world/camera inputs do not leak through.
- Hub pad/touch actions use the same metadata and dispatcher. There are no hidden old-grid hit boxes.
- Object/social rows show their selected action. Selection resets on opening and clamps when availability changes; invalid object/resident targets close safely. Pad A invokes the same action mapping as touch; B/Start takes precedence over choosing.
- Fixed Live HUD controls are usable while camera mode is enabled. Camera dragging still requires a fresh press after a modal.
- The household list names all six members, shows the current controlled member, and identifies baby inspection. Selecting a baby changes inspected member without changing the controlled member.
- Full-width rows, tabs, hints and Help paragraphs are fitted or wrapped with the shipped fonts. The maximum People row ends before the help/hints/Back region.
- The title now redraws when input or message visibility changes instead of repeatedly repainting throughout a toast. Both title screens are composed through the existing off-screen buffer. The top summary shows the actual day instead of a hardcoded one-day label.

## RED / GREEN evidence

The baseline source was extracted from the exact base commit into `task-2-baseline.c`. The new harness's baseline adapters contain the original inline Map/title/editor paths, not alternative implementations.

### Baseline RED

`task-2-red.log`:

```
DS play transitions: 29 checks, 22 failures
```

Failures cover destructive Map Start, Map B failing to return, Map editor Back, first-home Back, six-member identity/age/need loss during travel, Continue detour and failed-load reset, failed or missing-storage Save-and-title exit, editor cancellation/exit, and upper-floor A modifying the wrong floor.

### Final host GREEN

`task-2-green.log`:

```
DS play transitions: 43 checks, 0 failures
DS flow layout: 139 checks, 0 failures
DS modal input: 609 checks, 0 failures
DS modal input (DSTEST): 609 checks, 0 failures
git diff --check: exit 0
```

The flow harness adds coverage for safe New life/Create confirmation and old-save preservation, unconditional in-memory edited-lot reset on actual new life, same-lot control/position preservation, sea rejection, all six household members, baby inspection, and removed/empty household selection. Layout coverage measures actual DS font widths and all Help paragraph wraps; it exercises row corners and blank/outside regions, rather than only checking text strings.

The modal harness preserves the previous camera/drag/minigame/skating/Contacts checks and adds pad and touch access to all 17 named menu entries, all new modal ownership cases, object/social paging and stale targets, Career take/work/quit, and Games entry actions. `DSTEST` and release extraction both pass.

### Native evidence completed before integration

- Native worker ran the rewritten real-ROM purchase/save/Continue route successfully: chair placement, 51 objects, $3410, direct Continue. Its real-ROM Career route pays $80. Its save-delete route preserves the save after the first distinct press and deletes only after the second. These routes are owned by Task 3 and will run again on integrated pacing + interface source.
- Native worker captured the named Title, Home, People and Household screens in `ui-layout-probe/`; all visible rows were inspected. Earlier Title output exposed a separate redraw problem during the Delete confirmation toast.
- Preserved the exact one-Delete route's before/after at `title-toast-before.ppm` and `title-toast-after.ppm`. Route: an existing valid save, touch `(64,174)` at frames 140–142, capture at frame 260. Before: most title choices absent. After: all five title choices and Confirm delete visible. The save retains its `BR2S` journal.
- Additional after captures at frames 160, 200, 240, 280 and 300 show all five rows while the confirmation toast appears and then disappears. They are in the worktree's `out-flow/title_toast_after*.ppm`.
- The visual-proof ROM was built successfully with the local SDK. ROM SHA256: `8af7f877dd684087dc26d524dbbd94d53bef7752470fd918449d0d2908d6574b`. ELF SHA256: `493e1568c63c8ab0e95749ed1e649184312b0977b179468a293971b9c01f52a9`. A final Games wording-only change from Buy to Furnish followed this capture; the final source build is recorded below.

`task-2-build.log` contains the native build output. The linker reported a `.bss` alignment warning; no save layout, music bank or linker changes were made by this task.

Final exact-commit SDK build succeeded for `7fc20a8ca37ae08308d4700fd2be374b6e560670`:

- ROM SHA256: `6fcc89ba2e601f32d96a71124b95928bde1494086bef1e108d4ba7a9d4781125`.
- ELF SHA256: `76eea3440768754fe049e26be65010dddb66db11a1eb2b047a73cdc22d8852a3`.

## Visible interface contract for native replays

Coordinates are logical 256×192 touch-screen pixels. Each hit box is inclusive at its origin and exclusive at its far edge.

| Interface | Geometry / controls |
| --- | --- |
| Live Menu | x104,y168,w48,h24; Start also opens |
| Hub tabs | x8+60×tab,y14,w60,h24, order Home/People/Activities/Game |
| Hub rows | x8,y38+24×row,w240,h24 |
| Back | x184,y168,w64,h24 |
| Household rows | x8,y20+24×member,w240,h24, up to six |
| Object/social rows | x8,y38+24×visible-row,w240,h24, five per page |
| Prev / Next | x8,y168,w48,h24 / x60,y168,w48,h24 |
| Title rows | x8,y28+25×row,w240,h24: Continue/New life/Create a Bore/Settings/How to play |
| Delete save | x8,y162,w112,h24; separate second press confirms |
| Keep saved life | x12,y112,w232,h28 |
| Start new life confirmation | x12,y148,w232,h28 |

Hub contents:

| Home | People | Activities | Game |
| --- | --- | --- | --- |
| Resume | Household | Career | Save |
| Furnish | Needs | Contacts | Settings |
| Build | Life goals | Games | How to play |
| Neighborhood | Traits | Jukebox | Save and title |
| | Lifetime wish | | |

Hub state is `(menu_tab, menu_sel)`, both preserved when reopening; the row clamps when switching to a shorter section. Up/Down selects a row; Left/Right or L/R switches section; A chooses; B/Start resumes. Object/social state uses `action_sel`, with page `action_sel/5`; popup identities remain object=1, household social=2, citizen social=3. Household popup=7; Help popup=8 with `help_page` 0–2. Title selects New life without a save and Continue with one, so initial A is meaningful on both paths. Career's original touch geometry and Games' original three full-width buttons remain compatible with their visible controls.

## Integration notes and practical limits

### Review follow-up: editor toolbar transition ownership

Follow-up commit: `71cab95` — `Stop DS editor work when toolbar changes mode`.

Independent review found that the first implementation guarded editor input only before `ui_down`. A touch on Live or Map could change mode and still let the old editor camera/draw block run. It also found that a new A press processed before that touch could paint the old floor immediately before leaving.

Added a regression that compiles the actual main editor branch and the actual visible toolbar dispatch prefix of `ui_down`, with narrow platform/render/simulation stubs. It exercises Buy and Build, both Live and Map destinations, simultaneous new A plus touch, both held zoom directions and both turn buttons. It verifies no floor/purchase mutation, no editor camera movement, no editor render-camera assignment, no remaining editor simulation/draw, and also checks that ordinary Build A still paints the active storey.

`task-2-editor-red.log` records **42 checks, 28 behavioral failures** against `7fc20a8`. `task-2-editor-green.log` records **42 checks, 0 failures**, alongside the unchanged **43 transition** and **139 layout** checks. Both modal configurations still pass **609 checks** each.

The fix handles only B/Start before touch, consumes stale held/pad input after a toolbar mode change, and evaluates all remaining editor actions only if the mode still is Buy or Build. Build A is processed after that touch decision. The existing Task 1 simulation call is unchanged; preserve it during the follow-up cherry-pick. A `pacing_reset` stub was added to the host extraction because integrated `new_household` now calls Task 1's helper.

The maintained final-ROM Delete gate initially rejected a complete named title because its generic PNG encoder counted individual color-channel values. Native worker confirmed the row assertions passed and repaired the encoder to count full RGB colors. This was a capture-checker false positive, not a recurrence of the rendering failure.

Rerun on the exact `7fc20a8` ROM passed: **DS DELETE SAFETY PASS: single tap preserved every save byte and all title rows; second tap erased it**. Output is retained in `task-2-native-delete.log`. The editor follow-up `71cab95` still requires the combined-source native build; its source changes do not alter Title.

- Task 1 owns pacing/options and the main simulation loop. Keep its `pacing_reset()` in `new_household()` when combining changes.
- Preserve this task's editor exit guard around the old editor body and Task 1's replacement of the editor `sims_step` loop. They are adjacent changes, not alternative behaviors.
- Preserve Task 1's `o_spd` synchronization in the HUD speed handler. This task widens the camera-mode exception to route all fixed HUD controls safely.
- The existing modal host test changed substantially here; combine Task 1's `o_spd` stub/reset and its three speed-persistence assertions with this version.
- No Sim/SavCore layout, serialized option order, save magic, soundtrack, generic lot-arrival mechanics or action costs were changed. No normal current-generator New life seed reroll was added.
- The integrated native time/pause/round-trip acceptance suite, normal and candidate builds, old-save gates and other platform checks belong to root/Task 3. Do not treat the host extraction or these pre-integration native checks as proof that those integrated gates have passed. No physical DS/DSi or enhanced DSi certification is claimed.
