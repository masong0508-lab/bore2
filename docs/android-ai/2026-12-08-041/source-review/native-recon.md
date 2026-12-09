# Android 0.41 household AI native fixture reconnaissance

Verified at `7d0d9d2a4f9a1aef8474b872e854cec5c8b81c12` using the checked-in C world generator, production Java schedule and care classes, and a scratch Java probe. The ordinary checked-in household fixture also passed. No tracked files changed. This workspace has neither `adb` nor an Android emulator executable, so all current measurements are host observations. The UI outcomes below are assertions for a packaged APK run.

## Real native fixture

| Field | Value |
| --- | --- |
| World | Seed 1234, generation 9 |
| Leased home | (491,424), packed key 27787755, lot 4, TWO-STOREY, two floors |
| Ground floor entry | Cell 282, row 15 column 12 |
| Resident's original home | (491,422), packed key 27656683, native two-storey residential lot |
| Resident | Dale Dale, trait 10, Neat |
| Native route from lease to resident's original home | 2 blocks, packed steps `[27722219, 27656683]`, via (491,423) |
| Household save | `1,1234,27787755,27656683` |
| Contact save | `27656683,60,0,1,0,3` |
| World work venue | FARM (488,424), packed key 27787752, lot 20 |
| World lunch venue | DOZE MOTEL (494,424), packed key 27787758, lot 15 |
| Evening venue | Open lawn (490,423), lot 16 |

The generator already emits Dale as candidate 13 of 28. Its current stdout digest is `c1db4235a6a11a4ad2934659923564a77d14260cf9f22cb6ecf5914a2c86be8f`. `AIFixture.java` returns after the first acceptable control household, currently Neat Ben Moss, home (490,416), member (489,417), entry 173. Keep that control and also recognize the exact Dale scenario, or add the Dale checks as an independently named scenario reading the same C output. Validate `Household.load`, native residential lot pair, native valid route, actual `BuildingPlan` entry, and the production Java `locatedAt` schedule through the lease. The app's call `residentGridAt(homeX,homeY,6)` sets the cache coverage margin. A fresh grid is radius 10, as supplied by `ai_fixture.c`. Radius 6 is enough to cover this schedule's required radius-three reach, and will usually reuse the containing cached grid.

### Actual Wednesday schedule

| Half-open time interval | Phase | Block |
| --- | --- | --- |
| 11:59–12:00 | WORK | 488,424 |
| 12:00–12:06 | COMMUTE | 488,424 |
| 12:06–12:12 | COMMUTE | 489,424 |
| 12:12–12:18 | COMMUTE | 490,424 |
| 12:18–12:24 | COMMUTE | 491,424, the shared home block |
| 12:24–12:30 | COMMUTE | 492,424 |
| 12:30–12:36 | COMMUTE | 493,424 |
| 12:36–13:00 | LUNCH | 494,424 |
| 13:00–13:06 | COMMUTE | 494,424 |
| 13:06–13:12 | COMMUTE | 493,424 |
| 13:12–13:18 | COMMUTE | 492,424 |
| 13:18–13:24 | COMMUTE | 491,424 |
| 13:24–13:30 | COMMUTE | 490,424 |
| 13:30–13:36 | COMMUTE | 489,424 |
| From 13:36 | WORK | 488,424 |
| 21:00–21:06 | COMMUTE | 490,423 |
| 21:06–21:12 | COMMUTE | 491,423 |
| 21:12–22:00 | HOME | 491,424 |
| From 22:00 | SLEEP | 491,424 |

Saturday is settled HOME around 09:00 and has the same 21:12 return. The scratch probe checked each minute in the printed intervals against `Grid.stableUntil`.

## Current behavior and relevant integration

