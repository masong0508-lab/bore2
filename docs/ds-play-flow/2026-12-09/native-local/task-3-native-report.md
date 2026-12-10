# Task 3 — DS native play flow and release verification

## Outcome

Both final release ROMs pass the new native acceptance gate: **65 checks with the normal 126-track bank and 65 with the separate 127-track candidate**. The ordinary purchase/career/save flow, Delete safety, modal input, both historical save readers, and all ten workflow instrumented native gates also pass.

The final acceptance runs use the frozen application source at `d4bd5b725fe892126fd5d46c351850115a44d62d`, with the test-only follow-up committed as `83788c3ef58d3690a287aed60647e2e49081d6f4`. Each play-flow manifest pins all 251 source/build/test input files, the complete selected bank, ROM, ELF and runner. Application source was unchanged between building the ROMs and executing these tests. Both ROMs have the same ELF hash.

No product source, workflow, README or release documentation was changed by this task. The root agent owns publication, CI collection and final delivery.

## Committed test changes

- `2b5c165eac7cce5a8992ab63d4e585b4a3642700`: new `ds_play_flow_smoke.sh` and independent Python evidence verifier; current native startup/menu routes translated to visible controls; historical writer/reader routes separated; modal assertions translated to the four sections and menu pause; full-byte Delete preservation and visible-row regression added.
- `83788c3ef58d3690a287aed60647e2e49081d6f4`: exact cold-load and Map-transition household comparisons, event/wish/position mutation checks, archived ELF, and accurate 8 KiB replay scope.

The historical writer still uses its original title geometry. Its current reader uses the visible Continue row and enters Live directly. The purchase replay's second emulator process now resumes the saved purchase; it does not attempt to buy the same item again on an already furnished saved tile.

## Release identities

| Artifact | Normal | Separate candidate |
|---|---|---|
| Tracks | 126 | 127 |
| ROM bytes | 22,544,384 | 22,939,648 |
| ROM SHA-256 | `054a2f2a4e2c1df39abe5a513f106729e13472cb08a81b2acd73c57372332544` | `cd895efc2b7d219c452f8b2ab2187e08d213413da5edee72ba4065c55e99deb4` |
| Bank SHA-256 | `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2` | `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b` |
| ELF SHA-256 | `498a5f7d4d64425e2870206053c139184d0c5655d40058945c981280ec963d53` | Same |

Normal output: `/workspace/scratch/afa59f52f896/ds-release-normal/`.

Candidate output: `/workspace/scratch/afa59f52f896/ds-release-candidate/`.

Each `play-flow/` directory contains `manifest.json`, `results.json`, full decoded `states.json`, the exact `bore.elf`, all four input routes, emulator logs, 54 native screenshot pairs (PPM and PNG), persisted EEPROM files, the original/initialized secondary save and its exact byte-edit record. Forty complete 4 MiB RAM captures per bank are retained as lossless gzip files with raw and compressed SHA-256 receipts in `ram-archive.json`. The verifier can reread those compressed files.

## What the real release-ROM replay proves

The pristine route starts with an empty save chip and uses the actual title, Map, live Menu, Household, settings and Help controls. It exercises touch and pad input, changes control to the second member, returns from Map with both Start and B, changes day length and needs speed independently, saves through Save and title, then opens a fresh emulator process.

The fresh process selects New life with a save present, observes the confirmation, cancels it, and taps the visible Continue row. Canceling and inspecting the loaded game leave the entire original EEPROM file byte-for-byte unchanged.

The clock measurements in both banks were identical:

| Observation | Native state |
|---|---|
| Default day | Index 4, 240 active ticks per game minute |
| Default measurement | Frame 300: minute 700, ticks 99, remainder 99; frame 1260: minute 704, ticks 1059, remainder 99 |
| Default measured difference | 960 active ticks for exactly four game minutes |
| Custom day | Index 5, 480 active ticks per game minute |
| Custom measurement | Frame 2640: minute 705, ticks 1374, remainder 60; frame 3840: minute 707, ticks 2574, remainder 300 |
| Custom measured difference | 1,200 active ticks; two whole game minutes plus 240 remainder ticks |
| Needs Off | All six need values for every member unchanged over those 1,200 live ticks |
| Menu pause | Active counter and clock unchanged while switching sections and opening Household |
| Settings | Active counter unchanged through day/needs/game-speed changes; HUD speed stayed synchronized |

