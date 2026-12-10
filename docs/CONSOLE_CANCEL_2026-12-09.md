# PS1 and Dreamcast cancellation behavior

Build Mode and the action menu now handle cancellation before an action can run. On PS1 the cancel button is Circle; on Dreamcast it is B. A simultaneous confirm/cancel press cannot purchase, paint, sell, place a door, change a roof, build a room or execute the selected interaction.

## Build controls

| Input | Result |
| --- | --- |
| Circle / Dreamcast B while moving furniture | Return the item to its original position; remain in Build. If the original position has become occupied, retain the existing sale-refund behavior. |
| Circle / B with a first room corner selected | Release that corner; remain in Build. |
| Circle / B otherwise | Return to Live. |
| Start | Return any carried item, clear the room corner and return to Live, including when an action button is held. |
| Triangle / Dreamcast Y | Keep the selected tool's existing action: furniture rotation, room undo, room fill/wallpaper or its existing exit. |
| Dreamcast LT+RT+Start | Keep the existing tool-selection chord; this maps to Select, not Start. |

Cancel and Done also take priority over cursor movement, camera movement, storey changes and tool selection in the same input frame. Normal held painting, furniture placement, room creation and controller chords continue to work.

In the action menu, Circle, Start and Triangle (Dreamcast B, Start and Y) close the menu before confirmation or selection movement. Ordinary confirmation and citizen submenus retain their previous behavior.

## Source and host proof

The production change is limited to `build_update` and `pie_update` in `src/main.c`, which PS1 and Dreamcast share. It changes neither save formats nor the action engine's completion/reward policy.

Run the actual-handler regression:

```sh
bash test/console_cancel_test.sh
```

The harness includes the production handlers and links the real world accessors, item catalog, prices, editor operations and Sim tile functions. It doubles audio, reward notification and the action-dispatch boundary. Dreamcast cases pass physical face buttons and trigger chords through the production pad translator.

The recorded baseline at `917f5a71f7d0982f970a763ab934c4cfd9036d87` failed 129 checks in each port. With the fix, PS1 passes 364 checks and Dreamcast passes 365. Coverage includes new and held action conflicts, unowned ground, upper-storey painting, doors, roofs, carried-item return/refund, room corner release, Start precedence, camera/cursor ownership, and normal building/interaction controls. Existing Build hint/layout tests and the 21-case Dreamcast pad mapping test also pass.

## Native replay and its scope

The maintained Flycast entry point remains:

```sh
source /tmp/dc/environ.sh
bash test/dc_build_ui_smoke.sh "$PWD/out-dc-build-ux"
```

It preserves the existing trigger-chord and standalone B-exit routes, then adds held-A plus B and held-A plus Start routes. The three added replays share their input prefix. The before snapshot must show A held across consecutive gameplay input samples on unowned city ground; the exit snapshots must show Live and identical cash, ground tiles, floor styles, wallpaper/facing, roof settings and world stamp.

The route uses the existing `AUTO_CITY` and Build entry fixtures. `CIT_STAND=1` disables the fixture's automatic eastward stroll, so returning to Live does not introduce scripted movement or world streaming. After entry, the route uses emulated physical controller input. Owned-lot edits, carried items, room steps and upper-storey conflicts are covered by the host regression; the native added route specifically covers the held-action early-return defect.

The checker retains source hashes, compile flags, ELF/disc/bank receipts, complete native RAM, screenshots and controller routes. It verifies the catalog and bank record count, selected override bytes and the bank payload packaged inside the GDI. The default is 126 tracks. For the separate 127-track candidate, use the existing shared-console override:

```sh
export BORE_TOUKEBOX_PS1="$PWD/candidate-package/port-candidate/ps1"
bash test/dc_build_ui_smoke.sh "$PWD/out-full-dc-build-ux"
```

The local development environment had no Flycast runner/core or Dreamcast compiler. Its attempted native command stopped with `DC BUILD FAIL: no Flycast emulator` before building or replaying. Native results therefore remain a CI acceptance requirement; the host results above do not claim native or physical-console proof.

For review, retain `build_ux_results.json`, `source-start.json`, `symbols.txt`, all `build_*_ram.bin`, screenshots, logs and routes, plus the retained ELF, GDI, its three track files and selected `content/SONGS.BIN`, `content/songs.inc` and `content/selection.sha256`. The JSON records each file's digest and size. Physical-console performance and broad interrupted-action rewards are outside this change.
