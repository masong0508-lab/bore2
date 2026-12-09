# SDD ledger — plan: docs/superpowers/plans/2026-12-08-android-resident-agenda.md

## Identity and baseline
- Branch: improve/android40-resident-ai; dedicated restored checkout.
- Integration baseline: e50b63dc5eb7abd5b909b7fd1f351edd8a7cf879 (fresh origin/main).
- Baseline 41 portable Java mains plus native scene boundary checks PASS; log baseline-host.log.
- Baseline docs-only PS1 run 48211617847 passed.
- Library recovery search found screenshots, no matching source/APK recovery artifact; git contains durable prior work.
- Behavior/performance reconnaissance complete; reports attached. Scratch experiment is not final source verification.
- Fresh builder check: no consequential questions remain (android40_builder_check).

## Rulings
- Ruling: use this dedicated checkout and feature branch as isolation — no user working tree exists here — cost if wrong is moving a reviewable branch.
- Ruling: execute this documented pass without redundant design approval — standing continuation and developer autonomy instructions govern — cost if wrong is reversible implementation rework.
- Ruling: verified fast-forward publication is authorized by AGENTS.md and standing instructions — no new push question — cost if wrong is reverting a traceable commit.
- Ruling: agendas describe existing schedules and use short-lived adapters, no global cache — preserves routines and avoids invalidation complexity — cost is bounded on-demand query work.
- Ruling: route a ready public appointment through the existing Meet station/menu; ordinary chats preserve policy — avoids spending the cooldown before the completion gate — cost is one station/menu interaction.
- Ruling: defer household lunch tick and changing destination variety — independent simulation/balance changes — cost is retaining a documented baseline limitation until a later pass.
- Ruling: current local stripped JDK 21 uses source/target 17 with its known module-path warning; exact JDK 17 validation remains CI — source/target behavior cannot substitute API-floor proof — cost is waiting for the required build gate.

## Preflight conflict scan
| Tasks | Shared contract/file | Check/result |
| --- | --- | --- |
| 1 / 2 | ResidentAgenda + Point, MeetupPlan.Schedule | Constructor/method names match; adapter owns two-day mapping; UI re-creates after clock advance. |
| 1 / 3 | Agenda intervals, CI host compile/run | Fixture consumes actual implementation; generic lambda controls retain one-minute fallback. Sequential CI edits. |
| 2 / 3 | Contact strings, station flow, manifests | Task 2 report supplies actual strings; native driver executes real UI. Tests cannot write production hooks. |
| 1 / 2 / 3 | .github/workflows/build-android.yml | Single sequential implementation writer; existing checks retained. |
| 1 | Tests vs interval/planner code | Half-open stability and inclusive meetup endpoint agree; invalid callbacks bounded. Exact old offers/callback order expected. |
| 2 | Tests vs forecast/readiness integration | Forecast cannot authorize a call; household plan precedence; ordinary outdoor policy retained; saved WORK appointment no priority. |
| 3 | Native fixtures vs real schedules | Wes commute timing and cafe station controls grounded in generated world; full-save allowed diffs distinguish navigation from game costs. |
| All | Global constraints vs scope | No save/music/cost/schedule changes; version bump Task 2; final API/native claims wait for exact published-source CI. |

## Progress
- Design and plan complete, self-review complete. Task 1 pending dispatch.

- Task 1 dispatched: android40_agenda_core, base a24ba462e409f81123fdadfddbe52244ced8cf36.
- Ruling: nextPhone receives the phone-eligible conversationBudget(..., true).minute callback at the UI; low-affinity/unknown phone contacts must not gain a forecast from the in-person budget helper — matches current call authority — cost is no speculative phone time before acquaintance.
- Ruling: out-of-day or nonadvancing interval hints use one-minute fallback — avoids skipped endpoint/looping on malformed hints — cost is conservative extra reads only on invalid providers.

- Task 1 implementation complete: 5f444b3bd6c291376246150c3ceba48932988a61; 43 portable mains PASS; independent review android40_core_review running.
- Final-source measurement assigned android40_measurement on pinned 5f444b3 core; scratch-only artifacts.

- Task 1: complete (commits a24ba46..5f444b3, review clean).
- Task 1 cross-task evidence: API24 record/desugaring and exact JDK17 are explicitly covered by the existing final CI build/compatibility gates; no missing implementation found. Keep release unverified until those gates pass.
- Task 1 minor warning: local compiler environment lacks the Java17 symbol archive; source/target warning is disclosed, not suppressed. Exact Temurin17 CI is required.
- Task 2 dispatch base: 85de1e90c221b0ae7d18ff2674a798e59374e05f.
- Task 2 implementation running: android40_contact_integration.

