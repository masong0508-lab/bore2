# Independent review of the Android 0.43 release auditor

**Verdict: ready to use against completed CI artifacts.** No Critical, Important
or Minor findings; no unintended weakening compared with the preserved 0.42
auditor. Declined-to-judge list: `[]`.

This read-only review was performed by the independent `android43_code_review`
agent after its source review. It certifies auditor readiness, not completion of
the installed release checks.

| File at the original auditor review | SHA-256 |
|---|---|
| `audit-release.py` | `8a91257617752809964866da8be4072d90ec92071cd0a26d7d20e1cb122f020e` |
| `audit-player.py` | `166ecd7a1e60bc90fbd2ae3f8044ce92683a13d1360d73688bf16e045da4906c` |
| `release-pins.json` | `6b3f3e09745eb57154817b8c53c16c3ed15fe981757ef96fe19a0884f06f95d5` |
| `host-source-manifest.json` | `1170942710dcb019e0846d9b3e609baa78e935e31299fd47ea867ff86eded000` |

Pins identify application `79b1d05024033401e5df18a3e7fd9b5cd0723aae`,
tree `bf03a71f4a13204aa66dd19f3cf910571eb01a95`, version
`43` / `0.43-resident-focus`, and runs 48411930776, 48411930838 and 48411930696.
Missing or malformed pins fail closed, including Boolean values supplied where
integer workflow IDs are required.

The original 15 jobs, eight artifacts and four compatibility runs remain
required. AST comparison confirmed that artifact, job-log, audio-trace and
compatibility validators are unchanged from 0.42. Package/source identities,
archive digests and extracted bytes, installed results, manifests, banks and
alignment remain checked. The prior complete-care, bank and signer comparisons
now target 0.42. Signer changes remain reported rather than automatically
rejected, so delivery must explain any incompatible update.

The player validator checks five full typed saves per APK, exact keys and the
generated initial fixture. Both modal saves must be unchanged and both later
saves must equal one activity's complete result. One ordered raw marker interval
must contain four player events from one process/thread; saved events must equal
that raw trace. Production validators check a live interruption, matching pause
and resume, valid destination and remaining active time. Captured PNG/UI evidence
must show the initial controls, Music modal and returned Desk control, with tap
coordinates derived from the captured initial UI. All ten player saves are also
compared across the two soundtrack variants.

The normal CLI loads production validators and regenerates fixtures from a
verified clean detached checkout of the application commit. All 224 host inputs,
the manifest and complete host log match the published blobs. All 107 previous
manifest paths remain covered.

Independent focused verification passed 17 player/pins tests and nine retained
audio tests. The coordinator separately reran the combined 26 tests successfully.
Synthetic evidence tests are explicitly validator tests; they do not claim an
installed Android execution. The full artifact audit and visual inspection of
actual captures remain separate release gates.

## Follow-up review: explicit retry and artifact selection

The first full-content gameplay attempt stopped at the existing driver's input
calibration before sending its required second tap. Its evidence is retained in
`failed-full-render-attempt-1/`. One same-source failed-job rerun was requested;
the application and test assertions did not change.

The independent reviewer approved the narrow auditor adjustment with no findings
and declined-to-judge list `[]`. Pins now require normal/default attempt 1 and
full-content attempt 2. All attempt values must be positive integers, excluding
booleans, and each observed run must match its exact ID and expected attempt.
The full successful workflow/job/source checks remain required.

The selection file must contain exactly eight expected labels and eight unique
positive artifact IDs. A selected artifact must match its ID, expected name and
expected run before the original source, ZIP size, digest and extracted-byte
checks run. The report records the attempt map and selection-file hash. Complete
raw artifact metadata remains available, including an earlier artifact with the
same name if GitHub retains it.

The reviewer reconstructed the original reviewed auditor by reversing only
these additions and recovered its exact prior hash. The only change to the
player helper was removal of an unused import. Existing package, native,
fixture, player-save, timing, compatibility, care and source-equivalence logic
was not altered.

| File after the attempt-selection review | SHA-256 |
|---|---|
| `audit-release.py` | `bd7abd69240840baad6f0290fed3ae4f4172d7a63665b7e47021b3facbe41808` |
| `audit-player.py` | `4810a7e59452f9fe86f32f2fbca66d85b1e442f99c0eb1fb3cd454d96bd84b8d` |
| `test_audit_player.py` | `9159c72f46d6082a9e3e760a0e718fa2a57dea9aefcd00e8688acb481c3aa007` |
| `release-pins.json` | `57a02dfe824b476dea35f15186b68264eaeeaef410a5378fd274502d653c2dc5` |

All 20 player/pin tests and nine audio tests passed. Additional temporary
selector checks rejected wrong IDs, runs, names, ZIP digests and source
identities. At review time the incomplete six-artifact selection was correctly
rejected for missing the two gameplay archives. The full successful release
audit remains a separate gate.

## Follow-up review: the pre-background save schema

The independent reviewer approved one additional lifecycle correction with no
findings and declined-to-judge list `[]`. `saveLife()` writes 59 keys, while
`saveView()` writes the legacy `weekend` preference, including on backgrounding.
The Music-only player test does not require that background checkpoint.

The player audit now uses the shared `typed_save(..., pre_pause=True)` behavior.
This allows only an unwritten `weekend` key to be absent. Every other persisted
key and exact type remains required. Complete save comparisons still reject the
key appearing, disappearing or changing later. The report distinguishes observed
key count from the 60-key canonical schema and names any unwritten view key.

All 23 player/pin tests passed independently, including the original 60-key
case, all five states omitting `weekend`, its presence changing at every later
snapshot in either direction, arbitrary missing/extra keys and wrong types.
The nine audio tests remain unchanged. Reversing only this small correction in
memory reproduced the prior reviewed helper hash exactly.

Final reviewed `audit-player.py` SHA-256:
`e8882419ac565a8208bc45267068753188a591523c8fb65ac55141cc24a45a8d`.
Final reviewed `test_audit_player.py` SHA-256:
`c639c2723a2f8f414dc8727843fcc3992da237364bf10b29e0ce32a9cd52f8d2`.
The main auditor and release-pin hashes remain unchanged from the preceding
review. Actual native snapshot counts must still be checked when captures arrive.
