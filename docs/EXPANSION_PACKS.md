# Expansion packs and placeholders

## How packs work today (PS1)
The PS1 disc already has a pack system (tools/packs.py, release/README.md). Every pack is an overlay plus its art, padded to a fixed
slot. The BASE disc holds a stub in each slot (the pack's card says NOT ADDED / COMING SOON); a `.ppf` patch fills one slot. Packs
work alone, in any order. Today: KINGDOM, ARCADE (14 cabinets, prize counter), GOTCHI (Boreagotchi), SUPER, PRISON (crime, law, heist), PARTY, SPACE,
DOG, DJ, PARADISE, FARM, SKYSEA.

## Status of every pack (PS1)
"Before" is how it stood at the start of this pass, "after" is now. Every pack has a PACK PAGE (the EXPANSIONS shelf, X on a card, or
the story screen's R1 PACK GOALS), with five goals that pay cash, kept in the save (`pk_ext`).

| Pack | File | Before | After | Notes |
|---|---|---|---|---|
| KINGDOM (The Land Borefore Time) | KINGDOM.OVL | finished | finished | 16 missions, goals on its page |
| ARCADE (Bortua Fighter, 9 new games) | ARCADE.OVL, ARCADE2.OVL | finished | finished | another helper owns the games |
| GOTCHI (Boreagotchi!) | GOTCHI.OVL | finished | finished | another helper owns it |
| SUPER (Superstar) | SUPER.OVL | finished | finished | goals use the band and achievements |
| PRISON (Crime and Law + heist) | PRISON.OVL | finished | finished | counters kept in `pk_ext` (sentences, parole, breakouts, heists) |
| PARTY (Family Fun) | PARTY.OVL | finished | finished | party count and best score now saved |
| SPACE (Space Age) | SPACE.OVL | partly done | finished | panel layout fixed; a flawless flight pays a quarter more and adds astronaut XP |
| DOG (Create a Dog) | DOG.OVL | three goals | five goals | Five dog-play interactions and a worn collar, hat or outfit join the existing goals |
| DJ (DJ Booth) | DJ.OVL | partly done | finished | tip lines shortened (one was clipped) |
| PARADISE (Island Paradise) | PARADISE.OVL | finished | finished | |
| FARM (Farm Life) | FARM.OVL | finished | finished | |
| SKYSEA (Sky and Sea) | SKYSEA.OVL | finished | finished | |
| PACK PAGES | PKINFO.OVL | none | new | the page, the goals, the placeholder cards |

Placeholders (final name, icon, reserved slot, reserved save bytes, item codes; the card says COMING SOON and what it will add):

| Pack | Slot file | Save bytes (`pk_ext`) | Item codes |
|---|---|---|---|
| REAL WORLD | REALWRLD.OVL | 8 | F7 |
| SPEED CITY | SPEEDCTY.OVL | 8 | F9 FA |
| BIG SCREEN | BIGSCREN.OVL | 8 | FB |
| MAGIC AND MYTH | MAGICMYT.OVL | 8 | FC FD |
| WILD WEST | WILDWEST.OVL | 8 | FE |
| BORE-OUT MAN! | BOREOUT.OVL | 8 | none |
| BOREZIES! | BOREZIES.OVL | 8 | none |
| WORLD WAR BORE | WWBORE.OVL | 8 | none |
| BOREPILOGUE | BOREPILG.OVL | 8 | none |

There is no FAMILY TREE 2 pack: one family tree system, in the base game and GOTCHI. Its code F8 is a spare.
Save layout: `pk_ext` is 24 live bytes (goal claims, party counters at 12–13, prison counters at 14–17, dog-play count at 18) and 104 reserved bytes (written as zeros, read past), from save
version 47. Older saves load with the goals empty. Item codes F7 to FE are the only free ones: do not use them for anything else.

## Progression and patch compatibility

Create a Dog has five claimable goals. Playing with a dog five times pays $600; a worn collar, hat or outfit pays $700. Cat play does not advance the counter, which saturates at 255 in the already saved `pk_ext[18]` byte. Older saves start that previously unused counter at zero. The original three goal bits and their rewards remain intact.

The Pack Master badge requires every currently defined goal claim plus the saved mastery reward bit. A three-goal Dog master keeps its historical $3,000 reward and cannot receive it again; its badge returns after the two new goals are claimed. A save with all goal claims but no mastery reward bit visibly offers the pending bonus. The native PS1 and Dreamcast overlay shares these rules. The extension's introduction version (`PKX_VER=47`), the 24 live bytes, the 104 reserved bytes, overall save format, world size and disc slot allocations are unchanged.

The page renderer also handles base-game entries (Island Creator, Story Missions and Seasons) without indexing the 12-entry installed-pack or patch-name tables with their sentinel ID. The shelf keeps its existing direct actions for those entries.

Both `tools/packs.py` and the standalone `release/packs.py` validate PPF3 header length, format, flags and all record bounds before modifying the image: truncated data, invalid flags, empty records and writes beyond the image are rejected. The `apply` command reads pack extents from the original ISO directory and confines each patch to one pack's slots, including raw-sector error correction bytes. Renamed patches and packs with several files remain supported. Output is written only after every input patch succeeds. This checks structure and slot containment, not the identity of the base build; always use matching base and patch artifacts.

Host regressions cover malformed patches, record and slot boundaries, legacy rewards, dog-only progress, and the actual overlay's claim behavior. The build's disc test additionally applies each generated pack alone and all packs in forward, reverse and shuffled orders. These shared native changes do not introduce separately selectable packs or a new save format on DS or Android.

## The rule for unfinished work (placeholders)
Anything not finished ships as a proper placeholder, never as a half-working screen:
1. A menu entry or card with the final name and icon, saying COMING SOON (or NOT ADDED when its pack is off).
2. A reserved slot, save block id and item id range, so finishing it later breaks no save and no other pack.
3. A short line in the card on what it will add.
4. The build checks: saves made without it still load; with it off nothing crashes.

## Placeholders to add now (finish later as packs)
| Name | What it will be | Where it stands |
|---|---|---|
| ARCADE | DONE (PS1, in main): 14 games (9 new), bigger lot, prize counter, token machine, wall board, challenges, high scores, medals. ARCADE2.OVL is the games slot. DS d57: 13 games, scores, prizes | left: DS two-player, DS challenges, DS lot extras |
| GOTCHI 2 | the new Boreagotchi UI, content and families | PS1 done in main; DS in branch `wip-gotchi` |
| FIGHT (DS) | BORTUA FIGHTER on the DS | branch `wip-ds-fight`: rules run, the 3D picture is broken (fighters draw as black pieces), not shipped |
| BAND + DJ (DS) | two-deck mixer on the DS | not started |
| DREAMCAST EXTRAS | VMU pet rewards, Dreamcast furniture and outfits, water and glass, night glow, gallery, pads 3-4 | partly in EXTRAS tab |
| REAL WORLD | REAL TIME clock (done), real weather and holidays (idea) | placeholder card and reserved slot (REALWRLD.OVL) |
| HIGH FIDELITY (DS/DSi) | DSi-only extras: more memory, bigger crowds, camera skin colours | idea |

## Per-port plan
- PS1: new content goes in a new pack slot (an overlay and an art file); do not grow the base overlay. Keep more than 10 KB free past `_end` on 2 MB.
- DS: one ROM; packs are save blocks plus code gated by a flag. A pack that is off shows COMING SOON. Keep to the 8 KB save chip: measure.
- Dreamcast: packs are files on the disc (the GD-ROM has room); load them like the PS1's overlays.

## Order to do them
1. Placeholders for every row above (small).
2. Finish `wip-arcade`, `wip-gotchi`, `wip-ds-fight`.
3. Dreamcast extras, then Band and DJ on the DS.

## Screenshots (PS1, docs/packs/)
Taken in DuckStation from the merged build (the emulator shows 292 x 224 of the 320 x 240 picture). `<pack>_card.png` is the pack's page on the EXPANSIONS shelf of the full disc (what it holds, how to open it, the five goals); `<pack>_main.png` is its main screen. The shelf with every pack a stub: `shelf_base_disc.png`.
Made with `-DAUTO_PKLIFE=1 -DAUTO_PKSCR=1` (main.c: the script holds pad buttons for a code, the hook opens that pack's screen after 90 life frames; codes in main.c, the driver idea in test/ds.sh).

| Pack | Card | Main screen |
|---|---|---|
| KINGDOM | packs/kingdom_card.png | packs/kingdom_main.png |
| ARCADE | packs/arcade_card.png | packs/arcade_main.png (the lot), packs/arcade_prizes.png |
| GOTCHI | packs/gotchi_card.png | packs/gotchi_main.png, packs/gotchi_guide.png |
| SUPER | packs/super_card.png | packs/super_main.png |
| PRISON | packs/prison_card.png | packs/prison_main.png, packs/prison_heist.png |
| PARTY | packs/party_card.png | packs/party_main.png |
| SPACE | packs/space_card.png | packs/space_main.png |
| DOG | packs/dog_card.png | packs/dog_main.png |
| DJ | packs/dj_card.png | packs/dj_main.png |
| PARADISE | packs/paradise_card.png | packs/paradise_main.png |
| FARM | packs/farm_card.png | packs/farm_main.png |
| SKYSEA | packs/skysea_card.png | packs/skysea_main.png |
