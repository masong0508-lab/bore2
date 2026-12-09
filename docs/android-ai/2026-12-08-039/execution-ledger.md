# SDD ledger — plan: docs/superpowers/plans/2026-12-08-android-venue-continuity.md

## Authority and baseline

- User: continue improving/optimizing/expanding Android AI. AGENTS.md: fresh origin/main, verified fast-forward main, no PR unless requested.
- Fresh dedicated clone restored after workspace maintenance; origin/main 19a3b65ed8a95de7b937cd2068354136b7ea817b. Branch improve/android39-venue-continuity.
- Ruling: the fresh dedicated checkout and work branch provide isolation; no second worktree — there is no user working tree to preserve in this reset workspace — cost if wrong is relocating the branch, not loss of user changes.
- Ruling: proceed with the documented design and execution under the repeated continuation instruction — developer instructions require completing authorized routine choices without redundant confirmation — cost if wrong is a reviewable/reversible implementation choice.
- Ruling: active user/repository authorization covers verified fast-forward publication; no repeated push permission gate — AGENTS.md is explicit and standing — cost if wrong is reverting a traceable commit.
- Baseline: all 39 portable Java mains pass, including native boundary data; actual-view continuity passes. Logs /tmp/bore39-baseline.log. Local JDK21 source/target17 module-path warning is environmental and retained; CI exact JDK17 is required.
- Unmerged branches are existing withdrawn audio/toolchains/older WIP, not new Android changes; leave them intact.
- Recon agents android39_attendance_recon and android39_roster_recon completed read-only. Reports /tmp/bore39-attendance-recon.md and /tmp/bore39-roster-recon.md. Preserve them in durable evidence before release.

## Preflight conflict scan

| Pair/task | Producer and consumer / self-consistency | Finding and ruling |
| --- | --- | --- |
| 1 / 2 | MainActivity raw attendance snapshot versus indoor presentation/priority call | Disjoint changes but shared file; implement and review sequentially. Local floor list stays unchanged. |
| 1 / 3 | Admission API and workflow host entries versus generated/native driver | Task 3 observes the integrated transaction and consumes real schedule snapshots; no duplicated reward implementation. |
| 2 / 3 | Debug population protocol versus marker parser and cafe fixture | Exact bounded protocol specified; Task 3 consumes production output. Role/paint/transit behavior remains host-covered plus 0.38 native continuity. |
| 1 self | Admission tests and helper; old award remains authority | Consistent: same-day endpoints, venue scope, interval meetup reservation, completion-time budget. |
| 2 self | Retained cells/motion versus priority replacement and safety | Ruling: priority may replace only a nonmoving incumbent after safe placement; failed attempts restore cells. Protect all live path cells and retry at landing — admission priority must not break transit safety — cost is a temporarily unpainted priority if no safe placement exists. |
| 3 self | Seeded UI fixtures, exact source identity, host versus native status | Consistent: fixture-only reports cannot claim native execution; source commit and package verified before save seeding. CI remains sole available native runtime here. |

## Tasks

- Task 1: ready; implementation not yet dispatched.
- Task 2: pending Task 1 review.
- Task 3: pending Task 2 review.
- Whole-branch review, publication, native CI and final evidence: pending.

- Task 1 dispatched to android39_attendance at BASE 6f6c3a376e31edd26b5ef6ba6cad5f157301fed4; production implementation active.
- Parallel read-only native preparation: android39_native_recon.
- Preserved baseline/recon evidence in docs/android-ai/2026-12-08-039 (controller-owned, uncommitted until task boundary).

- Task 1 implementer DONE at 2ba3e394d1eb35dc1c2499404d603ab774f3f116. All 40 portable mains and focused gates passed. Task review android39_attendance_review active on 6f6c3a3..2ba3e39.
- Native preparation confirms canonical prefs, duplicate room/outdoor labels, refusal ground time733, and no-lease cafe isolation. Added these specifics to Task3/brief before execution.

- Task 1 review: production compliant, one Important test-composition gap (WORK/SLEEP/HOME/other-location exclusion through admit+award). Fix round1 dispatched to original implementer at HEAD af882203fbaf5e4ddfee4849f20928493ef84349.
- Task 1: minor (deferred): disclosed local JDK21 source/target17 module-path warning; exact JDK17 CI must pass before release.
- Task 1 native cannot-verify items are assigned to Task3; no native pass claimed.

