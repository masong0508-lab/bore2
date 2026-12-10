# Independent final DS release review

Reviewed on 2026-12-10. Published application source: `b3d368233f55f60037a24ac062e1cc179f0d3d13`.

## Decision

**DS source, native acceptance, downloaded CI artifacts and final ROM copies: APPROVE.** No open Critical, Important or Minor defect remains in the reviewed DS release. Both editions' final delivery files are byte-identical to their correct downloaded CI ROMs and match the build/evidence identities at the published source. The normal 126-track release and separate 127-track candidate remain correctly distinguished.

**Final workflow completion: PASS.** Normal DS, regular build, and the complete candidate workflow have all finished successfully at the published source. The candidate's final snapshot records all nine jobs and all 126 job steps successful, including Android rendering QA. The release guide now accurately states that normal and candidate DS builds are verified and downloads are available. No workflow-completion qualification remains.

The earlier source, verifier and local-acceptance reports remain the detailed reasoning for the gameplay review. This report closes the exact-source and final-artifact questions; it does not repeat gameplay runs.

## Published source and CI identity

The published commit and independently reviewed local checkpoint `6aa3588eda03a000e38461adbb5b1590deb4c0b7` both have tree `4ba377c8127bd6876f7885a71761337632eaa338`. I verified those Git tree identities directly. The application code is the already-approved code; the publication operation changed commit identity, not tree contents.

Both CI play-flow manifests identify `b3d368233f55f60037a24ac062e1cc179f0d3d13`. Their complete sets of **251 source/build/test hashes** match Git blobs at that commit. Each modality-specific manifest's **five source hashes** also matches that commit. Every collected artifact's API metadata and extraction receipt identify the expected workflow run and the same `main` source commit.

| Workflow | Reviewed status |
| --- | --- |
| `build-ds`, run `48450493140` | Complete, success. The `rom` job has all **73 steps successful**, with no skipped acceptance step. This includes host gates, historical saves, purchase/save/load/jobs, both new native checks, deletion, all maintained geometry/activity gates, and ROM upload. |
| Regular `build`, run `48450493120` | Complete, success. Disc, generated-world coherence and stock PS1 People controls/layout jobs pass; their **26, 53 and 7 steps** respectively are successful. |
| Full-content candidate, run `48450493148` | Complete, success, attempt 1. All **nine jobs and 126 steps** pass: native banks, DS disc, Dreamcast disc, PS1 runtime/disc, Android bootstrap, API 35 / 16 KiB pages, API 24 / 4 KiB pages, and Android rendering QA. |

The normal final status and step inventories are preserved in `ci-artifacts/normal/runs-final.json`, `ds-run-jobs.json`, and `build-run-jobs.json`. I read the candidate's final raw workflow object in `ci-artifacts/candidate/runs-final.json` and all job/step records in `jobs-final.json`; they identify the expected run and source, with final success updated at `2026-12-10T02:15:49Z`. These final snapshots supersede earlier in-progress observations. The coordinator's `ci-artifacts/runs-final-all-three.json` also preserves the final three-workflow status.

## Final ROM identities and copied bytes

The files below are under `/workspace/scratch/afa59f52f896/deliverables/bore2-ds-play-flow/`.

| File | Tracks | Bytes | Originating CI artifact |
| --- | ---: | ---: | ---: |
| `BORE2-DS-2026-12-09-b3d3682.nds` | 126 | 22,544,384 | `16356054799` |
| `BORE2-DS-127-Track-Candidate-2026-12-09-b3d3682.nds` | 127 | 22,939,648 | `16356224190` |

- Normal ROM SHA-256: `054a2f2a4e2c1df39abe5a513f106729e13472cb08a81b2acd73c57372332544`.
- Candidate ROM SHA-256: `cd895efc2b7d219c452f8b2ab2187e08d213413da5edee72ba4065c55e99deb4`.
- Normal complete-bank SHA-256: `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2`.
- Candidate complete-bank SHA-256: `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b`.

I performed direct byte equality checks between each delivery file and its corresponding extracted CI ROM. I also ran the read-only artifact helper against those actual delivery paths, using the explicit verified normal bank and the candidate bank regenerated and downloaded from this CI run. Both audits pass. The manifest's original absolute CI bank paths were neither followed nor changed.

The public `package-manifest.json` names these exact files, byte counts, hashes, track counts and artifact IDs. It agrees with the actual delivery files and independent audit. These ROM hashes also equal those of the final local release-ROM acceptance runs.

## CI ELF identity

Each CI artifact retains an ELF with SHA-256 `ba68c90ba28178e3be38a1bc780333a89d4275fa72c5be8ecd9cf0e58a7ebec8`, matching its own native manifest. The earlier local ELF hash was `498a5f7d4d64425e2870206053c139184d0c5655d40058945c981280ec963d53`.

