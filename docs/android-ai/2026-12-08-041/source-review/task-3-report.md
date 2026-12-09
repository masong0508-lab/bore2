# Task 3 — Installed household Wait and cold-reload verification

**Implementation commit** `48a3bb43a68e52c8e4126a3ef4ac4c7076832593`, parent `acfd97e8314b15171e7ebb46fe06bd913daf4142`. The complete local portable gate passed. The post-commit fixture records a clean 110-file manifest, 13 complete typed 60-key saves, and `native_runtime_executed=false`. The actual APK launch, UI screenshots, navigation and cold Android processes are pending the published-source API 30 job. No local native pass is claimed.

## Code and fixture

| Changed file | Responsibility |
| --- | --- |
| `ports/android/test/CareFixture.java` | Reads the existing native candidates, validates both residences and their route with production rules, loads Dale's genuine household and interior, generates the location/phase/exclusive-end samples, simulates the waits, and round-trips each complete save through LifeBackup's binary v1 serializer. |
| `ports/android/test/emulator_ai.py` | Extracts the existing C/Java generator compilation into a shared function parameterized by Java fixture name. The original Ben fixture name, output and installed controls are retained. HomeCareSchedule joins the explicit source hashes. |
| `ports/android/test/emulator_ai_care.py` | Pins the native data and literal care/player deltas, verifies source/package/device identity, seeds real preferences, drives normal UI, checks all typed keys and collects the actual artifacts. |
| `ports/android/test/test_emulator_ai_care.py` | Nine controls cover acceptance of a populated native result, identity/schedule/save/capture corruption, incorrect source/APK/SDK, physical devices, repeated process ID, fixture-only false passes and optimized Python. |
| `.github/workflows/build-android.yml` | Adds the care parser and fixture to bootstrap, followed by the installed run immediately after native agenda in the existing render job. All older checks and the evidence upload remain. |

The real candidates include home 27787755 at (491,424), entry 282, lot 4, two floors, member 27656683 Dale Dale, Neat, with a two-step route via 27722219. The unchanged C generator stdout SHA-256 is `c1db4235a6a11a4ad2934659923564a77d14260cf9f22cb6ecf5914a2c86be8f`. The Wednesday 12:18 and 12:21 entries are COMMUTE on the leased block. The lunch at 27787758 begins at 12:36 and ends at 13:00. The genuine HOME arrival is 21:12. The Java fixture uses its native-backed plan to generate canonical decor. The installed harness seeds complete outdoor saves at the lease, commits an ordinary lifecycle pause, relaunches, and compares the resulting typed preferences to the Java fixture.

Independent Python literals pin the Java-generated care and player values, then every installed checkpoint is checked against all 60 fixture keys with exact types. Historical Wednesday 719→780 yields `33,84,50,0,1,2`. Saturday 08:45→09:00 yields `33,12,58,0,1,2` for critical hunger after hourly decay, `33,37,32,0,0,3` for exhaustion above ordinary appetite and `0,89,92,1,0,1` for healthy Neat cleaning. Wednesday's split Wait ends with food 50 at 756 and food 42 at 786, with exactly one meal. The dirty healthy Wednesday roommate ends at 786 with `33,92,92,0,0,0`. At 21:12 hungry Dale has `33,92,42,0,1,2` and healthy Dale has `9,92,92,0,0,0`. Both evening waits end with player energy/food/fun/social 99/99/70/69, funds 317 and stock 5. Both lunch branches end at 99/98/70/70, funds 317 and stock 5.

## Host RED and GREEN

Run from the repository root.

```bash
python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_care.py -v
```

The first execution, before the driver existed, exited 1. The full output is in `task-3-red.log`.

```text
ImportError: Failed to import test module: test_emulator_ai_care
ModuleNotFoundError: No module named 'emulator_ai_care'
Ran 1 test in 0.000s
FAILED (errors=1)
```

The first implemented verifier passed all seven original controls in 2.776 seconds, recorded in `task-3-initial-green.log`. After adding the direct SDK/qemu gate control and process evidence, the same command passed all nine. One focused run reported `Ran 9 tests in 3.415s`. Bootstrap reported `Ran 9 tests in 2.638s`, followed by `OK`. The positive fixture constructs a synthetic native summary only inside unittest. It uses the generated full save dictionaries for all required captures, distinct process IDs and the expected panel lines. It writes no native success record.

## Current portable bootstrap

```bash
folder=.superpowers/sdd/2026-12-08-android-household-arrivals
bash "$folder/task-3-host-gate.sh" > "$folder/task-3-host-gate.log" 2>&1
```

The saved script contains the literal portable run steps from the implementation's Android bootstrap YAML before artifact download. It uses private temporary paths and the available JDK compiler module with Java 17 source/target as a fallback. The last additional command runs the continuity fixture, which also runs the legacy Ben and planning fixture generators. The script completed once, ending with the following output. All command output, including compiler warnings, resides in `task-3-host-gate.log`.

```text
Weekly fixture: 295 actual off-hour arrivals allowed; 16 weeks, interval points 197..229 (3388 total), point-only 161296
Activity actual-method lunch, split Wait and reload, hourly appetite, player time and needs PASS
Activity native grid requests: healthy short 0, hungry non-event 0, actual arrival 1, no roommate 0, no lease 0 PASS
Activity midnight, week wrap, passive buckets and full/shared rent PASS
Host venue fixture validated. Installed APK not exercised. /tmp/bore41-host-gate.UXV7Mj/bore-venue-fixture
Host agenda fixture validated. Installed APK not exercised. /tmp/bore41-host-gate.UXV7Mj/bore-agenda-fixture
Generated household, 13 complete typed saves and hourly priorities PASS. Installed APK untested. /tmp/bore41-host-gate.UXV7Mj/bore-care-fixture
Host continuity fixture validated. Installed APK not exercised. Ben Moss [191, 173, 174, 175]
HOST_GATE_ARTIFACTS=/tmp/bore41-host-gate.UXV7Mj
```

