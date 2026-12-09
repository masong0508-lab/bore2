# SDD ledger — plan: docs/superpowers/plans/2026-12-08-android-household-arrivals.md

## Identity
- Dedicated restored checkout: /workspace/scratch/4b6401816633/bore2.
- Fresh main baseline 7d0d9d2a4f9a1aef8474b872e854cec5c8b81c12; branch improve/android41-household-ai.
- User continues the Android AI improvement/optimization pass; AGENTS.md authorizes verified fast-forward main publication.
- Six focused baseline household/routine/residence suites passed. Known local stripped JDK21/source17 warning retained; an initial compile invocation omitted the existing InteriorPlanTest helper, corrected in invocation without source edits.
- Read-only care/native recon independently reproduced Dale's missed 12:36 lunch. Builder check: nothing important left. Spec and plan self-reviewed for coverage, signatures, exact fields and task boundaries.

## Rulings
- Ruling: continue the documented Android pass under the user's repeated execution instruction without another design-approval pause — standing authorization and developer autonomy apply — cost if wrong is reversible scope rework.
- Ruling: use the existing dedicated checkout with a fresh feature branch from fetched main — it contains no user worktree changes — cost if wrong is moving the reviewable branch.
- Ruling: add meal opportunities only at actual off-hour commute arrivals; retain hourly rest and chores — avoids changing home comfort and energy balance alongside the missed-lunch fix — cost is leaving immediate arrival rest/cleaning for a later pass.
- Ruling: preserve the existing appetite thresholds with no new meal cooldown or daily cap — distinct arrival and hourly decisions are valid events, and a cooldown needs a separate balance/save design — cost is that sufficiently hungry residents may eat again at a later nearby hour.
- Ruling: retain the ten-field save and derive event ownership from (start,end] — this gives partition/reload invariance without persistent event cursors or migrations — cost if wrong is fixing event-boundary logic rather than migrating saves.
- Ruling: gate native home-grid access with current appetite and shared schedule-clock facts, using per-action interval adapters — the Activity has a single native grid also used by street rendering — cost is conservative extra work for possible but unrealized arrivals.
- Ruling: publish verified source and final evidence to main by authorized fast-forward — AGENTS.md and standing user instructions govern — cost if wrong is a traceable revert.

## Preflight conflict scan
| Tasks | Shared contract/file | Check/result |
| --- | --- | --- |
| 1 / 2 | HomeCare.Schedule, wantsMeal, HomeCareSchedule | Exact signatures agree; core owns mutations, caller owns cheap eligibility and native grid access. |
| 1 / 3 | Exact care events and fixture expectations | Only off-hour COMMUTE→settled MEAL is added; typed expected states separate hourly depletion and no double dispatch. |
| 2 / 3 | Activity timing, version and real UI | Driver uses ordinary Wait/Home/Household/Care controls and exact code41; production caller remains observable without test hooks. |
| 1 / 2 / 3 | build-android.yml | Sequential implementation writers: portable Java, actual-Activity test, then new fixture/native driver. All previous gates retained. |
| 1 | Oracle vs interval implementation | Exclusive stability and inclusive action endpoint agree; fallback handles arbitrary one-minute providers; save schema unchanged. |
| 2 | Short-action gate vs within-hour arrivals | Home grid requested only after hour or possible hungry arrival gate; longer actions always retain hours and threshold changes. |
| 3 | Fixture/provenance vs installed proof | Generated actual world; full typed saves and APK/source checks; local fixture-only never claims native success. |
| All | Scope/global constraints | No music/save/schedule rewrite, dependency or timer; only Android version41 changes; runtime claims await exact-source CI. |

## Progress
- Recon, baseline, design, builder check and plan complete. Task1 next.

- Task1 dispatched: android41_care_core at ab62c52cf5f7dbe03a74d512332657b2dcd85510; production core/adapter and portable tests only.

- Task1 implementation ae9d435 complete: 46 portable Java mains and native boundary fixture passed; historical RED reproduced,62 split/reload checks,16-trait week oracle and295 actual off-hour arrivals verified. Independent task review android41_core_review running. Known local compiler system-module warning remains the planned exact-JDK17 CI gate.

- Task1: complete (commits ab62c52..ae9d435, review clean). No Critical/Important findings. Minor localJDK warning remains explicit; exactTemurin17 gate not waived. Task2 next.

