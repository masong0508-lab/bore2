# Published DS release evidence — 2026-12-09

Application source: [`b3d368233f55f60037a24ac062e1cc179f0d3d13`](https://github.com/masong0508-lab/bore2/commit/b3d368233f55f60037a24ac062e1cc179f0d3d13). The release date uses America/Chicago; the CI timestamps are UTC on December 10.

The normal and separate 127-track DS artifacts passed their published-source build, play-flow and modal-input checks. The files delivered to the user are byte-identical copies of the extracted GitHub artifacts. The accompanying [release guide](../../../DS_PLAY_FLOW_2026-12-09.md) explains the interfaces, time controls, fixes and save handling.

## ROM identities

| File | Tracks | Bytes | GitHub artifact |
| --- | ---: | ---: | ---: |
| BORE2-DS-2026-12-09-b3d3682.nds | 126 | 22,544,384 | 16356054799 |
| BORE2-DS-127-Track-Candidate-2026-12-09-b3d3682.nds | 127 | 22,939,648 | 16356224190 |

SHA-256 values:

- Normal: `054a2f2a4e2c1df39abe5a513f106729e13472cb08a81b2acd73c57372332544`
- Candidate: `cd895efc2b7d219c452f8b2ab2187e08d213413da5edee72ba4065c55e99deb4`

Both hashes also match the ROMs exercised by the earlier [local native acceptance](../native-local/README.md). The normal bank remains 126 tracks; the 127-track bank is packaged separately.

## CI and audit scope

- [Normal DS build](https://github.com/masong0508-lab/bore2/actions/runs/48450493140): all 73 steps passed, including the host suites, native gameplay gates, old saves and final artifact upload.
- [Regular build](https://github.com/masong0508-lab/bore2/actions/runs/48450493120): disc, generated-world coherence and stock People controls/layout jobs passed.
- [Full-content candidate](https://github.com/masong0508-lab/bore2/actions/runs/48450493148): the DS job passed, including its 65 play-flow and 70 modal-input checks. All nine jobs completed successfully, including PS1, Dreamcast and the Android installed rendering/compatibility suites.

Each DS play-flow capture contains 251 pinned source hashes, 54 screenshots and 40 complete RAM captures. The collected original ELF matches that artifact's manifest. The CI ELF differs from the local ELF outside the loaded segments; both loaded segments have identical addresses, sizes, flags, alignment and bytes, and both ROM hashes are identical across local/CI builds.

The six-member/upstairs route uses a disclosed fixture derived from a pristine release-ROM save; actions thereafter use the actual controller and stylus paths. Fresh-fixture completed-wish bitsets are zero. D78/D82 historical saves separately cover nonzero player wish bits. Persistent-save replay covers 8 KiB EEPROM, not physical cartridges or 64 KiB flash. These runs do not certify physical DS/DSi speed, enhanced DSi mode or a whole-game frame-rate target.

The [independent final review](final-release-review.md) approves source, native acceptance and the final delivery copies. It verified all eight selected archives and 521 extracted files without finding a mismatch. The machine audit is retained alongside it.

## Retained records

- `ci-status.json` records all three completed workflows and their final job/step inventories.

- `source-publication.json` binds the independently reviewed local tree to the published application commit. Later documentation-only commits do not change these ROMs.
- `package-manifest.json` records the final filenames, bytes, hashes and originating artifact IDs.
- `artifact-receipts.json` preserves API metadata and every extracted-file receipt for all eight selected normal/candidate artifacts. Archive sizes and SHA-256 digests match the API; extraction rejects unsafe paths. Only public API provenance URLs are retained.
- `native-ci-records.json.gz` contains the original normal/candidate play-flow and modal manifests/result inventories, RAM receipts, archived identity audits, bank comparison, normal collection verification and historical-save logs. Full screenshots, raw RAM, saves, routes and exact ELFs remain in the identified CI artifacts.
- `ci-elf-comparison.json` records the loaded-segment comparison.
- `audit_native_artifact.py` checks a complete extracted native artifact against an explicit ROM, verified local bank and source commit. Supply `--repo` when running this copy; it never follows the manifest's original CI bank path.

Re-audit an extracted play-flow artifact using its retained ELF and captures:

```sh
python3 audit_native_artifact.py /path/to/play-flow-artifact \
  --rom /path/to/matching.nds --bank /path/to/verified/dsmusic.bin \
  --tracks 126 --expect-commit b3d368233f55f60037a24ac062e1cc179f0d3d13 \
  --repo /path/to/bore2
```

Use `--tracks 127` with the candidate ROM and regenerated candidate bank. This is an archived identity/receipt audit; it does not rerun gameplay.