- `MainActivity.advanceTime` at lines 429–438 calls care only if `hasHome() && minute%60+elapsed>=60`. It uses `locatedAt`, maps missing entries or HOME at a different block to AWAY, and then updates player needs, day, clock, and rent. The shared home coordinate also appears during two Wednesday commute legs. `COMMUTE` with home coordinates remains ineligible for home tasks.
- `HomeCare.advance` invokes an hourly tick over `(start,end]`. Each absolute third-hour tick adds 3 dirt. Food loses 8 outside SLEEP and 3 during SLEEP; energy loses 8 when working or commuting, 3 for other waking phases, and 0 on the decay portion of a SLEEP tick. The existing chosen effect follows that hour's decay. No player resources participate in the care class.
- `HomeRoutine.choose` preserves critical food ≤25 before home exhaustion ≤20, then ordinary appetite, then home rest and cleaning. Lunch can choose a personal meal, and chores are only possible in HOME. `HomeRoutineView` shows immediate household intentions only for actual HOME at the lease so the lunch panel can show counts and last task but no home `Next:`/`Why:`.
- `ResidentSchedule.Grid.stableUntil` returns an exclusive bound for a concrete entry. For a commute it limits to the next six-minute step or schedule breakpoint. For a settled entry its next breakpoint may retain the phase and place. An arrival is a real eligibility transition, including same-block phase changes, and arbitrary action starts and continuing interval boundaries do not create new arrivals. At a boundary shared with an hourly tick, test for one decision and existing decay-before-decision ordering. Process endpoints inclusively, and handle the previous date on midnight comparisons. The schedule, counters and current persisted time are sufficient to identify whether a subsequent action actually crosses the same instant again.
- Historical case as reported in the 0.40 reconnaissance is verified. Wednesday 11:59, care suffix `30,100,26,0,0,0` becomes `33,92,18,0,0,0` at 12:00, still has that suffix through 12:59, and ends `33,84,10,0,0,0` at 13:00. The intended lunch award would raise the final food to 50 with one meal. For a 61-minute span, the host probe split the same clock interval into 1+59+1 to show both hourly effects. No custom 61-minute Wait is needed on device.

## Minimal installed-APK scenarios

Use the existing household driver's initial save shape, substituting Dale's fixture. Start the player inside the ground floor of the legitimate home at entry 282. Set `x`, `lifeX`, `homeX` to 491 and `y`, `lifeY`, `homeY` to 424, radius 8, and use the resident/household/contact records above. Set player `funds=317`, `supplyStock=5`, `energy=100`, `food=100`, `fun=70`, `social=70`; align `day`, `lifeDay`, and `weekend` with the intended date. Set `homeDirt` to the same starting dirt encoded in `homeCare`. No meetup is necessary. Start with the canonical typed save after ordinary Android HOME/onPause, launch again, then tap **Exit home** to reach the ordinary UI Wait actions. A forceless launch after a checkpoint is enough until a deliberate cold restart.

The care suffix column uses the current order `dirt,energy,food,chores,meals,last` following `1,1234,27787755,27656683,`.

| Step | Real action | Clock | Expected care suffix | Player energy, food, fun, social |
| --- | --- | --- | --- | --- |
| Both runs | Wednesday seed with player outside after the ordinary exit | 12:06, minute 726 | `33,92,10,0,0,0` | 100, 100, 70, 70 |
| Long | Select `60 minutes · 13:06`, confirm **Wait** | 13:06, minute 786 | `33,84,42,0,1,2` | 99, 98, 70, 70 |
| Split 1 | Confirm default `15 minutes · 12:21` | 12:21, minute 741 | `33,92,10,0,0,0` | 100, 100, 70, 70 |
| Split 2 | Confirm default `15 minutes · 12:36` | 12:36, minute 756 | `33,92,50,0,1,2` | 100, 99, 70, 70 |
| Split reload | Background for checkpoint, force-stop, launch, open normal home and care panel, close and leave | 12:36, minute 756 | `33,92,50,0,1,2` | 100, 99, 70, 70 |
| Split 3 | Select `30 minutes · 13:06`, confirm **Wait** | 13:06, minute 786 | `33,84,42,0,1,2` | 99, 98, 70, 70 |