These are emulated active-tick observations, not claims about emulator wall-clock execution speed or physical hardware performance.

For cold Continue, a real Start press is queued while the save is loading. The normal input latch opens Menu on the first Live frame. At the declared paused checkpoints, the verifier requires Menu open and exact equality with saved game minutes, active ticks and minute remainder. It then compares **every member's saved x/y, storey, names, age, appearance, all six needs, life data, creator data, trait IDs, lifetime wish, family links, personality seed, trait-event counters and completed-wish bits**. Target coordinates are intentionally excluded from exact restore comparisons because production `sav_apply()` cancels queued actions and resets the movement targets to the saved x/y.

- Pristine cold entry: saved and resumed ticks **2651**, minute remainder **377**, game minute **707**; zero simulation advance.
- Six-member cold entry: saved and resumed ticks **3007**, remainder **253**, game minute **708**; zero simulation advance.

Map returns are checked in declared three-frame transition windows. The first observed Live snapshot is selected, without falling back to a later snapshot. Its clock phases must exactly match the preceding paused Map state, and every member's x/y/storey and persisted progress must match. Actual selected frames were 1780 and 2020 for pristine Start/B, and 940 and 1220 for six-member Start/B. This avoids confusing legitimate autonomous movement after returning with restoration loss.

## Explicit secondary fixture

The pristine run remains unmodified. The separate six-member test starts from its actual release-ROM save, preserved as the origin. `fixture.json` records the origin, initialized save and ROM hashes, source hashes, all changed logical fields, and 37 exact raw byte-edit ranges. The original and resulting uncompressed save payloads are both retained. The fixture encoder roundtrips through the independent journal/CRC/RLE decoder and fits a normal safe-size 4 KiB journal entry inside the 8 KiB EEPROM.

The fixture adds three named members, including an age-one baby, distinct family links and life values, and a nonzero controlled adult on an actual first-floor landing. It derives object footprints from the production catalog, selects a clear lower stair/approach, adds a valid first-floor platform and leaves the stairwell empty. It does not merely set a storey flag on absent floor geometry. The retained original home did not have this upper platform; the fixture explicitly constructs it.

After initialization, only real controls are used. The six-row Household list selects the baby for inspection while leaving adult control intact, then returns inspection/control to the upstairs adult. Map Start/B retain all members and poses. Save and title followed by a fresh emulator Continue restores the upstairs adult and all persisted values. Actual Map travel moves the family to another generated lot; returning home restores the stored furniture, floors and walls. Arrival positions are intentionally allowed to change during travel.

The fresh-life fixture's completed-wish bitsets are zero. The equality and mutation checks cover those fields, but this run is **not evidence of nonzero completed-wish restoration for all six members**. The historical save gate separately exercises nonzero player completed-wish bits. Most additional members' trait-event fields also begin at zero; the disclosed snapshots show the exact values.

## Existing native regression gates

The normal release directory's `native-existing-results.json` records five successful gates:

| Gate | Result |
|---|---|
| Purchase, career, save/load | PASS; purchase retained and shift pays 80 |
| Delete safety | PASS; first tap preserves every EEPROM byte and all five title rows; second distinct tap deletes |
| Modal input | PASS, 70 checks; all camera/modal key and held-touch assertions retained |
| D78 historical save | PASS; exact historical writer, world generation 3 and trait checksum `1141753146` retained |
| D82 historical save | PASS; exact historical writer, generation 7 and the same written trait checksum retained |

Historical writers were built from exact published commits `02071f2bc0848358fb058f497486419a59392722` and `602f50aa018805dc02f2e59b07e471204b1dcef9`, using isolated detached worktrees. Only those temporary checkouts were removed after preserving their ROM/ELF, build logs and source receipts. Their output directories are `ds-native-old-d78` and `ds-native-old-d82`; current reader evidence is `ds-oldsave-current` beside them.