- Measurement complete on pinned core5f444b3: 6920 searches exact, reads700885→327769, 9-pair median CPU27.713→20.622ms, allocation14738232→14941280bytes (+1.38%). See measurement-initial/. Final provenance will compare benchmark input hashes after UI/native task completion and rerun only if those inputs changed.
- Release provenance note: if source publication uses GitHub tree/commit API, local5f444b3 will not be in public ancestry. Re-pin the reproduction script to the published application commit and run once during CI; retain final exact-source measurement and source/recipe hashes. This resolves reproducibility, not optional performance repetition.

- Task 2 implemented30e07be: 44 portable Java mains, production-view gate and extracted actual Activity routing/role/commit caller checks PASS; report pending then independent review.

- Task 2 review: production grounding/readiness/station/role quality approved in reviewed scope, one Important dependency break: VenueFixture.java123–124 still use removed5-argument select. Fix round1/5 starts from30e07bee67942c230b41f4b3f3a2ebd24a7b101b; update those two canonical caller timestamps and verify existing venue fixture/parser only.
- Task 2 native UI coverage remains Task3/CI gate; known local JDK warning stays disclosed.

- Task 2: fix round1/5 (1 addressed,0 open — old venue fixture selector; commits30e07be..db1486f). Scoped review clean.
- Task 2: complete (commits85de1e9..db1486f, review clean after fixture fix). Minor JDK warning remains the already recorded environment limitation; exact JDK17/API gates pending.
- Task 3 base: db1486f62d5ae9ee3ed8a539db8f26b820754338; native evidence implementation next.
- Task 3 dispatched android40_native_agenda, fresh most-capable integration worker. Production source changes remain prohibited for that task; native verification supplies final UI/state proof.

- Task 3 implementation a447ecc0c1f7130a1697fa6c46fba80258993978 complete: six new verifier tests, complete portable bootstrap (44Java), production-view and generated fixture pass; native false and actualAPK CI pending. 106 source hashes and60 full-save keys. Independent task review android40_native_review running.
- Native task review traced crossed-hour care:780 and1020 do not meet t%180==0 and no roommate is seeded; call/meetup leave care unchanged. Wait crossing720 correctly adds3dirt. Preliminary concern resolved by code trace.

- Task 3: complete (commitsdb1486f..a447ecc, review clean). Native execution/APK/API/bank evidence explicitly belongs to upcoming release gates.
- Task 3: minor(deferred): native-summary parser has no populated positive acceptance control; actual installed driver exercises acceptance. Final reviewer must triage.
- Task 3: minor(deferred): known local JDK21source17/deprecation and intentional duplicate-ZIP rejection diagnostics; precise logs retained, JDK17CI resolves environment capability.

- Whole-branch review complete e50b63d..a4daf13: two Important findings (stale appointment capture blocks ordinary worker talk; displaced contact receives unsupported schedule forecasts), two Minor findings (positive native-summary control; old 0.39 README verification tense). Single consolidated final fix wave dispatched next.
- Ruling: withhold forecasts for a displaced non-roommate while preserving old call readiness and real roommate relocation — live roster exclusion makes the new forecast unsupported; an absent agenda must not relax existing phone gates — cost if wrong is a conservative unavailable forecast until residency changes.
- Final review declined installed runtime/JDK17/API/package proof: these remain mandatory upcoming CI/artifact gates, not waived. Physical ARM/FPS/battery claims remain unmade. Destination variety and household sampling remain the documented deferred scope. Midnight call cannot occur with canonical sleeping schedules; date mapping stays covered by host tests.

- Release transport check: git push --dry-run cannot authenticate in this host (no username prompt); GitHub connector remains authenticated. Use exact-tree blob/tree/commit publication with expected-main CAS, preserving local reviewed branch. No credential or approval request needed.

- Consolidated final fix e9d3c182474a9978916ad173a72e3e822bb629f9 complete: four review findings implemented; both old Activity failures reproduced; four actual-caller regression cases, five Java suites and seven parser tests pass; generated native fixture unchanged. Scoped final re-review android40_final_rereview dispatched, only a4daf13..e9d3c18.
- Final portable host bootstrap on e9d3c18 completed with exit 0, including 44 mobile mains, four audio/render mains, C world/scene/boundary, production View and all parser/fixture gates. Log release-host.log and replay release-host-gate.sh. Known local JDK21 source17 module-path/audio deprecation and deliberate duplicate-ZIP diagnostic remain disclosed. Exact JDK17/native/API/package gates still pending.

