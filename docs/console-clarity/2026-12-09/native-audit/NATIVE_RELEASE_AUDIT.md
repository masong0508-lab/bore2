# Independent native release evidence audit

## Verdict

**PASS for all six native evidence artifacts and both DS release-ROM links. No mismatch or failed acceptance condition was found.**

The exact published verifiers were rerun against isolated copies of the collected CI evidence. All six regenerated result reports are byte-identical to their archived originals. The audit checked 200 native-artifact archive members, 82 captured frames, and 20 RAM snapshots containing 100 MiB of native RAM evidence. Both downloadable DS ROMs are byte-identical to the ROMs identified by their successful native replays.

This closes the independent evidence-audit portion of console clarity acceptance. Overall workflow completion and final playable packaging remain the coordinator's separate checks. No new emulator session or remote workflow rerun was performed by this audit.

## Published source and artifact identities

Source commit: `079e77fbd060fd6cafd61f5c647f0455190dd775`  
Git tree: `b1fa03854023f05784e248503916db9a28669e9f`

The tree identity was checked against the local Git object. Every source digest recorded by the native manifests was compared to the raw blob at this exact commit, rather than to an assumed current worktree. Each People artifact records 213 source files; each DS artifact records five relevant production/test/runner files. All match.

| Port / bank | Native artifact | Workflow run | Runtime evidence | Captures | Result |
| --- | --- | --- | --- | --- | --- |
| PS1 normal, 126 tracks | `16346796927` — `bore2_ps1_people_native` | `48429930463` | 16 trace events; 2 MiB RAM | 11 | PASS |
| PS1 candidate, 127 tracks | `16347263013` — `bore2_ps1_full_bank_people_native` | `48429930678` | 16 trace events; 2 MiB RAM | 11 | PASS |
| Dreamcast normal, 126 tracks | `16347640309` — `bore2_dc_people_native` | `48429930532` | 16 trace events; 16 MiB RAM | 12 | PASS |
| Dreamcast candidate, 127 tracks | `16347528042` — `bore2_dc_full_bank_people_native` | `48429930678` | 16 trace events; 16 MiB RAM | 12 | PASS |
| DS normal, 126 tracks | `16345973788` — `bore2_ds_modal_input_native` | `48429930665` | 69 acceptance checks; eight 4 MiB RAM snapshots | 18 | PASS |
| DS candidate, 127 tracks | `16345623359` — `bore2_ds_full_bank_modal_input_native` | `48429930678` | 69 acceptance checks; eight 4 MiB RAM snapshots | 18 | PASS |

The receipts identify the exact source, workflow run, artifact, archive and extracted members. The audit independently recomputed archive SHA-256, archive size, ZIP CRCs, member byte sizes and member SHA-256 values, and compared archive and extraction membership. Original evidence remained unchanged after the verifier executions.

The detailed machine-readable result is `NATIVE_RELEASE_AUDIT.json`. Per-artifact audit files and verifier logs are under `people/ARTIFACT_ID/` and `ds/`. Exact fingerprints for the supporting audit files are recorded in the consolidated JSON and `audit-deliverables-sha256.json`.

## People replay results

All four People evidence sets reproduce their original `people_results.json` byte for byte when checked with `test/native_people_verify.py` from the published commit. Their source-start and source-bank manifests agree, record no tracked source changes, and identify the expected port and 126/127 selection. Their input routes and route metadata also regenerate byte for byte from the published preparation function.

Each native RAM trace confirms the initial list, the six-member detail, selecting the sixth member, returning to the list, forward/backward 13-household pages, forward/backward 150-household jumps, returning to the phone, reopening details, Start from details, reopening the list, and Start from the list. The trace verifies controller masks, before/after states, selections, emitted row counts and simulation time. Directory/phone time remains fixed while those modal screens are active.

The PS1 captures match their scheduled emulator frames exactly after accounting for the recorded GAMESTART offset. Dreamcast captures occur at the requested frames or the next rendered frame, before the next scripted pad event. All capture dimensions, nonblank-color checks, row-band checks and saved hashes pass. The PS1 RAM dumps remain 2 MiB with expanded RAM disabled; Dreamcast RAM dumps are 16 MiB.

### Stock PS1 memory gate

The unchanged published `test/ps1_stack_headroom.py` was rerun against each People artifact's symbols. Its output exactly matches the archived `memory.txt`, with the default 16,384-byte floor preserved.

| Image under test | Free heap/stack headroom | Margin above 16,384 bytes |
| --- | ---: | ---: |
| Normal People fixture | 17,028 bytes | 644 bytes |
| Candidate People fixture | 16,932 bytes | 548 bytes |

These are the **instrumented fixture** budgets. The coordinator separately records 20,708 bytes for the normal production release ELF in `../normal-ps1-audit.json`; the fixture measurements must not be described as that production binary's memory budget.

