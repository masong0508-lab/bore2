# Independent DS native evidence audit

## Verdict

**PASS for both DS variants. Both modal-input native evidence artifacts pass independent re-verification, and both playable ROMs match the ROMs used by their respective native replays byte for byte.** The embedded banks match the native manifests with exactly 126 tracks for the normal build and 127 for the separately labeled candidate.

No mismatch, failed acceptance condition, unexpected source change, incorrect track count, or corrupted evidence file was found.

The audit is against published source commit `079e77fbd060fd6cafd61f5c647f0455190dd775`, tree `b1fa03854023f05784e248503916db9a28669e9f`. The verifier was extracted directly from that Git commit, rather than relying on a possibly changed working-tree copy. The original extracted artifacts were read only; verification ran on separate copies under this directory.

## Evidence identities

| Variant | Workflow run | Native artifact | Expected / observed tracks | Independent verifier |
| --- | --- | --- | --- | --- |
| Normal DS | `48429930665` | `16345973788`, `bore2_ds_modal_input_native` | 126 / 126 | 69 checks pass |
| Candidate DS | `48429930678` | `16345623359`, `bore2_ds_full_bank_modal_input_native` | 127 / 127 | 69 checks pass |

Both artifacts contain 57 files. Their archive hashes agree with the GitHub artifact metadata, collection receipts, and locally computed SHA-256 values. Every extracted file matches its receipt's byte count, SHA-256, CRC32, and original ZIP member bytes. Metadata and receipts attach each artifact to the selected workflow run and exact published source SHA.

| Artifact | Archive SHA-256 |
| --- | --- |
| Normal DS native | `04f42e3f975c8ccfb82148af03ff5be53a6ca60f58bb40f3d133cc85b644c3ef` |
| Candidate DS native | `dbea4cd57bce2a0227f428a59ff0dbd7db84cedd035d725089124477eb3ecdcf` |
| Normal playable DS | `2fa6592a6928718153a8e7417172145a09018cf30c95bcc586d9027be9ee7f94` |
| Candidate playable DS | `18312ec58087bb75b1e99da808fbaee2a356272b2e57e7bb50053a72f6bef410` |

## Re-verification and integrity checks

For each native artifact, this audit:

- Validated the manifest's five source-file hashes against exact Git blobs at the published commit. The source set is the DS production main, host regression, native shell runner, native verifier, and emulator runner source. The manifest records a clean tracked working tree.
- Checked the archived rebuilt runner hash against the manifest, and the route, screenshot schedule, RAM schedule, field list, and DBGMEM addresses against the published verifier constants and archived symbol listing.
- Ran the published `ds_modal_input_check.py verify` on an isolated evidence copy. The regenerated `results.json` and `states.json` are **byte-identical** to the archived files. All 69 recorded checks pass for each bank.
- Regenerated all **18 PNGs** from native PPM captures. Every regenerated PNG is **byte-identical** to its original, and all PPM hashes agree with the result report and collection receipt.
- Revalidated all **eight complete 4 MiB RAM snapshots** against exact-frame telemetry and the ELF symbol-address map. The per-snapshot hashes are retained in the machine-readable audit JSON.
- Confirmed native music initialization reports the expected 126 or 127 tracks throughout the replay, and retained the selected bank and release-ROM hashes.

The 18 screenshot checkpoints include Menu navigation, Job selection while Cam is enabled, B close with held touch, fresh camera drag, live zoom, Menu opening by touch, Start close with held touch, and a second fresh drag. These are native runtime observations from the CI replay. This audit re-verifies those observations; it does not execute a new emulator run.

## Observed camera and simulation state

Both variants produce the same relevant camera state transitions:

| Frame / action | Yaw and target | Pitch | Distance | Drag | Modal state |
| --- | --- | --- | --- | --- | --- |
| 450, live baseline | 4096 | 4300 | 12000 | 0 | None |
| 1050, after all Menu camera-key tests | 4096 | 4300 | 12000 | 0 | Menu |
| 1110, touch selects Job | 4096 | 4300 | 12000 | 0 | Job |
| 1200, B closes Job during held touch | 4096 | 4300 | 12000 | 0 | None |
| 1290, fresh live drag | 5296 | 4600 | 12000 | 3 | None |
| 1350, live X zoom | 5296 | 4600 | 11520 | 3 | None |
| 1410, touch opens Menu | 5296 | 4600 | 11520 | 0 | Menu |
| 1500, Start closes during held touch | 5296 | 4600 | 11520 | 0 | None |
| 1590, another fresh live drag | 6496 | 4900 | 11520 | 3 | None |

The native checks also compare camera position and pan/follow/tool preferences, not just the values summarized above. The game clock advances from minute **708** at frame 450 to **728** at frame 1050 while Menu owns input, consistent with preserved simulation cadence.

## Release ROM linkage

The DS replay uses the normal compiled release ROM and matching ELF. It does not enable a game fixture. This differs from the separate PS1/Dreamcast People evidence, which deliberately uses instrumented test images and must not be substituted for playable release files.

| Variant | ROM SHA-256 recorded by native replay | Delivered-ROM comparison |
| --- | --- | --- |
| Normal 126-track | `748a6bbe307fc43b6e73bbb06c9b834efcd34423ef5995f6e46f6d10db89532c` | Exact match, artifact `16346507444` |
| Candidate 127-track | `4d9b94cd00584ab48c403d1266cd79f927db5413e82a8da5a56403511310c86d` | Exact match, artifact `16347592384` |

Candidate playable artifact `16347592384` is from the same workflow run as its native evidence. Its `out/bore.nds` is 22,938,112 bytes and is byte-identical to the ROM recorded in the native manifest. The embedded music marker, offset, and size agree with the manifest. Its 21,701,120-byte embedded bank has SHA-256 `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b`, has a valid `BDM2` header with exactly 127 tracks, and is byte-identical to the selected candidate bank in artifact `16347073009`.

Normal playable artifact `16346507444` is from the same workflow run as its native evidence. Its `bore2_dsi_079e77f.nds` is 22,542,848 bytes and is byte-identical to the ROM recorded in the native manifest. Its embedded music marker, offset, and size agree with that manifest. The embedded bank is 21,305,856 bytes, with SHA-256 `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2` and the expected `BDM2` header with exactly 126 tracks.

Both native manifests identify the same ELF SHA-256, `ebef1008fd3e4bd0c31d5e008d2073c117506e18a3967816bf34cce001e0c94d`; the selected music bank is packaged separately. Both playable artifacts omit the ELF. That limits a second direct ELF-file comparison, but does not limit the direct byte comparisons between delivered ROMs and native-tested ROMs. Both playable ZIPs and every receipt member were independently checked; all 11 files in the selected candidate-bank artifact were also checked against its same-run source metadata, ZIP, and receipt.

## Audit files and limits

`normal-audit.json` and `candidate-audit.json` retain exact source, archive, member, route, runner, RAM, capture, release-ROM and bank identities. `audit_ds.py` records the independent checks; `published/ports/dsi/test/ds_modal_input_check.py` contains the exact verifier bytes extracted from Git. The `normal/` and `candidate/` directories retain isolated regenerated results and verifier logs.

Root owns visual inspection of the affected screens and final cross-platform packaging. This audit establishes integrity and behavioral re-verification of the native DS evidence. It does not certify physical hardware, enhanced DSi mode, general frame rate, unrelated UI paths, or completion of every other workflow gate.
