# School community fair on the console HUD

| PlayStation before | PlayStation after |
| --- | --- |
| ![A resident profile, three notifications and a speech bubble cover the classroom.](school-before.png) | ![One notification shows Mabel +6 and Met Dex. The action prompt names Dex.](school-after.png) |

The live view keeps the middle of the screen clear for the player and other residents. The two bottom panels each use 29 of the 240 rows, down from 52. The left panel shows all eight needs. **Pause → Bore Panel → Mood** still shows each need by name with a full meter.

**Try it in your game.** Go to school during a weekday morning and complete **School community fair** near two available residents. The first name shows who earned the relationship gain with you. The blue text names the person they met. If no one is close enough, the activity still finishes and reports its usual result.

## Talking to a resident

Press **X** on PlayStation or **A** on Dreamcast when the action prompt names a resident. The interaction menu keeps the selected resident's profile visible while you choose what to do.

![PlayStation conversation menu with the selected resident's details underneath.](talk-ps1.png)

## Dreamcast

| In play | Talk menu |
| --- | --- |
| ![The Dreamcast A prompt names Vic in the classroom.](school-dreamcast.png) | ![Vic’s details appear under the interaction menu.](talk-dreamcast.png) |

## A shared acquaintance on Dreamcast

| Finishing the school fair | First conversation | Next conversation |
| --- | --- | --- |
| ![Dex earns six points and meets Ollie.](fair-guests.png) | ![Ollie says “Dex? I know them too!” while the want reward appears in the notification row.](fair-introduction.png) | ![Ollie talks about school. The view stays clear under the reward.](fair-follow-up.png) |

The fair gave Dex six relationship points with the player. Ollie earned none until the player spoke to them. Opening and closing Talk left Ollie a stranger. The first completed greeting earned ten points, including two for knowing Dex. The next earned Ollie's usual eight points. The separate **Want Done +1000** is the player's aspiration gain.

This Flycast test used the school view at 10:05 on Monday. The test started one fair, moved the player into range of the second guest the game chose, then called the normal Talk menu functions and recorded the scores. The game generated the people, selected the pair and chose both replies. The replay controls stay out of the game builds.

## Capture notes

The 320 × 240 frames came from a 2 MiB PlayStation running in DuckStation with OpenBIOS. The 640 × 480 Dreamcast frames came from Flycast. The previous HUD is from `fe99fbbe8a886c7df19a9036f9ccf8b6b6321563`. The original HUD comparison and Talk menus use the source in `df074a2`. Both replays used the same school and camera. The exact residents and timing vary as the simulation runs.

A local test used `AUTO_CITY` and the `AUTO_LOTS` school view (index 11), held the clock at 10:05 on Monday, and called `sim_outing_start(21)` twice, after 180 and 2,500 steps. The game generated and scheduled the residents, selected the guests and rendered the results. A controller confirm opened Talk after the second fair. The regular builds have no forced time, trip or activity.

Run `bash test/console_action_test.sh` to check single and shared completion, guest selection, prompt changes, message length, queue overflow, duplicate suppression and display timing on both console paths. Run `bash test/build_ui_hints_test.sh` for the live controller prompts in all three text styles with the shipped fonts.

## Performance on the PlayStation emulator

The ordinary bank was tested against the previous HUD on the same 2 MiB configuration. On the fixed ten-tile roof view described in the [rendering notes](../OPEN_WORLD_LIFE_SIM_ROADMAP.md#community-outings-and-console-rendering-2026-12-12), the mean HUD time fell from 42.05 to 39.11 horizontal blanking intervals per frame.

The moving replay followed slightly different paths. It averaged **12.97 FPS** with this HUD and **13.06 FPS** with the previous HUD. The new run crossed five streaming boundaries and the earlier run crossed four. Peak packet use fell from 55,520 to 47,588 bytes, with zero overflow frames in both runs. The release build left 21,516 bytes for heap and stack. These measurements do not establish physical console performance.
