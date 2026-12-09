### Spec compliance

**Spec compliant for Task 3.** The patch supplies all eight requested files or edits. Version 39 and the Java 17 / API 24 / SDK 35 settings are visible in `ports/android/app/build.gradle:4`. The workflow adds host fixture checks at `.github/workflows/build-android.yml:108` and the installed-APK gate between continuity and backup at `.github/workflows/build-android.yml:191`.

**Cannot verify from the diff.** API 30 UI behavior, live roster output, actual package hashes and on-device cold reload require a terminal run. The retained host result for this commit explicitly records `native_runtime_executed=false` (`/tmp/bore39-task3-clean/venue-results.json:4`). Check both the installed-APK result and the associated cafe log, saves and screenshots. The unchanged API 24/35 compatibility gates and separate 126/127-track packages also require their workflow artifacts. The report correctly keeps these outcomes pending (`docs/ANDROID_AI_2026-12-08_039.md:3`).

### Strengths

- The C bridge supplies actual tile windows, interiors and activity rows (`ports/android/test/venue_fixture.c:15`). The Java fixture supplies room geometry, station routes and radius-zero schedules (`ports/android/test/VenueFixture.java:99`). The Python verifier pins both hotel endpoint schedules, the two native rows and the cafe’s initial and historical layouts (`ports/android/test/emulator_ai_venue.py:157`). I checked the risk that raw cafe schedule entries could differ from the presented roster. For this single-floor fixture the five candidates are WORK entries with no meetup, below the eight-person presentation limit (`ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1044`).
- Separate transactions check full preference maps against literal awards and needs, plus upper-floor station, two-minute stair cost, cancellation, reload and a separate floor-scoped local-list control (`ports/android/test/emulator_ai_venue.py:74`, `:323`, `:366`). I checked the duplicate-label risk against the production layout and actual dialog label construction (`MainActivity.java:717`, `:1069`, `:1499`) and verified that the shared tap helper sends a coordinate tap (`ports/android/test/emulator_life.py:11`).
- The driver tests the emulator property, run-as access, installed/packaged SHA, sidecar, fixture commit and clean source state before setting rotation or clearing app data (`ports/android/test/emulator_ai_venue.py:215`, `:273`). The manifest includes the fixture, Android sources, shared compilation inputs and music generation dependencies (`:28`, `:50`). The native roster check requires one app-PID snapshot per exact marker interval, unique IDs and cells, incumbent retention, scheduled newcomers and safe reachability (`:102`, `:119`). I checked the debug protocol and marker contract against `InteriorView.java:231` and `ports/android/test/emulator_ai_continuity.py:125`. The focused negative tests distinguish historical reconstruction, ineligible awards and duplicate occupants (`ports/android/test/test_emulator_ai_venue.py:65`, `:80`, `:105`).

### Issues

**Minor.** `ports/android/test/emulator_ai_venue.py:315` matches only the first two lines of the Tasting table choice. The current production menu includes the requested explanation that free venue guests may join (`MainActivity.java:1503`), but the installed check could continue to pass if that line disappeared. Checking the existing explanatory line alongside price, duration and readiness would protect the presentation requirement.

**Minor.** `ports/android/test/emulator_ai_venue.py:199` falls back to source/target mode when javac is unavailable. The report records an existing system-modules warning under JDK 21. The CI path uses the JDK 17 compiler. If the fallback runtime exposes its release-17 symbol archive, use the compiler module with --release 17 to obtain the same API checks and clean output.

### Assessment

**Task quality approved.** No Critical or Important findings. The checks exercise observable interactions and include controls for the old failures. The reported host suites were not rerun in review.
