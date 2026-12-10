# DS interfaces and slower time — 2026-12-09

Source: [`b3d368233f55f60037a24ac062e1cc179f0d3d13`](https://github.com/masong0508-lab/bore2/commit/b3d368233f55f60037a24ac062e1cc179f0d3d13).

Release status: **normal and candidate DS builds verified; downloads available**. Both published-source DS jobs, archived-artifact audits and final ROM byte comparisons passed. All three triggered workflows completed successfully, including every cross-port candidate job. The [release record](ds-play-flow/2026-12-09/release/README.md) preserves the exact download identities, independent review and CI evidence.

## Downloads

| Edition | File | Bytes |
| --- | --- | ---: |
| Standard, 126 tracks | `BORE2-DS-2026-12-09-b3d3682.nds` | 22,544,384 |
| Separate 127-track candidate | `BORE2-DS-127-Track-Candidate-2026-12-09-b3d3682.nds` | 22,939,648 |

Use the standard edition for this DS update. Both files contain the same interface, time and stability changes. Their SHA-256 hashes and originating GitHub artifact IDs are retained in the [package manifest](ds-play-flow/2026-12-09/release/package-manifest.json).

## Everyday DS play

The Live menu now has four named sections and full-width choices. Start opens it; Up/Down selects a row, Left/Right or L/R changes section, A chooses, and B returns. Touch uses the same visible controls.

| Home | People | Activities | Game |
| --- | --- | --- | --- |
| Resume | Household | Career | Save |
| Furnish | Needs | Contacts | Settings |
| Build | Life goals | Games | How to play |
| Neighborhood | Traits | Jukebox | Save and title |
| | Lifetime wish | | |

The title offers Continue, New life, Create a Bore, Settings and How to play. Household lists all six possible members by name, identifies the controlled resident, and lets babies be inspected without taking control. Needs, goals, traits and lifetime wish open directly for the inspected member. Object and social interactions use named, paginated rows with pad selection; social choices retain relationship and personality context. Career and Games also support pad selection.

## Time settings

Open **Start → Game → Settings → Time**. Clock duration and passive need loss can be adjusted separately.

| Setting | Choices and behavior |
| --- | --- |
| Day length | 6, 12, 24, 48, **96**, or 192 real minutes per game day at 1×; 96 is the new default |
| Game speed | 1×, 2×, or 3×; fast-forward includes simulation, activities, clock and needs |
| Needs speed | Off, Slow, **Normal**, Fast; neutral non-social needs lose a point about every 40/20/10 seconds at 1× with Real time Off |
| Pause in menus | **On** by default; pauses household simulation in Live panels and Furnish/Build. Off allows those panels to continue. Settings and Title always pause |
| Real time | Explicitly follows the DS clock, catches up on resume, and retains its separate, much slower need-decay intervals |

At the new default, one game minute takes about four real seconds. Day length does not change ordinary walking speed or interaction duration. Social needs decay half as often; traits and deliberate action costs still apply. Needs Off stops passive loss and does not refill needs.

An older save on the former 12-minute default migrates to 96 minutes once. Other identifiable custom day choices retain their meanings. Existing simulation-speed and Real-time choices remain. Clock fractions and need-decay phase are saved, so reloading does not restart their timing.

## Stability fixes

- Map B/Start returns to the active life without regenerating the world or clearing ownership.
- Map travel carries the existing household instead of rebuilding the starter family. Returning home restores its stored furniture, walls and floors.
- Continue resumes the saved lot, member and storey directly. Native cold-load checks compare every member's saved position and persistent state before simulation advances.
- Save and title leaves only after a verified write. A failed write retains both the session and its current day/birth/death counters while refreshing storage metadata.
- Build A uses the validated action on the selected storey. Leaving an editor consumes stale touch/button input before it can paint, purchase or move the camera.
- The title no longer repeatedly repaints through a confirmation message, which previously left rows partially visible during development.
- New life asks before replacing an existing life. The prior save remains until the replacement is saved or autosaved. Delete requires two separate taps; the first preserves every save byte.

## Verification

Local verification passed all **38 maintained host steps**, including 156 pacing checks, 43 transition checks, 42 actual editor-frame checks, 139 font/layout checks, two real save-recovery failure cases, and 613 modal checks. The modal suite also passed 613 checks in the instrumented configuration.

The normal 126-track and separate 127-track playable ROMs each passed **65 native play-flow checks**. Each run retained 54 screenshots and 40 complete RAM captures. Other native gates passed for purchase/career/save, deletion, 70 modal-input checks, exact D78/D82 historical saves, stairs, furnished homes, town geometry, skating, character caching, cutaways, roofs and outings.

The six-member/upstairs replay uses a disclosed secondary fixture derived from the pristine release-ROM save, followed by ordinary controller and stylus input. The fresh fixture's completed-wish bitsets are zero; historical-save tests separately cover nonzero player wish bits. The persistent-save replay covers 8 KiB EEPROM. Physical DS/DSi timing, enhanced DSi mode and 64 KiB flash were not certified by these emulator runs.

Evidence: [source and host checks](ds-play-flow/2026-12-09/source-review/README.md), [local native acceptance](ds-play-flow/2026-12-09/native-local/README.md), [published-source CI and delivery](ds-play-flow/2026-12-09/release/README.md), and the [play guide](DS_PLAY_GUIDE.md).

## Updating a ROM

Keep your existing `.sav` and use Continue. Emulators may associate a save with the ROM's filename; retain the old name or explicitly attach the existing save to the new ROM. In-game save compatibility does not imply compatibility with emulator save states.
