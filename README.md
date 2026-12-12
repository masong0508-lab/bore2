# BORE 2 (PlayStation)

**San Boreas · In-game soundtrack update · December 10, 2026**

The jukebox and in-game score now use song-specific gain and stereo placement on PlayStation, Dreamcast, DS/DSi and Android. The six featured arrangements and Winner V9 also use individual instrument levels. The changes apply automatically. On Android use **Game → Music → Sound mode** to compare Studio stereo, Headphones, Device spatial and Classic. [How the mixes work](docs/GAME_SOUNDTRACK_047.md)

- On DS and DSi, [create a dog with your family or visit the Adoption Center](docs/DS_PLAY_GUIDE.md#bring-a-dog-home). The adoption screen shows the remaining balance before you pay.
- On the full PlayStation and Dreamcast discs, open **Pause → Pet Center**. You can also opt in on the **Your Family** card in Create a Bore with Square on PlayStation or X on Dreamcast. At move-in you can meet six dogs, adopt one for $150 or create one for free. An existing pet keeps its place in the family.
- On [Android 0.47](ports/android/README.md), tap **Create a Bore** to make a resident and a family dog. In a saved life use **People → Pet Center**. Tap the gold suggestion on **Live** to find a home and preview your trip. See [the Android release notes](docs/ANDROID_SAN_BOREAS_046.md) before changing installations.
- **You’re a Winner V9** by Dippinn Corporations joins the original song on all four platforms. It closes the 127-track standard soundtrack and the 128-track candidate. The candidate keeps **Duck & Cover** in its previous slot.

**Living development roadmaps:** [Open-world life simulation](docs/OPEN_WORLD_LIFE_SIM_ROADMAP.md) · [Product bugs, rendering and QA](docs/PRODUCT_QA_AUDIT_ROADMAP.md) · [Research archive](docs/RESEARCH_AUDIT_NOTES_2026-11-21.md) · [Existing per-port checklist](docs/ROADMAP.md).

**DS activities and console fixes (2026-12-10)** · [Create a resident, work, play music and care for Rex](docs/DS_PLAY_GUIDE.md) · [Gameplay changes and regression tests](docs/DS_ACTIVITIES_2026-12-10.md)

**DS everyday play and console stability (2026-12-09):** [Readable Furnish and service screens, housemate care, safer actions, and PS1/Dreamcast cancellation](docs/DS_EVERYDAY_FLOW_2026-12-09.md). The [DS play guide](docs/DS_PLAY_GUIDE.md) covers the 96-minute default, independent need decay, menu pause and continuing an existing save. [Release evidence and download hashes](docs/ds-everyday-flow/2026-12-09/release/README.md) identify the tested builds.

**Console clarity (2026-12-09):** [Verified PS1/Dreamcast People layout and controls, one-pass location totals, DS modal camera ownership, and clearer planned-pack pages](docs/CONSOLE_CLARITY_2026-12-09.md). The standard 126-track and separate 127-track console packages pass their scoped checks; all seven source-pinned workflows are green.

**Android 0.43 (2026-12-09):** [Player walks pause behind dialogs, resident queries skip unreachable homes, and both APK variants pass installed gameplay and compatibility verification](docs/ANDROID_AI_2026-12-09_043.md). Export the current life before replacing an APK; the release record explains the new signing certificates and restore steps.

**Rendering continuity repairs (2026-12-06):** [Seven reproduced fixes across PS1/Dreamcast, DS/DSi and Android, including a PS1 startup memory collision, with native captures and regression results](docs/RENDER_CONTINUITY_2026-12-06.md).

**Sprite refresh recovery (2026-12-07):** [Household turn priority, complete sprite-image updates, recovered verification records and measured PS1 limits](docs/SPRITE_REFRESH_RECOVERY_2026-12-07.md).

**PS1 recursive-stack reduction (2026-12-06):** Near-renderer recursive frames shrink from 424 to 128 bytes while preserving depth-eight detail and 576 exact GPU packet streams. Native taxi and normal boot pass with the packed roof cache and strengthened 16 KiB memory gate. The subsequent combined-source CI replay measured 12.60 emulated FPS; this is a memory-safety repair, not a frame-rate improvement. [Original validation record](docs/evidence/ps1-stack-lifetime-2026-12-06.json) · [Combined-source traversal](docs/rendering/2026-12-06/ps1-combined-stream-results.json).


The sequel to BORE (GBA), in true 3D. The voxel people (6x4x8 blocks, built by the GBA game's own buildLook), the items
(the GBA's textured boxes), the 40x40 lots, 103 wallpapers and the default 127-track soundtrack are included in normal builds.

## Play it
**Current PS1 download:** open [the PS1 build workflow](https://github.com/masong0508-lab/bore2/actions/workflows/build.yml),
choose the latest successful run on `main`, and download **BORE2-full** under Artifacts. Unzip it and open `BORE2-full.chd` in
DuckStation (File > Start File). Turn on *Settings > Console > Enable 8MB RAM* for the bigger world: the game finds the extra RAM
by itself, and still runs on a normal 2 MB PlayStation.

**Current DS download:** open [the DS build workflow](https://github.com/masong0508-lab/bore2/actions/workflows/build-ds.yml), choose the latest successful run on `main`, and download **bore2_dsi_rom**. Keep your existing `.sav` when replacing the ROM; the [DS guide](docs/DS_PLAY_GUIDE.md) explains controls, time settings and save naming.

For a real PlayStation or PCSX-ReARMed, burn or open `bore2.cue` + `bore2.bin` from `cmake --build build --target iso`.
The same successful workflow publishes **bore2_disc** for that CUE/BIN set. Check the run's commit against the change you want to play.
The run also uploads **BORE2-base** (no packs) and individual `BORE2-pack-*` patches (one .ppf for each pack; they go on in any order).
**BORE2_release** bundles both discs and all the patches. The EXPANSIONS shelf has a page for every pack, with five goals each.

The checked-in [disc/BORE2.chd](disc/BORE2.chd) is a historical snapshot last rebuilt in `ccdc33d` on October 27, 2026.
Source changes do not replace that file automatically; use the successful workflow artifacts for subsequent fixes and content.

On PlayStation and Dreamcast, select **Create a Bore**, customize your resident, then buy a furnished home in Bore City. **Continue** appears after your first save and opens the most recently saved life. **Worlds** shows three independent slots on the memory card or VMU. Pick a saved slot to play it or an empty slot to choose its world and game mode. From **Pause**, open **Life Goals** to see your progress or choose **Save and Title** to save and return to the title screen. See the [DS/DSi play guide](docs/DS_PLAY_GUIDE.md#start-or-continue) for the handheld flow and its save storage options.

**Try a shared outing.** Visit the library during opening hours and finish **Library volunteer**. On PlayStation, Dreamcast and DS/DSi, look for a nearby neighbor's name and the relationship gain when they join. On Android, open **Local activities → Choose a guest** to see who can stay for a whole activity and what it will cost. The original activity buttons still pick a guest automatically when possible.

For a busy venue, try **School community fair** on a weekday morning. When two eligible locals join a community outing, watch for a message saying they met or caught up. Only your main guest earns the relationship gain with you. The neighbors remember each other and may recognize one another on the street later.

**[Reading the console HUD](docs/console-hud/README.md).** The bottom strip shows all eight needs. Open **Pause → Bore Panel → Mood** for names and full meters. The action prompt names the resident in reach. Press **X** on PlayStation or **A** on Dreamcast to see their profile alongside the conversation choices. Notifications share a row with the current goal and appear one at a time. Adjust **Message Time** in Options to change how long each stays visible.

An empty slot under **Worlds** opens the mode picker. SAN BOREAS opens PICK A WORLD: RANDOM WORLD (fresh dice), three set worlds (MAPLE SHORES, SUNNY HOLLOW, PINE BAY: the same map every
time, the capital named for the world), CREATE A WORLD (its own screen: pick the LIFE (SAN BOREAS, CASTAWAY or RAGS TO RICHES), the LAND (MAINLAND, ISLANDS, ONE BIG ISLAND, CONTINENT, LAKES), SEA level, CLIMATE (desert to jungle), HILLS (flat to mountains), the CAPITAL SIZE (tiny to giant), how many CITIES (0-8), TOWNS (0-20) and VILLAGES (0-32), up to 61 places, PEOPLE (few to PACKED: up to 1,748 households, twice the usual 874), HOUSEHOLDS (small to huge families), how built up, the capital's name and the map number; for a castaway, the island's SIZE, COAST, JUNGLE and HILLS too. The map redraws as you turn each dial; SQUARE is SURPRISE ME, START plays. Saves keep the dials: version 9), CASTAWAY ISLAND (the family begins
stranded on the island), and MISSIONS, PACKS (RAGS TO RICHES: $1,000 and no home; the expansion packs say COMING SOON). TRIANGLE
switches TOWNS between ROOMY (parks, green gaps, towns far apart) and PACKED (built up, towns close together, as before).
MISSIONS, PACKS > STORY MISSIONS is the GBA game's story mode: ten stories (ROOMMATES, NEWLYWEDS, SINGLE PARENT, SKATE LIFE, HOUSEFULL,
BEST FRIENDS, RAGS TO RICHES, CAREER CLIMBER, NEW IN TOWN, SECOND CHANCE), each with its own lead you play and its own people, five
chapters and THE END. A chapter is a scene with up to three tasks, done in any order: places in SAN BOREAS (a skate plaza, a bar, a
park, a town square, STRANGE TOWN), things to do (a pizza, a joke, tricks off the ramps, a paycheck, a promotion), people to win round
(a friend, love, GO STEADY on the pie menu, a best friend), money to save, a baby that comes home. A card opens each chapter and
closes it (it pays $500 to $1500); the phone's GOALS is the story journal (X takes a taxi to where the chapter sends you, TRIANGLE
shows THE STORY SO FAR; with no story on, SQUARE there picks one for the life you are living, and its people move in); the HUD shows
the next task. TV SHOW & TELL (Missy's story) is held back for its own voiced, filmed version.
`src/story.c` has the stories; saves keep them (since save version 5).
SELECT names your capital city (a letter keyboard: X types, SQUARE deletes, START keeps it). In play, the phone's MAP renames any
town: pick it and press TRIANGLE. Saves keep the names. In CREATE A BORE, SQUARE names your Bore (first and last name).

PHONES: a new life starts with an old FLIP PHONE (calls, texts, pizza, a party, taxis to the island and the town, the family).
ELECTRONICS SHOPS in SAN BOREAS (BYTE BARN, GADGET GARAGE, BLEEP & BLOOP, ZAP ELECTRONICS) sell a SMARTPHONE ($350: the map,
jobs, homes, the people, goals, photos) and the BORE PHONE MAX ($900: every app, the music and games), and two handhelds, the
BOREBOY ($120) and the BOREBOY ADVANCE ($220), played from the phone's GAMES for fun. Locked apps show a padlock and say what
unlocks them. Each phone has its own look (grey, black, gold). Saves keep what you own (version 10; older lives keep every app).

**Time and needs on PlayStation and Dreamcast**

Open **Options → Time → Day length** to pick a pace. At normal speed, Short takes about 18 minutes per day, Normal takes 36, Long takes 72 and Epic takes 144. On Normal you get about 90 seconds per game hour. Sleeping and working still fast-forward. Movement, conversations and meals keep their usual pace.

**Options → Game → Needs** controls passive losses separately. With both settings on Normal, an awake Bore with neutral traits loses about four food points per game hour. Mood follows needs, surroundings, aspirations and recent events gradually. It recovers more quickly than it falls. A direct event such as being comforted can still change it immediately.

For handheld controls see [DS/DSi time settings](docs/DS_PLAY_GUIDE.md) and [Android walking time](ports/android/README.md#walking-time).

Settings are saved with each game. SCREEN includes VIEW DISTANCE and SPEED HELPER. When enabled, SPEED HELPER brings the view in if the game gets slow.

**Real time** is off by default. Enable it in **Options → Time**. The clock runs at real speed and shows your own time of day, weekday and season (the
season by the month: MARCH spring, JUNE summer, SEPTEMBER autumn, DECEMBER winter; the festival is the month's first SATURDAY). Shops,
work, school and night follow it. The PlayStation has no clock chip, so switching it on asks the time and date (SET THE CLOCK, the
overlay CLOCK.OVL: `src/clock_ui.c`); the vblanks keep it while the console is on (50 a second on a PAL machine). After loading a save
when the clock has not been set since the console came on, it asks IS IT STILL 9:41 PM? (X keeps it, or change it). The Dreamcast reads
its own clock, with no question. Real-time needs keep their separate rate, with about five hours awake from full to hungry.
NEEDS still scales it and DAY LENGTH reads REAL TIME. Sleep and work still go fast: sleep fills REST in seconds and you wake rested even
at night (housemates sleep the real night through); at work the shift's minutes are done a minute a step and you go home, paid when the shift ends. The clock never leaves the
real one. The minutes gone by since the last look (a load, the clock set later) are played through, at most a day of them (bills,
pay, birthdays; past a day the rest is skipped); needs do not fall for that time. Saved from version 44 (the real minute at the save).

From BORE on the GBA: YOUR BORE ALONE (OPTIONS, GAME: OFF, LOW, HIGH): put the pad down and after 25 s (or 10 s) your Bore looks
after itself like the rest of the household; any button gives it back. THE JOB HUNT: the paper comes at 6 AM (a headline, and three
jobs in TODAY'S CLASSIFIEDS, a different three each day, on the phone's JOBS); a smartphone or the COMPUTER at home shows the whole
JOB BOARD. The COMPUTER also has a game, the web, a cooking class, chatting online and a paid FREELANCE GIG (a few of each a day).
A NEW LIFE starts without a job (no shifts, no pay, and no bills until you are hired). MOVE OUT (the phone's FAMILY, SQUARE):
a grown-up of the household goes to live in a home of their own in SAN BOREAS, with their own looks and name, and stays a friend
(you can ask them to move back in). ARE YOU SURE? comes before a new life, quitting, moving house and moving out.
ASK TO MOVE IN: a good friend may come and live with you, with the GBA game's voices for the asking, the yes and the no.

CREATE A BORE's FACE tab has 41 eyes (star, heart, dizzy, sparkly, robot, snake, crying...), 39 mouths (teeth, laugh, braces,
vampire, kiss, yell...), 19 brows, 20 noses, 23 cheek marks (freckles, hearts, war paint, stitches, a mole...) and MORE MARKS to
add a second, 17 glasses, 9 ears (elf, long elf, droopy, huge...), MAKE-UP (liner, lashes, eye shadow in six colours, glitter)
and LIPS (ten colours). `tools/make_face.py` makes the art (`src/face_more.inc`). Saves are version 6 (they hold the new looks;
older saves still load).

CREATE A BORE's WEAR tab is the big wardrobe: about 300 things to put on in ten places (64 hats, 36 face things, 29 for the
neck, 31 on the back, 64 to hold, 21 at the waist, and new EARS, WRISTS, SHOULDER and FEET: earrings, watches and bracelets,
a parrot or a little dragon on the shoulder, boots, skates and flippers). 32 colours and 29 patterns (stripes to galaxy and
flames). OUTFIT at the top dresses your Bore all at once in one of 36 ready-made looks (PIRATE, ASTRONAUT, WIZARD, CHEF,
SKATER, BEACH DAY, ROYALTY, SPOOKY...); change any piece after. `tools/make_wear.py` makes the wardrobe (`src/wear_*.inc`).

Then THE NEIGHBORHOOD (like the PC games' neighborhood screen): the capital's blocks from above, with 48 lots picked at random from
what is for sale, about a third empty lots to build on and the rest furnished homes. The d-pad hops from lot to lot (L1 R1 go in
order), the card shows the address, the kind, the price and your $20,000; X buys it and the family moves in, TRIANGLE stays at
THE MAN BASE. The phone's HOMES app opens the same screen round where you are (SQUARE goes to see a lot, SELECT shows the list).

Controls: stick / d-pad move, X uses the thing in front (fridge, bed, shower, sofa, TV, radio, the DeadSet...), talk to a
housemate with X, O gets up, SQUARE runs, O rides a skateboard (buy one at a clothes shop, or pick one up off the floor with X), TRIANGLE game speed. SELECT opens your PHONE: CALL, PIZZA, PARTY, MAP, TRAVEL (the
island and the desert town), JOBS, HOMES, PEOPLE, FAMILY (play as another Bore), ADOPT, MUSIC and GOALS. START is the short
menu: the BORE PANEL, BUILD MODE, CREATE A BORE, OPTIONS, HOW TO PLAY.

Camera: L1 R1 orbit, L2 R2 zoom, the right stick orbits and tilts; L1 + R1 together swing it round behind you. L2 + R2
together switch between three cameras: THE SIMS (it orbits you), BEHIND YOU (it follows round as you walk) and FIRST PERSON
(through your Bore's eyes: up walks, left and right turn, L2 R2 look down and up, L1 + R1 together turn right round; the head levels out as you walk and sways a little, more when you run; a dot in the middle shows what X will do; your own roof is the ceiling). OPTIONS,
CAMERA also sets how high it looks down from, how fast it turns, whether zooming in tilts it down and the WALL VIEW: AUTO (the walls between you and
the camera are cut low, but not in first person), CUT AWAY (always) or FULL WALLS (never). In first person nothing near you is dropped: a floor, wall or
ceiling that reaches behind the eye is cut at a near plane and drawn from what is in front, and close ones are split so they do not swim.

## Skating
On the board (O gets on it), it plays like a Tony Hawk game (`src/skate.c`). The stick pushes and carves (pulling back drags a foot).
X held winds up an ollie and pops it on letting go (held longer, higher). In the air: SQUARE flips (with the stick: kickflip, heelflip,
impossible, pop shove-it; again for a double), CIRCLE grabs (indy, melon, nosegrab, tailgrab, stalefish: held, it scores more), L1 R1
spin. TRIANGLE grinds a rail, a ledge, a bench or a quarter pipe's coping (the stick picks 50-50, nosegrind, 5-0 or crooked; side on it
is a boardslide). SQUARE on the ground is a manual. Grinds and manuals have a balance meter: the stick across (a grind) or forward and
back (a manual) holds it. Every trick goes into the combo, points times tricks, banked when you land clean and roll away; land a flip
unfinished or sideways and you bail. Speed is real: climbing costs it, dropping gives it, and a quarter pipe throws you straight up
into vert air and catches you on the way down (riding back fakie).

Everything in the skate park is life size now (a person is 1.8 m): rails and ledges 45 cm, a funbox 45 cm, a manual pad 20 cm, a
board 85 cm. Ramps laid one behind another are one ramp (`items.c`, items_ramp_at): a kicker 0.5 m on one tile, 0.8 m on two;
a launch 0.7 m, 1.4 m; a quarter pipe a real curve with a steel coping, 0.8 m, 1.65 m on two tiles, 2.5 m on three. The SKATE
PLAZA has quarter pipes round three sides, a funbox with kickers, a rail, a ledge, a manual pad and a launch ramp. A few other things
were set to their real heights too (chairs, the TV, street lamps, bus stops, flags, trees).

## Build it
1. Install PSn00bSDK (https://github.com/Lameguy64/PSn00bSDK/releases) so `mipsel-none-elf-gcc` and `cmake` work.
2. In a terminal:

       export PATH=/path/to/psn00bsdk/bin:$PATH
       export PSN00BSDK_LIBS=/path/to/psn00bsdk/lib/libpsn00b
       cmake --preset default
       cmake --build build --target iso

3. Open `build/bore2.cue` in DuckStation. (`--target chd` also makes the one-file `build/BORE2.chd`: `tools/mkchd.py`.)

## The music
All 52 jukebox songs are SEQUENCES, not recordings: each is its note events plus small instrument samples in the PS1 sound chip's
own format, in one file, `assets/SONGS.BIN` (5.6 MB; a song's notes are a few KB). `src/audio.c` loads one song's samples into sound
memory and a 480 Hz timer interrupt keys the notes on, so the sound chip does the playing. `tools/build_music.py <bore-gba-main> assets`
rebuilds the tracker songs with the GBA game's own converter (`tools/xm2gba.py`), so they play the same notes, volumes and pans as on
the GBA; a song whose samples are too big for sound memory (about 300 KB each) has its biggest samples made smaller until it fits.
The notes are packed (`tools/pack_songs.py assets/SONGS.BIN`, after any rebuild): laid out in play order and LZSS-packed, they are
unpacked a row at a time as the song plays (`src/seqdec.h`), so the biggest song's notes take 34 KB of RAM, not 94 KB.
`test/seqcheck.c` (built with the PC's gcc) checks a packed SONGS.BIN plays every note of the old one, over two laps of every song.
New from the latest GBA build: MISTER QUICKBULLET, OVER MY VOICE, OHIO HOE, CYNICALLER MADNESS and 12 Dipper Man demos.
The creature code: `python3 tools/port_look.py <bore-gba-main>/source/main.c src/look_port.inc`.

The HERE TODAY family (HERE TODAY GONE TOMORROW by Singhs; HERE TODAY (MISSY'S SONG), its FULL VERSION and the ORIGINAL by Missy
Jeanne) has no tracker file: the GBA game renders them from Python scripts. `tools/build_midi_songs.py <bore-gba-main> assets
id|NAME|ARTIST|script|fx|gain ...` runs those scripts, catches every note they play, makes each instrument one small looped sample, and
writes the notes as a sequence like the others (with note offs and stereo pans), so they are small too. They are in the jukebox and the
radio (CHILL WAVE). (`audio.c` can also stream sound off the disc, kept for later; `tools/build_streams.py` makes those streams.)

## Folders
- `src/` the game (C). `look_port.inc` is the GBA creature code ported by `tools/port_look.py`.
- `assets/` voices, the songs (`SONGS.BIN`), the song list.
- `tools/` porting, audio tools; `xaenc.c` (XA encoder using libpsxav); `lrrun.c` (headless emulator runner for screenshots).
- `test/` scripts used to take emulator screenshots and measure FPS.

## Known gaps
Someone walking or chatting when you save stands idle after loading (sleeping, eating, working and the like carry on), the card driver is tested only in an emulator (no real card yet), tested only in an emulator.

## Saving
START, then SAVE GAME, then pick one of 3 slots. CONTINUE on the title shows the 3 slots (the family, the day, the Bores, the money) and loads one. Each save is one file on the memory card in slot 1, usually 1 or 2 blocks (it takes only what it needs; a very long life, hundreds of days, can reach 4). Saving over a slot in use asks first (X again). SQUARE, then SQUARE again, deletes a save. `src/mcard.c` talks to the card over the serial port like the pad; `src/save.c` packs the game. A save holds the family (looks, needs, wants, relationships, skills, what each one is doing), the clock, money, job, the home lot and every building you made, the island's camp and the town as you left them, the open world's seed and the changes since (who grew up, moved, passed on), the island's stores and secrets, and the options. The world itself is made again from its seed.

## Wants and fears
Each Bore has 4 wants and 2 fears from their aspiration, age and personality. Doing a want pays aspiration points; a fear coming true takes them. Wants include throwing a party, buying a home, riding a skateboard, finding an island secret, visiting the island or the town, skills, money and friends. Fears include losing someone in the family. Reaching PLATINUM gives a PROUD moodlet.

## Memory
The game targets the PS1's 2 MB. The ordinary disc at `f770a56` leaves 21,268 bytes above the resident executable for the SDK heap and CPU stack; this is shared space, not unused memory available for new features. [The rendering repair record](docs/RENDER_CONTINUITY_2026-12-06.md) includes the startup collision diagnosis and native heap/stack measurements. A Bore keeps room for 96 solid blocks (the most any rolled Bore used was 58),
the creator's studio parks the live lot in a free storey slot instead of a copy of its own, a townsperson is built in the same
scratch Bore the crowd unpacks into, the song buffer is exactly the biggest song (94 KB), and the packet buffers share the crowd's arena (see "Packet buffers and the stack" below).

## Cutscenes (CUT.OVL)
A film is data: camera keys (a smooth path with hard cuts), actor walks and poses (every pose is blended, so nobody pops), a prop path, subtitles, voice cues, fades and letterbox. It plays on a 60 Hz clock and is drawn from that clock alone, so a slow frame costs picture, never timing. Missy's opening ("TV SHOW & TELL") is the first film. Watch it from the locked Missy card in STORY MISSIONS (TRI). START, O or TRI skips. The engine is `src/cutscene.c`.

## Switching sims
R3 in the world (or SELECT in the Bore panel) opens a card with everyone in the household. X plays that person, SQUARE tells a housemate to wait (no free will) or lets them live again.

## Packet buffers and the stack
The street's packet buffers are 76 KB each and live in the crowd's arena (the overlays' room, which the street leaves idle); the small ones every other mode uses (32 KB each) sit at the arena's end. The build requires at least 16 KiB between `_end` and the end of RAM for the SDK heap and CPU stack. This static gate complements native stack/heap checks; it does not prove every recursive render path safe. See [the current memory measurements](docs/RENDER_CONTINUITY_2026-12-06.md) and docs/PS1_PERFORMANCE.md, RAM round 4, for the earlier allocation work.

## Speed
In SAN BOREAS, as soon as a frame runs long the full-detail range pulls in a tile (up to 4) (buildings past it are drawn as simple boxes) and goes back out when things are quiet, so the city holds 30 frames a second more often. Far-off roofs are drawn as bigger pieces.

The combined `f770a56` stock-timing city replay still averages 12.60 emulated FPS on 2 MiB, compared with 12.89 before the December 6 rendering repairs. City frame delivery remains an open performance issue; these fixes do not establish a speed improvement or a physical-console frame rate.

## Buying and building
BUILD MODE (START, BUILD MODE), BUY tool: the catalog has eight tabs (SEATS, TABLES, KITCHEN, FUN AND TECH, DECOR, GARDEN, SKATE, SPECIAL),
each sorted cheapest first. X buys, or picks up an item you already own to MOVE it (X again puts it down, O puts it back; carry it to
another storey with L2 R2). SQUARE sells for 3/4. TRIANGLE turns the item under the cursor, or the next one you buy. Hold X and walk
to lay a row of hedge, fence or any cheap item. The second furniture pack (46 more things: drums, pool table, slot machine, swing set,
hedges, a four-poster bed...) is generated by `tools/make_items2.py` into `src/items_more.inc`.

Construction: ROOM tool, SQUARE chooses NO DOOR / A DOOR / DOOR + WINDOWS (put in with the room, front wall), TRIANGLE takes back the
last room and its cost. FLOOR and WALLPAPER tools, TRIANGLE: lay the floor over, or paper the walls of, the whole closed room under the cursor.
Collision: things block where they really stand (their boxes), not the whole tile, so a fridge leaves a margin and a fence a gap; paths still plan by tile.

## Sleeping
Lying down is an animation, not a swap: the Bore sits back and tips over a second (the legs stay hanging as the body goes down), and
getting up plays it backwards (`gait.lie` in `voxel.c`, eased by `main.c`). In a bed the back rests on the pillow's top, the head
turned a little on it, the legs hang over the foot, a quilt and a folded-down sheet cover the body (`voxel_draw_covers`), and the
chest rises and falls. Bores are bigger than the bed art, hence the dangling feet.

## Crowds and parties
THROW A PARTY (the phone) brings up to 60 guests, who walk in, dance round you and go home after three hours.
Every person in a crowd is the full model, like your own Bore: `src/crowd.c` keeps a compact copy of each model (~2 KB) in the
RAM the voice clips used before they went into the sound chip, draws the few biggest on screen live in 3D, and shows the rest as
sprites of that same model, rendered into spare video memory and redrawn round the crowd as the frame's time allows.

## The city and places to go
SAN BOREAS is a whole state worked out from the save's seed (`src/bigmap.c`): towns, cities and villages, and on their blocks homes
and 19 kinds of place: shops (grocery, clothes, electronics, furniture, music), diners, cafes, restaurants, bars, gyms, pools, spas,
salons, cinemas, galleries, libraries, clinics, arcades, inns, hotels, offices, towers and schools. `src/world.c` builds each one's
inside (`lot_*`), `src/places.c` knows their names and opening hours, and the pie menu (X) sells what each one sells: a meal, a latte,
a drink or a round, a film, a haircut, a massage, a checkup, a swim, a room for the night, groceries for home, an outfit.

Jobs (PHONE, JOBS) are at real places too: 14 careers (13 in town, and the old factory) with their own shifts, days, pay and six titles each (DISHWASHER to
RESTAURATEUR, INTERN to CEO, ORDERLY to MEDICAL LEGEND...). Go there (the boss pays the taxi) and X on a counter, desk or machine.

## Farm life
Farms stand in the villages and out in the country (and BUILD MODE sells crop beds, a coop, a cow stall and a farm stand for your
own yard). All the beds are one farm, yours: X on a thing shows what it can do.
- **Crops through the seasons** (a crop bed): PLANT WHEAT, CORN, TOMATOES or a PUMPKIN, WATER THE CROPS, and they grow each night
  they had water; HARVEST when ready. Each crop loves its seasons (wheat spring and autumn, corn summer, tomatoes spring and summer,
  pumpkins summer and autumn) and grows every other day out of them. Three dry days and a crop withers; bugs eat half (SPRAY);
  the last day of autumn warns FROST TOMORROW, and the first winter night kills what is left. In winter the ground is too cold to
  plant, unless you have the GREENHOUSE. A sprinkler, a scarecrow and a tractor help too (the stand).
- **Animals** (the coop, the stalls): BUY A HEN ($40, up to 6) or A COW ($250, up to 3), FEED them and PET THE HENS / BRUSH THE COWS
  every day. They have a happiness bar: fed and petted they lay and give twice as much; hungry or sad they give nothing. COLLECT the
  eggs and MILK THE COWS in the morning.
- **Selling**: at the farm stand (SELL PRODUCE, the ORDER board, the FAIR on festival days), at any grocery in town (SELL FARM FOOD,
  a fifth more), or in the FARM BOOK. While you are by a stand with food to sell, the townsfolk come over to buy (a few at a time, at
  the stand's price), and they know you after.
- **A farm job**: FARMING is a career on the JOBS list (FARM HAND, PICKER, HERDER, GROWER, FARM MANAGER, FARM BOSS; 6 AM to 2 PM,
  Monday to Saturday) at the nearest farm: X WORK on its beds, coop, stalls or stand. It raises the farming skill.
- **Wants and moodlets**: PICK A CROP, SELL FARM FOOD and CARE FOR ANIMALS come up for a family that farms; GOOD HARVEST,
  HAPPY ANIMALS, SOLD AT MARKET and LOST A CROP come with them.
- **The FARM BOOK** (the phone's FARM LEDGER, or FARM BOOK at the stand; the FARM LIFE pack's `FARM.OVL`): FARM shows each crop with a
  growth bar and READY, WATER ME, BUGS! or GROWING, which crops are GOOD NOW this season, and one TO DO line (what to do next);
  ANIMALS shows the hens and cows, their happiness, fed and petted ticks and what waits to be collected; SELL, BUILD (barn, silo,
  orchard, beehives, farm stand, windmill: they earn every day) and ORDERS.
Saves keep it all (version 43; older saves load with content animals and nothing sold yet).

## Growing up
Every Bore grows up a day at a time: BABY, CHILD, TEEN, ADULT, ELDER (OPTIONS, LIFE: off, short, normal or long lives).
On a birthday, X on the fridge or the stove bakes a cake, and BLOW CANDLES on it makes the birthday a party (with confetti).
Two grown-ups who get on can START A FAMILY (X on one of them); or ADOPT on the phone. A baby takes after its parents, cries
when it needs something (FEED, CHANGE, PLAY, CUDDLE, PUT TO BED) and the grown-ups come running; a crib comes with the first one.
Kids and teens catch the school bus at 8 on weekdays and are home at 3; homework at a desk or a bookshelf keeps the grade up
(the SCHOOL tab in the Bore panel). At the end of the elder years they pass on (or not: OLD AGE, LIVE ON) and a stone stands in the
yard. The family tree (partner, parent, child, sibling, grandparent) is in the panel's PEOPLE tab. The rest of SAN BOREAS grows up
too (`src/pop.c`): its people have birthdays, babies, leave home, pass on, and new families move into the empty homes.

## A home of your own
PHONE, HOMES lists the homes for sale near you in SAN BOREAS: houses, cottages and two-storeys nobody lives in, and empty lots,
each with its price (dearer in a city). A FOR SALE sign in a yard sells that one too (X on it). Buy one and the family moves in by
taxi; a house comes furnished for them, an empty lot is cleared for building. That block is theirs from then on (`src/home.c`,
and `world.c` keeps it just as they build it, every storey), TRAVEL has HOME at the top, and the map shows where it is. THE MAN
BASE stays yours too.

Properties: besides the home, the family can own up to 8 more places nobody lives in. X on a home for sale (THE NEIGHBORHOOD or the
list) asks BUY IT HOW?: MOVE IN, KEEP OLD HOME (the old home stays theirs as a property), MOVE IN, SELL OLD HOME (it sells for what
it cost), or BUY AS PROPERTY (theirs, but they live where they are). A FOR SALE sign offers MOVE IN and BUY AS PROPERTY. A property
is not furnished for the family and has no sign; walking onto it says YOUR PROPERTY. The phone's MAP marks the home (a house on a
green disc) and every property (a house on an orange disc; the YOURS key in the corner). You can build on it like your home, never on
other people's lots. MY PROPERTIES (TRIANGLE on THE NEIGHBORHOOD, R1 on the list) shows the home and each property with its
value: X GO THERE (a free taxi), SQUARE MOVE IN (it becomes the home, furnished for them if nothing on it was changed; the old
home becomes a property), TRIANGLE SELL (for what was paid). The home you live in only sells by moving first. The home's and the
properties' tiles are kept packed row by row in the zone keep (`world.c`); saves are version 42 (older saves load with no
properties).

Build mode has seven tools: BUY, ROOM (X on one corner, X on the other: walls round it, a floor inside), WALL, DOORS AND
WINDOWS (X on a wall), FLOOR, WALLPAPER and ROOF. L2 R2 change the storey (five in all): a room upstairs stands on the walls
below it, and the stairs (BUY) open the floor above them. In SAN BOREAS you build on your own lot only.
The cursor is a tile with corner brackets: green when X will work, orange when it would take away what is there (SQUARE sells
it back for three quarters), red when it cannot (not your lot, no money, someone standing there). A BUILD MODE banner slides in
as you enter, the last buy or sale shows beside your money, and BUY has a card with the pick's price and sell-back value. Hold X
and move to draw a run of walls or wallpaper (or floor); hold SQUARE and move to take a run of walls away.

## Castaway Island
TRAVEL takes the family to CASTAWAY ISLAND (once they have earned a paycheck): a new island every life (`world.c`), with a coast
that wanders, beaches, meadows, jungle, rocky hills with pines, a pond, islanders' huts, and an islet out at sea. The family camps
by the jetty, and lives off the land (`src/island.c`): X on trees, bushes and rocks gathers WOOD, LEAVES, BERRIES, COCONUTS and
STONE; fish off the jetty and the beaches; COOK AND EAT at the campfire (every meal on the island comes out of what was gathered,
and when there is none the others go foraging). CRAFT at the campfire makes a TENT, a LOG BENCH, an OUTHOUSE, a SPEAR (fish
faster, catch more), a plank SHELTER, and a RAFT that sails out to the islet. Eight secrets are hidden round it: a message in a
bottle, buried treasure, a tiki idol, a shipwreck, six seashells, a hermit's journal, the islet, and a golden idol. The map
(PHONE, MAP) shows the island, ticks off what is found and hints at the rest; finding them all is one of THE STORY's goals.

The island is drawn as a place rather than as blocks (`src/nature.c`): the ground is coloured corner by corner (sand into meadow
into jungle, wet sand and foam at the waterline, shade under the trees, a sea that goes from turquoise shallows to deep blue)
over fine grain textures; palms have ringed, curving trunks and drooping fronds, the jungle trees ragged leafy crowns, the pines
tiers of needles; boulders, berry bushes, a stone-ringed campfire with flickering flames, an A-frame tent, log benches, a sailing
boat, the raft and the wreck are all modelled. Past the near ground the rest of the island is drawn coarser out to 36 tiles (its
woods as a raised canopy), going into the haze, and the sea runs on to the horizon.

## DS port (in progress)
The game code is split so a Nintendo DS build can sit beside the PS1 one:
- `src/platform/compat_math.*` the PS1 SDK maths (rotations, matrices, sin, sqrt) in plain C, tested against the real values.
- Still PS1-only: `gfx.c` (GTE drawing), `audio.c` (SPU and CD music), the pad code in `main.c`, and the GTE calls in `items.c`.
- Plan: `src/platform/nds/gfx_nds.c` on libnds' 3D engine (it sorts depth itself, so no ordering table, and gouraud colour is free), BlocksDS to build.
