# Android 0.40 final fix re-review

Reviewed `a4daf132104a7227cc235c283c3ee68b7622ccc7..e9d3c182474a9978916ad173a72e3e822bb629f9` for the four recorded findings and regressions introduced by the three-file fix. The review checked the supplied patch, the relevant call sites and the recorded host evidence.

## Findings

1. **Important — ADDRESSED. Stale WORK appointment.** New direct and People here conversations capture appointments through `LocalResidents.readyAppointment` at `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1104` and `:1128`. Contacts uses the same capture at `:1175`. The predicate already governs role, floor and priority. A stale WORK plan yields an ordinary conversation with no captured plan to complete at `:1274`. A valid capture reaches the existing identity, schedule and access checks at `:1108`, `:1121`, `:1138`, `:1144` and `:1270`. The Activity evidence shows the stale worker failure on the base, a single ordinary charge with the plan preserved on the fix, and rejection at open, topic selection or commit when a captured plan is replaced. The strict test also checks lost availability and exactly one completion for the valid control.
2. **Important — ADDRESSED. Lease-displaced contact forecasts.** `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1050`–`:1060` suppresses the displaced identity's public agenda, including the dialogue day plan at `:1130` and contact details and phone forecast at `:1177`. Phone readiness at `:1073` still checks the effective residence. The generated lease control records the ordinary 12:12 lunch and 13:12 work forecasts, disappearance from the lunch roster after the lease, and withheld forecasts while WORK, COMMUTE and SLEEP still block calls and LUNCH allows one. The roommate control verifies the shared home's address in the agenda and distinguishes its relocated readiness from the original-address schedule. `ports/android/app/src/main/java/com/bore2/game/Household.java:12` requires the member's identity and shared residence to differ.
3. **Minor — ADDRESSED. Native summary validator coverage.** `ports/android/test/test_emulator_ai_agenda.py:78` provides a populated positive summary with all 11 required captures and matching provenance. The negative at `:88` removes only `call-reloaded`. The committed contract at `ports/android/test/emulator_ai_agenda.py:82` matches both checks, and the recorded parser run passes all seven tests.
4. **Minor — ADDRESSED. Android 0.39 README status.** `ports/android/README.md:15` records the completed installed interactions, 15 passing CI jobs and both artifact audits, consistent with `docs/ANDROID_AI_2026-12-08_039.md:3` and its installed-APK results.

## New breakage

None found in the fix diff.

## Out-of-scope observations

None.

## Verification status

The controller reports that the complete portable bootstrap exited 0 on `e9d3c18`. Android 0.40 installed-APK execution and exact JDK 17 CI verification remain pending. The recorded local compilation used JDK 21 with source and target 17 and emitted the module-path warning.

## Verdict

**Approved for publication and release verification.** All four findings are addressed.
