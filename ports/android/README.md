# BORE 2 Android — career hours (0.25)

Regular career details now show the native workplace's actual hours, latest possible start for a full shift, duration, energy/food costs, gross wage (including experience and employer rank) and skill gain. The first work-station job/casual choice uses the same non-mutating pay calculation as the actual shift. Closed workplaces provide a schedule explanation. When a full shift opens within 60 minutes and the player will still meet its requirements after waiting, the station offers an exact neutral wait. Confirmation revalidates the world, date, station, daily limit and projected needs. Waiting never starts or pays for a shift; use the work station again. Offices and towers have no weekend shifts. Existing careers, activity calendar, 0.23 portable saves and soundtrack remain compatible; no save fields were added. Host and emulator checks exercise real hours, wage preview, cancellation and separate payment. New runtime verification is required.

## Activity calendar (0.24)

**Find places → Activity calendar** lists up to twelve actual scheduled venues in the current map window, with the two weekday/weekend activities, opening hours, fee and duration. **Tomorrow / Today** previews the native calendar without advancing the game. Selecting an entry computes only that venue's actual local route; the preview reports travel time, energy, arrival clock and projected cash after existing rent rules, plus native activity eligibility when the arrival day matches the calendar day. When there is no route or insufficient energy, the preview explains it rather than teleporting the player. **Select venue** only selects the map lot; travel, entering the venue, walking to the correct station and paying for activities still use the original gameplay. Eligibility is recalculated at the station. The directory does not reserve activities or change save data, soundtrack assets or console code. Host checks cover exact venue IDs, nearest ordering, caps, midnight/weekend rollover, existing debt, shared rent and exhaustion; the device regression checks Friday versus Saturday entries and read-only selection. Physical device and new workflow verification are separate from this implementation.

## Portable life and activity hours (0.23)

The current Android port includes the shared generation-9 world and all 48 calendar activities, mobile interiors and careers, saved household progress, and a sequenced Toukebox. Use **Music** to choose normal tracks or the **Music archive**, change volume, skip, or pause. The default build packages all 126 tracks; recovery CI supplies 127, with Duck & Cover at its preserved appended ID126. The archive retains all 74 contextual arrangements.

Use **Life saves** while outdoors and stationary to export a `.bore2save` file through Android's document picker. It includes the current world generation, location, clock, character and appearance, money and needs, skills, home, household, furnishings, career, contacts and meetup progress. Keep the file somewhere you can access after replacing the app. **Restore life** validates the selected file and shows its character, time, funds and home before **Replace life** changes this device's save. Canceling the picker or preview leaves the current life in place. Music settings remain separate. This is an Android life backup, not a console memory-card converter.

The portable format is versioned and limited to 32 KiB, with typed fields, value checks and a checksum. Document-provider reads and writes run off the UI thread. Only the small confirmed local preferences transaction stays on the UI thread, preventing a recreated activity from loading an intermediate restore state. A failed commit attempts to restore the previous values, including absent keys; unrelated preferences are retained. The outgoing activity suppresses its save callbacks after a successful replacement. The emulator gate uses the actual file picker to export, cancel, reject a damaged file, restore all 60 world fields and cold-reload the result.

Local activities now display their opening and closing hours. At the activity station, an opening within the next hour offers **Wait until opening** with the exact wait and normal time costs. Confirmation checks the same world, day, clock, venue, floor, station and activity again. Waiting does not join or reward the activity; select it again once open to pay its usual fee and participate. The device regression uses the real Monday cafe workshop, waiting from 07:45 to 08:00 before a separate $18, 45-minute activity.

Use **Wait** beside Rest to advance 15, 30 or 60 minutes outdoors. At the correct meetup venue, a meeting starting within the next hour also offers an exact wait to its start. The choices show the time, all four need costs, rent payment and resulting arrears before confirming. Cancel changes nothing, including idle Walk mode. Waiting advances resident schedules, household upkeep, passive needs and the existing rent clock without granting rest, skill, money or relationship rewards. Food and energy costs follow crossed clock boundaries, so several short waits cost the same as a continuous wait. Existing movement guards and saved progress remain in use.

