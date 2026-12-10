# Independent final release review

## Verdict

**APPROVED for the exact two ZIPs and two standalone DS ROMs recorded below. No blocking findings remain.** This completes the delivery checks deferred in `final-release-review-draft.md`.

The application source is `793b412f879082cecc29408dbf0e7f7c14a34ac6`, tree `77bbc162bd3e765c84e886ebc0f47324ec88e23e`. That application tree is identical to the independently reviewed and locally tested `42c34df1f92e36e508f61f64900d2e80b0523927` tree. This final pass inspected delivered bytes and receipts; it did not rebuild the game or rerun emulators.

## Final CI

All seven required workflows completed successfully on the published source, at workflow attempt 1. Their seventeen unique jobs and all 375 recorded steps are successful. A new independent GitHub query confirms the final seven workflow conclusions and all nine candidate job conclusions, including Android render QA. The eight normal jobs agree with the independent successful receipts collected during the draft review.

The exact seven IDs are `48469613946`, `48469612093`, `48469612203`, `48469612048`, `48469611985`, `48469612000`, and `48469612044`. The canonical metadata, release-input workflow records, both package manifests and independent API records agree. `ci_complete_passed` is now the Boolean `true`.

Final canonical CI receipt SHA-256: `4dacf749aa5742402af11ad4f12e6579da2d243bd5a668b50b8652bdfa4bc399`.

Final release-input SHA-256: `6e8a6ce950011cdce45516a6024bc3ea6f335d16e8e02595eb14b1d45db98564`.

## Exact approved delivery files

Files are under `/workspace/scratch/afa59f52f896/deliverables/bore2-ds-everyday-flow/`.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `BORE2-Console-Ports-2026-12-09-793b412.zip` | 58,485,155 | `02f2526b649c9ada2b9c100c76b0bf8de22117535918f89f13d52cca877c42d6` |
| `BORE2-DS-2026-12-09-793b412.nds` | 22,550,016 | `fdc9cbc0e9669c238c5e6908c87e5ccba3a23964de33ae8aa8218f11ecb7678c` |
| `BORE2-Console-Ports-127-Track-Candidate-2026-12-09-793b412.zip` | 59,449,130 | `91271c7c501e234c33b4e145e92659310a02d0292f8c2cb7edfa92747c64d4b5` |
| `BORE2-DS-127-Track-Candidate-2026-12-09-793b412.nds` | 22,945,280 | `68f56edfc12d348e5a2f7dedc6fc86f601e0903eda0b18cb2c691067b86f8d39` |

## ZIP, manifest and instruction checks

Each ZIP contains exactly nine unique ordinary file entries: six playable files, `README.txt`, `DS_PLAY_GUIDE.md` and `manifest.json`. All entries have safe relative names; there are no encrypted members, links, duplicate or case-colliding names, or unexpected files. Both ZIPs pass complete CRC integrity checks.

The six playable files per edition are the full PS1 CHD, DS ROM, Dreamcast GDI and its three tracks. All twelve playable members are byte-identical to the previously approved source-artifact members and current input paths. The two standalone ROMs are byte-identical to their respective ZIP members and the locally tested/CI-audited ROMs.

Both GDI descriptors contain tracks 1, 2 and 3 with exactly the three included local filenames: `track01.bin`, `track02.raw` and `track03.bin`. Referenced track offsets are valid. The ZIPs keep the complete descriptor and track sets together under `Dreamcast/`.

Both embedded manifests exactly match their packaging receipts and the audited input records after removal of private local paths and the internal audit flag. They retain the correct source commit, edition, track count, all seven successful workflow receipts, original artifact/run/member association, member sizes and SHA-256 values. The standard edition remains 126 tracks; the separate candidate remains 127 tracks.

The delivered `DS_PLAY_GUIDE.md` is byte-for-byte the player guide committed at the reviewed application source, SHA-256 `dc45d5760e6cee3c60fe1a07609c76dad286132d0d78f13cad808ac74d0fb36b`. It is distinct from the separately prepared release notes; both documents were inspected. The player guide correctly describes the clock, independent need settings, input ownership, furnishing/services, basic housemate care and save preservation. Both READMEs name the correct edition/source, explain full GDI extraction, preserve existing save basenames, and state the emulator validation limits. No unsupported physical-console performance claim was added.

## Scope and retained limitations

The completed draft review already established the live GitHub artifact/source/bank associations, every collected DS and console archive/member hash, native evidence audits and the modal auditor's corruption refusals. The final package checks preserve those exact playable bytes; no broad host or emulator retest was needed.

The established evidence limits remain accurately stated. Some native People binaries and the candidate PS1 raw disc/production ELF are not exported; their particular binary identities are CI records. The shipped candidate PS1 CHD is the exact successfully verified CI artifact member. Emulator evidence does not certify physical-console performance, enhanced DSi mode, every save-flash type or a whole-game frame rate.

The root agent retains responsibility for publication and durable delivery. This reviewer did not modify tracked source, documentation, native evidence or the four approved output files.

## Machine-readable evidence

`final-output-identity.json` records all four output paths/sizes/hashes, all twelve playable member hashes, manifest and README hashes, GDI references, guide identity and final CI receipts. `final_output_review.py` is the bounded read-only verification used for this pass. Independent final API records are `final-complete-runs-independent.json` and `final-complete-candidate_jobs-independent.json`.
