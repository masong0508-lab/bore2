# Console clarity release collection plan

Status: preparation only. No remote action, artifact request, or download is authorized for this agent until the coordinator supplies the published source SHA. The coordinator owns publication and final delivery.

## Source and run selection

1. Pin the full published application/source SHA and tree. Keep later evidence-only commits separate. Fetch source into the local checkout and record the exact checked-in test/workflow hashes used to interpret evidence.
2. List workflow runs filtered by that SHA and `push` event. Preserve complete run/job/step/artifact API records, including attempt numbers, instead of relying on a dashboard color or the newest branch run.
3. Require every expected job to finish with `success`; cancelled, skipped, missing, or merely uploaded artifacts are not passes. Confirm each checkout/head SHA and run source match the pinned source.
4. If a retry becomes necessary, the coordinator diagnoses the failure first. Retain the initial failed logs/results and explicitly select the successful attempt's artifact IDs from its upload logs; duplicate artifact names across attempts must not be resolved by name alone.

## Required normal workflows and actual job display names

| Workflow file | Expected jobs |
|---|---|
| `build.yml` | `Generated-world map/lot coherence`; `disc`; `Stock PS1 People directory controls and layout` |
| `build-ds.yml` | `rom` |
| `build-dreamcast.yml` | `disc` |
| `ps1-camera-visual-qa.yml` | `ps1-camera` |
| `ps1-stream-motion-qa.yml` | `stock-city` |
| `ps1-save-compat-qa.yml` | `historical-cards` |

The three existing PS1 QA workflows are triggered by the selected `src/main.c` edit and remain part of the current release checks. Their native capture/save/stock-memory gates are not replaced by the new focused UI replay.

## Required candidate workflow and display names

Workflow `toukebox-integration.yml` / display name `BORE 2 full-content soundtrack integration candidate`:

- `native-banks`
- `ps1-disc`
- `ds-disc`
- `ps1-runtime`
- `dreamcast-disc`
- `android / bootstrap`
- `android / render-qa`
- `android / API 24 / 4096-byte pages`
- `android / API 35 / 16384-byte pages`

These names match the current reusable Android workflow and the previous raw CI job records. The console source change is expected to produce seven workflows / seventeen jobs in this matrix; recompute if the final changed-file set or workflows differ. Normal Android is not triggered by the presently selected console files. Its existing delivered 0.43 APKs need no replacement; candidate Android remains a required existing integration job without implying a new Android release.

## Playable artifacts and supporting identity evidence

| Variant | Artifact names to collect | Required files / use |
|---|---|---|
| Normal PS1 | `BORE2_release`, `bore2_disc`, `memreport` | Full/base CHD and all existing pack patches; raw BIN/CUE and ELF/map for identity/content checks; memory report. `BORE2-full` is a duplicate convenience artifact and need not be downloaded in addition to `BORE2_release`. |
| Normal DS | `bore2_dsi_rom` | Exactly the named `bore2_dsi_<source7>.nds`; hash must equal the ROM in the native modal manifest. |
| Normal DC | `bore2_dc_disc` | GDI, every referenced track BIN/RAW, ELF and `content/selection.sha256`; executable separate from user-playable image. |
| Candidate banks | `full-content-127-bank-candidate` | `port-candidate/port-candidate.json`, PS1 SONGS.BIN/catalog and DS dsmusic.bin; retain whole artifact/digest even when only needed members are used. |
| Candidate PS1 | `BORE2-PS1-full-content-unverified-candidate` | Full/base CHD, patches, `recovery-memory.txt`, candidate manifest. Current artifact does not contain raw BIN/ELF: offline content proof therefore also relies on its exact-head packaged-content verification step/log, rather than pretending to compare a missing release ELF. |
| Candidate DS | `BORE2-DS-full-content-unverified-candidate` | `bore.nds` and candidate manifest; NDS hash must equal the candidate modal manifest. |
| Candidate DC | `BORE2-Dreamcast-full-content-candidate` | GDI, referenced tracks, ELF, selected bank hashes, candidate manifest. |

Keep normal126 and candidate127 filenames/directories distinct. Do not silently rename the candidate as a full release; the new UI proof is scoped and does not establish every historical candidate acceptance item.

## New native evidence artifacts

| Port | Normal artifact | Candidate artifact |
|---|---|---|
| PS1 | `bore2_ps1_people_native` | `bore2_ps1_full_bank_people_native` |
| DC | `bore2_dc_people_native` | `bore2_dc_full_bank_people_native` |
| DS | `bore2_ds_modal_input_native` | `bore2_ds_full_bank_modal_input_native` |

Also retain current existing QA results needed for unchanged behavior: PS1 stream/taxi/historical cards and camera/film checks, DS flow/save/skate/visual/outing results, and DC title/film/build/taxi results. The relevant complete job logs are the canonical record of steps without standalone results artifacts. Download large raw capture bundles only as needed for a concrete failure or visual inspection, rather than duplicating every legacy image in the new report.

## Actual DS output contract inspected

`ds_modal_input_smoke.sh OUT [BANK_DIR]` uses existing `OUT/bore.nds` and `OUT/bore.elf` and creates `OUT/modal-input/`. If the restored runner lacks RAMDUMP/exact-shot telemetry, it rebuilds only the runner from checked-in code and existing core libraries; it does not rebuild the game. The artifact root is that directory's contents after Actions strips its common path.

