# Task 2 · Contact readiness and remembered interests

Implemented against `cf91a642d2cc8bc5047affd9aad85143ef747e00`. Fourteen portable Java test mains and both generated fixture checks passed. Installed-APK UI and save/reload evidence remain with Task 3 and the Android matrix.

## Changes

| File | Change |
| --- | --- |
| `ports/android/app/src/main/java/com/bore2/game/MobileContacts.java` | Added a read-only budget with typed ready, cooldown, daily limit, future-day record, unknown phone, full book and invalid-input results. Both meetup timing and interaction commits derive from it. Kept numeric refusal codes and the 64-contact limit, 30-minute cooldown and three-interaction cap. Shared meals use the existing Cooking-topic gain and store no new interest. |
| `ports/android/app/src/main/java/com/bore2/game/ContactReadiness.java` | Combines the current channel, actual local access, current phone phase, energy and contact budget. Local WORK remains eligible, and a known phone contact with a missing schedule can still be called from home. |
| `ports/android/app/src/main/java/com/bore2/game/MainActivity.java` | The contact detail shows the selected channel and current status, with a disabled conversation button when it cannot start. The same check gates topic selection and commit. The original local lot, floor, station and proximity checks supply the access result. The original roommate residence override supplies the phone schedule. The shared meal changed its contact award call and retains its existing resource and care logic. |
| `ports/android/app/src/main/java/com/bore2/game/ResidentDialogue.java` | Reworded remembered-interest greetings to describe a prior chat. |
| `ports/android/test/MobileContactsTest.java` and `ports/android/test/ResidentDialogueTest.java` | Cover Books through cooking and reload, neutral conversation preservation, original favorite and nonfavorite gains, max affinity, legacy 0/6 and five-field records, refusal/mutation boundaries, late-day cooldown and new-day reset, current phase and local access, phone affinity and energy. |

All contact records still use the existing optional sixth field. A later interest conversation replaces that field, a greeting or day check-in preserves it, and a legacy 0/6 field remains loadable without implying an interest. A same-day replay before a stored interaction minute follows the existing cooldown. A future stored day yields `INVALID_CLOCK` and the original `-1` adapter result. Cooldown reaching midnight or beyond carries no current-day timestamp.

## Verification

Before production edits, the new greeting-preservation test failed on `greetings keep the last interest topic` and the new dialogue text test failed on `recall an interest without implying it was the latest interaction`.

```bash
mkdir -p /tmp/bore38-social-red
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all \
  -sourcepath ports/android/app/src/main/java -d /tmp/bore38-social-red \
  ports/android/test/MobileContactsTest.java ports/android/test/ResidentDialogueTest.java
java -cp /tmp/bore38-social-red com.bore2.game.MobileContactsTest
java -cp /tmp/bore38-social-red com.bore2.game.ResidentDialogueTest
java -cp /tmp/bore38-social-recon com.bore2.game.SocialBaselineProbe /tmp/bore38-social-recon/generated_activity.txt
```

The baseline probe separately reproduced the shared-meal bug with the original production classes. A Books conversation earned 10 affinity. The subsequent +2 meal serialized `1966100,12,0,2,630,3`, and the reloaded greeting changed from Books to Cooking.

```bash
mkdir -p /tmp/bore38-social-green
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all \
  -sourcepath ports/android/app/src/main/java -d /tmp/bore38-social-green \
  ports/android/test/{MobileContactsTest,ResidentDialogueTest,MeetupPlanTest,MeetupAvailabilityTest,RoommateScheduleTest,HouseholdTest,HomeSuppliesTest,HomeCareTest,HomeRoutineViewTest,LifePacingTest,LifeBackupTest,LifeRestoreTest,BuildingPlanTest,InteriorPlanTest}.java
for main in MobileContactsTest ResidentDialogueTest MeetupPlanTest MeetupAvailabilityTest RoommateScheduleTest HouseholdTest HomeSuppliesTest HomeCareTest HomeRoutineViewTest LifePacingTest LifeBackupTest LifeRestoreTest BuildingPlanTest InteriorPlanTest; do
  java -cp /tmp/bore38-social-green "com.bore2.game.$main" || exit
done
python3 ports/android/test/emulator_ai_planning.py --fixture-only --output /tmp/bore38-social-planning-fixture
PYTHONDONTWRITEBYTECODE=1 python3 ports/android/test/emulator_ai.py --fixture-only --output /tmp/bore38-social-household-fixture
git diff --check
```

Compilation and all fourteen test mains exited 0. An initial command omitted `InteriorPlanTest.java`, which `HomeRoutineViewTest` uses as a fixture. Adding it resolved the compilation error. The local OpenJDK 21 compiler module emits the expected system-module-path warning for `-source 17`.

The host planning fixture retained Ben Moss's path `[191, 173, 174, 175]` and the two Juno Moss meetup control records `1,1234,27197933,27197932,5,615` and `1,1234,27197933,27197932,6,615`. The host household fixture retained generation 9, seed 1234, Ben Moss, home 27263466, member 27329001, and workplace 27394538. These runs exercised the generated C/Java inputs and planner. `git diff --check` passed.

## Native and build integration

- The explicit workflow `javac` list needs `ContactReadiness.java`. Root added it with the existing test mains.
- Contact detail title is `<name> · <affinity>/100`. At home for a non-roommate, the message begins `Phone call` and the positive button is `Call now`. Otherwise the message begins `Local conversation` and the positive button is `Talk here`. `Arrange a meetup` and `Back` remain actions.
- Representative messages are `Ready to talk.`, `They're at work right now.`, `They're sleeping right now.`, `They're on their way somewhere.`, `They aren't here right now.`, `Rest before talking.`, `Conversation cooldown until HH:MM.`, `Conversation cooldown for the rest of today.`, and `Daily conversation limit reached.` The timestamp describes only the budget. The existing meetup planner continues to combine timing with its own venue, schedule and travel rules.
- The greeting for topic 5 contains `I remember talking about books with you.` The generated Neat roommate favors Cooking. Starting with Books in the optional topic field, the `Cook at home` → `Cook with <name>` action preserves Books and adds 8 affinity. The nonfavorite equivalent adds 2. With at least two portions and an unupgraded stove, the meal deducts two portions, costs no funds, adds 45 food and 12 Cooking XP before caps and normal time effects, and advances the existing 30 minutes. The actual APK fixture verifies saved deltas, disabled actions, and cancellation.
- This workspace had neither `adb` nor a local Gradle/Android SDK. Task 2 verification used host Java and generator fixtures. The Android job must still exercise the positive button's disabled state, accessible meetup action and cold-reloaded greeting.
