# Task 3 review

## Spec compliance

- ✅ Spec compliant for `db1486f62d5ae9ee3ed8a539db8f26b820754338..a447ecc0c1f7130a1697fa6c46fba80258993978`.
- ⚠️ Installed UI observations, exact packaged APK hashes, the real Java 17 CI run, API 24/35 compatibility and screenshot inspection remain release gates. The host evidence for the commit has `native_runtime_executed: false` and has no `passed` claim (`task-3-committed-fixture/agenda-results.json:4`). The workflow uses the same render job for direct and reusable runs and archives its evidence even after failure (`.github/workflows/build-android.yml:4`, `:174`, `:199`, `:212`).
- ⚠️ Audio contents and compatibility are package-level outputs. Task 3 changes no application, asset or other-platform files. The retained Gradle settings are Java 17, min SDK 24, compile and target SDK 35, version 40 / `0.40-resident-agendas` (`ports/android/app/build.gradle:4`, `:8`, `:18`). The retained soundtrack preparation selects 126 by default and validates the separate 127-track input (`tools/prepare_android_music.py:12`).

## Strengths

- The shared C fixture generates tile windows, room geometry, native place names and routes; the default invocation still emits the original venue activity rows (`ports/android/test/venue_fixture.c:28`, `:40`). Production Java constructs the schedules and serializes Cleo's appointment after validating its arrival and availability window, then derives the occupied Meet route and canonical save keys. The Python verifier pins the identities, locations, phase and time boundaries, including Milo's work/lunch changes at the same location (`ports/android/test/AgendaFixture.java:43`, `:54`, `:61`; `ports/android/test/emulator_ai_agenda.py:97`).
- The driver rejects optimized Python and calls the shared emulator, debuggability, package SHA-256, commit and clean-source guard before changing device settings, launching the app or seeding preferences (`ports/android/test/emulator_ai_agenda.py:5`, `:147`; `ports/android/test/emulator_ai_venue.py:255`). It records both the source manifest and the generated C digest (`ports/android/test/emulator_ai_agenda.py:120`). The shared fixture compile and manifest paths preserve the default venue call, and the save-reader type restriction is opt-in (`ports/android/test/emulator_ai_venue.py:54`, `:221`, `:242`; `ports/android/test/emulator_backup.py:189`).
- The busy-to-free scenario checks the actual identity, routine and phone-opportunity lines and the enabled state of the production button. It compares a complete canonical save before and after normal wait and checkpoints both cancellation paths (`ports/android/test/emulator_ai_agenda.py:34`, `:164`, `:192`, `:200`). The startup checkpoint validates the complete set of save keys against `LifeBackup.keys()`, the typed reader rejects unsupported tags, and shared equality detects added/deleted keys and type/value changes (`ports/android/test/AgendaFixture.java:66`; `ports/android/test/emulator_ai_agenda.py:152`, `:178`; `ports/android/test/emulator_ai_venue.py:71`).
- The phone scenario checks the Books greeting, names the diner and 13:12 work arrival after the 13:10 completion, and compares the complete state through a cold launch and a new pause (`ports/android/test/emulator_ai_agenda.py:62`, `:230`). The cafe scenario uses Contacts → Talk here → People here, checks the generated station cell and navigation-only state before selecting the first contact, verifies a single completion and interaction with preserved topic memory, and cold-reloads the cafe state (`ports/android/test/emulator_ai_agenda.py:68`, `:76`, `:256`).

## Issues

### Critical

None.

### Important

None.

### Minor

- The native result corruption test exercises rejected provenance summaries, while a successful result with all required captures is only exercised by the installed driver (`ports/android/test/test_emulator_ai_agenda.py:68`; `ports/android/test/emulator_ai_agenda.py:82`). A populated positive control would make the parser test fail if its native acceptance path were accidentally disabled.
- The local fallback compiler emits the source/target 17 system-module warning on JDK 21 (`ports/android/test/emulator_ai_venue.py:229`; `task-3-green-host.log:163`). The log also records an older audio test's JDK 21 API deprecation (`ports/android/test/SequencedMusicTest.java:294`; `task-3-green-host.log:168`) and the intentional duplicate ZIP-entry diagnostic from package rejection coverage. These are disclosed local diagnostics. The pinned JDK 17 workflow and installed run supply the remaining evidence.

## Assessment

**Task quality: Approved.** The change exercises the ordinary app entry points, reuses the existing fixture and provenance helpers, narrows the typed preferences check to the new caller and makes no production-field or runtime changes.

Focused checks outside the diff covered the potential device mutation ordering and manifest omissions in the shared package gate (`emulator_ai_venue.py:255` and the native and music build inputs), production dialog/route/save behavior (`MainActivity.java:743`, `:943`, `:1038`, `:1132`, `:1167`, `:1264`, `:1299`, `:1576`, `:1632`; `InteriorView.java:197`, `:317`), and incidental time effects (`MainActivity.java:429`; `HomeCare.java:31`; `LifeRules.java:43`). The 12:00 wait boundary changes home dirt and passive needs. At 13:00 and 17:00 there is no home dirt increment, and the seeded saves have no roommate. The call and meetup expected changes therefore match the paths under review. The parser, fixture and portable/production-view evidence was read from the reported logs, with no suite rerun.
