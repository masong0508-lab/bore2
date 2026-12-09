# Android 0.39 final fix re-review

Reviewed the consolidated fix from `4e09096559cdc308ad0b95cabaa356d5219e00f1` through `1970119f4595e950ff2238d534c67e30613a5f73`. The scope was the whole-branch findings and any new breakage in this fix.

| Original finding | Disposition | Evidence |
| --- | --- | --- |
| Important — menu cap removes continuing floor residents and prevents direct TALK | **ADDRESSED** | In `MainActivity.updateIndoorResidents`, the view receives the full ordered floor selection and its eligible READY priority. Only `localResidents()` takes the eight-entry menu. `localConversationAccess` combines fresh floor membership with the view's actual ID-bound adjacency. The rank-nine worker can converse when approached, while a distant overflow resident receives ABSENT even at Meet. The generated 505,434 cafe case preserves Milo West at cell 284, with eleven eligible residents and eight menu entries. The installed regression checks all eight rows, taps cell 284, verifies Milo's own dialog and a wall-permitted adjacent player position, then requires his exact persisted contact record. |
| Minor — native ready-choice assertion omitted the free-guests explanation | **ADDRESSED** | Menu discovery and selection both use `is_ready_tasting`, which requires the complete three-line choice. A focused negative test rejects the former two-line string. |
| Minor — trailing whitespace in the native reconnaissance report | **ADDRESSED** | The space was removed. The reviewer checked the entire branch with `git diff --check 19a3b65..1970119` and it passed. |
| Minor — stripped local JDK warning | **ADDRESSED by disposition** | The local fallback and its disclosed limitation remain. CI explicitly installs Temurin 17 for the portable gate. Exact-JDK-17 execution remains pending. |

**New fix breakage:** None found. The selection preserves floor and phase filtering, ordinary admission order and the four-slot model. Conversation revalidates eligibility when the player selects a topic and when it commits. The native overflow driver uses the existing cutaway coordinate mapping, a fixed resident ID and wall-aware adjacency evidence.

**Verification boundary:** The recorded fix-wave results include 16 venue verifier tests, six continuity parser tests, the production-view test and mutation controls for capped roster input, capped TALK, uncapped menu and remote TALK. The controller ran the C boundary and all 41 portable Java mains at the exact fix commit. Its clean fixture check matched all 101 source inputs to Git and explicitly records `native_runtime_executed=false`. Covered suites were not rerun in this review.

**Out of scope / declined to judge:** No additional fix-related behavior was set aside. Installed APK identity and UI outcomes, exact-JDK-17 CI, compatibility, and both soundtrack package variants remain assigned to terminal CI. Physical-phone performance remains outside this release's claims.

**Ready to merge/publish? Yes.** The reproduced production defect and both selected minor edits are resolved. The authorized fast-forward can proceed, followed by exact-commit CI and artifact verification.
