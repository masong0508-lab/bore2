### Spec Compliance

- ❌ Issues found. The native entry point can attribute an installed APK to the fixture checkout without verifying the package, and its dirty-source check omits APK build inputs. See Important below.
- ⚠️ Native behavior and timing remain pending the API 30 installed-APK run. The local host result explicitly records `native_runtime_executed=false` and carries no native pass. See `ports/android/test/emulator_ai_continuity.py:362`.

### Strengths

- `ports/android/test/emulator_ai_continuity.py:25` combines the actual household and doorway generators, requiring matching seed, generation, home, resident, commit and native candidate hash. Its only diff is the Python driver. The native cases use real controls, the normal cutaway, generated geometry and debug traces. The driver adds no gameplay hook or animation slowdown.
- `ports/android/test/emulator_ai_continuity.py:5` rejects optimized Python before fixture or device calls. The first device operation at line 139 checks `ro.kernel.qemu` unconditionally. Debuggable package access is verified at line 141 before rotation, data clearing or save seeding. `--fixture-only` returns at line 368 before ADB imports or execution.
- `ports/android/test/emulator_ai_continuity.py:209` captures the real Home care, Clean and cutaway coordinates before the transit. Lines 231–277 check a real dialog, same elapsed/cell on resumption, a validated matching endpoint, exactly one arrival, and actual queued TALK dispatch and named conversation. Lines 71–80 and 263–273 compare the entire world save with only the intended Clean effect and allowed player/view checkpoint changes.
- `ports/android/test/emulator_ai_continuity.py:287` checks actual action enabled/disabled state, channel, reason, contact and topic UI across the requested readiness cases. Lines 315–342 check cancellation, exact meal effects and six-field record, then cold reload and Books UI. The normal results and failure paths retain readable panels, screenshots, trace and full-state evidence.

### Issues

#### Important

- `ports/android/test/emulator_ai_continuity.py:148` and `ports/android/test/emulator_ai_continuity.py:352`. Omitting `--apk` skips both installed/downloaded package equality and the source-sidecar check, but line 371 still publishes the local fixture commit as an unqualified installed PASS. CI supplies the argument, but local native runs can publish a correct installed digest paired with an unrelated source commit. Require `--apk` for native mode, verify its adjacent `source-commit.txt` and the installed digest before any device mutation, and record the verified packaged commit explicitly. Keep it optional for `--fixture-only`.
- `ports/android/test/emulator_ai_continuity.py:32` and `ports/android/test/emulator_ai_continuity.py:154`. `tested_sources_modified` covers only the per-file fixture/helper manifest. `ports/android/app/src/main/cpp/CMakeLists.txt:4` identifies compiled `jni_world.c` and `scene_mesh.c`, neither of which is hashed or included in the dirty check. Local APK builds with modified native/build inputs and a sidecar containing the unchanged HEAD can therefore pass the check that claims local sources match the packaged commit. Cover the APK's production source/build inputs in the manifest and dirty check, or require a clean source tree in verified native mode and add the missing compiled sources to the manifest. Check the proper APK and commit independently of the host-only fixture.

#### Minor

- `ports/android/test/emulator_ai_continuity.py:239` and `ports/android/test/emulator_ai_continuity.py:278`. The pause case checks that arrival is not early but its 20-second log wait is the only upper bound. The queue case checks the dispatch log's nominal duration field, which `ports/android/app/src/main/java/com/bore2/game/InteriorView.java:132` derives from hops, not actual elapsed wall time. Both can accept a resident taking several seconds longer than its path. Compare start/arrival or resume/arrival device timestamps against expected active time plus a documented emulator scheduling allowance, while retaining the existing bounded diagnostic timeout. If the hobby goal is counted as post-arrival evidence, require that event to follow the matched arrival; the current line 241 search starts at the case marker.

### Assessment

**Task quality: Needs fixes.** The native motion and save assertions exercise the specified game paths. Close the provenance gaps before treating a native PASS as exact-head evidence.

Focused source checks covered the app's native compile list to establish the provenance gap, `InteriorView` movement/gesture logs and geometry to match the test oracle, and `MainActivity`, `ResidentSchedule`, and `ResidentDialogue` for the exact UI, save checkpoint, and fixture phase expectations. Read the existing host manifest and frozen prior native doorway trace. No host checks were rerun. No new installed-APK run was performed.
