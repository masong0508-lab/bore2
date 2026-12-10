# DS published-source CI collection and audit

**Result: both DS jobs and all ten archive audits passed.** The normal 126-track ROM and the 127-track candidate ROM are each byte-identical to the corresponding locally tested ROM. No product source, tracked file, Git ref, or final deliverable was changed in this collection task.

## Source and jobs

- Published source: `793b412f879082cecc29408dbf0e7f7c14a34ac6`.
- Source tree: `77bbc162bd3e765c84e886ebc0f47324ec88e23e`. This is the same tree tested locally as `42c34df1f92e36e508f61f64900d2e80b0523927`.
- Normal DS run `48469611985`, job `148890203941`: success, all 82 steps successful.
- Candidate DS run `48469613946`, job `148891259593`: success, all 21 steps successful.
- This report covers DS. The other candidate workflow jobs are tracked separately.

## ROMs ready for packaging

| Build | Bytes | SHA-256 | Artifact |
|---|---:|---|---:|
| Normal — 126 tracks | 22,550,016 | `fdc9cbc0e9669c238c5e6908c87e5ccba3a23964de33ae8aa8218f11ecb7678c` | 16364839545 |
| Full bank — 127 tracks | 22,945,280 | `68f56edfc12d348e5a2f7dedc6fc86f601e0903eda0b18cb2c691067b86f8d39` | 16366010361 |

Exact absolute ROM paths, archive hashes, run IDs, source identity and collection receipts are recorded in `package-inputs.json`. These are input files; final deliverables have not been copied or renamed.

The selected normal bank has SHA-256 `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2`. The candidate bank has SHA-256 `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b`. Each audit located the complete expected bank inside the actual downloaded ROM and verified the bank header and track count. The candidate bank artifact had already been collected by the root agent and was reused.

## Native archive audit

| Gate | Checks per build | Screenshots per build | RAM captures per build |
|---|---:|---:|---:|
| catalog | 34 | 22 | 2 |
| services | 250 | 63 | 63 |
| household | 46 | 14 | 11 |
| play-flow | 65 | 54 | 40 |
| modal | 70 | 18 | 9 |
| Total | 465 | 171 | 125 |

Every recorded audit passed independently for the normal and candidate builds. The auditors checked the exact committed source inventory, retained CI ELF, release ROM, soundtrack bank, deterministic input routes, source-pinned decoders, recorded states and raw RAM, save journals, disclosed fixture edits, screenshot digests, and PNG/PPM pixel equality. The services verifier-refusal receipts were retained and checked. These are read-only audits of CI output; no gameplay was rerun or assertion relaxed during collection.

Four representative archived images were inspected visually: the five named Furnish category rows, the insufficient-funds travel explanation, the household switcher, and Contacts availability labels. Their paths, hashes and observations are in `visual-inspection.json`.

The modal auditor is `.bore2-generated/ds-next-flow/audit_modal_evidence.py`, SHA-256 `5780bd2027d795f68233dd9d6457ed6abaf1d6b0b749bec8deb5ae27e8297237`. The approved catalog/services/household auditor remains unchanged at SHA-256 `65aea08f59fa3735b3667cbda408921336ccea994736ecb729a85e43be62d80e`. All helper identities and per-audit invocation receipts are recorded.

## ELF comparison

The normal and candidate CI retained ELFs are identical, SHA-256 `941e9d533eea32fe0161b3a5fbd20139dd74c9b6cb536eed7ea6d116830314e3`. The local ELF has SHA-256 `c7581e18ddfced6e93ab369f97b85c143977b24b8d88cf585bdb41878e17d42b`. Every PT_LOAD segment has identical loaded bytes, addresses, sizes, flags and alignment. Only the nonallocated `.comment` section differs: 152 bytes locally and 66 bytes in CI. This difference does not enter the ROM. The full section comparison and candidate equivalence receipt are retained.

## Historical saves

The archived D78 and D82 writer/current-reader gate passed. Both writers reported status 301 and both readers reported status 401 at frame 690, retaining trait checksum `1141753146`. D78 retained generation 3; D82 retained generation 7. Both 8 KiB saved journals decode with valid CRCs and valid household bounds. The CI job log independently contains both pass lines.

The oldsave artifact retains instrumented logs and saves, not the historical or instrumented ROM/ELF executables. This is a separate compatibility gate; it does not claim that the instrumented reader is byte-identical to the release ROM. The exact historical writer commits, raw log hashes, save hashes and decoded journal metadata are in `historical-save-audit.json`.

## Collected artifacts

Each archive was checked against the GitHub API source commit, workflow run, artifact ID, byte count and SHA-256 digest before safe extraction. Extraction rejected unsafe paths, duplicate/case-colliding members, links and special files; receipts include every member hash.

| Build | Artifact | ID | Files |
|---|---|---:|---:|
| normal | `bore2_ds_catalog_native` | 16365394033 | 60 |
| normal | `bore2_ds_household_native` | 16365143229 | 65 |
| normal | `bore2_ds_modal_input_native` | 16365576381 | 58 |
| normal | `bore2_ds_oldsave_compatibility` | 16365212828 | 9 |
| normal | `bore2_ds_play_flow_native` | 16365723906 | 191 |
| normal | `bore2_ds_services_native` | 16364662883 | 274 |
| normal | `bore2_dsi_rom` | 16364839545 | 1 |
| candidate | `BORE2-DS-full-content-unverified-candidate` | 16366010361 | 2 |
| candidate | `bore2_ds_full_bank_catalog_native` | 16366130092 | 60 |
| candidate | `bore2_ds_full_bank_household_native` | 16365786182 | 65 |
| candidate | `bore2_ds_full_bank_modal_input_native` | 16365219416 | 58 |
| candidate | `bore2_ds_full_bank_play_flow_native` | 16365960202 | 191 |
| candidate | `bore2_ds_full_bank_services_native` | 16365394825 | 274 |
| candidate | `full-content-127-bank-candidate` | 16364159731 | 11 |

Final job steps and full logs are retained under each build’s `ci-artifacts/.../metadata/` directory. Every collection receipt and every audit result is indexed by `DS_CI_AUDIT.json`.

## Scope limits

- 8 KiB emulator EEPROM only; no physical DS/cartridge or 64 KiB flash validation.
- Deterministic disclosed save fixtures exercise service and care cases; pristine new-game routes and ordinary controls are retained separately.
- Native evidence is scoped to the specified replay routes and captured frames; it is not an exhaustive long-session or hardware soak test.
- Historical compatibility artifact archives instrumented logs/saves, not the instrumented or historical ROM executables.

No failed CI gate, failed archive audit, mismatched ROM or omitted assertion was found. The tracked checkout remained clean on the published source.
