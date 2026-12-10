# DS activities and console gameplay fixes · 10 December 2026

The [DS play guide](DS_PLAY_GUIDE.md) covers the controls, timing choices and save handling. The previous 96-minute default is unchanged. For slower days choose 192 minutes at 1×, or turn on Real time to follow the system clock. Passive pet food loss now obeys the same settings as the household. The save layout is unchanged.

## DS and DSi in DS mode

- Solid navy backgrounds and darker selected rows make the small labels easier to read. How to play includes two new pages covering shifts, promotions, pet care and jukebox controls.
- The title reads the same save slot as Continue. The top screen shows the controlled resident’s name, base portrait, funds, day and time even after leaving another character in the creator. It uses a neutral expression and omits hats. Without a save, it explains the two ways to start.
- A new order after a save or interruption between tiles returns the resident to a reachable tile center and then plans a route. New walls, furniture and missing upstairs floors still block movement.
- Name editing keeps both names in a draft until the player accepts them. One input handles each transition. Leaving the creator and starting play each have their own confirmation.
- Career lists all six jobs with entry titles and pay. The shift page gives a time window, pay estimate, rank and progress. A second shift on the same day is blocked even if the player changes jobs. Confirming resignation takes a separate deliberate input.
- Jukebox shows five selectable song names, a page control, a skip control, automatic playback and a switch between Classics and the archive. Walking up to an accessible jukebox opens this same screen. The normal bank has 52 Classics and 74 archive tracks. The candidate adds one Classic.
- Rex can be reached from Household or a dog bowl. Opening the bowl spends nothing. The feeding goal requires room for food and at least $5. The player can see food and funds before paying. Returning to a saved lot or traveling repositions Rex and preserves his food level. Seamless street crossings continue to shift his coordinates with the rest of the household.

## PlayStation and Dreamcast

Canceling a task keeps costs and gains that already happened during play. Only actual completion awards the final effects of homework, digging, care and calls. Taking control clears stale walking targets while leaving timed work already in progress with its resident. Furniture users look for an open neighboring square on the correct floor. A child checks that the desk still exists, is nearby and is free before starting homework. A child leaving for school or changing floors interrupts homework help. Crossing a city block no longer cancels ongoing activities when only a previously visited waypoint has left the area. Calls check the available funds. The traits table includes the outing action, fixing an out-of-range read during trips.

## Verification

The ARM9 link now aligns the start of the zero-initialized data section to 32 bytes. A linker assertion checks that its base meets the alignment required by its buffers. The toolchain template and overlay load addresses stay unchanged.

Both local DS release images were exercised through ordinary input with fresh EEPROM in melonDS. The creator and pet replays verified accepted and canceled names, duplicate purchases, a paid feed, a refused feed while full and cold Continue. The activities replay checks the visible menu state, pay and shift counts, selected song data and ARM7 playback. Physical hardware and enhanced DSi mode were not tested.

| Test | Scope |
| --- | --- |
| `ports/dsi/test/ds_activities_test.py` | 633 checks of career timing, pay, music selection, pet care and reachable furniture |
| `ports/dsi/test/ds_title_preview_test.py --sanitize` | 20 checks of saved portraits, multiple slots, cold starts, cancellation and incomplete records |
| `ports/dsi/test/ds_creator_test.py --sanitize` | 121 creator and keyboard checks |
| `ports/dsi/test/ds_activities_smoke.py` | 34 emulator assertions per edition across 28 checkpoints, including the last occupied song row |
| `test/console_action_test.sh` | 113 checks per console configuration with array bounds checking |
| `test/console_cancel_test.sh` | 364 PlayStation and 365 Dreamcast input checks |

The normal and candidate workflows build their own audio banks and run the same regression suites. The candidate is kept separate throughout packaging.