The lower outdoor **Wait** button opens the dialog. Use the current accessible radio-row text matching prefix, followed by the distinct dialog's **Wait** confirm. Have the runner wait until `Wait here` is present to disambiguate. Both 15-minute pieces end away from an hourly boundary. The second lands exactly at the event. The 10 food seed makes the post-meal food 50, still inside ordinary appetite, so accidental replay from the loaded 12:36 save or a subsequent action's start increases the count a second time and fails. 0.40 leaves the same care unchanged at 12:36 (food 10, no meals) and produces food 2, zero meals at 13:06 in either chunk pattern.

At 12:36, reopen the genuine generated home using **Enter** or the previous harness's outdoor **Sleep** shortcut. Both call `enterHome(-1)` at the lease and do not advance time. Avoid selecting the bed inside. Opening an interior commits the actually reloaded in-memory state, while reading the old pref file alone could hide a load bug. In **Household**, capture `Dale Dale · Neat` and `Lunch · Block 494, 424`. In **Home care**, capture `Cleanliness: 67/100`, `Energy 92/100 · Food 50/100`, `Chores completed: 0 · Meals: 1`, and `Last task: Had a meal`. Dismiss read-only panels and tap **Exit home**. Capture an ordinary external pause/checkpoint as needed. Compare the complete typed post-exit checkpoint against the split 12:36 checkpoint and compare both 13:06 terminal saves. Both branches should use the same entry/exit normalization so the interior metadata has identical shape. At every checkpoint assert funds, groceries, household, contacts, and all unrelated state are unchanged. Assert care and the exact natural player wait costs separately. Fun and social incur no 12:06–13:06 decay because their previous buckets broke at 12:00.

For explicit negative and priority controls, use the same location and UI actions with these state differences.

| Control | Seed and action | Care suffix expected |
| --- | --- | --- |
| No remote chores | Wed 12:06 `33,100,100,0,0,0`, Wait 15 to 12:21 physically on home block but phase COMMUTE | `33,100,100,0,0,0` |
| No remote chores, continued | Wait 15 to 12:36, settled LUNCH, dirty home, enough resident energy, no appetite | `33,100,100,0,0,0` |
| No remote chores, continued | Wait 30 to 13:06 through the ordinary commute hourly tick | `33,92,92,0,0,0` |
| Critical food wins | Sat 08:45, care `30,15,26,0,0,0`. At HOME, Wait 15 to 09:00. Food starts above 25 and drops below it on the hourly tick. | `33,12,58,0,1,2` |
| Home exhaustion above ordinary appetite | Sat 08:45, care `30,15,40,0,0,0`. At HOME, Wait 15 to 09:00. | `33,37,32,0,0,3` |
| Positive cleaning control | Sat 08:45, care `6,100,100,0,0,0`. At HOME, Wait 15 to 09:00. | `0,89,92,1,0,1` |

The Saturday 15-minute waits cost the player one energy, one food and one social. `HomeRoutineView` at 08:45 with food 26 naturally reports rest before the tick. The resulting earned meal is the decay-before-choice assertion, so avoid using the pre-tick intention as an expected meal label in that control. Existing urgent-meal at food 20 still supplies a positive meal intention before the tick. The existing Ben `working-away` control continues to check WORK and no remote chores, while this Dale negative case also covers passing through his home address and settling somewhere eligible only for food.

An optional home-arrival regression, if the implementation includes all allowed actions on real arrivals, naturally starts at Wed 20:57 and reaches the 21:12 HOME arrival with a 15-minute wait. Seed dirt 6 and healthy needs. The 21:00 COMMUTE tick gives dirt 9 and 8 food/energy loss. At 21:12, Neat household care should choose cleaning, deduct only the action cost, conclude `0,84,92,1,0,1` for initially full care needs, and leave the player's supplies and cash unchanged. The negative remote case is the same setup but uses lunch rather than home. If maintaining hourly-only nonmeal actions is intended, that arrival expected state is instead `9,92,92,0,0,0` until a later hourly choice.