- Task 1: fix round 1/5 (1 addressed, 0 open — composed rejection coverage; commits 2ba3e39..0658218).
- Task 1: complete (commits 6f6c3a3..0658218, review clean). Native verification belongs to explicit Task3 gate; no missing Task1 production requirement.
- Task 2 BASE: 0658218dbe34546b160380b26a6d700493b3245b; ready to dispatch.
- Task 2 dispatched to android39_roster (most capable model for identity/motion shared state).

- Task3 implementer android39_native completed read-only preparation and is awaiting GO. Corrected the brief spatial wording from above cutaway to below cutaway within the upper room pane, above the outdoor ScrollView, based on current production layout.

- Task2 implementer complete at 10efe9be472968f93d90181a399c88d7a9e7ab74; 40 portable mains, focused crowd/view and six prior native parser checks pass. Fresh android39_roster_review active on 0658218..10efe9b.
- Host-only crowd model allocation comparison on 10efe9b: 6,000 updates, rebuild 53,577,240 bytes versus reconcile 1,040,584 bytes (98.06% less). Source/raw results/limits saved in durable evidence; no phone performance claim.

- Task2 review Important: MainActivity busy guard drops snapshots during queued NPC actions, bypassing view reconciliation. Original implementer resumed for fix round1 at 10efe9b.
- Ruling: share an executable refresh-eligibility decision that blocks actual player paths but permits queued NPC input, while leaving busy() unchanged for gameplay — direct view tests must cover the production caller decision — cost is one small production predicate and focused boundary coverage.
- Task2: minor (deferred): local JDK warning; exact Java17 CI remains required. Native packaging/runtime findings belong to Task3 gate, not a claimed host result.

- Task2 round1 fix at b5cb476179b5cef33a02ffcf4b83a6e646c5a8f3 adds shared canRefreshPeople decision and real-view boundary regression; red old guard and green fix recorded. Scoped re-review active with original reviewer.

- Task2: fix round1/5 (1 addressed, 0 open — production snapshot eligibility; commits 10efe9b..b5cb476).
- Task2: complete (commits 0658218..b5cb476, review clean). Native/packaging observations assigned to Task3; exact runtime not claimed.
- Crowd model used for allocation benchmark is identical between 10efe9b and b5cb476 (git diff --quiet passed).

- Task3 GO issued to prepared fresh implementer android39_native at BASE693122e2e71c5efcdab3147d5749d3c369cc1a95. Task3 has exclusive implementation ownership; root preparing release/review only.
- Publication helper prepared at /tmp/bore39-git-payload.py; it exports immutable HEAD blobs with mode, Git SHA and UTF8/base64 content, and expected base/head/tree. No remote mutation has occurred this pass.

- Task3 implementation complete at 9bfa5747c44a5a10f3e312e4c91bb8b5da54d5f9, fresh android39_native_review active. 12 new verifier tests, 6 prior trace tests, actual view, boundary+40 portable mains passed; native runtime still pending.
- Root independently checked all 100 clean venue manifest hashes against git blobs at 9bfa574; zero mismatches, fixture_validated=true/native_runtime_executed=false. Summary retained in host-fixture-check.json.

- Task3: complete (commits 693122e..9bfa574, review clean). This is the implementation/host gate; actual runtime assertions are an explicit controller-owned release gate after publication.
- Task3: minor (deferred): native menu check does not assert the existing Free guests explanation; final review to triage.
- Task3: minor (deferred): stripped local JDK21 source/target fallback warning. Existing environment lacks release17 symbol archive; exact JDK17 CI required.
- No parked Critical/Important findings. All three task reviews and both focused fix re-reviews are approved.

- Whole-branch review at 4e09096559cdc308ad0b95cabaa356d5219e00f1: one Important production caller gap, eligible floor incumbents beyond the eight-person menu are falsely removed; direct TALK uses the same capped membership. Reviewer reproduced real cafe (505,434), Seat486→546, resident28443128 at cell284, ninth of eleven. One consolidated final fix wave is authorized before publication; no remote mutation yet.
- Ruling: preserve the eight-person menu while feeding all currently eligible same-floor residents to crowd reconciliation and validating direct adjacency separately — the stable-incumbent spec governs physical membership, while the menu cap governs presentation — cost if wrong is a bounded selection-helper change, covered by generated overflow and direct-conversation regressions.
- Whole-branch minor triage: include the existing free-guests explanation in the native assertion and remove evidence trailing whitespace in the same fix wave. Retain the disclosed local compiler warning; exact-JDK-17 CI is the release gate.

