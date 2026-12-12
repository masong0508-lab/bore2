# BORE 2 — Living Open-World Life Simulation Roadmap

Established 2026-11-21. **Status: proposed milestones, not an implementation claim.**

This document preserves the life-sim and open-world research as an actionable, version-controlled plan. It supplements [DESIGN.md](../DESIGN.md), [ROADMAP.md](ROADMAP.md), [HOUSING_DESIGN.md](HOUSING_DESIGN.md), [DSI_ROADMAP.md](DSI_ROADMAP.md), [DREAMCAST.md](DREAMCAST.md), and [PS1_PERFORMANCE.md](PS1_PERFORMANCE.md). Technical defects and verification are tracked in [PRODUCT_QA_AUDIT_ROADMAP.md](PRODUCT_QA_AUDIT_ROADMAP.md); sources and provenance are in [RESEARCH_AUDIT_NOTES_2026-11-21.md](RESEARCH_AUDIT_NOTES_2026-11-21.md).

## Vision: a town that actually lives

BORE 2 should let players steer a character, build a home, move neighborhoods, meet neighbors, raise a family, explore, create, take a job (or not), skate for fun (or perhaps turn it into a career), pursue optional stories, and encounter consequences from systems interacting. The world must keep its history even outside the current camera or lot. More terrain and more features do not automatically mean greater freedom.

**The five promises:**
1. **One coherent place.** Lot footprints, roads, heights, interiors, roofs, map, distant buildings, nearby geometry and collisions must agree.
2. **People who persist.** Citizens keep identities, homes, relationships, activities, schedules, needs and memories when out of view.
3. **Player agency.** No default mandatory career, skating progression or linear mission gating in free life/sandbox. Story mode can preserve its designed unlocks.
4. **Emergence.** Daily needs, money, jobs, friendships, mood, events, activities and world changes influence one another in ways the player can observe.
5. **Reliable play.** Stability, legibility, frame pacing and backwards-compatible saves take priority over adding more generated objects.

## Benchmarks and useful trade-offs

| Reference | Lesson to adapt | Do not copy blindly |
|---|---|---|
| The Sims 3 | Seamless-neighborhood illusion, visits across town, living routines, traits, opportunities and non-scripted goals. | Full-detail world simulation is expensive. Use near/far simulation tiers with state continuity. |
| The Sims 2 | Wants/fears, memorable household drama, personality, social interaction and strong object affordances. | Small separated lots make depth easier, but BORE 2 should maintain world identity across transitions. |
| The Sims 4 | Readable controls, character expression and accessible building. | Discrete zones need not erase offscreen consequences. |
| Stardew Valley | Local characters with recognizable schedules, places, attachments and long-term changes. | Adapt relationship/schedule structure rather than unrelated farming genre mechanics. |
| Paralives / inZOI | Modern comparison points for customization, spatial design and presentation. | Verify exact current feature sets and target feasible systems on PS1/DS/Dreamcast. |

The distinctive BORE identity remains: direct 3D control, voxel people, original GBA assets/music, recognizable characters, odd humor, aspiration/wants/fears and substantial PS1/handheld-compatible systems. The repository already documents world generation, houses, lives, stories, items, traits and ports; this is an improvement plan, **not a request to rebuild completed features from zero**.

## Milestone 0 — World coherence before expansion (P0/P1)

- [ ] **OW-001 Shared world contract:** define canonical generation/version/seed, road class, height, lot footprint and facing, room/floor/roof footprint, entrance, object occupancy and saved edits. Map, far view, near world, interior, pathfinding and collision use compatible facts.
- [ ] **OW-002 Invariants:** use existing host lotsim/townmap, road tests and per-port scene audits to catch floor-over-floor bleed, floating houses, absent floors, unsupported roofs, off-road furniture, inaccessible entrances, stairs without a reachable destination, missing essential fixtures, overlapping objects and incorrect north-facing lots.
- [ ] **OW-003 Same-location visual atlas:** save native-resolution PS1/DS/Dreamcast captures for map, street, overhead, interior and distant view at identical seed/lot/time. Compare layout and occlusion, not pixel identity across different hardware.
- [ ] **OW-004 Camera and interaction clarity:** room cutaway, near-plane, perspective warp, profile/scale consistency and controls must show where the player can walk and act.

