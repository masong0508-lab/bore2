# Android 0.40 final fix report

All four whole-branch findings are addressed in production fix commit `e9d3c182474a9978916ad173a72e3e822bb629f9` on `improve/android40-resident-ai`. Its parent is `a4daf132104a7227cc235c283c3ee68b7622ccc7`.

## Changed files and behavior

- `ports/android/app/src/main/java/com/bore2/game/MainActivity.java` captures a new appointment for direct, People here and Contacts conversations only when the tapped resident passes `LocalResidents.readyAppointment`. An early identity check avoids a schedule lookup for unrelated contacts. The captured object still passes through all existing open, topic and commit checks. Active-plan object identity, schedule availability and station/adjacency access are revalidated. A worker whose saved plan matches the current time and venue can complete an ordinary conversation. Its regular effects apply and the saved appointment survives.
- The same Activity file separates the current public agenda from the existing contact schedule used for call readiness. A lease suppresses the original resident from the public agenda exactly as the world roster suppresses that identity. The existing unavailable text covers the current routine, next routine and phone opportunity. The day-plan reply falls back to the generic answer. Call readiness continues to consult the effective residence, including the roommate's shared home. A roommate retains a distinct identity under `Household.local`.
- `ports/android/test/test_emulator_ai_agenda.py` exercises the successful native summary validation path with a clean source commit, matching hashes and 11 populated capture records. Removing only `call-reloaded` must fail. The same complete summary is also the control for both provenance corruption cases.
- `ports/android/README.md` now records the completed 0.39 installed-APK interactions, 15 successful CI jobs and both artifact audits in the previous-release section, consistent with its linked 0.39 report.

The fix contains these three tracked files. The evidence scripts and logs listed below accompany this report. The change does not alter the save format, costs, simulator, fixture contracts, music or release configuration.

## Production Activity regression

The two replay files are `final-fix-activity.py` and `FinalFixActivity.java.in` beside this report. The Python driver extracts the Activity's actual Java method bodies and compiles them into the host harness. This extends the earlier task-2 extraction approach through contact details, button enablement, topic and follow-up clicks, and commit. The C bridge generates the original generation-9 seed-1234 venue terrain on each run. The real Java grids, schedule, roster, floor selection, contact budget, dialogue and meetup classes consume it. The harness substitutes the Android dialog widgets, player position/adjacency, side-effect counters, venue name lookup and time advance. It exercises callbacks in process and does not execute an APK.

From the repository root, set `D` to the directory containing the two replay files. The following is its working location for this fix:

```bash
D=.superpowers/sdd/2026-12-08-android-resident-agenda
BORE_ACTIVITY_REVISION=a4daf132104a7227cc235c283c3ee68b7622ccc7 python3 -B "$D/final-fix-activity.py"
python3 -B "$D/final-fix-activity.py"
```

The parent Activity exits 1. `final-fix-red.log` includes these two independently reproduced failures. Its strict and roommate controls pass.

```text
AssertionError: Contacts enables ordinary Talk here for the stale-plan worker: Local conversation
Ready to talk.
This meetup contact is unavailable here right now.
...
AssertionError: displaced contact has no public forecasts at 717: Phone call
They're at work right now.

Current routine: At work at THE DIPPER DINER.
Next routine: Today, 12:12 — Lunch at THE SLEEPY INN.
Next phone opportunity: Today, 12:12. Calls require being home with enough energy.
```

The fixed Activity exits 0, as captured in `final-fix-activity-green.log`:

```text
PASS worker
PASS strict
PASS lease
PASS roommate
```

| Case | Verified behavior |
| --- | --- |
| Worker | Generated Monday 11:59 at PERK UP. Milo retains his work floor, WORK role and ordinary priority. An adjacent player can open topics from Contacts or the shared direct/People here entry. The committed ordinary interaction advances 30 minutes, deducts two energy and increases affinity once. The same saved plan remains with zero meetup completions. |
| Captured appointment | Generated Milo is at lunch at 12:45. Replacing the plan with a freshly loaded, value-equivalent object stops the Contacts open, topic transition and final commit independently. When the same captured plan reaches 13:00 WORK, the ordinary interaction is still ready on the work floor, yet the appointment commit produces no charge, save or completion. The positive 12:45 control completes once, and replay cannot charge twice. |
| Lease | Known Wes appears in the generated Wednesday 12:12 hotel snapshot under the normal rental. At 11:57 details show 12:12 lunch and phone eligibility. At 12:12 they show 13:12 work and the day-plan follow-up names that arrival. Leasing his own generated residential lot removes him from the lunch snapshot. Details then give unavailable current, next and phone forecasts, and the dialogue gives no definite plan. WORK at 11:57, COMMUTE at 12:00 and SLEEP at 01:00 still block calls. LUNCH at 12:12 permits a call. |
| Roommate | The household invitation succeeds, the generated nighttime snapshot places Wes at the leased shared residence, and the agenda matches that entry. The roommate receives a next routine and local details. At 12:06 the original-address Wes is commuting while relocated Wes is already at lunch. The underlying phone readiness uses the relocated schedule. An intermediate original-address-only lookup failed this last control with “expected READY, original address gives COMMUTING” (`final-fix-roommate-red.log`). |

## Focused checks

The Java helper commands ran five suites. The extra Java sources are compile-time dependencies for their shared test fixtures.

```bash
O=$(mktemp -d)
java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all \
  -sourcepath ports/android/app/src/main/java -d "$O" \
  ports/android/test/{ResidentAgendaTest,ResidentAgendaTextTest,ResidentDialogueTest,LocalResidentsTest,RoommateScheduleTest,ResidentScheduleTest,ResidentScheduleCacheTest,ResidentScheduleBaseline,MeetupIntervalTest,BuildingPlanTest}.java
for suite in ResidentAgendaTest ResidentAgendaTextTest ResidentDialogueTest LocalResidentsTest RoommateScheduleTest; do
  java -XX:-UsePerfData -cp "$O" "com.bore2.game.$suite"
done
python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_agenda.py -v
python3 -B ports/android/test/emulator_ai_agenda.py --fixture-only --output "$D/final-fix-fixture"
```

- `final-fix-helpers.log` records all five passes, including 241,920 agenda interval-minute checks, 112 topic/trait combinations and 336 follow-ups.
- `final-fix-parser.log` records seven tests passing. Two temporary copies of the validator independently required an extra capture or omitted the required `call-reloaded` capture. Each caused the new summary test to fail, demonstrating sensitivity to both sides of the contract. The production validator is unchanged.
- `final-fix-fixture.log` records a clean committed fixture at `e9d3c182474a9978916ad173a72e3e822bb629f9`, with 106 source hashes and 60 save keys. The full generated JSON equals the task-3 committed fixture after dropping only `source_commit`, `source_sha256` and `tested_sources_modified` from both. The raw native input SHA-256 is still `028ab4f931aceb2bb282f2c477738f78893c414b690e792bc50a29eab5734b99`. This equality covers the named itineraries, station path, appointment and complete save-key list. The fixture summary has `fixture_validated: true` and `native_runtime_executed: false` and makes no native pass claim.
- `git diff --cached --check` passed before the production commit. The coordinator's separate release evidence was left out of the fix.

Local Java compilation used the JDK 21 compiler module with source/target 17. It emitted the known warning, “system modules path not set in conjunction with -source 17”. Installed-APK execution, exact Temurin 17 compilation, compatibility and package audits remain release verification. The coordinator owns the scoped re-review and publication.