- Consolidated final fix committed at 1970119f4595e950ff2238d534c67e30613a5f73. Shared LocalResidents selection supplies complete eligible floor membership, cap8 menu and fresh ID-bound adjacency/access. Native overflow case taps Milo West at cell284 and requires his exact completed contact record. Both selected Minors fixed; four separate bad-boundary mutations rejected.
- Controller final committed-tree gate: C world boundaries plus all 41 portable Java mains pass. Clean fixture generation passes, native_runtime_executed=false. Independently verified all101 source hashes against Git1970119, zero mismatches. Logs /tmp/bore39-release-host.log and /tmp/bore39-release-host-fixture-check.json.
- Sole scoped whole-branch fix re-review dispatched to android39_final_review on 4e09096..1970119. Publication and native matrix still pending.

- Final fix wave: 1/1 (Important and both selected Minors addressed; no open findings or new breakage, commits4e09096..1970119). Sole scoped re-review approves publication. Compiler warning remains disclosed and assigned exact-JDK17 CI.
- All implementation tasks, host gates, task reviews and whole-branch review/fix re-review are complete. No parked Critical/Important findings. Publication and exact installed-APK/native matrix verification are the remaining release steps.

- Published the exact reviewed tree `1247cb4cdfe84c7554964cb5498700acd112838a` as source `d80865c0cd60a5d8be1cfadd24d31031a4b53137`, fast-forward from `19a3b65`. Local reviewed branch retained; publication checkout verified the identical tree. Completed plan workspace removed after preserving all reports and six rulings.
- Exact-source CI: normal Android run `48206587451`, normal PS1 run `48206587271`, full-content candidate run `48206587369`. Normal bootstrap passed under Temurin 17.0.21+2, resolving the disclosed local compiler limitation. Both normal PS1 jobs passed.
- Downloaded normal APK artifact `16239057676`; archive SHA-256 `c9372a692d8f9e33c478e5eaf53a4d45f9fe16edd57eeb9140a2e43788aa3851`; APK SHA-256 `2152274b06090c6dd28b8ddbaec20f078c9df0e7ab791df3d5653ca6ee023000`. Verified sidecar source, binary manifest code 39 / version 0.39 / min SDK 24 / target SDK 35, new classes, the exact 126-track bank with 74 archive entries, and 16 KiB package alignment for all three ABIs.
- Normal API 24 / 4096-byte and API 35 / 16384-byte compatibility jobs passed. Downloaded archive digests checked; result JSON independently confirms actual measured page sizes, rendering changes and background/resumed audio. Both jobs consumed the same verified normal APK artifact. New API 30 gameplay and full terminal release proof remain pending.

- Final normal API 30 gameplay job passed. Downloaded render artifact 16238669038 matches archive SHA-256 0d0d9d90ab9ad22ab7ce0ef142e99dfd06a9b5c28036ddb0f26931f324e43ef9. Root verified all five venue cases, full typed activity saves, cold reload, exact raw rosters, 15 screenshots present and the installed normal APK hash. All 101 venue and 100 continuity source inputs match Git. Milo dialog, stable cafe and Wes +3 completion captures were visually inspected.
- Candidate run 48206587369 passed all nine jobs. Independent artifact audit confirms the separate 127-track APK, bank-byte identity, all five venue cases, 101/100 source inputs, raw motion/roster traces, 15 visually inspected venue captures and both measured compatibility results. Root confirmed the source maps equal the normal package.
- Root freshly re-fetched all three workflow/run/job/artifact records: all 15 jobs succeeded on first attempts at d80865c. All 15 completed job logs are preserved in deterministic gzip archives with their original SHA-256 hashes. Source, package, native evidence and limits are recorded in release-provenance.json and the release report. No native findings remain open.
- Final update contains documentation/evidence only. The delivered normal APK remains tied to tested application source d80865c; final publication verifies every app/build/test input against that source.