**Exit:** every selected seed passes documented geometry/route invariants; common lots are recognizably the same across maps and cameras; old-generation saves still produce their original towns.

### Milestone 0 checkpoint — automated world-coherence gate merged (2026-11-21)

**Completed safeguard, not the entire milestone:** [PR #3](https://github.com/masong0508-lab/bore2/pull/3), squash commit `63a2d2e`, installs [test/world_coherence.py](../test/world_coherence.py) as a blocking host test in the PS1 build workflow. Against world generations **7 and 8** and three seeds (`1`, `0x5EED1234`, `0xC0FFEE`), the checks covered **11,557 lot-check instances in 12 tests, 0 mismatches** for main-house bounds, planned doors/drives, and non-home building footprints shared with the map/far renderer. The underlying host audit now recognizes the existing complete 2×2 backyard sheds as intentional *secondary* structures; malformed or unexpected walls still fail. All six parser guard tests passed.

The [DS/DSi neighborhood audit](../ports/dsi/test/ds_town7_audit.sh) now fails its exit status when it finds invalid geometry or cannot build/emulate. The handheld build workflow requires that audit. Its verified run checked **162 homes** with **zero** missing essential fixtures, overlapping objects, unreachable rooms, bad doors or stair/loft geometry. PS1 disc build and packaging also passed. [Host/PS1 CI evidence](https://github.com/masong0508-lab/bore2/actions/runs/44956101766) · [DS CI evidence](https://github.com/masong0508-lab/bore2/actions/runs/44955879489).

**Still open:** canonical shared world facts across every renderer (OW-001), native-resolution map/near/far photo atlas (OW-003), interactive camera/occlusion validation (OW-004), all generated floor and collision edge cases, full hardware testing. This checkpoint adds **testing and audit correctness**, not a claim that gameplay graphics or all world-generation bugs were fixed.

### Milestone 0 checkpoint — DS graphics coherence and native screenshots merged (2026-11-21)

**Real rendering fixes:** [PR #4](https://github.com/masong0508-lab/bore2/pull/4) (squash `2b0177d`) makes planned DS neighborhood lot previews respect actual street bits, preserves complete upper floors outdoors when *Roofs: Hide* is selected, and gives the lower L-house garage wing matching materials and a roof across preview/distant views. [PR #5](https://github.com/masong0508-lab/bore2/pull/5) (squash `180dd51`) ties roof and storey cutaways to the **controlled Sim**, not unselected household members; it also avoids redundant multi-Sim enclosure scans. Native host C99 geometry regression, DS build, purchase/save/load, stair/island/home interaction, 162-home audit, world coherence and PS1 disc build passed on the respective heads.

**In-game visual evidence:** [PR #6](https://github.com/masong0508-lab/bore2/pull/6) (squash `0749482`) adds [the DS native screenshot atlas](DS_VISUAL_ATLAS.md). The verified [melonDS run](https://github.com/masong0508-lab/bore2/actions/runs/44958873981) captured **three** generated-home views in Cutaway and Always modes at frames 345/385/425, all at 256×384 native paired-screen resolution. Their gameplay-screen differences were **31,442 / 35,403 / 40,484 RGB channels**; the actual images were manually checked and show furnished interiors in Cutaway and roofs in Always. An earlier draft captured two pre-tour frames and was corrected before merge. The checked branch's DS ROM/test suite, host consistency and PS1 packaging jobs passed. The atlas is now a CI release gate, not a proof of exact visual parity across hardware.

**Still open:** OW-001 canonical shared facts across all renderers; OW-003 matching-location PS1/DS/Dreamcast map, near/far and first-person captures with coordinates; OW-004 all camera/occlusion edge cases; PS1 and Dreamcast native graphics/performance measurements and actual hardware. Do not mark all of Milestone 0 DONE.

### Milestone 0 checkpoint — DS skate ramps, stairs and perspective coherence merged (2026-11-21)

**Player-visible engine work:** [PR #7](https://github.com/masong0508-lab/bore2/pull/7) (squash `21d5793`) improves DS kicker/launch/quarter-pipe meshes from 2/3/4 to 3/4/5 surface chords; keeps actual stair-tread silhouettes at lower detail instead of a floor-tall opaque block; restores two PS1 fixed-facing kicker placements as correctly turned, rideable DS objects; and draws a coherent low-polygon skatepark across the neighborhood lot/map and distant view instead of trees/a generic crate. The skating collision surface cache now invalidates when Build mode moves or rotates obstacles, even when object count stays fixed. All changes preserve save structure and use the existing display-list/geometry caches. [Full code, repro and caveats](DS_SKATE_GEOMETRY.md).

**Verified integration:** [DS CI run 44962316808](https://github.com/masong0508-lab/bore2/actions/runs/44962316808) passed C99 geometry tests, ROM, purchase/save/load, stair/island routes, furnished-home interactions, **162-home audit**, prior roof/cutaway atlas and new skating emulator route. The corrected `-DAUTOSC=41` replay remained on-board across **17 samples**, changed rider coordinates by **6,233 X / 6,490 Z units**, measured **30 fps min/mean/max** on that emulated run, and captured **three** manually checked 256×384 skatepark frames. The model's peak `polys_last` was **3,788 counted triangles** (below the test's 4,096 threshold), not an actual handheld GPU certification. The first attempt accidentally captured a house because its RAM-poked scene failed; the final test fixed that timing. [PS1 packaging and world-coherence CI](https://github.com/masong0508-lab/bore2/actions/runs/44962316836) also passed.

**OW-004 partial, not complete:** still compare identical map/street/lot and actual riding perspectives across PS1, DS/DSi and Dreamcast. In particular measure close-up field-of-view distortion, floor/camera clipping, shadow/occlusion, stair access under all facings, and rider landing/grind results on physical hardware. The DS polygon and frame numbers reflect an emulator run only; leave the broad Milestone 0 checklist open.

### Milestone 0 checkpoint — PS1 orbit lens and near-perspective math merged (2026-11-21)

[PR #8](https://github.com/masong0508-lab/bore2/pull/8) (squash `0a54fa9`) adds a measured narrower third-person PS1 GTE lens (**230→260 px**, ~69.6°→~63.2° horizontal FOV) and proportionally increases camera distance (**260/230**) to preserve the focal subject's size while reducing foreground/background perspective exaggeration on steps, ramps, rails and people. The impostor sprite pass now uses/restores the same world focal, and the GTE resets to baseline at the frame boundary for menus. **First person and Dreamcast are unchanged**. There are no new image/VRAM/save/heap allocations or polygon increases. Exact formulas, source files, repro and further acceptance work are in [PS1_CAMERA_PERSPECTIVE.md](PS1_CAMERA_PERSPECTIVE.md).

**Verified:** [PS1 disc/host CI 44963154954](https://github.com/masong0508-lab/bore2/actions/runs/44963154954) passed disc packaging, existing seed/lot coherence and new PS1/DC C99 camera projection/parallax tests. [Dreamcast full compile 44963102464](https://github.com/masong0508-lab/bore2/actions/runs/44963102464) also passed for the affected shared source. **Still open (OW-004 / OW-003):** identical-seed native 320×240 DuckStation camera/lens screenshots, cramped-room/roof-cutaway tests, PS1 affine texture warp at near planes, and handheld/real-console FPS/camera validation. A mathematical parallax improvement is *not* proof that every rendered staircase is visually fixed; this remains a partial milestone.

### Milestone 0 checkpoint — DS horizon touch/3D camera target coherence (2026-11-21)

[PR #9](https://github.com/masong0508-lab/bore2/pull/9), squash `8d3d3a7`, corrects a real Live-mode ray-plane picking bug: near-horizon or upward 3D screen touch rays could intersect the active floor **behind** the camera (`t<0`) yet be accepted as a walking/item target. The new `ds_touch_plane_hit` guard rejects negative, parallel and implausibly far intersections before any cell is selected; valid floors/stairs/upper storeys retain their old coordinate mapping. The 2D Build/Buy plan isn't altered; no per-frame computation, new assets or save changes. [Repro, code and limitations](DS_TOUCH_RAY.md).

**Verified:** [DS ROM/emulator CI 44963841329](https://github.com/masong0508-lab/bore2/actions/runs/44963841329) passed the native C99 forward/reverse/upstairs/horizon tests, purchase/save, stairs/island, furnished-home interactions, **162-home audit**, skatepark playthrough and 3-house visual atlas. [PS1 host/disc run 44963841433](https://github.com/masong0508-lab/bore2/actions/runs/44963841433) passed. **Still needed:** explicit tap-on-horizon **emulator marker/coordinate screenshots**, and broader camera/perspective alignment across native DS, PS1 and Dreamcast. This addresses one OW-004 interaction failure, not full scene rendering quality.

### Milestone 0 checkpoint — speed-aware PS1/Dreamcast skate chase framing (2026-11-21)

[PR #11](https://github.com/masong0508-lab/bore2/pull/11) (squash `e809132`) improves actual skating playability framing on the shared **PS1 and Dreamcast** third-person camera. It now looks from 0 units ahead while stationary/manual, through **128 units** at skating speed 22, to a **240-unit maximum** at high speed (less than one 256-unit tile), aligned with the actual board travel direction. The existing frame-time-aware focus smoother manages acceleration/dismount; no new allocations, scenery omissions, ray casts, save fields or physics changes. First person and DS cameras are untouched. [Implementation and caveats](PS1_SKATE_CAMERA.md).

**Verified:** [PS1 disc/world/host CI 44964964631](https://github.com/masong0508-lab/bore2/actions/runs/44964964631) and [Dreamcast full build 44964924189](https://github.com/masong0508-lab/bore2/actions/runs/44964924189) passed; the deterministic speed/cap function has a C99 regression. **Still open:** gameplay screenshot showing a kicker/rail earlier in the view at multiple pitches, physics landing/grind timing, ordinary PS1 and Dreamcast native frame times. This advances OW-004 but is not final camera/perspective certification.

### Milestone 0 checkpoint — all-port skating controls and DS render budgets (2026-11-21)

[Implementation and evidence](ALL_PORTS_PLAYABILITY_2026-11-21.md): reverse-stick braking now works and north/south rail attachment preserves travel direction in PS1, Dreamcast and DS. The DS roof renderer covers enclosed upstairs stairwells while leaving their floors open. Exact character-cache costs, budget-aware cache invalidation and optional street-detail limits keep the tested skate scene within its existing geometry gate. Production controller tests, native per-port skating and native DS packet decoding verify these changes; the DS steady skating samples measure 30 FPS in the emulator.

This advances OW-004 and adds safeguards for OW-002/003. It leaves the broad milestone open: complete map/near/far location parity, every building/camera case, physical consoles and enhanced DSi need further evidence.

## Milestone 1 — People with lives, not moving scenery (P1)

- [ ] **OW-101 Stable citizen state:** home, household, location, needs, work or school commitment, personal schedule, relationships, relevant memories and current task remain consistent across travel, load and time skip.
- [ ] **OW-102 Tiered autonomy:** near citizens have full navigation and interactions; offscreen citizens update schedules and important events cheaply. Give known contacts and story-critical citizens priority, as the performance notes already recommend.
- [ ] **OW-103 Social consequences:** friendships, rivalries, invitations, family moves, work, mood and significant events should feed at least two systems (e.g. a social memory affects a later invitation).
  - 2026-12-12, partial progress. Shared outings now name the neighbor and show the relationship gain on both consoles and DS/DSi. A full handheld contact list still allows a nearby existing contact to join. Android lets the player choose a guest and previews the capped gain. Admission respects the guest's schedule, planned meetups and contact limits. This uses existing relationships and save formats.

- [ ] **OW-104 Interruption recovery:** if a path becomes blocked, an object is taken, a shop shuts, a conversation ends or a story begins, NPCs replan without hanging, duplicating or teleporting through geometry.

**Exit:** a complete in-game week with representative households and 100+ citizen stress scenes has no stuck critical actors, inexplicable identity changes or save/load divergence.

## Milestone 2 — Open-world opportunity, not mere acreage (P1/P2)

- [ ] **OW-201 Neighborhood identity:** distinct but coherent housing, shops, parks, job sites, skate areas, landscape and street patterns. Build on world generations 7 and 8 instead of random scattering.
- [ ] **OW-202 Functional destinations:** each destination offers reasons to visit, services/actions, relevant NPC presence, opening hours where appropriate and feedback after interaction.
- [ ] **OW-203 Optional careers and stories:** preserve story missions as chosen scenarios; free life should allow hobbies, skating, creation, friendships, family, work or aimless wandering without forced career classification.
- [ ] **OW-204 Persistent consequences:** returning after time passes should preserve renovations, family changes, purchases, social outcomes, scheduled visits and world edits.
- [ ] **OW-205 Travel continuity:** roads, traffic, doors, entrances and world/lot transitions should follow the same map and navigation information.

**Exit:** a player can create a multiday personal story through three distinct destinations with no mandatory mission chain, fake/nonfunctional venues or inexplicable resets.

## Milestone 3 — Rich systems, easy to understand (P2)

- [ ] **OW-301 Usable Build/Buy/Create:** clear categories, functional previews, valid placement and rotation, readable object affordances, consistent character/hair/outfit appearance at multiple camera angles.
- [ ] **OW-302 Readable interaction UI:** the phone, map, pie menu, traits, household panel, saves and DS dual-screen controls should give obvious labels, focus, feedback and recoverable exits.
- [ ] **OW-303 Events that propagate:** parties, promotions, rejection, bill trouble, home moves, new neighbors or other events change mood, social patterns, wants/fears, relationships or opportunities.
- [ ] **OW-304 Replayability from systems:** seed, neighborhood structure, life stages, traits, relationships and household context should produce distinct decisions without huge per-scenario code trees.
- [ ] **OW-305 Distinctive presentation:** improve animation transitions, silhouettes, scene lighting and scenery without removing functional geometry or introducing heavy per-frame work.

## Milestone 4 — Port-specific fidelity and release quality (P1–P3)

- **PS1:** retain real 2 MB compatibility and optional 8 MB mode; target 30 fps, with historically documented ~20 fps city and 25 fps interim improvement requiring current remeasurement. Protect overlay/packet buffers, memory margin and ordered-table constraints; tune draw distance and model complexity without hiding essential rooms/props.
- **DS/DSi:** preserve 256×192 two-screen clarity, ordinary DS limits, deterministic rooms and roofs, efficient geometry, readable UI and music timing. Real hardware and enhanced DSi variants need their own verification.
- **Dreamcast:** stronger rendering/fog/depth, larger scenes and input flexibility are opportunities only after parity, VMU save roundtrip and actual GPU/CPU profiling. Emulated FPS is not a real-console guarantee.
- **Future 3DS/others:** first establish build, storage, graphics, input and save tests; then scope parity honestly.
- **All ports:** share state and rules, not incompatible graphics shortcuts. Maintain prior-save migrations and deterministic world versions.

## Suggested next implementation pass

1. Reproduce the open items in PRODUCT_QA_AUDIT_ROADMAP.md on the latest main commit; close stale historical failures already fixed.
2. Build a cross-port seed/location screenshot and room/door/roof test baseline (OW-001–004).
3. Fix reproducible visual/geometry/path failures *before* increasing density or view distance.
4. Instrument and protect current PS1/DS/Dreamcast FPS, memory and save compatibility.
5. Prototype one block, five named citizens and one full day of tiered autonomy before simulating the full population more deeply.

## Updating the document

For each OW item record **status, responsible port(s), issue/PR, tested commit SHA, reproducible demonstration, acceptance test and current blocker**. Only mark completed after the code is merged, the relevant tests pass and a native screenshot or playthrough demonstrates player-visible changes. Keep the existing port histories; update this cross-cutting plan rather than deleting older findings.

**Rule:** coherent world → dependable saves/tests → autonomous people → meaningful places → added breadth and polish.

### Local rendering measurements, 2026-12-12

Compared with main `6e5f2ca7e809fe5784b4e08637985a6c47bd2a72`, ordinary 127-track bank, DuckStation/OpenBIOS, stock 2 MiB. Use `test/ps1_stream_motion.sh` for the 7,200-vblank seeded city replay. No speed or radius override was applied to that replay.

| Measurement | Before | After |
| --- | ---: | ---: |
| Mean emulated FPS | 12.32 | 12.72 |
| Mean world time in horizontal blanking intervals | 863.19 | 846.50 |
| Mean detail radius in tiles | 5.06 | 5.06 |
| Window crossings | 4 | 5 |
| Frames with packet overflow | 0 | 0 |
| Peak packet bytes | 51,184 | 50,280 |

The replay advances with game timing, so the two runs cover slightly different streets. For a controlled comparison, a separate `AUTO_CITY=1 AB_LOCK4=1 AB_FREEZE=150` replay ran for 5,200 vblanks. Mean world time fell from 697.83 to 674.45 horizontal blanking intervals. The same street image appeared one game frame earlier in the new build. The baseline capture at script tick 5,000 matched a capture at tick 4,994 byte for byte. These samples do not establish hardware performance or meet the 30 FPS goal.

`bash test/projection_regression.sh` compares the emitted ground packet fingerprint with the baseline over 46,200 lens, slope, fog and clipping cases. It also covers mixed terrain cache hits at the window boundary and checks that skipped building runs stop at courtyards and adjacent owners.

### Community outings and console rendering, 2026-12-12

Finish **Library volunteer** with two eligible neighbors. The community session can introduce them or acknowledge a reunion. The main guest keeps the player relationship reward. The second guest only enters the existing peer history. Ordinary social activities still award one guest and leave peer history alone.

PlayStation, Dreamcast and DS/DSi check the same block and a four-tile radius at completion. They share the street encounter cooldown and the existing four-pair save record. Android keeps the full-session guest list when a player selects a guest, checks who stayed to the end and records at most one meeting per pair per day. The native and Android save formats are unchanged.

Run `bash test/console_action_test.sh`, `python3 ports/dsi/test/ds_services_test.py` and the Android `VenueAttendanceTest` for guest choices, cooldowns and rewards. The native peer save tests also cover a reunion after loading a meeting with a partially elapsed cooldown.

The PS1 and Dreamcast renderer skips runs of outdoor tiles beyond the detail area, shares roof-height calculations and keeps the unaligned copy path out of ordinary projection. `bash test/projection_regression.sh` compares slopes with four independent heights, checks gable edges and overhangs up to the map boundary, and compares projections and bounding boxes for aligned and short-aligned arrays of 0 through 37 vertices.

The ordinary 127-track PS1 build was measured against `2781969c0d8c2748fe5b0e7eb59374b8ebc181af` in DuckStation/OpenBIOS with 2 MiB. The seeded walking replay uses default timing. It crossed five streaming boundaries before the change and four afterwards, so the two runs cover different distances.

| Walking replay | Before | After |
| --- | ---: | ---: |
| Mean emulated FPS | 12.72 | 13.06 |
| Mean world time in horizontal blanking intervals | 846.50 | 794.78 |
| Mean detail radius in tiles | 5.06 | 5.05 |
| Peak packet bytes | 50,280 | 55,520 |
| Frames with packet overflow | 0 | 0 |

The release executable left 21,260 bytes for the SDK heap and CPU stack. The People test build left 17,588 bytes, above the 16 KiB minimum. The PS1 performance goal remains 30 FPS. Physical hardware timing is still unverified.

For a fixed view across the roofs, use `AUTO_CITY=1 AUTO_TOWER=1 AB_LOCK4=1 AB_FREEZE=150 AB_NOSHED=1` for 5,200 vblanks. Both builds held a ten-tile detail radius. Mean world time fell from 971.65 to 927.76 horizontal blanking intervals (4.5%). The faster replay reached the same images earlier. Sampling the baseline at script ticks 4,850–5,099 and the new build every five ticks from 4,180 through 4,880 yielded 43 distinct byte-identical PNG pairs. Baseline tick 4,850 and new tick 4,460 both gave SHA-256 `19d4e9366efbb1de4531ea109a3d0c450667586481aff880ee268978ff3e1c2c`.

### Remembering a mutual acquaintance, 2026-12-12

Try **Library volunteer** with two available neighbors you have yet to meet. Only the primary guest gets the relationship award. Save while the guests are still nearby, reload and use Talk on the other guest. On Android choose Say hello in person. A successful first greeting can name the mutual contact and add two relationship points on PS1, Dreamcast and Android, or one on DS/DSi. The player needs a positive relationship with that contact. Later greetings use the ordinary rules.

When choosing a companion, a community guest prefers someone they have met, then a local they can meet for the first time if the familiar pair is still cooling down. The player's choice on Android and the usual primary guest ranking on consoles stay intact. The native versions check availability at completion. Android checks the entire session. On PS1 and Dreamcast, students can join community events at their own school. Staff on duty are unavailable.

The native four-pair record and Android's sixteen-pair history remain bounded. A repeat meeting buys more time under pressure, and a new arrival cannot evict an active cooldown. On native builds the extra retention is 16 scheduling slots per reunion, capped at two extensions. On Android it is three game days per reunion, capped at six days. These are replacement preferences when the history is full. A record can remain indefinitely when there is space. No save version changed.

For OW-101 and OW-103, run `bash test/console_action_test.sh` for live actor synchronization, repeated loads across 160 identities, name and price formatting, passing greetings, and scheduled attendance. Run `python3 ports/dsi/test/ds_services_test.py` for handheld routes and introductions. Android's `VenueAttendanceTest` and `LocalResidentsTest` cover daily limits, shared contacts, save continuity and crowded venues.

On PS1 and Dreamcast, finish a community activity with **Chat with someone** as a current want. Try opening Talk and backing out before the first conversation. The first real chat can still mention a mutual acquaintance. Check that the green reward shares the timed notification row and leaves the reply visible. A second conversation uses the resident's regular dialogue and relationship rules. Run `python3 test/wants_regression.py` to check that the displayed points match the meter after traits and limits, including when a fear comes true.

### Staying in touch across time and travel, 2026-12-12

On **PS1 and Dreamcast**, call a friend who has been away, save and reload. You have already caught up today. Let a few days pass and the relationship changes just as it would in one continuous session. Someone who moves out of your household keeps their chosen first name in call messages. A new tenant starts with their own identity.

The population save keeps up to 128 active contacts and counts up to 49 days apart for call priority. Beyond that, relationship strength and then resident ID settle ties. Friendship and romance can still change every day. The v57 stage byte keeps its original remainder modulo five. Its quotient now records the contact and time apart, which can change the compressed size. Existing readers retain the life stage. Older saves without that history rebuild the roster and start the clock at zero.

On **DS/DSi**, open Contacts on a weekday morning. A student away from the current neighborhood follows the same school hours as a nearby student. The selected row's hint shows when you can try again today. Calling during class or a shift leaves the daily call available. Older worlds without stable resident IDs keep their previous behavior for contacts outside the loaded streets.

On **Android**, open a busy friend's details at home. If they can answer within the next hour today, you can preview the exact wait and its effect on your needs. The option respects conversation limits, available energy and planned meetups. Waiting returns you to the contact. You decide whether to call.

Run `bash test/console_action_test.sh` to compare seven days of continuous play with nightly reloads across 160 residents and to check long absences. The handheld checks in `ports/dsi/test/ds_services_test.py` cover 128 residents over a week. The DS services replay checks school, a successful call and a repeat attempt. The installed Android agenda replay cancels a preview, waits 13 minutes for lunch and compares the entire resulting save with a manual wait across the same noon boundary.