## Evidence and provenance

`emulator_ai.py` is already in the API 30 x86_64 debug APK native workflow (`.github/workflows/build-android.yml:194–212`), after backup, wait, visual, gameplay, and music. Its existing fixture hashes an explicit Java list and only two C production files. Its native runner currently restricts to a qemu emulator but has no installed APK hash comparison. Follow the established `emulator_ai_agenda.py` contract where applicable. Verify qemu, debug `run-as`, installed base APK hash equals the referenced packaged APK, adjacent `source-commit.txt` equals fixture and checkout HEAD, and clean tested sources before any device writes. Record the SDK, package/installed hashes, commit, native generator stdout digest, clean-status check, and evidence capture names. In fixture-only output keep `native_runtime_executed=false` without a native pass claim. The existing AI cases and `cold_reload` result names are read by the prior release supplemental audit, so preserving those keys eases verification.

Reuse `emulator_ai_venue.source_manifest("ai_fixture.c","AIFixture.java",...)` and its typed `assert_save` / package verification. It covers the application source tree, JNI and Gradle inputs, workflow, common fixture and Python helpers, and C dependencies from `cc -MM` for `world_bridge.c`, `src/bigmap.c`, `scene_mesh.c`. Include any new runner, fixture and Python unit-test paths in its explicit test list. If using the existing `emulator_ai.py` as the driver, import the venue helpers inside the calling path. The venue module itself imports constants from `emulator_ai`, so a top-level mutual import can fail. Add the production schedule/event helper to any remaining explicit legacy list. The exact native dependency command is below. It identifies shared `src/bigmap.h`, `common.h`, `landscape.h`, `trail_plan.h`, `world_surface.h`, `outings.h`, `scene_music.h`, `music_library.h`, `living_calendar.h`, `outing_links.h`, `park_plan.h`, `lot_footprints.h`, `road_index.h`, `settlement_index.h`, `parcel_plan.h`, and the host PSX shim headers, in addition to C and Android CPP inputs.

`read_preferences("world_preview", allowed_tags={"int","boolean","string"})` and `assert_save` are used by the existing agenda workflow. For full-map comparisons use a complete canonical startup state validated against `LifeBackup.keys()`; raw manually seeded prefs are not a complete baseline. Capture result save, UI XML or readable text, screenshot, and failure log. If the existing gameplay runner gains required `--apk`, pass the already present `/tmp/bore-apk/BORE2-Android.apk` in the render job, alongside its packaged source-commit file, as done for venue/continuity/agenda.

## Reproduction commands and scratch outputs

Run from `/workspace/scratch/4b6401816633/bore2`.

```sh
python3 -B ports/android/test/emulator_ai.py --fixture-only --output /tmp/bore41-ai-host
cc -std=gnu11 -O2 -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp \
  ports/android/test/ai_fixture.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c \
  -o /tmp/bore41-native-recon/ai-fixture
/tmp/bore41-native-recon/ai-fixture > /tmp/bore41-native-recon/candidates.txt
sha256sum /tmp/bore41-native-recon/candidates.txt
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all \
  -sourcepath ports/android/app/src/main/java -d /tmp/bore41-native-recon \
  /tmp/bore41-native-recon/DaleProbe.java
java -cp /tmp/bore41-native-recon com.bore2.game.DaleProbe /tmp/bore41-native-recon/candidates.txt
cc -MM -MT fixture -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp \
  ports/android/test/ai_fixture.c ports/android/app/src/main/cpp/world_bridge.c \
  src/bigmap.c ports/android/app/src/main/cpp/scene_mesh.c
```

Raw fixture output and scratch probes live in `/tmp/bore41-native-recon`. The host data and manifest emitted by the checked-in driver are in `/tmp/bore41-ai-host`. The Java probe reproduces the exact current hourly gate and uses production `ResidentSchedule`, `HomeCare`, `Household`, `HomeRoutine`, `BuildingPlan`, and `LifeRules`.