### Instrumented-image boundary

The People jobs compile `AUTO_CITY=1` and `NATIVE_PEOPLE_SMOKE=1`. Their native results prove the replayed directory behavior in those test-instrumented PS1/Dreamcast images. The manifests record hashes for the instrumented image files, but those image files are not exported in the native evidence artifacts, so this offline audit cannot independently rehash them. Their recorded image hashes must not be substituted for the hashes of the separately built playable releases.

This is an expected evidence boundary, not a failed check. Production release packaging and binary identity remain separately checked by the coordinator.

## DS release-ROM results

For both banks, the exact published `ports/dsi/test/ds_modal_input_check.py` produces 69 passing acceptance checks. Regenerated `results.json`, `states.json` and all 18 PNG files per variant are byte-identical to the archived originals. The audit independently checked the archived runner hash, route and screenshot frame lists, symbol mapping, every RAM dump, telemetry/RAM agreement and image hashes.

The runtime observations are consistent across both variants:

- Camera yaw/target, pitch, distance and preferences remain unchanged while Menu and Job own input.
- B and Start close the panel without resuming a held drag; suspended drag state is zero at the close checkpoints.
- A fresh drag changes yaw from 4,096 to 5,296 and pitch from 4,300 to 4,600. Live zoom reduces distance from 12,000 to 11,520. After the later Menu close, another fresh drag reaches yaw 6,496 and pitch 4,900.
- Simulation minutes advance from 708 at frame 450 to 728 at frame 1050 while Menu owns input.
- Native music initialization reports exactly 126 or 127 tracks as selected.

The playable ROM files were then hashed directly and their embedded music markers, sizes, hashes and bank headers checked:

| Variant | Playable artifact | ROM bytes | Native-tested and delivered ROM SHA-256 |
| --- | --- | ---: | --- |
| Normal DS | `16346507444` — `bore2_dsi_rom` | 22,542,848 | `748a6bbe307fc43b6e73bbb06c9b834efcd34423ef5995f6e46f6d10db89532c` |
| Candidate DS | `16347592384` — `BORE2-DS-full-content-unverified-candidate` | 22,938,112 | `4d9b94cd00584ab48c403d1266cd79f927db5413e82a8da5a56403511310c86d` |

Both downloaded ROMs directly match the native replay manifests. The artifact's historical name containing “unverified” is retained here as its exact identifier; this audit's successful checks are recorded separately.

Neither playable DS archive includes an ELF. The native artifacts retain symbol evidence and the ELF hash used by CI, while the delivered ROM itself is directly byte-linked to the successful native replay. The missing exported ELF does not break that ROM identity check, but this audit cannot compare it with a separately delivered ELF.

## Soundtrack identity and separation

The baseline console bank was independently extracted from normal raw-disc artifact `16347497304`. The candidate bank and catalog were checked against artifact `16347073009`, from the same published source and candidate run. Both reference artifacts also passed archive/receipt/member integrity checks; results are retained in `reference-integrity.json`.

PS1 and Dreamcast select identical console bank/catalog bytes for the same variant. The DS banks are separately packaged handheld content and remain separately identified.

| Bank | Tracks | SHA-256 |
| --- | ---: | --- |
| Normal PS1/Dreamcast bank | 126 | `38582515bdd895bb39aa9a3b6326363a53f2e22a7c2a91a50003284488feca8c` |
| Candidate PS1/Dreamcast bank | 127 | `6c2473dcb7f260db37e252c836f451725f2049a0bce9890851fd5eb25ba77569` |
| Normal DS embedded bank | 126 | `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2` |
| Candidate DS embedded bank | 127 | `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b` |

The candidate DS bank embedded in the delivered ROM additionally matches the candidate-bank artifact byte for byte. No baseline/candidate substitution was found.

## Separate visual review

The coordinator inspected 17 original native captures spanning all six port/variant sets. The observations record readable People columns, six-member detail and controller hints, and correct DS toolbar suppression/restoration on Menu, Job and live screens. The visual review is in `../visual-review.json`.

This audit independently rehashed all 17 referenced original captures and confirmed they match the visual record and native evidence. The visual observations belong to the coordinator; this audit does not represent them as a second independent visual inspection.

## Findings and limits

No blocking or nonblocking mismatch was found in the six native evidence sets, source hashes, archive integrity, bank selections, regenerated results, RAM/capture evidence, or delivered DS ROM links.

This is scoped evidence for the changed People screens and DS modal ownership behavior. It does not establish physical-console performance, enhanced DSi behavior, a general FPS result, a full UI tour, or the wider QA-011 audit. It also does not replace the coordinator's check that the full required workflows succeeded and that the final packaged PS1/Dreamcast releases match their separately verified release artifacts.
