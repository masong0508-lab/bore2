# BORE 2 Android (0.49)

## Start a life in San Boreas

Choose **Create a Bore** and design your resident. You can add a dog before choosing a home. Review the price and balance, then choose **Buy and move in** to begin on a residential street in Bore City. **Continue** appears after that first purchase is saved. **Worlds** has three separate saves. In an empty slot, choose **San Boreas** or **New map**, then **Create a Bore**.

**My day → Life goals** shows progress across six milestones. **Life saves** exports or restores the selected world.

Your portrait opens the journal. Tap Energy, Food, Fun or Social to choose care. The gold button on Live suggests an action based on the selected lot, your household and your needs. Use the route preview to see the arrival time and energy cost before setting off.

| Tab | Things to do |
| --- | --- |
| Live | Find a place, travel, visit home, enter a building or edit your character |
| Places | Explore the map, adjust zoom, inspect a lot or return to your location |
| My day | Check work, activities, goals, meals and time controls |
| People | Meet locals, visit contacts, open Pet Center or check your family |
| Game | Save, export, choose music, change settings or return to the title |

After moving in, tap **Home** to step inside. Existing rental agreements keep their original terms. A lease costs $75 plus $12 per game day.

Inside a building, the controls switch to that room’s stations, stairs and available actions. Use **Menu** for the journal, saving, music, settings or help. **Save and title** keeps your progress.


## Walking time

In **Walk mode**, tap clear ground to set a destination. Tap again to change course or press a direction to take one step after the current one. Your Bore finishes the step in progress before turning. An unreachable tap leaves the previous route in place. Each completed step counts once toward the clock.

**Settings → Walking clock** starts on Normal. Every 2.4 seconds of outdoor walking advances one game minute, or 15 ordinary paved tiles. The clock, daylight and needs now update as you finish tiles, even if you keep changing direction. Stopping halfway through a step only counts the tiles you finished. Choose Classic for the previous 1.2 seconds, Slow for 4.8 or Very slow for 12. An explicit choice and any partial minute already walked carry over. The setting leaves your movement speed and the duration of trips, jobs and waits alone.

Fun now loses one point every three game hours and Social every four. Wait previews include these changes. Individual activities can still cost or restore needs immediately.

## Music and headphone playback

Open **Game → Music** or use the indoor menu. **Choose track** lets you search by title or artist within the current set. Select **Sound mode** during a song to compare mixes. Your selection is saved on this device.

| Sound mode | When to use it |
| --- | --- |
| Device spatial | Leave the phone’s spatial audio enabled. On Android 13 or later, the player checks the current route and offers six channels to the system when supported. The output line shows 5.1 or stereo fallback. |
| Headphones | Switch off other surround effects to hear the built-in stereo headphone mix with short room reflections, crossfeed and a centered low end. |
| Studio stereo | Use this for ordinary speakers or headphones with no added room sound. |
| Classic | Play the original score with the legacy interpolation and level balance. |

The first run picks Device spatial if the route advertises support, otherwise Studio stereo. The 5.1 signal is an upmix of the score. The phone handles virtualization. The game does not encode Atmos or change phone settings.

The new modes use a 48 kHz band-limited renderer and per-song gain, tone and width settings with linked peak control. Thirty arrangements have corresponding studio references. Other scores use their measured balance and a common tonal curve. The compact score bank still supplies the notes and samples. No network or separate album is needed.

## Pet Center

Open **People → Pet Center**, use the **Pet Center** button at home, or visit from **Character**. Meet six dogs and review the $150 adoption before confirming. **Create a dog** lets you name a companion and choose a breed, coat, collar and temperament for free. You can keep one dog per family.

At home, your dog follows you between furniture stations. Tap the dog or its small portrait to reopen care. Your dog steps aside when you decorate. Outdoors, the portrait keeps care within reach. Play takes 15 game minutes and improves your resident’s Fun and Social. Feeding costs $3 when your dog is hungry. You can edit your dog without resetting its needs. The Life saves export includes your dog's name, appearance and needs. Earlier pet-free backups still load.

## Keep your family when changing installations