- `manifest.json`: `commit`, `tracked_worktree_status`, `source_sha256`, `rom_sha256`, `elf_sha256`, `bank_tracks`, `bank_sha256`, `embedded_music`, runner hash, route, exact screenshot/RAM frame lists, fields and symbol addresses.
- `results.json`: `passed`, `method`, `commit`, `rom_sha256`, `bank_tracks`, `bank_sha256`, `checks`, `screenshots`.
- `states.json`, `route.txt`, `symbols.txt`, `emulate.log`, shot/telemetry lists, replay save, eighteen `modal_FRAME.ppm` plus PNG, and eight complete `ram_FRAME.bin` dumps.
- Replay: 1,620 frames; native Menu inputs/touch, Job selection, Back/Start with held touch, restored live camera movement, selected-bank music initialization and advancing simulation.
- PNG conversion uses Python stdlib/zlib, so no added Pillow dependency is needed for DS.

Acceptance: result passes; every check passes; commit/source hashes match published inputs; track count is exactly126/127 for its variant; bank hash matches selected bank and actual NDS bytes; delivered NDS hash equals both manifest/report; source state has no unexplained tracked modifications. Re-evaluate state assertions and RAM decoding using the checked-in verifier on an isolated copy, retaining original downloaded bytes and hashes. Inspect relevant before/Menu/Job/after screenshots at native size. Do not compare camera coordinates between independently seeded variants without first proving the fixture's complete initial state matches; the verifier's relational invariants apply within each replay.

## Actual People output contract inspected

Interface: `bash test/native_people_smoke.sh ps1 OUT` or `dreamcast OUT`; bank selected with existing `BORE_TOUKEBOX_PS1`. Files: `people_results.json`, `source-start.json`, `source-bank.json`, `route.txt`, `route.json`, `symbols.txt`, `build.log`, `emulate.log`; PS1 also `config.log`, `memory.txt`, `ram.bin` and `shots/**/frame_*.png`; DC also `people_ram.bin` and `people_*.ppm`. The initially proposed PS1 upload path covered only `people_ram.bin`; the workflow was corrected to retain the actual `ram.bin`, plus route JSON and prebuild source identity in all four People artifacts.

`source-bank.json` includes `commit`, complete `source_sha256` mapping, `tracked_changes`, `compile_flags`, `port`, `song_count`, `selected_override`, `soundtrack_sha256`, `catalog_sha256`, `packaged_soundtrack_verified`, `route_sha256`, and `image_sha256` for the native images/ELF. It checks that source bytes stayed unchanged throughout compilation and checks the bank extracted from the native image.

`people_results.json` includes `result` equal to `PASS`, `port`, `source_commit`, `song_count`, `soundtrack_sha256`, `source_bank_manifest`, four entry fields, sixteen symbol-decoded input/state samples, screenshot records, RAM byte count/hash, and the explicit emulator-only scope. Each screenshot record has label/path/dimensions/color count/text-band pixel counts/hash. There are eleven scripted captures on PS1 and twelve DC captures including its final frame. Both traces require six member rows, 13-row pages, 150-row jumps, Back to the phone, both Start exits, and no directory/phone simulation advance. Native captures use font look1; exact glyph bounds in all three font looks are covered by the separate production-source host gate.

People native builds have test-only entry/trace hooks and are not byte-identical to release images. Require same product-source hashes and selected bank, and preserve native ELF/image hashes plus compile flags; never claim the instrumented ELF is the exact delivered game ELF. Both PS1 release and instrumented fixture must independently retain at least16,384 bytes stock heap/stack headroom. Every reported screenshot/state must be present and match its recorded hash. Verify navigation and render font results and inspect crowded list/six-member detail captures on both consoles.

The checked-in verifier's `verify ps1 EXTRACTED_OUT` / `verify dreamcast EXTRACTED_OUT` needs only the retained identity, route, symbols, raw RAM and screenshots. Re-run it on an isolated copy and compare regenerated result bytes. It does not require retaining the large instrumented disc images; their build identities remain in the source/bank manifest and CI logs.

## Safe collection and archive provenance

`collect_artifact.py` in this directory is a small offline helper, not a replacement for the native validators. Given a downloaded ZIP and one exact GitHub artifact metadata object, it requires the expected source/run, non-expired status, exact API byte count and SHA256 digest, validates all member paths and types, and extracts into a new directory without overwriting evidence. It retains each extracted member's byte count, SHA256 and original ZIP CRC in a separate receipt. It rejects unsafe/duplicate paths, links/special files, encrypted members and archives larger than2GiB expanded.

```bash
python3 .superpowers/sdd/2026-12-09-console-clarity/collect_artifact.py \
  artifact.zip artifact-api.json extracted-new artifact-receipt.json \
  --source FULL_PUBLISHED_SHA --run EXACT_RUN_ID
```

Artifact names locate candidates, while exact IDs/upload logs select them. Store raw metadata and original ZIP alongside extraction receipts. No private/sign-in URLs or signed download URLs belong in the public evidence report.

## Packaging Dreamcast correctly

Parse each GDI with `shlex.split` and verify the first-line count equals the number of six-field track records. For this repository's generator the descriptor references `track01.bin`, `track02.raw`, and `track03.bin`, with 2048/2352/2048-byte sectors. Preserve descriptor text and each relative filename. Reject absolute paths, parent traversal, missing files, duplicate track IDs and impossible offsets. Copy all referenced tracks beside `bore2_dc.gdi` under one variant-specific directory; the user opens that GDI. Do not deliver the GDI alone or rename its tracks without rewriting and re-verifying its references. Keep ELF and evidence separately. Run the existing `tools/verify_packaged_music.py dc` against the packaged descriptor and bank after copying.

## Final report/delivery checks

Hash every packaged playable file, record source SHA/tree, exact run/job/attempt/artifact identities and bank variants. Require all delivered file hashes to equal collected artifacts. Include brief per-console boot instructions and variant labels in the package. Final chat distinguishes concrete UI/scan improvements from unmeasured physical-console FPS, and discloses any same-source retry. The coordinator owns the final publication, Library saving and user links.
