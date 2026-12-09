# Android 0.41 household arrivals — whole-branch review

Reviewed the supplied 17-file patch from `7d0d9d2a4f9a1aef8474b872e854cec5c8b81c12` to `71d56a18040855074ef1104e16bcfcd8ce43c455` against the household-arrival design, implementation plan, progress ledger and three task reports and reviews. HEAD matched the supplied head. I read the runtime and evidence helpers on the normal call paths. I did not rerun any reported suite or use an emulator. I independently compared the saved fixture manifest against checkout bytes.

## Strengths

- **Each event belongs to one elapsed action.** `HomeCare.java:34` caps the span before adding the local start minute. At `:43–60`, the initial sample establishes the previous phase without dispatch, the exclusive bound is validated before arithmetic, and the earlier of the next bound and hour advances the cursor. The phase is refreshed before applying the hourly debit. The mutually exclusive arrival branch prevents a second decision at a coincident hour. Midnight samples the new weekday. The no-roommate/no-schedule path counts three-hour dirt boundaries over the same open-left interval.
- **The appetite gate preserves the priority rules.** `HomeCare.java:19–28` derives eligibility from the existing LUNCH choice. The actual destination is reconsidered with the then-current needs. At HOME, energy at or below 20 still suppresses an ordinary meal, while food at or below 25 still takes priority (`HomeRoutine.java:13–17`). A qualifying off-hour arrival changes the roommate's food, bounded meal count and last-task label. Hourly rest, cleaning, sleep and decay retain their order and amounts. The ten-field care encoding, identity checks, reset for a replacement roommate and player resource paths remain compatible.
- **The clock filter agrees with real movement.** `HomeCareSchedule.java:16–31` uses the member's identity and the rented residence together, checks HOME against that address and passes COMMUTE through even on the rented block. The phase and interval hint refer to the same grid entry. Missing or mismatched entries fall back conservatively. The clock guard at `:35–56` uses the same boundaries, block step, maximum trip duration and midnight convention as `ResidentSchedule.java:147–170`. It includes possible segment interruptions and checks the right endpoint. `MainActivity.java:429–450` requests the native grid only after admission. An hour crossing bypasses the initial appetite check, so a later arrival in the same action still sees hunger created by the debit. The rest of the action clock preserves player decay and rent.
- **The split checks can detect both a skipped and a repeated meal.** `HomeCareArrivalTest.java:25–36` and `HomeCareScheduleTest.java:28–55` assert the historical 11:59→13:00 result and each of the 62 split/reload positions. Arrival leaves food at 50, which still qualifies Dale for a second meal if the event is replayed. `HomeCareScheduleTest.java:80–129` compares the full capped week, point-only schedule and varying interrupted intervals to the minute oracle across all 16 traits and week rollover. The saved run reports 295 allowed real off-hour arrivals and 3,388 interval point queries against 161,296 point-only queries. `HomeCareActivityTest.java.in:129–211` reaches the real extracted Wait/advance path, checks native-grid request counts and independently pins player fields, rent, and appetite after an hourly debit.
- **The proposed installed trace exercises player-visible behavior.** `CareFixture.java:102–149` uses C-generated lots, route and building data. `emulator_ai_care.py:27–89` pins the schedule, exact outcomes, identities and unaffected fields. The installed driver selects the actual duration and Wait button, requires distinct process IDs after an ordinary pause/force-stop/relaunch, enters the rental, reads both dialogs and leaves through the home entry. The subsequent home entry/exit writes provide a check of the reloaded live state. All 60 typed fields are compared across the normalized visits and at the partitioned and unpartitioned endpoints (`emulator_ai_care.py:123–142,164–260`). The dirty, home-arrival, and existing Ben controls cover positive and negative household behavior.
- **Device writes and native success have explicit prerequisites.** The local manifest is recomputed, API 30 is required, and the shared verifier checks qemu, run-as, installed and packaged SHA-256, source sidecar, checkout and clean source paths before changing rotation or device data (`emulator_ai_care.py:144–160`, `emulator_ai_venue.py:255–275`). The runner writes the actual screenshot and text at each capture and requires all 21 capture records and the panel text. Bootstrap retains old gates and adds the new ones. The render job retains the legacy scenarios and always attempts the evidence upload (`.github/workflows/build-android.yml:113–130,202–226`).
- **Host evidence matches the source under review.** All 110 recorded path hashes matched the checkout. Their canonical SHA-256 was `439b567b21e63eda3a02cd4ba27819675e10f0769c63e57fb604302b8dea44b6`. The fixture has 13 records of 60 keys each. Its companion result identifies the implementation commit `48a3bb4` and explicitly sets `native_runtime_executed=false`. The later task-review commit preserved the measured inputs. The native package, screenshot contents and process behavior still require the installed run.