C world/landscape/routing/mesh/boundary, portable Java life/resident/backup/clock/view/render/audio, the Activity extractor, the continuity/venue/agenda/care evidence suites, music/package/compatibility/log parsers all passed. This bootstrap ran on the final implementation working tree, immediately before committing it. Its recorded parent HEAD is acfd97e. OpenJDK 21.0.13.1 reports the expected local `system modules path not set in conjunction with -source 17` warning. CI sets up Temurin 17. Local cc is Debian 14.2.0-19. The application does not gain a dependency.

## Post-commit provenance

```bash
folder=.superpowers/sdd/2026-12-08-android-household-arrivals
python3 -B ports/android/test/emulator_ai_care.py --fixture-only --output "$folder/task-3-host-fixture"
```

```text
Generated household, 13 complete typed saves and hourly priorities PASS. Installed APK untested. .superpowers/sdd/2026-12-08-android-household-arrivals/task-3-host-fixture
```

The generated fixture records `tested_sources_modified=false`. The result contains the fixture filename, `fixture_validated=true`, source commit, manifest digest and `native_runtime_executed=false`. It contains no native pass, package hash or captures. The SHA-256 of the canonical sorted compact source-hash mapping is `439b567b21e63eda3a02cd4ba27819675e10f0769c63e57fb604302b8dea44b6`. The fixture and result files have SHA-256 `7a2b88b8fddd5c2f59715b2b789282662f7989cbeb28acdafbe8cd387e6b57fb` and `fc1cc338b81d26c3939609f30bb3b27512cf2d708e7668834d338d0d4c1e3e81`. The portable shell script and log have digests `39edbf9a50af6b991ced4d2d4ef14668260fce08216f23ee6d5969a67082de35` and `4b921831045014ce3e1470ef4986de227abfc4a604066b6aea14a0c2aaf42088`.

## Installed CI contract and self-review

Bootstrap's new step is `Verify generated household arrivals and native evidence checks`. It runs the nine-control unittest command above and `python3 -B ports/android/test/emulator_ai_care.py --fixture-only --output /tmp/bore-care-fixture`. The existing API 30 Google APIs x86_64 render job runs the following command against the exact APK already installed from its bootstrap artifact.

```bash
/usr/bin/python3 ports/android/test/emulator_ai_care.py --apk /tmp/bore-apk/BORE2-Android.apk
```

Before a settings write, UI dump, launch, clear or seed, the runner verifies the freshly recomputed full manifest and requires API 30, qemu, run-as access, installed base.apk SHA-256 equal to the packaged file, clean tested source paths and adjacent `source-commit.txt` equal to checkout HEAD and fixture source. The manifest includes the app tree, Gradle inputs, workflow, checked shared C/headers, generator, CareFixture and imported Python helpers via the venue manifest plus the explicit extra inputs. Planning's existing wildcard already includes every production Java class including HomeCareSchedule, so a planning file edit was unnecessary.

On the device, Wait selects the CheckedTextView for the specified duration/clock and checks the exact selected state before tapping the positive Android dialog button. At the split checkpoint, normal backgrounding precedes force-stop and relaunch. Distinct old/new process IDs are recorded for both long and split reloads. The outdoor Sleep shortcut enters the actual leased home with no clock cost, and the player exits at its real entry. Long and split branches each normalize using one entry/exit. At 12:36, the split visit opens Household and Home care inside the genuine home, checks the specified panel lines, dismisses through Cancel and Close, exits and reads the fully committed outdoor save. Each panel also checks that no home-only Next/Why intention appeared at lunch. All typed keys are compared across the reload visit as well as between final long and split saves. A read of old preference bytes directly after relaunch is supplemented by actual UI panels and ordinary enter/exit writes of restored live state.

The render evidence directory receives `care-fixture.json`, `care-results.json`, and PNG plus UTF-8 UI text for every caption below. `captures[label]` contains the complete typed `save`, actual `ui` lines and exact `screenshot` and `text` filenames. Summary verification requires every label exactly once. Package hashes, SDK, qemu gate, commit and manifest identity, process changes, fixture validity and the literal complete outcomes are enforced before writing a successful result. On a failure after the pre-write gates, the runner attempts to save `care-failure.png`, `care-failure.xml` and `care-failure.logcat.txt`. Earlier failures are recorded in the JSON without writing an Android UI dump.

| Scenario | Required capture labels |
| --- | --- |
| Single Wait | long-start, long-preview, long-end, long-normalized |
| Split Wait and cold reload | split-start, split-waypoint, split-preview, split-arrived, split-reloaded, split-household, split-care, split-normalized, split-end |
| Dirty but satisfied, commute and lunch | dirty-start, dirty-waypoint, dirty-lunch, dirty-end |
| Actual home arrival | home-start, home-end, healthy-start, healthy-end |

The pre-commit staged diff passed `git diff --cached --check`. Self-review covered source list inclusion, typed boolean/int distinction, avoiding a no-op read as proof of restoration, UI button disambiguation, failure-state writes, and preservation of existing drivers. The host results do not verify a real emulator's widgets, process lifecycle, rendered screenshots, physical devices, battery or FPS. The controller owns the exact JDK 17 and installed normal/candidate runs, package audit, final release evidence and publication.