All ten workflow instrumented gates passed; aggregate receipt is `/workspace/scratch/afa59f52f896/ds-native-gates/results.json`:

- Island/stairs: all 16 interactions respond.
- Furnished homes: eight homes, 218 items, zero unreachable actions or age refusals.
- Town audit: 176 homes, 581 rooms, zero failures across the original and strict geometry/access checks.
- Skate playthrough: retained existing performance and geometry gates; minimum reported 29 fps, mean 29.88, peak 3,530 triangles in the scoped replay.
- Skate controls: reverse-stick braking and rail direction gate passes.
- Character cache: 72 independently decoded entries, zero packet/geometry cost mismatches.
- Visual atlas and temporal screenshot detector: both pass.
- Stairwell roof: current and historical fixture cameras match; upper floor remains open while the current roof covers the bedroom.
- Detached cutaway: all roof/storey cases pass with camera continuity.
- Venue outings: both sidewalk approaches and paid completion cases finish and pay once.

These instrumented ROMs are kept separate from the playable releases. The two release play-flow runs contain no game test hooks and never set `POKE`.

## Visual inspection and evidence rejection

Inspected final native title, full-width Home/People rows, Time settings and the six-member Household. All labels and controls are present. Useful review images are normal `play-flow/play_80.png`, `play_1340.png`, `play_2540.png`, `family_360.png`, and `title_one_tap.png`.

A separate short release-ROM visual replay taps Ronald's visible position in the ordinary starter home and then the visible Next control. Native telemetry confirms the real household social popup (`popup=2`, member 1) and selection moving from 0 to 5. The inspected first page shows Ronald's name, relationship context and five full-width choices. Source/ROM-pinned captures and the real input route are retained in normal `social-visual/`; `social_340.png` is the first page and `social_400.png` the next page. This is additional visual evidence, outside the 65-check acceptance count.

The preserved broken title-toast image fails the named-row visibility predicate; the fixed image passes it. A separate verifier false positive was corrected: a valid flat DS menu can have fewer than 20 distinct single-channel intensities. The PNG helper now counts full RGB colors to reject nearly blank captures, while the title/home/household acceptance checks still require text in every named row.

The final native gate also proves rejection of corrupted clock, control, menu-confirmation and telemetry values; mismatched RAM/telemetry; lost storey or x/y; and changed trait-event/completed-wish fields. Missing evidence, invalid save zero runs, malformed lengths/CRC, missing source symbols, a mismatched source/ELF/ROM/bank, or an incomplete selected music bank cannot produce a native pass.

An initial driver probe incorrectly pressed A after canceling New life, leaving New life selected. That preliminary failure is retained in `/workspace/scratch/afa59f52f896/ds-play-probe/play-flow/`; the corrected replay explicitly taps Continue. It was a test-input correction, not a product defect.

## Toolchain and scope

The repository's pinned DS SDK and melonDS source were restored through the maintained scripts. The host lacks root/sudo package installation, so official LLVM 18.1.8 packages were downloaded from the official package index, checked against its SHA-256/size metadata and extracted locally. Receipts are in `/workspace/scratch/afa59f52f896/ds-toolchain-local/packages.json`; the environment is `env.sh` there. Pinned melonDS core libraries were rebuilt without LTO because the archived GCC13 LTO objects could not link with the host GCC14. `/tmp/dsrun-current` uses the current repository runner with those rebuilt pinned libraries.

The runner's persistent save is **8 KiB EEPROM**, including both historical writer/reader runs. Physical cartridges, physical DS/DSi timing and 64 KiB flash behavior are outside this replay. Claims about source support for other save chip sizes belong separately in the project documentation.

The original destructive Map Start baseline and pre-fix title images remain preserved. No unrelated projects or source branches were deleted. Large complete RAM evidence was compressed losslessly; release ROM bytes and source receipts remain intact.
