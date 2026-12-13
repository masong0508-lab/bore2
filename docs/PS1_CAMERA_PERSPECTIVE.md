# BORE 2 — PS1 Third-Person Perspective / Near-Camera Coherence

**Implemented and merged:** [PR #8](https://github.com/masong0508-lab/bore2/pull/8), squash commit `0a54fa9bba264591cddd8e87d62c8ea406a4c409` (2026-11-21). This is a change to the **real PS1 game engine**, not a mockup.

## What changed

The PS1 previously used a fixed **230 px GTE projection focal length**, on a 320px-wide screen (~69.6° horizontal FOV), for every third-person and first-person camera. That relatively wide perspective exaggerates the apparent size gap between the near and far ends of skate rails, ramps, stairs, and buildings.

- **Third-person orbit camera:** uses **260 px** GTE focal length (~63.2° horizontal field of view) while the eye is moved away from the target by the same **260/230 factor**. This compensating dolly keeps the selected Sim/house at approximately the same on-screen size while reducing near/far perspective distortion. The implementation uses inexpensive integer math, does not edit geometry or world positions, and preserves manual camera zoom input behavior.
- **First-person:** retains the 230 px lens to preserve its established head-height/collision/near-plane handling.
- **Dreamcast:** retains its previous 230 px projection and camera distance, including the existing separate Dreamcast tighter-camera handling. It was compiled in CI after changing shared source files.
- **People-as-sprites and crowd LOD:** render-to-texture impostors temporarily scale the **current world focal length** instead of always using 230. They then restore the chosen world lens, preventing characters from disagreeing with the geometry in third person.
- **Safe context restoration:** the GTE projection returns to baseline 230 after the frame so that Build/Create/menus and other screens cannot inherit the third-person view. No new images, framebuffer allocations, save versions, heap allocations or gameplay collisions.

Implementation: `src/camera_lens.h`, `src/main.c`, `src/gfx.c`, `src/gfx.h`. Independent regression: `test/camera_lens_test.c` is a required host C99 check in the `build` workflow for PS1 and `-DBORE_DC`.

## Tested

- [PS1 disc + host world-coherence CI 44963154954](https://github.com/masong0508-lab/bore2/actions/runs/44963154954): both **success**. The host C99 camera tests passed at focal-subject distances 600–7000 units: distance-proportional lens framing, compressed near/far parallax, unchanged first person and unchanged Dreamcast behavior. PS1 base and pack discs compiled and were uploaded.
- [Dreamcast full disc CI 44963102464](https://github.com/masong0508-lab/bore2/actions/runs/44963102464): **success** for the shared `gfx.c`, `gfx.h`, `main.c` source changes. That run was on the last commit touching Dreamcast-relevant source; subsequent PS1-workflow-only commits did not alter those files.
- **Limits:** mathematical camera tests and compiling a disc do **not** prove that native in-game perspective, nearby walls, roof cutaways, collision camera, visibility or frame timing look correct. The initial native close-home lens comparison is now verified below; broader stair/ramp routes and ordinary PS1/PS2 hardware playthroughs remain pending. No DS lens change was made in this pass.

## Native verification added after PR #8

[PR #10](https://github.com/masong0508-lab/bore2/pull/10), squash `82f49a9`, adds a native 320×240 legacy/current lens comparison at one close-home angle sampled three times. Its final head passed [disc/world CI](https://github.com/masong0508-lab/bore2/actions/runs/44966694452) and [frozen native-camera CI](https://github.com/masong0508-lab/bore2/actions/runs/44966694552). Final RAM verifies matching seed, clock, camera and map data; all three CI image pairs match the manually inspected local captures exactly. This closes the initial screenshot gap, not the full matrix below.

The subsequent [active-lens consistency correction](PS1_PROJECTION_CONSISTENCY.md) fixes nearby and distant software projection paths that still used 230 while the GTE used 260. It includes real-function regression tests and same-lens close/wide/first-person native controls.

## Visual acceptance matrix (OW-004 / QA-002 / QA-009)

Capture the **same seed/lot/player state**, no scripted motion, and fixed light/time for the baseline main parent `dc54597c` and changed squash `0a54fa9`. For each: third-person orbit with 600 / 1500 / 3600 logical camera distances, front and side view of two stair facings, all three skate ramp kinds at two rotations, a long metal rail, a narrow indoor room, a staircase landing, first-person and an outdoor street corner. Preserve native 320×240 capture, camera HUD, FOV/eye positions, projected pixel bounding boxes, roof clipping, and two per-frame CPU/packet counters. Compare **object shape, continuity, placement and controlled movement**, not just how many pixels differ. Check same-viewport controls and FPS, and perform real hardware tests before claiming console-quality improvement.

Relevant scripts `test/ds.sh`, `test/ab.sh`, and `test/gviews.sh` use a DuckStation regression runner external to CI; do not claim these were executed in PR #8. The DS/DSi camera remains at its own 40° vertical view (and the corresponding picking equations); changing it will require matching its touch rays, HUD projection and proof with its native `DS_VISUAL_ATLAS.md` before merge.

## Further perspective tasks

- Compare fixed-camera captures and prevent **wall/roof occlusion regressions** at the new slightly farther eye location.
- If the PS1 outdoor/indoor trade-off is undesirable in a specific scene, implement validated scene-aware focal/eye constraints instead of undoing the whole graphical upgrade.
- Verify PS1's affine textured stair and ramp surfaces and close GTE near-plane clipping: a narrower lens reduces geometric exaggeration but **does not itself fix affine texture warp**.
- Apply equivalent level-of-detail shape and visual-picking contracts to DS, with real emulator captures and touch-pick tests; review Dreamcast's native PVR projection and geometry.

This is a verified **source/CI partial Milestone 0 change**, not a certified full 3D renderer replacement.

## The first view after Continue

The title menu can load the newest save immediately. Once the game switches to Live, it now draws the household. Drawing one more menu frame replaced the camera with the orbit used for the title scene.

The regular follow camera starts at the saved actor. On the family's city lot it faces the house from the street, as it does on move-in. The camera stays within the full-detail range for the player on PS1 and Dreamcast. Existing first-person and chase modes keep their own controls. No camera fields were added to the memory card.

These two 320 × 240 frames use the same PS1 card and controller sequence in DuckStation with OpenBIOS and 2 MiB of RAM.

| Before on `c777786` | After the camera change |
| --- | --- |
| ![A roof obscures the player after Continue](ps1_continue_roof.png) | ![Dixie stands at the front door after Continue](ps1_continue_door.png) |

To reproduce the controller check, build the PS1 `iso_lite` target and run `python3 test/ps1_home_continue.py build out-home` with the regression runner and SDK available. It creates a household on a temporary card, buys a home, saves, restarts and chooses Continue. It compares the household, finances, lot, player, camera position and angle between runs. Both sets of screenshots are available for visual review in the save compatibility workflow.

The same move-in, VMU save and cold Continue were also played in Flycast.

![Dreamcast Continue with the family visible from the street](dc_continue_door.png)

## Street visibility and household control

In AUTO, the camera checks the line from its eye to the player. A street building crossing that line drops to its lower exterior walls. Nearby roofs stay up, and the entered room still has its short doorway hold. A tree that crosses the line at the player's height steps out of the view, including its distant sprite. Full Walls, first-person mode and the roof preview keep their separate rules.

| Street view on `6ae72b5` | Updated AUTO view |
| --- | --- |
| ![The building covers Dixie at the stop](ps1_stop_before.png) | ![Dixie is visible on the sidewalk](ps1_stop_after.png) |
| ![A pine covers the player at wide zoom](ps1_stop_wide_before.png) | ![Dixie remains visible in the wider street view](ps1_stop_wide_after.png) |

The DuckStation captures use the same bus stop and controller sequence on a temporary copy of a v57 card. Only the player's starting coordinates were changed to put Dixie at the stop. The final angles and passing traffic vary slightly with frame timing. The screenshots show the sightline, while the stock controller run above tests a normal move-in and reload.

The distant model now uses the resident's leg, torso and head heights. Thin limbs survive the change in detail, and sleeves and hands follow the arm joints. Matching halves of the shirt or head share faces only where their exposed edges agree. The renderer tests in `bash test/projection_regression.sh` cover the sightline, roof hold, prop selection, terrain cache and 1,000 residents from all life stages.

### Switch Sim

On PS1 and Dreamcast, Wait now belongs to the resident. It stops walking orders immediately and lets an activity already underway finish. Taking control ends the wait. Continue restores the other residents' orders and hands the active resident back to the player. The original autonomy byte now also represents Wait. File size and the v57 layout stay the same. Earlier builds treat a waiting resident as having Free Will.

The controller test checks Free Will, Wait, a cold Continue and release back to Free Will. The two captures below show the same household after loading.

| After Continue | After releasing Wait |
| --- | --- |
| ![Moss is still waiting](ps1_wait_continue.png) | ![Moss is free to act again](ps1_wait_release.png) |

While the controller is idle at home, the active resident chooses strolls and conversation partners on the home lot. Residents there look for household furniture first and keep their search within the lot. An unattended player away from home can request a taxi for an urgent need. A housemate can no longer interrupt play by sending everyone home. A controller input cancels a pending automatic return.

![Dixie still at home after the Dreamcast VMU reload and idle interval](dc_idle_home.png)