I independently decoded the ELF32 program headers from the local, normal CI and candidate CI files. Both PT_LOAD segments have identical virtual/physical addresses, file/memory sizes, flags, alignment and segment-byte hashes across all three. The result agrees with `ci-elf-comparison.json`. The whole-file difference is outside those loaded contents. The audit therefore uses each artifact's actual retained ELF; it does not substitute the local ELF or weaken the manifest hash check.

## Native inventories and archived evidence

| Evidence | Normal CI | Candidate CI |
| --- | ---: | ---: |
| Play-flow checks, all passing | 65 | 65 |
| Source/build/test hashes checked against published commit | 251 | 251 |
| Native screenshot receipts | 54 | 54 |
| Full 4 MiB RAM archives, compressed/raw hashes checked | 40 | 40 |
| Modal checks, all passing | 70 | 70 |
| Modal source hashes | 5 | 5 |
| Modal screenshot receipts | 18 | 18 |
| Modal RAM snapshots agreeing with recorded exact-frame state | 9 | 9 |

The archived play-flow audit includes save receipts, declared replay inputs, original fixture identities, retained ELF, complete embedded bank and the actual delivery ROM. The strengthened verifier's zero-tick cold Continue and first-Live Map-return checks remain passing. I also independently decoded all nine modal RAM snapshots per edition and compared them with their recorded exact-frame state; modal and play-flow build/bank identities agree within each edition.

The normal CI historical-save logs contain the expected original-writer status `301`, current-reader status `401`, trait checksum `1141753146`, and generations `3` and `7` for D78 and D82. Those logs and save files are part of the verified old-save artifact. The source review and previous local acceptance already addressed save failure, editor frame ownership, migration and gameplay preservation; the final CI job retains and passes those gates.

## API, ZIP and extraction integrity

I audited all **eight selected artifacts**, containing **521 extracted files**. For every artifact, the actual ZIP byte count and SHA-256 equal both its GitHub API metadata and download receipt. Artifact IDs, names, workflow IDs and source identity agree. For every member, its actual extracted file and its bytes read directly from the ZIP agree with the recorded SHA-256; sizes and ZIP CRC values also agree. No artifact or extracted-member mismatch was found.

| Edition | Artifact ID | Kind | Files checked |
| --- | ---: | --- | ---: |
| Normal | `16356054799` | ROM | 1 |
| Normal | `16355739269` | Play-flow evidence | 191 |
| Normal | `16356133799` | Modal evidence | 58 |
| Normal | `16356891222` | Historical-save evidence | 9 |
| Candidate | `16356224190` | ROM and bank manifest | 2 |
| Candidate | `16356473315` | Modal evidence | 58 |
| Candidate | `16357381644` | Play-flow evidence | 191 |
| Candidate | `16357425034` | Regenerated complete bank | 11 |

The independent machine-readable result is `.bore2-generated/ds-play-flow/final-artifact-audit.json`. This is an audit of existing artifacts, not another emulator run.

## Release documentation and durable records

I reviewed `docs/DS_PLAY_FLOW_2026-12-09.md` and the compact public evidence under `docs/ds-play-flow/2026-12-09/release/`. The guide accurately describes named navigation, six-member/baby behavior, adjustable time/needs, menu pause, migration, direct Continue, safe return/travel, failed-save retention, editor exits and keeping an existing `.sav`. It retains the actual test scope and fresh-fixture wish qualification. Its current status states that normal and candidate DS builds are verified and downloads are available, and its Delete wording correctly describes two separate taps. The complete candidate workflow is now also confirmed successful by the final snapshots above.

The public package manifest matches both final files. `artifact-receipts.json` reproduces all eight checked API/receipt pairs. The decompressed `native-ci-records.json.gz` reproduces the original normal/candidate manifests, results, RAM receipts, audits, bank comparison and all seven preserved historical-save/build logs. `source-publication.json` matches the actual parent and reviewed/published tree. The public audit helper is identical to the reviewed helper; its usage correctly supplies `--repo` for the relocated copy. No production source, maintained test or workflow was edited during this review.

## Scope qualifications

- Native acceptance covers the tested emulator and 8 KiB EEPROM configuration. Physical DS/DSi timing, enhanced DSi mode, physical cartridges and 64 KiB flash remain outside certification.
- The fresh secondary fixture's completed-wish bitsets are zero; the checker proves preservation of those captured values. Nonzero player wish bits are exercised separately by historical saves. It does not establish every possible member/progress combination.
- The saved-state assertions concern the named identity, need/life, family, trait/progress and pose fields. Loading intentionally cancels transient actions and travel intentionally relocates arrivals. No claim of blanket serialized-byte equality across those operations is made.
- CI artifacts are retention-limited; the public compact records preserve identities and conclusions, while full screenshots, saves, RAM and exact ELFs remain associated with their identified artifacts.

All required source, local/native acceptance, published-source CI and final-ROM artifact gates are satisfied. The reviewed normal ROM and separate candidate ROM are ready for the coordinator's final delivery statement. No further gameplay or artifact re-audit is requested.