Test builds can have different signing certificates. Before uninstalling, leave the building, finish your trip and use **Life saves → Export life**. Save the file in Downloads and verify it is there. On a new installation choose **Life saves** from the title and select that file. If you have already started a life, use **Game → Life saves → Restore life**.

## Music

Open **Game → Music → Toukebox → Choose track** and scroll to the last entry for
**YOU'RE A WINNER V9** by DIPPINN CORPORATIONS. The standard APK contains
127 tracks. The candidate contains 128 and keeps Duck & Cover immediately
before Winner. Both editions retain the original Winner at ID 34 and the
74-track archive. The sequencer plays the original V9 band notes alongside
the intro, vocals and saxophone using two reusable sample buffers.

## Previous update — resident queries and player focus (0.43)

Indoor player walks now pause while a dialog owns focus or the interior view is
hidden. The player stays at the same point in the current step, and dismissing
the dialog resumes the remaining walk before the chosen activity takes effect.
Leaving the game or replacing the interior still cancels the pending activity.

Resident snapshots skip homes that are beyond the maximum reachable distance.
A venue query considers 25 ordinary home positions instead of 49; a radius-two
street query considers 97 instead of 121. Resident identities, ordering, routes,
and the separate roommate lookup are preserved. These are reductions in
scheduling work; physical-phone frame rate has not been measured.

The new production-view regression covers focus, visibility, stale callbacks,
repeated pauses, and exactly-once arrival. An installed-game check opens Music
during a walk to the desk, verifies the complete save remains unchanged while
the dialog is open, then verifies one completed activity after dismissal.
Both APK variants passed the installed checks and complete release audit. All
15 required CI jobs are successful, with one same-source gameplay-job retry for
an existing input-calibration deadline. The complete care saves still match
0.42; both builds' player-dialog saves agree. See the
[verified 0.43 release record](../../docs/ANDROID_AI_2026-12-09_043.md), including
export/restore guidance for the fresh signing certificates.

## Previous update — resident map reuse (0.42)

Household care and the displayed neighborhood can reuse their resident maps when
the player is away from home. This reduces repeated terrain loading and resident
planning during waits and other actions. The cache retains at most two areas and
clears them when a new world is initialized.

The generated action regression compares every street actor's identity and
position and the complete household-care result while reducing native resident
map loads from seven to two in its split-wait sequence. This is a workload
measurement; physical-phone frame rate has not been measured. Both APK variants
passed the installed gameplay and API 24/35 compatibility checks; all fifteen
source-matched CI jobs succeeded on their first attempts. See the
[verified 0.42 release record](../../docs/ANDROID_AI_2026-12-09_042.md).

## Previous update — household arrivals (0.41)

Hungry roommates can now eat when they finish a commute and settle at lunch, at leisure, or at the leased home. This includes arrivals between the game's hourly checks. A roommate uses their own food budget, so personal meals leave your funds and groceries intact.

Roommate needs still decay each hour, and rest and cleaning remain hourly decisions. Household dirt accumulates every three hours. Existing saves load with their recorded household condition and meal counts. An arrival can earn a meal only when a game action crosses it.

The generated action-clock tests and both installed APK variants passed the household arrival, reload, and Android compatibility checks. See the [verified 0.41 release record](../../docs/ANDROID_AI_2026-12-09_041.md).

## Previous update — resident agendas (0.40)

**Contacts** shows a resident's current routine and the time and place of their next settled routine today or tomorrow. For a commuter, that means their arrival. Contacts outside your household also show the next possible phone call based on the resident's routine and your conversation budget. Calls require being at home with enough energy. Opening or dismissing the contact details leaves the saved game as it was.

In a conversation, **How is your day? → What are you doing after this?** reflects the resident's plans after the 30-minute conversation. A roommate's current household intention takes priority. Forecasts use existing routines, so they describe the resident's movements only through tomorrow.

For a ready appointment at a venue with a **Meet locals** station, **Contacts → Talk here** takes you to the station and puts the available appointment contact first in **People here**. A resident who is working keeps their usual floor and role. Meetup search checks the same travel, conversation and availability rules and can skip minutes within known schedule intervals.