- Final fix wave: 4 addressed, 0 open; a4daf13..e9d3c18, scoped re-review clean. No new breakage or out-of-scope observations. Whole-branch review and its single consolidated fix wave are complete. All ten rulings retained. Source ready for authorized fast-forward publication and exact-source release gates.

- Published source ff67ccceb963684005da2ac6c92ddd8a86fbf272 as fast-forward from e50b63d using exact tree fdf1cf63158d6571e718f5f218025cf9cb39328d. Tree equals local publication head a63f013; reviewed production head e9d3c18 plus documentation only. Fetched the public commit into verify/android40-release and confirmed a clean identical tree. Runs: Android48224574654, PS148224574670, separate127candidate48224574671. CI watcher android40_ci_watch owns status/log collection; root owns artifact audits and evidence publication.

- Public-source benchmark at ff67ccc complete, exit 0: all6920 results/callback sequences exact; schedule reads700885→327769 (53.23% lower), nine-pair median CPU27.554→20.503ms (25.59% lower), allocation14516792→14719840bytes (1.40% higher). Host JDK21/model-only scope unchanged; no phone FPS/battery/memory reduction claim. Native no-argument fixture hash remains a10f3959e7f5b63ff30cc37a31a123a6a91a2fcd3c57fe461847e0d842cc018a. Public-pinned recipe, source manifest and raw data preserved under meetup-performance/; initial measurement retained separately.

- Downloaded default and127 APK packages and bank archive; archive SHA-256, APK SHA/source, actual binary manifest, embedded soundtrack and all3ABI native alignment audited. DefaultAPK8ece8f5c9f25d9ec79df6a5682e685f916b4ae5c7fdf11b03b7eff995f502771; candidateec2cc391c43ce182ab7d7d18436e4c3800567b47d93ec9b05aa07e5b527fd7cb. Candidate bank matches separate artifact byte-for-byte. API30 runtime pending.
- Platform audit complete: all4 API24/4096 and API35/16384 runs passed with actual page measurement, same-run bootstrap archive identity, rendered/orbit screenshots and audio pause/resume. Candidate5DS outings and configuredPS1 runtime passed; PS1 recorded12.89FPS, oneoverflowframe,19deniedallocations, no claimed30FPS/physicalconsole performance. Source-matched6archives, rawresults, report, code and52retainedfilehashes promoted. 13/15CIjobs successful; bothAPI30gameplay jobs remain active.

- Upgrade check resolved a concrete installation risk: fetched hash-matched previous0.39artifact16239057676 and compared publicv2certificates with both0.40APKs. Default0.39/0.40certificates differ; documented Life saves→Export life before replacement and Restore life afterward. No signing/build policy changed. Parser records four zero trailing signed-data bytes as uninterpreted and makes no full cryptographic verification claim.


- Final application-commit CI: all three runs succeeded on attempt 1, 15/15 jobs (normal Android4, normal PS12, separate candidate9). Exact Temurin17.0.21-2 compilation and APK assembly passed. All15 full CI logs copied and independently verified by compressed/original byte counts and SHA-256;33 artifact records retained. The only skipped step is the normal bootstrap's conditional candidate-bank artifact download.
- Normal and candidate API30 independent audits PASS: the actual installed/package APK hashes agree, all3 complete generated fixtures match public-source Git,106agenda/103venue/102continuity entries cover110distinct source blobs. Each package passes11agenda saves with60typed keys,19venue saves and7continuity snapshots. All11agenda saves are identical across the two banks. All22new screenshots individually viewed; root additionally viewed working and meetup-complete. Supplemental gameplay/backup/music/AI/planning/GL results and command chain passed without missing or failure files.
- Original API30 render archives retained byte-for-byte: normal37d16080a743916083132de4b8038abe28ccf4d09d165d8b40b7d53d3771d2ec; candidatef595bd87e13229e1e21d70899a4698047413ba89a88f942419a2f97382354cd1. Full189files per package remain available in the ZIPs; selected fixtures/results/traces and allnewagenda screenshots/text are directly browsable. Audit source and manifest reader retained for independent reproduction.
- Release report, package provenance, upgrade instructions, completed controller checklist and portable evidence indexes prepared. Final publication is a documentation-only fast-forward from the tested application commit. All non-documentation Git entries are unchanged; no application, workflow, build or test input was edited or rebuilt for evidence publication. Normal126-track APK delivered asBORE2-Android-0.40.apk with exact SHA256 sidecar. Allten rulings retained for the final user report. This plan's ignored SDD directory may be removed only after its complete checkpoint is preserved and the final evidence publication is verified.
