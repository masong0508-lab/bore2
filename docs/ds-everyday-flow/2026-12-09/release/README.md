# Release evidence — DS everyday play and console stability

**Published-source CI passed: seven workflows, 17 jobs, first attempt. Both packages and standalone DS ROMs passed independent delivery review and match the tested bytes.** The successful candidate workflow includes its final Android rendering job; the DS and console audit reports retain their narrower ownership.

## Source identity

Published application commit: `793b412f879082cecc29408dbf0e7f7c14a34ac6`. Reviewed local commit: `42c34df1f92e36e508f61f64900d2e80b0523927`. Both contain tree `77bbc162bd3e765c84e886ebc0f47324ec88e23e`; the publication changes commit identity without changing source bytes. See the [publication receipt](../source-publication.json) and [local same-tree receipt](../native-local/same-tree-publication.json).

This pass covers readable DS Furnish and service lists, consistent pad/touch navigation, visible prices and refusal reasons, Contacts and physical service access, bounded housemate care, interruption-safe social actions, farm preflight, and PS1/Dreamcast cancellation ownership. The existing slower-time settings, independent passive need decay, and menu-pause behavior remain covered by regression checks. See the [gameplay record](../../../DS_EVERYDAY_FLOW_2026-12-09.md) and [console cancellation record](../../../CONSOLE_CANCEL_2026-12-09.md).

## Published-source workflows

All runs below name the published application commit. [ci-summary.json](ci-summary.json) provides the concise final seven-workflow/17-job receipt; [ci-status.json](ci-status.json) preserves full run/job metadata.

| Workflow | Run | Final result |
|---|---|---|
| DS normal build and native gates | [48469611985](https://github.com/masong0508-lab/bore2/actions/runs/48469611985) | Success |
| PS1 normal build and People | [48469612044](https://github.com/masong0508-lab/bore2/actions/runs/48469612044) | Success |
| Dreamcast normal build | [48469612000](https://github.com/masong0508-lab/bore2/actions/runs/48469612000) | Success |
| PS1 camera visual QA | [48469612093](https://github.com/masong0508-lab/bore2/actions/runs/48469612093) | Success |
| PS1 stream/memory and taxi QA | [48469612048](https://github.com/masong0508-lab/bore2/actions/runs/48469612048) | Success |
| PS1 historical memory cards | [48469612203](https://github.com/masong0508-lab/bore2/actions/runs/48469612203) | Success |
| Separate full-bank integration candidate, including Android | [48469613946](https://github.com/masong0508-lab/bore2/actions/runs/48469613946) | Success |

## Evidence map

| Record | What it establishes |
|---|---|
| [Source review and host checks](../source-review/README.md) · [independent combined review](../source-review/combined-review.md) | All 41 maintained DS host steps passed; resolved findings and failing baselines remain recorded. Actual-handler, sanitizer, layout and console pad-translation checks are distinguished from native execution. |
| [Combined local native acceptance](../native-local/LOCAL_NATIVE_REPORT.md) | All 19 orchestration steps passed on the frozen local source, covering both soundtrack editions and selected historical-save/stair regressions. |
| [DS CI audit](../ci-ds/DS_CI_AUDIT.md) · [machine report](../ci-ds/DS_CI_AUDIT.json) | Both downloaded ROMs, selected banks, source manifests and five native gates per edition: 465 recorded checks, 171 screenshots and 125 RAM captures per edition. |
| [Console CI audit](../ci-console/console-audit.md) · [machine report](../ci-console/console-audit.json) | Exact PS1/Dreamcast playable inputs, stock-memory bounds, historical cards, People and held-action cancellation evidence; 76 captures and 16 RAM snapshots across six native evidence sets. |
| [Final independent release review](final-review.md) | **Approved:** both completed packages and standalone ROMs, exact guide and manifests, complete disc files, and final CI receipts. |

The [DS records guide](../ci-ds/README.md) and [console records guide](../ci-console/README.md) explain the compressed audit/receipt collections. [Final candidate records](candidate-final-records.json.gz) preserve the completed run, all nine jobs and the last Android render log. Full native images, screenshots, RAM, input saves and retained binaries remain in the specifically identified GitHub artifacts. Original working paths in records are provenance, not required paths for readers.

## Checksums, fixtures and package receipts

Artifact receipts associate each download with its API artifact ID, source commit, workflow, archive byte count and SHA-256; safe-extraction receipts hash every member. Native manifests separately identify the source, ROM/ELF, selected soundtrack, fixed routes, symbols, captures and saves. Disclosed deterministic save fixtures exercise difficult service/household cases; those fixture edits are reconstructed and verified. Ordinary new-game routes remain distinct.

Both CI DS ROMs equal the corresponding locally tested ROM bytes:

| Edition | ROM SHA-256 |
|---|---|
| Normal, 126 tracks | `fdc9cbc0e9669c238c5e6908c87e5ccba3a23964de33ae8aa8218f11ecb7678c` |
| Separate candidate, 127 tracks | `68f56edfc12d348e5a2f7dedc6fc86f601e0903eda0b18cb2c691067b86f8d39` |

Local and CI DS ELF hashes differ only in a nonloaded compiler-comment section; all loaded segments are identical. Release images and instrumented console test images retain separate identities.

Created output records: [normal package receipt](normal-package.json), [candidate package receipt](candidate-package.json), and [delivery-file checksums](delivery-files.json). Each ZIP's `manifest.json` binds its six playable members—DS ROM, full PS1 CHD, and Dreamcast GDI plus three tracks—to the exact source artifacts, sizes and SHA-256 values. The [packager](package_release.py) consumes the [audited release inputs](release-inputs.json); the independent [final output identity check](final-output-identity.json) passed. The [delivery verification](delivery-verification.json) confirms that all four files retained their approved bytes after transfer. Output checksums are separate from the upstream CI archive checksums. The two editions contain the same gameplay, with separate soundtrack banks.

| Created ZIP | Bytes | SHA-256 |
|---|---:|---|
| Standard 126-track edition | 58,485,155 | `02f2526b649c9ada2b9c100c76b0bf8de22117535918f89f13d52cca877c42d6` |
| Separate 127-track candidate | 59,449,130 | `91271c7c501e234c33b4e145e92659310a02d0292f8c2cb7edfa92747c64d4b5` |

## Precise limits

- These are scoped emulator and actual-handler checks, not physical DS, PlayStation, Dreamcast, cartridge, memory-card or VMU certification. No 60 FPS or whole-game frame-rate claim is made.
- DS native coverage uses normal DS mode and 8 KiB EEPROM. Enhanced DSi behavior, physical cartridges and 64 KiB save-flash variants are outside these replays.
- Native routes and captured checkpoints establish the stated behaviors; they do not establish exhaustive world coverage or a long-session soak result.
- Historical DS compatibility retains instrumented logs and CRC-valid saves, not the historical/instrumented ROM executables. Candidate PS1 raw disc/production ELF and People test binaries are not exported; those specific identities rely on the recorded successful exact-source CI checks, as the console audit explains.
- The candidate Dreamcast verifier used a temporary evidence copy to rebind an absolute bank path to the exact collected bank. Original source, bank, route, RAM and capture bytes remained unchanged.