## Previous update — venue continuity (0.39)

Free guests can join a shared activity when their schedule places them at the venue at both ends of the session. A hotel guest on the dining floor can join an upstairs activity. **Meet locals** lists up to eight people on the current floor. A successful session can award one eligible guest a relationship gain and preserves the last real conversation topic.

Residents who stay in a room keep their cells when the roster changes, while new residents fill safe spaces. A walk already in progress keeps its position and elapsed time when its resident stays. A ready meetup contact can take an available safe place or replace a stationary resident when the room is full.

Host tests covered generated hotel attendance, cafe seating and interrupted indoor movement. The installed-APK checks verified paid and refused hotel sessions, cold reload, floor-specific locals, cafe seating and a direct conversation with a worker outside the eight-person menu. All 15 CI jobs passed, and both the normal and full-content Android artifacts passed their audits. See the [0.39 report](../../docs/ANDROID_AI_2026-12-08_039.md).

## Previous update — resident continuity (0.38)

An indoor resident keeps the same visible walk when a dialog takes focus or the app goes into the background. The walk resumes from its paused position. Tapping a moving resident, a floor tile or a service queues one action until the resident lands, then computes a fresh player route. A newer tap replaces the queued action; Back and backgrounding cancel it. Turning Crowds off prevents new steps and lets the current step finish while the room is active.

Contact details explain whether a local conversation or phone call is available before opening the topic picker. Schedule, location/access, conversation cooldown, daily limit and energy are checked again when the conversation commits. Shared meals and brief check-ins preserve the last real interest discussed, so a remembered Books chat is not replaced by an invented Cooking conversation. Existing relationship rewards, contact saves and meetup rules remain compatible.

