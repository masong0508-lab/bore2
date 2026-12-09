# Android 0.39 final fix wave

Base `4e09096559cdc308ad0b95cabaa356d5219e00f1`. Committed fix `1970119f4595e950ff2238d534c67e30613a5f73` on `improve/android39-venue-continuity`. The Important production boundary and both selected Minors are addressed. Exact JDK 17 and the installed app are pending CI. The fix agent performed no remote publication.

## Reproduction and repair

I re-ran the reviewer's generator probe. On Monday the cafe at (505,434), seed 1234, generation 9, lot 21/floor 0, grows from two workers at minute 486 to eleven at 546. Milo West, 28443128, remains WORK at venue 28443129 throughout and ranks ninth at the endpoint. Seat begins and ends at player cell 227.

| Snapshot / input | Admitted residents and cells |
| --- | --- |
| Before Seat | 28377593/285, 28443128/284 |
| Prior cap at eight | 28377593/285, 28246521/267, 28312056/232, 28312058/266 |
| All eligible floor entries | 28377593/285, 28443128/284, 28246521/250, 28312056/232 |

The Activity supplied its menu list to both the view and local conversation readiness. A ninth-place incumbent therefore disappeared and checking their current eligibility for direct TALK also failed. The new production floor selection preserves snapshot order with a free READY meetup guest first. It filters the venue, phase and assigned floor before producing a complete ordered list. The Activity supplies all entries, intentions and roles to the four-slot reconciler. Only the first eight populate People here. Every local readiness check resolves the current schedule again. Adjacency to the admitted resident allows a direct chat outside the menu. A distant overflow resident, another floor, another block, a sleeper or a commuter cannot use that path. The room tap listener, painted identity, routing, budgets and award transaction stay in their existing production paths.

## Changed files and coverage

- `ports/android/app/src/main/java/com/bore2/game/{LocalResidents,MainActivity}.java` implement current floor membership, priority, menu and local access and connect all three consumers.
- `ports/android/test/LocalResidentsTest.java` covers eleven eligible workers, menu cap/order, adjacent and distant overflow access, menu station access, fresh commuting/sleeping state, other venue, house floor, distinct ground and upper commercial floors, exterior behavior and eligible READY priority.
- `ports/android/test/{venue_fixture.c,VenueFixture.java}` generate the second cafe from the real C world and feed its Java schedule through the production selection/reconciler. The host checks route-to-person, wall-aware adjacency and ContactReadiness. The original hotel and cafe remain.
- `ports/android/test/emulator_ai_venue.py` checks literal schedule, floor order and menu prefix, exact reconciled seats, walkability, player adjacency and readiness. Its installed gate takes two PID/marker-scoped roster snapshots before the menu or talk, walks to Meet locals, reads the real rows (including scrolled viewports), then taps the retained cutaway cell. It checks Milo West's own topic dialog, floor 0 and the same minute with wall-aware arrival next to 284. The chosen topic and follow-up must commit the exact contact `28443128,5,0,1,546,-1` at minute 576. It saves screenshots, rows, typed saves, tap coordinates and dialog text. An old Activity caller passing the menu to the view fails the observed roster assertion; a stale capped readiness call fails to open/complete the direct dialogue. The hotel menu now requires the full ready label including “Free guests in this venue may join.”
- `ports/android/test/test_emulator_ai_venue.py` rejects the generated pre-fix loss, missing dialogue evidence, incorrect floor/time/cell or a wall on the final edge, a missing/extra/reordered menu row and a missing activity explanation. Existing verifier checks for hotel outcomes, cafe continuity, logcat markers and provenance still execute.
- `.github/workflows/build-android.yml` compiles the class and runs the new portable main. The native venue fixture explicitly compiles the shared selector. `ports/android/test/emulator_ai.py` adds the selector to the household evidence source hashes.
- `docs/ANDROID_AI_2026-12-08_039.md` and `ports/android/README.md` cover the menu, direct conversation and new required native case. `docs/android-ai/2026-12-08-039/native-recon.md` trims the single trailing space.
- Existing `ports/android/test/IndoorContinuityViewTest.java` drives real InteriorView paint/hit, pause/resume, route, target and deferred-action behavior using the host adapter.

## Executed red controls

Commands ran from the repository root. The original reviewer probe can be repeated with:

