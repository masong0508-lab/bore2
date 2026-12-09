# Console interface clarity and input ownership

## Intent

Continue the user's request to declutter BORE 2 and improve the console ports. This pass targets two reproduced usability problems in current main `72d67e5657ebb1ac2438ed45625e8bf24f958481`: crowded PS1/Dreamcast People screens with inconsistent exits, and DS/DSi modal menus that also operate or lose touch input to the camera. Keep existing gameplay and content accessible.

## Approach

The selected approach is a focused repair of existing screens and input routing, using each port's current drawing and controller conventions. A new universal UI framework would add memory and regression risk; removing menu actions would lose content. Neither is needed. The coordinator selected the implementation details under the user's standing instruction to continue improvements and publish verified work to main.

## PS1 and Dreamcast

The People directory must show all existing households and up to six members, with readable, non-overlapping name/type/count/settlement and member/job/activity text. Keep all three font looks and native controller glyphs. The household surname belongs in the detail heading; member rows need only first names. Preserve the displayed taxi price, actual trait-adjusted payment, address, and destination behavior.

Circle/B returns one level: detail to list, list to its calling screen. Start closes to live gameplay from either level, including an empty population. Clamp a remembered selection after loading or generating a smaller population. Never dereference a family on an empty list. L1/R1 moves one visible 13-row page, L2/R2 retains its 150-household jump.

The directory is modal and the simulation does not advance while it is open. Snapshot the bounded household prefix once on opening, and compute the five location totals in one population pass. Keep the existing single-total API for other callers and exact comparison. No population or save data is modified.

Planned expansion pages should show the gameplay preview, their unavailable status, and how to return to available content. Remove displayed overlay filenames, reserved save-byte counts and item codes from those pages. Keep all 25 cards, their underlying reservation metadata, installed-pack instructions, goals and rewards unchanged. Use "Planned" rather than implying a release date.

## DS and DSi

An open Menu, interaction popup, Contacts, Jobs, Songs, Travel, Crafting, Farm or minigame owns its input. Its pad and touch input must not orbit, tilt, zoom, change follow mode, or drag the live camera. This applies to the frame that opens or closes the modal as well as later frames. Opening Menu while the camera tool is active must hide its toolbar and route taps to Menu. Preserve the camera tool preference and camera position; clear stale drag state so closing a modal cannot resume an old drag.

All existing menu actions remain reachable. Preserve live camera controls outside modals, trait-page member selection, skating/minigame controls, and the independent title/options/create/map/buy/build control paths. Camera follow/smoothing and simulation cadence are unchanged.

## Constraints and acceptance

- Preserve save formats, generation, activity IDs, assets and the normal 126-track bank. The 127-track candidate remains a separate build and artifact.
- Preserve the stock PS1 2 MiB configuration and its 16,384-byte minimum heap/stack headroom.
- No claim of physical-console performance or FPS improvement without measurement. Counted reduction in directory scans is a separate result.
- Production-code host regressions must fail on the previous behavior and pass on the repair. Native console replays must preserve state evidence and screenshots of the affected screens.
- Build and verify PS1, Dreamcast and DS/DSi from one source commit; verify the separate candidate bank on the same source.
- Replace contradictory DS setup instructions with a short current entry point. Preserve historical development notes in a clearly labeled archive.

## Out of scope

Android 0.43 application changes, new platforms, large renderer redesigns, removing existing game features, and changes to soundtrack selection or save versions.