The normal [Android workflow](https://github.com/masong0508-lab/bore2/actions/workflows/build-android.yml) retains the APK, native gameplay/music/AI evidence and API24/4 KiB plus API35/16 KiB compatibility checks. Select a successful run for this version and download **BORE2-Android-candidate**, then extract `BORE2-Android.apk`. The [0.38 report](../../docs/ANDROID_AI_2026-12-08_038.md) records the tested source, actual results and remaining scope.

## Previous update: resident planning (0.37)

Residents can traverse narrow passages between safe stopping cells. The normal adjacent-step policy runs first; if everyone is blocked, the planner can cross up to four real cardinal edges to a landing that preserves every player route. Animation follows each edge at the existing walking speed, and tapping follows the visible position. The entry may be crossed when the player is elsewhere, but residents never stop on the entry or stairs. Player movement, decoration and view changes settle resident motion before other movement begins. Residents already at their goal skip the repeated distance search.

Meetup offers now account for the same conversation cooldown and daily interaction limit used by actual conversations, including interactions earned through shared activities. Offers use a reachable eligible arrival within the existing window and search tomorrow when today's interactions are used up. Existing plans recheck availability, and **Until meetup** can wait precisely for the contact to become available at the venue. Contact and meetup saves, conversation rewards and the normal 126-track soundtrack are preserved.

The normal [Android workflow](https://github.com/masong0508-lab/bore2/actions/workflows/build-android.yml) retains the APK, gameplay/music/AI regressions and API24/4 KiB plus API35/16 KiB compatibility checks. Select a successful run for this version and download **BORE2-Android-candidate**, then extract `BORE2-Android.apk`. Exact results and scope are recorded in the [resident planning report](../../docs/ANDROID_AI_2026-12-08.md).

## Previous update: resident AI (0.36)

Roommate intentions now use the same food, energy, cleanliness and personality decisions as the hourly household simulation. Urgent hunger and exhaustion take priority; Foodie and Lazy residents tend to eat or recover earlier, while Neat and Messy residents have different cleaning thresholds. Satisfied residents prefer reading, hobbies, stretching, company or relaxation according to their traits. Home care and Household show **Next** and **Why**, and the roommate's day conversation uses the actual current plan. A follow-up after a conversation checks the newly advanced clock.

Indoor goals retain safe player access and separate the activity pose from the furnishing: tidying near a sofa uses a cleaning pose, and reading at a desk uses a reading pose. The first placement follows the current intention; later changes use ordinary movement. An NPC waits when a narrow passage would otherwise block the player's room access. Seeking company does not invent a call or award a relationship, and leisure animation does not grant money or skills. The existing one-roommate model, ten-field household-condition save and 60-key life backup remain.

Neighborhood schedules reuse bounded, per-grid reachability, destination and commute data while preserving their exact previous locations and times. Indoor navigation reuses separate distance/parent/queue storage and allocates only the chosen returned player route. The normal soundtrack remains 126 tracks. Actual-method desktop benchmarks and their cold-cache tradeoff are documented in the [AI pass report](../../docs/ANDROID_AI_2026-12-07.md); they do not establish Android FPS.

The normal [Android workflow](https://github.com/masong0508-lab/bore2/actions/workflows/build-android.yml) retains its APK, API30 gameplay/rendering and API24/4 KiB plus API35/16 KiB checks. It also runs a real generated-household fixture through the installed APK's Wait UI, checking autonomous chores/meals/rest, no remote cleaning while at work, unchanged player resources, displayed intentions and cold reload. Select a successful run containing the changes, then download **BORE2-Android-candidate** for `BORE2-Android.apk`.

## Previous update: resident continuity (0.35)

Residents now arrive with the neighborhood mesh in the same successful GPU-buffer commit. Previously a scene rebase changed the mesh revision before its UI-ready callback could submit the matching residents, so the first new-scene frame omitted every resident. The new handoff includes the prepared population, preserving its world positions on the new ground from that first frame. A failed upload retains the previous scene and population; a deliberately empty population removes the old residents immediately.

The UI callback reuses that snapshot and its schedule-cache values instead of calculating the population again. A production-renderer event-order regression records the actual draw submissions, GPU-upload boundary and queued UI callbacks: the old source and a removed-adoption mutation submit zero residents on the first rebase frame, while the corrected source submits the expected resident before its callback runs. It also covers replacement requests, failed uploads, new origins/heights, GL context recreation, empty populations and malformed inputs. These checks establish submission and ownership continuity; native APK/emulator verification remains a separate workflow. [Host evidence](../../docs/rendering/2026-12-07/android35-resident-host-results.json).

## Previous update: foreground audio recovery (0.34)

The version 33 Android 15 / 16 KiB runtime check exposed a startup recovery gap: Android denied the resume, top-resumed and window-focus audio requests, then the app had no remaining opportunity to request focus. Native rendering and orbiting had passed, but music never started. The failure is retained as a failed audio check; it is not treated as a passing render/audio run or hidden by a retry.

A denied resume now retains three additional attempts, spaced 500, 1,000 and 2,000 ms apart after the app has current window focus and, on API 29 or newer, is top resumed. Every attempt still requires an actual Android focus grant before any playback. Losing either foreground signal, an audio-focus callback, backgrounding, muting, disabling, closing, an error or an explicit music control cancels startup recovery. Already granted playback keeps its existing behavior when an in-app dialog changes window focus. A stale timer from an earlier resume cannot affect a newer session, and persistent denial exhausts the finite budget without repeated requests.

Host regressions reproduce the exhausted lifecycle sequence and verify delayed grants, bounded denials, callback order, legacy API readiness and cancellation across foreground sessions. The failed device evidence did not include AppOps or UID capability state, so it does not establish that Android's denial was transient. Compatibility diagnostics now retain those read-only system records; assertions and timeouts remain unchanged. Use the version 34 APK/emulator workflow result for actual startup, playback and lifecycle verification. Rendering, world generation, saved coordinates and soundtrack bytes are unchanged by this correction.

## Previous update: world-edge rendering (0.33)

Walking near an outer world boundary now keeps the native scene, collision grid, player and picking in the same world coordinates. Previously the map's zoom-dependent center could push the 3D neighborhood several blocks away from the player; native mesh construction also moved near-edge requests inward without updating the origin used by Java. Walking now requests the same center as its 3×3-block collision grid. The renderer preserves that origin and fills the bounded portion beyond the finite world with ocean. Map and overview windows retain their existing bounds, and returning from walking requests the correct overview scene.

This supports walkable tiles in every valid world block, including blocks 0 and 1023, without relocating saved life/tile coordinates or changing world generation. Ocean and other blocked terrain remain unwalkable. The 9×9-block mesh budget and the fixed ±26.5-tile follow offset from version 32 are retained, with the same 22-tile ordinary follow distance and zoom/fog continuity.

Regressions first reproduced both wrong-origin failures, then verified all four edges and corners in generations 8 and 9. Actual native mesh/mask/height fixtures feed Java's production routing and ground-query code: 64 routes and 3,392 steps retain their world positions, ground heights and follow coverage. Tests also cover every map radius control setting and retain the prior camera/rebase suite. The outermost-land fixtures use the existing world editor API only in tests; naturally generated shores need not reach every world edge. Use the version 33 APK/emulator workflow result for device verification; host fixtures do not measure phone frame pacing.

## Previous update: rendering continuity (0.32)

Walk-mode camera distance and boundary fog now stay anchored to the player across neighborhood mesh swaps. The previous 0.31 coverage calculation could change the physical camera distance when the same player position was expressed relative to a new mesh origin; its edge fog could also change abruptly on shared terrain. Follow mode now reserves the full ±26.5-tile walking offset, using a fixed 54.5-tile extent with a 45.5–54.5 fade interval around the player. Overview mode retains the 81-tile extent and 72–81 fade interval. Drawing, picking, residents and the player use the same active camera and fog origin.

The ordinary 22-tile follow distance is unchanged. The tradeoff is a tighter maximum follow zoom: at a 1280×512 viewport, yaw 42° and pitch 76°, a requested 105 tiles is limited to approximately 46.53 tiles throughout a mesh rebase; overview mode still allows approximately 73.63 tiles at that angle. The requested zoom is retained. Entering Walk mode waits for a compatible actor mesh before applying its initial zoom, and pinches during that wait are retained without moving an unrelated old overview. This does not redesign the existing world-edge map-center clamping behavior.

Regressions cover 200,000 foreground camera configurations, identical physical camera positions and world-point fog through ±18/±36-tile rebases, fully faded departing/arriving strips, and deferred initial follow activation versus later scene swaps. Use the version 32 APK/emulator workflow result for this correction; version 31's successful workflow does not verify it.

## Previous update: rendering continuity (0.31)

The 3D camera now accounts for the viewport shape, orbit, pitch and follow position when choosing its actual zoom distance. It keeps foreground ground coverage inside the bounded native 9×9-block mesh. The last half block fades into the current sky color, so shallow horizon views and wide overhead views do not expose a sharp square end to the world. Requested zoom remains within 10–105 tiles; wide views may stop farther inward to preserve visible terrain. Drawing and tap picking share the resulting projection matrix.

Physical trees now keep the same positions and silhouettes throughout that mesh. Previously, changing the neighborhood center could remove four to seven park trees or a forest tree while those invisible trees still blocked movement. The regression checks each tree's actual world position, ground height and collision in generated generation-8 and generation-9 neighborhoods before and after recentering. Camera tests cover portrait and landscape views, every control pitch extreme, multiple orbit directions, follow offsets and zoom levels. Host geometry/math tests and offscreen GLES captures do not substitute for Android emulator or phone verification; the normal APK and runtime workflows remain required. Saves, world generation, activities and soundtrack are unchanged.

## Previous update: weekly clubs (0.30)

Thursday adds 24 new local activities (IDs 96–119) across the twelve venue groups. The activity calendar and actual station menus both use these entries; the native bridge and Android entry validation accept all 120 activities. The new regression exercises the Thursday cafe's paid Bread lab and retains Tuesday, Wednesday, weekend and original weekday fixtures. No existing activity IDs, world generation, save format, contact rules or soundtrack were changed. Android SDK/emulator and hardware verification are required.

## Previous update: community world (0.29)

Twenty-four new Tuesday sessions (IDs 72–95) join the 72 existing activities. Each venue has one free community-service program and one learning or leisure option; the existing Monday/Thursday/Friday, Wednesday and weekend sessions remain. The map calendar's venue detail now displays the native description, need effects, skill gains and possible contact reward before any spending. Successful participation may add +6 affinity for community sessions or +3 for sufficiently social sessions to one resident who is free on the same venue and floor at both start and finish. It uses the normal saved contact book, shared 30-minute interval and three-interaction daily limit, preserves the prior conversation topic and does not complete scheduled meetups. If no qualifying local resident is available, no contact is created. This does not simulate uninterrupted attendance between the endpoints. The shared settlement lookup uses a bounded sorted ID index; original world layouts, road order and save formats remain intact. New runtime tests are required.

## Midweek world (0.28)

The activity calendar now includes two new Wednesday sessions at every one of the twelve existing venue groups. The 24 appended IDs (48–71) are available in the actual native activity station, not just the directory. Monday, Tuesday, Thursday and Friday still use the original weekday sessions, and Saturday/Sunday retain all existing weekend sessions. The same fee, age, time, energy and reward rules apply across the four ports. Android's calendar and station regression exercises a real $6 Wednesday tea tasting. The DS replay retains both original entrance cases and adds the $14 Wednesday pastry lab. No save fields, soundtrack IDs, or existing activity IDs changed. The same shared world improvements reduce highway lookup comparisons with a 140-byte index and avoid interpolation on flat terrain patches, with exact legacy-result tests. New builds and device verification remain required.

## Render scheduling (0.27)

Prepare the two CPU mesh indexes on the existing serial neighborhood worker, before submitting the immutable prepared scene to the graphics thread. Superseded requests stop between preparation stages; only a successful GPU upload adopts the mesh and its matching indexes. Missing bounded indexes still use the original exact scans. Reuse projection/view matrices when the actual camera inputs and viewport are unchanged; compute the inverse only on demand for picking and invalidate it when camera inputs, viewport, mesh or GL context change. The host checks exercise ownership, cancellation, fallback and one camera update across 601 stationary frames, plus motion/rotation invalidation. This does not change world geometry, draw distances, lighting, resident behavior, saves or soundtrack. Device frame-time impact requires measurement.

## Render queries (0.26)

The 3D renderer uses six-tile ground-query bins instead of 18-tile bins for resident/actor height probes, with the same one-million-reference limit, automatic coarse fallback, and original full scan fallback. Exact tap picking uses conservative padded three-dimensional bounding boxes over consecutive 96-triangle groups, retaining the original triangle hit test and scan order, including walls, roofs and occlusion. Invalid or oversized indexes fall back to the old scan; both indexes belong to the successfully committed mesh and are discarded when that mesh is replaced. No visible geometry, world, soundtrack, collision or save layout changes. Host fixtures check bit-identical heights/hits, edges, roof occlusion, budget fallback and candidate counts. Synthetic benchmark: 47,357 vs 126,399 height candidates and 446,688 vs 27,799,200 ray candidates. These are query-work counts, not measured device FPS.

## Career hours (0.25)

Regular career details now show the native workplace's actual hours, latest possible start for a full shift, duration, energy/food costs, gross wage (including experience and employer rank) and skill gain. The first work-station job/casual choice uses the same non-mutating pay calculation as the actual shift. Closed workplaces provide a schedule explanation. When a full shift opens within 60 minutes and the player will still meet its requirements after waiting, the station offers an exact neutral wait. Confirmation revalidates the world, date, station, daily limit and projected needs. Waiting never starts or pays for a shift; use the work station again. Offices and towers have no weekend shifts. Existing careers, activity calendar, 0.23 portable saves and soundtrack remain compatible; no save fields were added. Host and emulator checks exercise real hours, wage preview, cancellation and separate payment. New runtime verification is required.

## Activity calendar (0.24)

**Find places → Activity calendar** lists up to twelve actual scheduled venues in the current map window, with the two weekday/weekend activities, opening hours, fee and duration. **Tomorrow / Today** previews the native calendar without advancing the game. Selecting an entry computes only that venue's actual local route; the preview reports travel time, energy, arrival clock and projected cash after existing rent rules, plus native activity eligibility when the arrival day matches the calendar day. When there is no route or insufficient energy, the preview explains it rather than teleporting the player. **Select venue** only selects the map lot; travel, entering the venue, walking to the correct station and paying for activities still use the original gameplay. Eligibility is recalculated at the station. The directory does not reserve activities or change save data, soundtrack assets or console code. Host checks cover exact venue IDs, nearest ordering, caps, midnight/weekend rollover, existing debt, shared rent and exhaustion; the device regression checks Friday versus Saturday entries and read-only selection. Physical device and new workflow verification are separate from this implementation.

## Portable life and activity hours (0.23)

The current Android port includes the shared generation-9 world and all 48 calendar activities, mobile interiors and careers, saved household progress, and a sequenced Toukebox. Use **Music** to choose normal tracks or the **Music archive**, change volume, skip, or pause. The default build packages 127 tracks. The 128-track candidate keeps Duck & Cover at ID 126. The archive retains all 74 contextual arrangements.

Use **Life saves** while outdoors and stationary to export a `.bore2save` file through Android's document picker. It includes the current world generation, location, clock, character and appearance, money and needs, skills, home, household, furnishings, career, contacts and meetup progress. Keep the file somewhere you can access after replacing the app. **Restore life** validates the selected file and shows its character, time, funds and home before **Replace life** changes this device's save. Canceling the picker or preview leaves the current life in place. Music settings remain separate. This is an Android life backup, not a console memory-card converter.

The portable format is versioned and limited to 32 KiB, with typed fields, value checks and a checksum. Document-provider reads and writes run off the UI thread. Only the small confirmed local preferences transaction stays on the UI thread, preventing a recreated activity from loading an intermediate restore state. A failed commit attempts to restore the previous values, including absent keys; unrelated preferences are retained. The outgoing activity suppresses its save callbacks after a successful replacement. The emulator gate uses the actual file picker to export, cancel, reject a damaged file, restore all 60 world fields and cold-reload the result.

Local activities now display their opening and closing hours. At the activity station, an opening within the next hour offers **Wait until opening** with the exact wait and normal time costs. Confirmation checks the same world, day, clock, venue, floor, station and activity again. Waiting does not join or reward the activity; select it again once open to pay its usual fee and participate. The device regression uses the real Monday cafe workshop, waiting from 07:45 to 08:00 before a separate $18, 45-minute activity.

Use **Wait** beside Rest to advance 15, 30 or 60 minutes outdoors. At the correct meetup venue, a meeting starting within the next hour also offers an exact wait to its start. The choices show the time, all four need costs, rent payment and resulting arrears before confirming. Cancel changes nothing, including idle Walk mode. Waiting advances resident schedules, household upkeep, passive needs and the existing rent clock without granting rest, skill, money or relationship rewards. Food and energy costs follow crossed clock boundaries, so several short waits cost the same as a continuous wait. Existing movement guards and saved progress remain in use.

Music uses the existing BDM2 notes and instrument samples, mixed at 44100 Hz independently of rendering. The APK stores the bank without ZIP compression for direct asset reads, and the player decodes only the selected song. Backgrounding and focus loss pause output; rotation preserves the player. Music preferences use a separate file and do not change game saves. Platform sound effects, voice/film audio, console save interchange, the complete console household simulation, and console-only expansion/minigame flows remain outside this milestone.

[Android 15 restricts audio-focus requests](https://developer.android.com/media/optimize/audio-focus) to the top app or a foreground service. A denied resume request gets one further opportunity when this activity becomes top resumed and one when its window gains focus, followed by the bounded foreground recovery described for version 34 above. The actual focus result remains authoritative. A grant, focus callback, pause, close, or explicit music control cancels the remaining recovery budget; normal focus loss cannot trigger automatic reclamation through later dialog/window events or timers. Debug builds record each attempted request's source and result. Host regression checks cover both callback orders, cancellation and the finite retry budget; real API35 playback remains a separate device gate.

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