```sh
java -cp /tmp/android39-branch-review:/tmp/bore39-task3-portable-mobile com.bore2.game.OverflowProbe /tmp/android39-branch-review/venues.txt
```

Output included `phase and place before=[1 @ 28443129] after=[1 @ 28443129]` and `lost=28443128 rank=9`. Before implementing the selector I compiled the new Java tests and fixture against a scratch port of the Activity's capped loop and access check. The first failing assertion was `floor lost an eligible resident: 8`. The generated fixture then showed the prior exact four positions above and `adjacent_talk=false`. No installed APK was used for either red.

```sh
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore39-final /tmp/bore39-final/LocalResidents.java ports/android/test/LocalResidentsTest.java ports/android/test/VenueFixture.java
java -cp /tmp/bore39-final com.bore2.game.LocalResidentsTest
cc -O2 -std=gnu11 -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/venue_fixture.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -o /tmp/bore39-final/venue
/tmp/bore39-final/venue > /tmp/bore39-final/native.txt
java -cp /tmp/bore39-final com.bore2.game.VenueFixture /tmp/bore39-final/native.txt > /tmp/bore39-final/old.json
python3 -S -B /tmp/bore39-final/mutations.py
```

The final mutation script separately compiled four temporary variants of the production selector against the same fresh C fixture. Each changed one boundary and ran the same Python validator used in the installed gate. Output from `/tmp/bore39-final/mutations.log`:

```text
floor-cap REJECTED: ('cafe incumbent moved or departed', 28443128, 284, {28377593: 285, 28246521: 267, 28312056: 232, 28312058: 266})
talk-cap REJECTED: overflow conversation access
uncapped-menu REJECTED: overflow floor/menu
remote-talk REJECTED: overflow conversation access
```

The first variant capped all floor entries. The second limited only the access scan to eight, so the right seats survived while adjacent conversation still failed. The third returned the full menu. The fourth allowed a distant resident beyond the menu to talk from the Meet station.

## Final host checks

```sh
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore39-final ports/android/test/LocalResidentsTest.java ports/android/test/BuildingPlanTest.java
java -cp /tmp/bore39-final com.bore2.game.LocalResidentsTest
python3 -S -B -m unittest discover -s ports/android/test -p test_emulator_ai_venue.py -v
python3 -S -B -m unittest discover -s ports/android/test -p test_emulator_ai_continuity.py -v
python3 -B ports/android/test/run_indoor_continuity.py
python3 -S -B ports/android/test/emulator_ai_venue.py --fixture-only --output /tmp/bore39-final/host
python3 -S -B ports/android/test/emulator_ai.py --fixture-only --output /tmp/bore39-final/household
cc -Wall -Wextra -Werror -fsyntax-only -std=gnu11 -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/venue_fixture.c
git diff --cached --check
git diff --check 19a3b65..HEAD
git status --short
```

All commands exited zero. The focused Java main printed “LocalResidents floor, menu, adjacency and priority checks passed”. The venue Python suite passed 16/16 and the continuity capture suite passed 6/6. The actual view reported “Indoor continuity PASS: identity-bound hits, stable roster, exact pause/resume, landing admission and deferred actions on generated rooms”. The host venue driver printed “Host venue fixture validated. Installed APK not exercised.” The generated JSON reports eleven ordered floor IDs, the first eight in the menu, the exact fixed four seats, adjacent talk true and distant access ABSENT. The household fixture regenerated Ben Moss at the original home and included the new source hash. C syntax and the committed branch-range whitespace checks passed. The post-commit worktree status was empty.

## Self-review and limits

I traced the native path from `InteriorView.onTouchEvent` through TALK arrival, `Listener.talkResident`, `showConversation`, each revalidation, and `finishDialogue`. The fresh floor check combines with actual ID-bound adjacency each time. The native case requires that same chain on the packaged commit, from coordinates through persisted contact identity. The current host has no adb/emulator and uses the stripped OpenJDK 21 compiler module with source/target 17, which emits its existing system-modules warning. Fixture generation is host-only. Precommit host fixture results report dirty sources by design. Exact-JDK-17 CI, actual UI timings, package identity, native compatibility and release artifacts are pending. The controller owns the sole full portable run and clean same-commit fixture regeneration before publication, plus terminal native CI. No child agents, remote mutations or compiler fallback changes occurred during this wave.