## Issues

### Critical

None found.

### Important

None found.

### Minor

- **A missing APK or sidecar leaves a console diagnostic only.** `ports/android/test/emulator_ai_care.py:272–282` calls `parser.error` before opening the result-writing block. The command exits unsuccessfully and makes no device change, but a standalone invocation with an evidence directory cannot distinguish that attempt from a run that never started by looking at the directory. This is nonblocking for the reviewed source. A follow-up can move the existence check inside the result-writing block and pin the no-device JSON failure with a CLI test.
- **Two local compiler warnings remain to be reconciled with the release toolchain.** `ports/android/test/run_homecare_activity.py:51–54` uses source/target 17 on the stripped local JDK 21. The retained host log at lines 61 and 199–203 shows its system-modules warning and the existing `Thread.getId()` deprecation at `ports/android/test/SequencedMusicTest.java:294`. Inspect the configured Temurin 17 output. No warning suppression or audio source change is warranted on this evidence.

## Remaining release verification

- Collect the exact reviewed application inputs, actual Temurin 17 build/test logs, and successful normal Android, PS1 and separate full-content candidate jobs. Confirm the API 24 / 4 KiB and API 35 / 16 KiB runtime checks. These are explicit post-publication gates.
- On the API 30 runs, audit the complete installed results, 21 screenshot/text pairs, source identities and typed saves. Read the 12:36 Household and Home care captures, the two reload PID pairs, the split and single-Wait final saves and the legacy scenarios. The code and fixture-only result establish the expected outcomes, not device observations.
- Audit the downloaded normal and candidate APKs, build identity, package metadata, bank contents (126 normal, 74 archive, 127 candidate) and alignment. Complete the reproducible performance comparison and identify its runtime and allocation scope. Query counts alone establish lookup savings.
- Preserve the final evidence on main and verify that evidence publication leaves the tested application inputs byte-identical. The version-41 Gradle metadata and pending-verification README are appropriate at this review stage.

## Declined to judge

- Extra resting or cleaning on off-hour arrival — the adopted design retains hourly rest and chores. Their absence at an off-hour arrival was reviewed as a required behavior.
- A new meal cooldown or daily meal quota — the plan deliberately permits a separate subsequent hourly decision using current appetite.
- Retroactive meals on loading an older save — the accepted save contract preserves the stored state and only grants a meal when a later action crosses a qualifying event.
- Equality between one over-week call and multiple calls that collectively exceed a week — the pre-existing cap applies per call. Partition equivalence was assessed for the full supported 10,080-minute span.
- Recovering the true phase from a provider that deliberately certifies a false, otherwise well-formed interval — the provider contract requires truthful bounds. I reviewed the production provider, conservative early interruptions and rejection of invalid numeric bounds.
- Physical ARM behavior, handset FPS and battery use — the planned host and emulator measurements cannot establish these device outcomes.

## Assessment

**Ready to merge the reviewed source: Yes.** The historical failure is addressed in both the event processor and its real caller. The submitted code and host evidence preserve single-event ownership, prior priorities, player resources and save compatibility. No consolidated source-fix wave is required. Release and APK delivery remain contingent on the published-source gates above.