Music uses the existing BDM2 notes and instrument samples, mixed at 44100 Hz independently of rendering. The APK stores the bank without ZIP compression for direct asset reads, and the player decodes only the selected song. Backgrounding and focus loss pause output; rotation preserves the player. Music preferences use a separate file and do not change game saves. Platform sound effects, voice/film audio, console save interchange, the complete console household simulation, and console-only expansion/minigame flows remain outside this milestone.

[Android 15 restricts audio-focus requests](https://developer.android.com/media/optimize/audio-focus) to the top app or a foreground service. A denied resume request now gets one further opportunity when this activity becomes top resumed and one when its window gains focus. The actual focus result remains authoritative. A grant, focus callback, pause, close, or explicit music control cancels the remaining recovery budget; normal focus loss cannot trigger automatic reclamation through later dialog/window events. Debug builds record each attempted request's source and result. Host regression checks cover both callback orders, cancellation and the finite retry budget; real API35 playback remains a separate device gate.

Gradle prepares and validates the full bank before packaging. To build the recovery candidate, set `BORE_TOUKEBOX_DS` to the approved candidate's `ds` directory. Validation rejects omitted/reordered archive tracks; APK verification compares the actual bank bytes. `emulator_music.py` checks native AudioTrack progress, library ranges, pause/resume, rotation and persistence. Its Play and rotation assertions require newly rendered positive audio after the respective lifecycle boundary; retained earlier log entries cannot satisfy them. It also checks that the original process remains alive while backgrounded.

The renderer regression forces debug-only shader, link, EGL-configuration and silent EGL window-surface failures, checking usable map navigation, travel and save/reload followed by a healthy 3D retry. A valid, visible and resumed surface has 12 seconds to produce an actual GL frame before using the existing map fallback. Pause, hide, detach and surface destruction retire the deadline; an old frame cannot satisfy a new surface's token. A valid clear completes the deadline before mesh upload, so native world-generation time is independent. Actual device results must be taken from the exact commit's Actions run; physical-device performance and subjective listening remain unverified until measured.

Native libraries are built with 16 KiB LOAD and RELRO alignment, and the packaging gate checks the actual ELF headers and ZIP offsets for ARM64, ARMv7 and x86-64. A compact compatibility job measures the device SDK and page size, renders and orbits the native world, then checks real AudioTrack advancement across background/resume. Its matrix covers API24 with 4 KiB pages and API35's experimental 16 KiB image; the existing API30 gameplay/music/GL-failure suite remains separate. Static alignment alone is not a runtime pass: inspect the exact commit's Actions results and captured evidence.

On API24 images without `getconf`, the page-size measurement reads the kernel's `AT_PAGESZ` from `/proc/self/auxv`; it never substitutes the expected value. The API35 experimental image is provisioned with 6 GiB of emulator RAM because first-boot system services triggered low-memory kills with both its default 2.5 GiB and a 4 GiB guest. [Public Ubuntu runners](https://docs.github.com/en/actions/reference/runners/github-hosted-runners) provide 16 GB of host RAM. Compatibility evidence records device memory before launch and during final diagnostics so this infrastructure failure is distinguishable from an application error. The camera check first waits for stable viewport bounds, retaining the exact geometry and motion assertions after Android publishes its navigation-bar insets.

Audio checks retain a continuous log stream from before launch and attribute errors to the tested BORE process or package. This preserves catalog and load events when the device log ring rolls over, while a crash in an unrelated system app remains diagnostic evidence. The same-process, single-score-load, playback advancement and background-pause assertions remain required. Each intentional cold start gets a new capture, and raw log output is saved on failure as well as success.

### Updating development APKs

The workflow currently builds debug APKs without a persistent signing key.
Compare the actual APK certificates before relying on an in-place update;
matching package IDs and higher version codes alone are insufficient. The
previous delivered 0.22 APK has signing-certificate SHA-256
`b8e02467abf76302487bfad694adcd2c0e9bbf12530f600a8746e5279492e942`.
If Android refuses an update because the certificate differs, keep the old app
installed until its saves have been copied and verified. Uninstalling removes
its private data. Starting with 0.23, use **Life saves → Export life** before
replacing an installation, then **Restore life** in the new installation.
Versions through 0.22 have no in-app export, so installing 0.23 does not by
itself recover an older installation's private data. Automatic backup is disabled.

For an older build and an authorized ADB connection, the persistent
files are `shared_prefs/world_preview.xml` (world and life) and
`shared_prefs/soundtrack.xml` (music). `adb exec-out run-as com.bore2.game cat`
can copy each file before replacement. Keep both valid XML copies. A deliberate
clean debug installation can receive them through `adb shell -T run-as
com.bore2.game tee` while the app is stopped, before its first launch; create
`shared_prefs` first and verify byte-for-byte readback. The CI fixtures use this
debug access mechanism, but transfer on a particular user's phone is unverified.
[Android update requirements](https://developer.android.com/google/play/app-updates)
and [app signing](https://developer.android.com/studio/publish/app-signing)
describe the certificate requirement and debug signing behavior.

The sections below retain the implementation history; their pending notes describe each milestone at the time it was written.

## Original 0.2 milestone

Android compiles the original src/bigmap.c generator using the NDK. The
game draws a depth-tested perspective 3D neighborhood with planned exterior
walls and roofs, shared terrain corners, streets, and local venue schedules.
Orbit and pinch zoom reuse an uploaded mesh; the map remains a navigation tool.

Start at the capital, use Find places to choose a residential lot, travel
there, then lease it through Home. Sleep, cook, practice a hobby or call a
friend at home. Daily rent follows game time and unpaid rent is carried
forward, not silently lost. Work at actual generated workplaces and earn
career bonuses; eat at home or a food venue. Find places also lists local
venues. Meet local residents at generated residential lots and venues during
free hours, learn personality preferences and build persistent relationships.
Call known contacts at home; repeat-chat cooldowns and a daily limit avoid
unbounded rewards. Their activities retain the shared calendar, availability and
effects. Life goals record meaningful early progress. Home, finances, skills,
career, clock, position and progress are saved locally; New life requires
confirmation.

Travel validates the native cardinal route, shows a moving block marker and
a depth-tested resident proxy, then commits the complete trip on arrival.
Canceling or pausing during travel restores the original position with no
charge. This is block-scale navigation, not continuous tile-level walking.

Build from ports/android with JDK 17, Gradle 8.9, SDK 35, NDK 27.2.12479018,
CMake 3.22.1: gradle :app:assembleDebug. CI checks native geometry, pure Java
life rules and resident geometry, then assembles ARM64, ARMv7 and x86-64
APKs and captures emulator frames in portrait, orbit and landscape.

This is a larger playable mobile milestone, not full console parity.
Interiors, real articulated character animation, full console household/NPC AI,
tile-level collisions, native console save interchange, full careers and
audio remain to be ported. Host tests are not device performance measurements.

The emulator life smoke test uses the public UI to select a generated home, travel, lease, sleep, cook and reload the app, checking the actual stored state. Resident identities are mobile-only proxies; this is not yet the console population engine.

## 0.3 home life

Home opens a playable cutaway of the native residential lot rather than an action list. Its floor cells follow bm_lot_foot exactly, including wings and the existing generated entrance where provided. Furnished rooms are deterministically laid out with wall edges, a connecting passage, and collision-safe cardinal routes. Tap a tile to walk or furniture to approach and use it; accessible controls trigger the same routes. Sleep, cook, practice a hobby, call a contact, and rest only after the resident reaches the corresponding furniture. Exit via the entry. Interrupted movements have no unfinished action reward. Save and restore the committed interior cell; the full neighborhood map/3D scene returns on exit. These are mobile-generated ground-floor cutaways, not the original console interior furniture/upper-floor system. Native geometry and standalone route tests plus the real APK housing smoke test cover the new path. Device visual and performance testing remains necessary.

## Outdoor walking pass

Walk mode follows the resident in the existing depth-tested 3D scene. Tap visible ground to route across a 54x54 tile local area (three by three blocks). The native mask excludes building unions, water, pool cells, crop rows, tree trunks and fountain footprints, using the same material/plan helpers as the mesh. Paths use cardinal adjacent cells only; movement interpolates position, facing and a simple leg/arm swing, with ground heights sampled at step endpoints. On cancel/background, only completed tile steps are saved. Long-distance block travel remains separate. This is static outdoor collision, not dynamic NPC or vehicle collision or a full console animation port. The new host path test covers barrier routing and edge cases; native mask checks are in the bridge test. Android device testing is required.

Walk mode has a visible overlay with directional controls in addition to touch-picked ground; these route through the same collision map. The life emulator regression now also walks one tile east outside the rented home and checks that the actual tile and game time survive relaunch. A bridge can be crossed in walking mode; long block travel requires a land block as before.

## 0.5 resident schedules

Mobile residents now occupy one deterministic location at a time: home/sleep, weekday work, lunch and leisure with different personality preferences and opening hours. A bounded land-only block search prevents isolated destinations; the chosen lot is independent of camera position. Meeting locals queries their current scheduled location. Up to 16 depth-tested resident proxies are shown outside nearby active venues, using fixed distinct exterior slots and cached terrain heights. The player's leased home is excluded from the proxy population. The new host test covers unique destinations, daily rhythms, water barriers and bounded stable render snapshots. These are scheduled mobile proxies, not the complete console household simulation or animated crowd navigation. Android music remains unported; console contextual arrangements are preserved in their hidden archive.

## 0.6 playable public buildings

Enter opens a ground-floor cutaway using the same native footprint and front door as the 3D exterior. Nineteen existing public lot types have service-specific furnishings: workstations, food counters, activity stations, social seating, and rest seats as appropriate. Work, meals, and indoor activities approach their station before invoking existing native gameplay checks. Food counters generally operate 07:00–21:00, while lodging and convenience locations remain open. Outdoor parks, pools and farms keep their outdoor activity paths. Home furnishings and save keys are preserved; venue interiors persist their committed tile across relaunch. These are mobile ground-floor layouts, not all floors of the console buildings. The host checks cover 456 synthetic furnished layouts plus native generated footprint/door alignment; the expanded Android emulator test exercises a meal counter and interior reload. Device results are pending.

## 0.7 living streets and daylight

Residents retain their home-based schedules and now move through reachable land blocks during departures, lunch breaks and the return home, using a bounded cardinal commute (six game minutes per block). Conversation lists exclude travelers until arrival. Nearby street proxies independently walk along distinct exterior lanes, with facing and leg/arm motion based on monotonic time. They are still local exterior proxies, not full tile-level autonomous households. The on-demand renderer refreshes moving crowds at eight Hz when visible and resumed; the Crowds toggle keeps people visible without idle animation and persists locally. Terrain probes now use exact triangle bins, capped auxiliary memory with static crowd fallback, instead of repeated whole-mesh scans. The same game clock controls smooth daylight and night colors, without altering music. The new JDK tests verify route barriers, unique location during commutes, bounded gait and lighting, and 10,000+ bit-identical indexed height comparisons. APK, emulator and real-device profiling remain required.

## 0.8 multi-storey buildings

Interior floor counts now match the native building heights used by the Android exterior renderer (one to six floors). The existing ground-floor home layout is retained; larger homes gain study and exercise rooms, and taller public buildings place work and activity stations upstairs. A reserved, reachable staircase landing aligns on every level. The player walks there before changing one floor, and returns downstairs before exiting. The game clock advances two minutes per transition. Saved interiors include the floor index, with old saves defaulting to ground and invalid cells safely returning to the entrance/landing. Find places includes tall public buildings. The planner is tested against 756 synthetic building layouts, and the bridge and emulator workflows now check native floor counts, actual stair movement and upstairs save/reload. The cutaways are generated mobile layouts sharing the exterior envelope, not the original console room-by-room upper floors or separate apartment households. Device compilation and visual QA are pending.

## 0.9 character customization

Character opens a live preview of the actual generated model. Players can choose a name, six skin tones, six hair colors, eight tops, six trouser colors and four hair shapes. Confirm applies the selected appearance to the outdoor character and indoor cutaway; Cancel does not change the saved character. Appearance persists across relaunch and starting a new world. The detailed low-poly model has tapered/bevelled body parts, shoes, facial features and geometry-based hairstyles. The shader rotates four independently tagged limbs about shoulder/hip pivots instead of shearing by vertex height. Residents receive stable appearances from their seed and home ID, with a cheaper six-sided mesh, cached by appearance for the current bounded resident snapshot. The existing static terrain and soundtrack policy remain unchanged. Host tests verify persistence and geometry constraints; the emulator smoke test also exercises outfit changes and relaunch. Full APK and actual visual verification remain pending.

## 0.10 home decorating

The rented home's Decorate home button switches furniture controls into selection mode. Select a piece on the floor or via its button, then tap a free tile; Next spot is an accessible alternative which finds a valid new location. Moves update the actual collision and interaction grid atomically. Doors, stair landings, the player, other furniture and every path must remain clear; rejected changes leave the room unchanged. Room style offers six coordinated flooring, wall and upholstery palettes per floor, and Reset room restores just the current floor after confirmation. Decoration is free and does not advance game time. The saved layout is bound to the world seed and rented home coordinates, with individual invalid floor records falling back to generated defaults. Old saves and public buildings are unchanged. HomeDecorTest covers actual movement, obstructed passages, invalid placement, reset, identity and corrupt-save recovery. The Android gameplay smoke also moves the bed, applies a style, uses the relocated bed and checks persistence. Full SDK and emulator verification are pending.

## 0.11 shared household

At a leased multi-storey home (ground-floor and upstairs bed stations), the Household panel lets the player invite one local known resident. The invitation requires relationship 30, no overdue rent, a valid connected residential origin within three blocks, and a free resident (at home or at leisure). Once accepted, the same resident identity uses the shared address for its work, meal, leisure and commute schedule. Original-home spawning is suppressed in both local conversations and rendered street snapshots. The shared lease receives a fixed $4 daily rent contribution, so the player's portion is $8; existing debt is still paid and contribution never generates cash. Chat together is available only while the roommate is awake at home. The panel shows schedule/status and supports a confirmed move-out returning the resident to its original schedule. Household records are seed/address bound, checked against the contact book and native residential routes on reload, and cleared when the player moves or starts a new life. This is a bounded one-roommate model, not separate playable household members or a complete autonomous economy. Existing decor and music policy remain intact. Host tests cover invitation eligibility, capacity, billing, identity, persistence, commute and single occupancy; CI includes the new regression and existing Android gameplay checks.

## 0.12 home economy

The existing meal counter in a shop or convenience store now offers a real purchase list. Groceries cost $12 for three portions (up to 24 carried); cooking spends a portion before the original $5 ingredient fallback. A rented home's shop sells a $30 mattress (420 rather than 480 minutes for a full night's rest), $40 stove (55 rather than 45 food and 16 rather than 12 cooking skill), and $25 sofa (30 rather than 20 energy when used at home). Purchased upgrades are indicated on the matching furnishings, cannot be purchased twice, and are tied to the current lease. Moving preserves grocery stock but leaves installed upgrades behind. Store hours, cash, capacity and physical counter interaction are checked at purchase time. When a roommate is available for all 30 minutes, the kitchen offers cooking together; two portions are consumed, the existing daily conversation cooldown limits relationship rewards, and the shared meal increases fun. Old saves preserve the cash-cooking path and default to no upgrades or stock. The Android smoke extends the actual retail fixture to purchase groceries and a mattress, restore inventory after relaunch, cook at home and verify shortened sleep. Full Android integration and roommate invitation/meal playback still require device verification.

## 0.13 regular careers

At a real workplace station choose a regular employer or a casual shift. A regular contract records its generated address and lot type; work elsewhere is casual and does not advance that employer. Three, seven, twelve and eighteen completed employer shifts unlock Associate, Experienced, Senior and Lead (respectively $10/$20/$30/$40 extra on the next matching shift). Past global experience bonuses and skills remain. Locate workplace selects the actual lot; quitting resets only the employer rank, not skills or daily shift history. Native shift hours, hunger, energy and physical station checks still apply. One shift per game day is enforced across casual work, hiring, quitting, job changes and reloads. World/address/lot validation prevents a stale job being restored. Existing saves default to casual employment and preserve the last paid shift day. The new host regression tests employment and overflow bounds; the extended emulator smoke hires at the generated shop, receives pay and attempts a second shift after restart.

Rotation QA: v0.11 timed out when its portrait screenshot remained portrait after a settings-only rotation request (portrait rendering/orbit had passed). The test now explicitly locks WindowManager rotation, checks screenshot dimensions before verifying the render surface, and saves display diagnostics if rotation itself fails. This is a test-harness hardening, not a verified fix for any actual device rotation issue.

## 0.14 contextual resident conversations

A conversation now opens with a greeting that uses the relationship, the resident's actual scheduled activity and location, and the previous successfully discussed hobby. Choose from six familiar topics or ask about the day; the resident gives a topic-related response and three relevant follow-up choices. Only completing a follow-up commits time, needs, charisma, and relationship gain. Supporting, asking a question, or disagreeing respectfully affects the relationship score. The existing daily cooldown/cap still applies. Calls from home use the same flow and known schedules block calls while a resident is sleeping, commuting or at work. Conversations recheck availability before completion; canceling or changing topics has no gameplay cost. Older five-field contact records load unchanged, and new records preserve the last topic. This is a deterministic branching conversation system, not free-form AI or a full autonomous simulation.

The previous v0.13 emulator passed portrait/landscape rendering and the home economy scenarios but stopped at the career fixture's over-escaped regex. The fixture now parses numeric distances correctly and retains every existing career assertion. Host dialogue coverage and contact persistence are checked by CI; the full updated Android build remains pending.

## 0.15 scheduled meetups

Contacts with a relationship of 10 or more can arrange one meetup at a time. The planner looks through the existing resident routine for a public destination today or tomorrow where the resident remains available for at least 60 minutes, including the 30-minute arrival window and the normal 30-minute conversation. It checks the native route and travel time before proposing a meeting. This does not teleport residents or alter their normal routines. The contact list shows the meeting plan and can select the actual venue after the player exits any current building. Visit the lot and complete a normal in-person conversation (at the social station if the venue has one) with the correct resident during the arrival window. The planned resident is prioritized in the local list. Only that conversation increments completed meetups; merely booking or calling does not earn rewards. Missed meetings can be canceled or replaced. Saves validate the world, contact, public venue and date; expired meetings are discarded on reload. Moving house or taking the planned contact as a roommate cancels the relevant plan. The JDK regression uses the real resident scheduler and covers travel, uninterrupted availability, completion window, identity, expiry and save validation. Device UI verification remains pending.

## 0.16 populated interiors

Up to four currently scheduled residents are drawn in accessible public interiors and an awake roommate appears downstairs at home. Work and lunch use the relevant service floor; planned meetups prioritize the social floor. The existing social station remains available for the larger local contact list. Each visible resident has their persistent generated appearance. Tap a person to walk to an adjacent tile and start a conversation, or use the social station as before. The same collision-aware search now routes floor walking, furniture, exits, stairs and resident approaches around occupied cells. Placement rejects layouts that block an exit, stair, station or another person's approach. Narrow rooms may show fewer residents to preserve access. Decoration temporarily clears the visual crowd, then recomputes valid placements. Residents are static indoor proxies refreshed by game actions, not autonomous animated indoor characters. The portable regression verifies layout determinism, walls, occupancy, corridors, accessibility and conversation adjacency; APK and end-to-end device verification remain pending.

## 0.17 indoor movement

Visible indoor residents now take independent cardinal steps using the existing collision and connectivity grid. Each candidate move is validated against the player, walls, other residents, entry, stairs and access to all furniture and people before occupancy changes. A bounded round-robin update moves at most one of four residents per tick, interpolating a short walk animation and gait with an 80 ms refresh only during movement. Positions are retained when the same resident snapshot is refreshed. Player walking, dialogues (window focus), decoration, invisible views, backgrounding and the existing Crowds setting stop the indoor animation; occupancy remains at the last committed tile. Narrow rooms may keep residents stationary. The new portable regression advances 1,200 movement ticks with a changing player position and verifies safety, reachability and movement by every resident. This is local ambient walking, not full task-driven NPC AI. Full APK and emulator verification remain pending.

## 0.18 goal-directed indoor routines

Indoor resident movement now targets the standing tiles of an actual service or furnishing instead of random pacing. Workers head toward workstations, lunch customers toward counters, leisure residents toward activity/social stations, and roommates toward kitchen, hobby desk or sofa depending on game time. Meetup participants prioritize the social station. A bounded multi-source cardinal search routes around walls and occupied tiles; every candidate still has to preserve access for the player, doors, stairs, furniture and other residents. Residents stop at an available goal and wait if no safe step exists. The renderer preserves current positions when just the routine changes and stops the movement callback entirely when no move is possible; player movement, schedule changes or focus restoration wake it again. Local conversation lists and visual residents share the same schedule-entry selection. This is station-directed movement, not yet simulated task execution or a general autonomous household planner. The portable regression verifies wall detours, target changes, arrival, reserved cells, repeated multi-resident goal changes and last-station protection. Full Android and emulator testing remains pending.

## 0.19 household upkeep

Home condition now changes on fixed three-hour game-clock boundaries even while the player is away. The Home care panel reports cleanliness, and a 30-minute cleaning action costs six energy, restores up to 25 cleanliness and preserves cash and groceries. Very untidy homes have a modest five-point penalty to ordinary rest; sleep itself remains unchanged. Visible dirt is a subtle, bounded floor overlay that does not affect collision. Roommate food and energy advance on hour boundaries against the existing resident schedule. Roommates sleep, eat from their own abstract budget, rest at home and clean when at home and able. Shared meals actually replenish the roommate's food; personal needs and task counts are shown in the home care panel. Autonomous upkeep does not spend player money or groceries. Save data is bound to the world, home and roommate, with valid home condition retained when the member changes. The model uses bounded discrete time steps rather than background real-time processing and does not yet animate completed chores. JDK regression covers chunk invariance, needs, chores only at home, week rollover, shared meals, bounds, rest penalty and save identity. The emulator smoke now also checks manual cleaning, costs and restoration. Full v0.19 integration verification remains pending.

## 0.20 articulated indoor activities

Indoor characters use tile-local articulated poses for walking, working, cooking, eating, resting, reading, exercising, talking and cleaning. A resident uses the appropriate station pose only after reaching a valid standing tile; an obstructed resident stays idle rather than pretending to have reached the task. Newly arrived residents play a short motion clip and then hold their activity pose. Player actions animate only after successful gameplay changes (including cleaning, cooking, eating, resting, working and study), without delaying or repeating simulation effects. More detailed silhouettes include sleeves, hands, shoes, necks, hair, facial features and appropriate small activity props. The player has a subtle ground marker. The render path reuses a pose buffer; clips update at 80 ms intervals for 1.2 seconds and stop when idle, decorating, walking, or unfocused. This improves cutaway 2D presentation; autonomous household chores still run on the existing discrete clock model, not on per-frame animation completion. The host regression covers 1,230 sampled poses, safe values, actual goal checks, action mapping, mirroring and distinct limb motion. SDK build and visual QA are pending.