- Task2 dispatched android41_activity at c17a758bd1a5a685512634215d22cab26184142a, actual action gate/version/harness.
- Benchmark recipe ready under /tmp/bore41-measure; immutable Task1 compile/small fixture smoke passed. Full validation/timing intentionally waits for reviewed public application source. Worker android41_measurement is ready for follow-up.

- Task2 RED: extracted actual commitWait→advanceTime at c17a758 with new core and real native Dale fixture c1db4235... still skips12:21→12:36, leavingfood10/meals0 instead offood50/meals1. No blocker; narrow Activity gate and metadata being implemented.

- Task2 implementation 7f0becc complete: actual Activity historical RED now GREEN;12 focused Java suites and View continuity passed. Independent reviewer android41_activity_review running. Task3 android41_native completed read-only prep; no tracked changes pending review approval. Release auditor preparing scratch-only scripts; native and exactJDK17 evidence remain pending.

- Task2 complete and independently approved (c17a758..7f0becc). No Critical/Important findings. Known local compiler warning remains pending exactTemurin17 CI, not waived. Task3 native implementation authorized after its read-only prep.

- Task3 dispatched android41_native at acfd97e8314b15171e7ebb46fe06bd913daf4142. Actual installed UI/reload and source/APK evidence contract; no local emulator available. Agent android41_release_audit prepares scratch-only offline/provenance audit for later CI artifacts.

- Task3 verifier RED recorded, then7 populated/negative verifier control groups passed. Generated Dale C digest unchanged;13 complete60-key expected states round-trip. Driver contract CAPTURES/PANELS/assert_result settled; installed UI implementation and full bootstrap pending. Evening Wait15 player effects independently pinned99/99/70/69.

- Task3 implementation48a3bb4 complete;9 evidence verifier control groups, current full portable bootstrap and clean postcommit fixture passed.110 source hashes,13 fulltyped expected saves; nativefalse retained. Independent task review android41_native_review dispatched for acfd97e..48a3bb4. Release auditor ready; CI collector preparation starts without polling an old source.

- Task3 independently approved, no Critical/Important findings. Deferred Minor for final review: missingAPK/sidecar argparse rejects before JSON failure record (console diagnostic remains). Local JDK21/source17 and unchanged audio-test deprecation warnings retained; inspect exactTemurin17 CI output. Fullsource digest and13 fullsave records independently matched. All implementation tasks complete.

- Wholebranch final review android41_final_review dispatched for7d0d9d2..71d56a1;123953byte provided package. This is the only broad final review. Sourcepublication remains pending its verdict.

- CI collector android41_ci_watch ready for immutable publicSHA/tree, with3workflow/15job schema and terminal log/artifact indices. No oldsource Actions polling. Read-only audit scripts ready in/tmp/bore41-audit, including21 care captures perbank, API24/35, signer and source identities. Task1/2 raw logs copied into this evidence workspace.

- Wholebranch final review APPROVED at71d56a1, no Critical/Important findings; no source fix wave needed. Independent110source manifest match and13x60fixture verification retained. Actual native and exactJDK17 remain release gates.

## Final review adjudications
- Off-hour rest/cleaning: uphold the existing arrival-meals-only ruling.
- Meal cooldown/quota: uphold the existing threshold/no-new-cap ruling.
- Retroactive older-save meals: uphold the unchanged-save and future-event ownership ruling; loading alone never advances time.
- Ruling: keep missing-APK/sidecar CLI validation as a nonzero console diagnostic for this pass — it makes no device changes or false success claim — cost is consulting stderr rather than a JSON result for an invalid invocation.
- Ruling: retain the existing per-call one-week cap and require truthful schedule interval hints — supported-span partition equivalence and the production provider are verified — cost is that callers exceeding the cap or supplying false valid-looking hints need a separately defined contract.
- Ruling: deliver only after the planned emulator/package gates while limiting performance claims to measured host/emulator scope — no physical ARM phone is available in this workspace — cost is remaining device-specific behavior and battery/FPS validation on real hardware.
- ExactTemurin17 CI will resolve the localJDK21 system-module and unchanged audio deprecation warnings; no warning suppression or unrelated audio edit authorized by this evidence.
